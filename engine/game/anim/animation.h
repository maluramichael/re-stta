// Animationswiedergabe der PDO-Modelle: Schlüsselspuren abtasten (Pools tset.dat/qtset.dat, assets/anim_keys.h),
// Knotenhierarchie zu einer Pose (je Knoten eine Matrix Knoten nach Modell), Zeit in Logik-Ticks mit Zwischenbildern.
// Die Pose zeichnet render/mesh_draw (Paket w5-modellbib); dieser Header kennt den Zeichenweg nicht.
//
// Belege im Nachbau (Nvidia-Stand, src/re/game):
// - anim_track_sample_53f5d0 (0x53f5d0, text_53.cpp): eine Spur abtasten. Knoten mit Art-Bit 1 (+0x28, kNodeKindStatic,
//   geprüft an Abschnitt 0) werden nicht abgetastet. Schlüsselpaar: der letzte Schlüssel mit Zeit <= t; ab der Zeit des
//   letzten Schlüssels gilt dieser, bei einem Schlüssel gilt er immer. Anteil = (t - zeit) * kehrwert (qtset +0x14),
//   Lage linear ((n - a) * anteil + a) mal Maßstab der Art (+0x58 = PdoModel::scale), Drehung über quat_nlerp_53cde0
//   (nlerp, kein slerp: Anteil auf 0..1 begrenzt, bei negativem Skalarprodukt zweiter Schlüssel negiert, normiert,
//   Vorzeichen nach 0x53cfb0). Am Ende und bei einem Schlüssel wird der Schlüssel unverändert kopiert.
// - Knotenmatrix: tqs_stack_push_53d780 (0x53d780): q = q_elter * q_knoten (quat_mul_53cef0, Hamilton-Produkt),
//   p = p_elter + R(q_elter) * p_knoten; quat_to_matrix4_53cb90 mit matrix_transform_vec3_53c7d0 ist die übliche
//   Drehung q v q* (nachgerechnet mit einem x87-Nachbau beider Funktionen). Spaltenweise also
//   Modell_kind = Modell_elter * translate(p) * R(q). Das achte Wort des Knochens (+0x38, "Maßstab") liest 0x53d780
//   nicht.
// - Reihenfolge: spw_instance_draw_recursive_541200 (0x541200, text_54.cpp) läuft den Baum in Vorordnung über die
//   Kinderzahl (+0x00) ab; Knoten 0 bekommt die Lage des Objekts (obj+0x18), also im Modellraum die Einheitsmatrix.
//   Daten: in allen 322 PDO ist Knoten 0 die Wurzel, jeder Elternindex kleiner als der eigene und die Vorordnung über
//   die Kinderzahl ergibt genau die Elternindizes aus +0x24 (Test "game: anim alle Animationen der Installation").
// - Ruhelage: spw_create_dynamic_object_data_53faa0 (0x53faa0, text_53.cpp) kopiert je Knoten die 8 Wörter ab +0x44
//   (Lage x, y, z, Drehung x, y, z, w, ein Wort vermutet Maßstab) in den Knochen, für jeden Abschnitt neu an dieselben
//   Plätze; es gilt also die Ruhelage des letzten Abschnitts. Knochen [0] = Knoten +0x08 ist der Spurindex, Knochen des
//   Knotens = +0x04; beide sind in allen Daten gleich dem Knotenindex.
// - Zeit: spw_animate_object 0x5422a0 (objects.cpp): Zeit += frame_seconds_avg (0x533f10, Mittel der letzten drei
//   Bilddauern) * 4800 (0x55ca0c) * Tempo, nur bei Tempo > 0; Länge = Animation +0x1c; mit Kanalbit 3 Halt auf der
//   Länge (Tempo 0, Rückruf +0x120), sonst je Umlauf Länge abziehen und Rückruf.
// - Anhängepunkte: spw_find_named_child_541890 (0x541890, text_54.cpp): Knoten des Abschnitts 0 mit Art == 2 und
//   Namen gleich ohne Groß-/Kleinschreibung über höchstens 0x14 Zeichen (fn_55ba20), erster Treffer nach Index.
//
// Namensraum restta::game::anim. Umsetzung: Paket w5-anim.
#pragma once

#include "assets/anim_keys.h"
#include "assets/pdo.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/math.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace restta::game::anim {

// Ticks der Animationszeit je Sekunde (0x55ca0c = 4800.0f, gleich assets::kTicksPerSecond).
inline constexpr float kTicksPerSecond = 4800.0f;

// Lage eines Knotens relativ zu seinem Elter: Knochen +0x1c (Lage) und +0x28 (Drehung x, y, z, w) im Original.
struct NodeTransform {
    vec3 pos;
    vec4 rot{0, 0, 0, 1};
};

// Pose eines Modells: je Knoten des Abschnitts (Reihenfolge wie PdoLevel::nodes) die Matrix Knoten nach Modell.
struct Pose {
    std::vector<mat4> nodes;
};

// Quaternionen (x, y, z, w) wie im Original.
vec4 quat_mul(vec4 a, vec4 b);             // Hamilton-Produkt a * b (quat_mul_53cef0)
vec4 quat_nlerp(vec4 a, vec4 b, float t);  // quat_nlerp_53cde0 samt Vorzeichenregel 0x53cfb0
mat4 quat_to_mat4(vec4 q);                 // Drehung q v q* (quat_to_matrix4_53cb90), ohne Normieren
mat4 node_matrix(const NodeTransform& t);  // translate(pos) * R(rot)

// Ruhelage eines Knotens: Wörter +0x44..+0x5c des letzten Abschnitts (0x53faa0), Lage ohne Maßstab (ORIGINAL).
NodeTransform rest_transform(const assets::PdoModel& model, size_t node);

// Abtastpunkt einer Spur: Zeit in Ticks und Maßstab der Lage (PdoModel::scale).
struct TrackSample {
    double time = 0.0;
    float scale = 1.0f;
};

// Eine Spur (gepackte Schlüssel) zur Zeit at.time abtasten wie 0x53f5d0. Ohne Schlüssel oder mit einem Index
// außerhalb der Pools: fallback.
NodeTransform sample_track(std::span<const uint32_t> keys, const assets::KeyPools& pools, TrackSample at,
                           const NodeTransform& fallback);

// Welche Pose: Abschnitt level, Animation animation (außerhalb, z.B. -1: Ruhelage) zur Zeit time (Ticks).
struct PoseQuery {
    size_t level = 0;
    int animation = -1;
    double time = 0.0;
};

// Pose zu query. level außerhalb: leere Pose.
void sample_pose(const assets::PdoModel& model, const PoseQuery& query, const assets::KeyPools& pools, Pose& out);
Pose sample_pose(const assets::PdoModel& model, const PoseQuery& query, const assets::KeyPools& pools);

// Index des Anhängepunkts name (Art == 2 in Abschnitt 0) oder -1. Die Suche des Originals in angehängten
// Unterobjekten (Knochen +0x44) gehört zur Instanz, nicht zum Modell.
int attach_point(const assets::PdoModel& model, std::string_view name);

// Verhalten am Ende der Animation (Kanalbit 3 in 0x5422a0).
enum class EndMode : uint8_t { Loop, Hold };

// Zeit einer Animation in Logik-Ticks, gezeichnet mit interpolierter Zeit (Entscheidung 13.2, architektur.md 3).
// Das Modell muss leben, solange der Spieler es nutzt (Besitz: Modellbibliothek des Einsatzes).
class AnimationPlayer {
public:
    AnimationPlayer() = default;
    explicit AnimationPlayer(const assets::PdoModel& model) : model_(&model) {}

    void set_model(const assets::PdoModel* model);
    const assets::PdoModel* model() const { return model_; }

    // Animation starten: Zeit 0 ohne Überblendung (0x5402d0 setzt 0.0, dann 0x5405b0). animation außerhalb: keine.
    void play(int animation, float speed = 1.0f, EndMode mode = EndMode::Loop);
    // Animation nach Namen (ohne Groß-/Kleinschreibung); false, wenn es sie nicht gibt (dann unverändert).
    bool play(std::string_view name, float speed = 1.0f, EndMode mode = EndMode::Loop);
    void set_speed(float speed) { speed_ = speed; }
    void set_mode(EndMode mode) { mode_ = mode; }

    int animation() const { return animation_; }
    float speed() const { return speed_; }
    EndMode mode() const { return mode_; }
    float length() const;  // Länge in Ticks (Animation +0x1c), 0 ohne Animation

    // Ein Logik-Tick: Zeit += seconds_avg * 4800 * Tempo, Schleife oder Halt. Speichert die Zeit unter der Nummer
    // tick_number (Interpolated::store); ohne Angabe gilt time.tick (bei der Spiel-Uhr gleich MainLoop::ticks()).
    // Rückgabe: wie oft das Ende erreicht wurde (Rückruf +0x120 im Original); im Halt höchstens 1, danach Tempo 0.
    int tick(const FrameTime& time);
    int tick(const FrameTime& time, uint64_t tick_number);

    float time() const { return time_.current(); }  // Zeit nach dem letzten Tick
    const Interpolated<float>& time_track() const { return time_; }
    // Zeit zum Zeichnen: zwischen den Ticks überblendet, über einen Umlauf hinweg vorwärts. Der Wert liegt wie die
    // gespeicherte Zeit auf float.
    double time_at(const DrawTime& draw) const;
    // Pose zum Zeichnen.
    void pose_at(const DrawTime& draw, const assets::KeyPools& pools, size_t level, Pose& out) const;

private:
    const assets::PdoModel* model_ = nullptr;
    int animation_ = -1;
    float speed_ = 1.0f;
    EndMode mode_ = EndMode::Loop;
    Interpolated<float> time_;
    int last_wraps_ = 0;  // Umläufe im zuletzt gespeicherten Tick (für time_at)
};

}  // namespace restta::game::anim
