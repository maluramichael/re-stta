// Kamera des Einsatzes (docs/engine/welt-terrain.md 3.4, Arbeitspaket W6; architektur.md 12 Zeile Kamera;
// Vorbereitung Welle 5). Eingefroren seit der Vorbereitung von Welle 5, Umsetzung Paket w5-kamera (world/camera.cpp).
//
// Zwei Teile:
// - make_camera_view: Ansicht für Renderer, Terrain und Kartenobjekte aus einer (interpolierten) input::CameraPose.
// - GameCamera: die Regeln der Spielkamera (camera_update_47bfa0 STTA 0x47bfa0: Schwerpunkt, Abstand, Augpunkt,
//   Kartengrenzen, Boden) als input::CameraWorld für input::CameraControl (input/camera_control.h).
//
// Festlegungen für alle Pakete (eingefroren, Grundlage für jeden, der Weltpunkte zeichnet):
// - Welt in m, z oben (world/units.h).
// - Sichtraum wie die CPU-Pipeline (render/projection.h, w = -1/z): Blick entlang -z, x rechts, y oben.
//   ViewParams::view bildet Welt in den Sichtraum ab (look_at(Augpunkt, Augpunkt + Blickrichtung, kUp) aus
//   core/math.h), ViewParams::model ist die Einheitsmatrix. Wer Weltpunkte zeichnet, rechnet sie selbst mit
//   CameraView::world_to_view in den Sichtraum (wie Renderer::draw_line_world).
// - Bildschirm: x nach rechts, y nach unten (ScreenVertex). Ein Punkt geradeaus liegt in der Mitte der Fläche
//   (center_x = Breite / 2, center_y = Höhe / 2), ein Punkt rechts davon bei größerem x, ein Punkt darüber bei
//   kleinerem y. w5-kamera wählt dafür die Vorzeichen von scale_x und scale_y und belegt es mit einem Test.
// - Sichtfeld: 0x3f32b8c2 (40 Grad, fn_4edb00) ist das SENKRECHTE Sichtfeld, das waagerechte rechnet 0x535640 mit
//   doppeltem Tangens (Befund w5-kamera; kMissionHfov und vertical_fov_like_original in world/frustum.h sind
//   vertauscht benannt; die Umbenennung steht aus).
// - Tiefe und nahe Ebene aus Eintrag 6 der Tabelle 0x560990 (fn_4edb00 ruft table_560990_entry(6) beim Anlegen der
//   Ansicht): nah 1 m, Tiefe 0,2 bis 0,9999 (render::depth_layer). Die ferne Ebene kommt NICHT aus der Tabelle,
//   sondern aus der Sichtweite des Levels (Leveltabelle +0x58, mission::LevelEntry::view_distance; je Bild
//   fern = sqrt(Augpunkt z² + Sichtweite²), MissionViewSettings unten). Korrigiert in der Vorbereitung von Welle 6.
// - Clip-Ebenen der Ansicht: nah, fern, links, rechts, unten, oben im Sichtraum; CameraView::frustum enthält
//   dieselben Ebenen in Weltkoordinaten in derselben Reihenfolge (world::Frustum::PlaneIndex).
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "input/camera_control.h"
#include "render/scene_state.h"
#include "world/frustum.h"
#include "world/heightfield.h"
#include "world/units.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace restta::world {

// Tiefenebene des Einsatzes in der Tabelle 0x560990 (render::depth_layer).
inline constexpr int kMissionDepthLayer = 6;
// Mindesthöhe der Kamera über dem Boden (obj_raise_to_ground_47c390, 0x55c358 = 2.0).
inline constexpr float kCameraGroundClearance = 2.0f;
// Rand, mit dem clamp_to_camera_42fd80 Punkte in die Kartengrenzen klemmt (0x55c4e4 = 15.0).
inline constexpr float kCameraBoundsMargin = 15.0f;

struct CameraView {
    render::ViewParams view;         // für Renderer::set_view bzw. render::SceneSink::set_view
    Frustum frustum;                 // dieselbe Pyramide in Weltkoordinaten (Terrainkacheln, Kartenobjekte)
    mat4 world_to_view;              // gleich view.view
    vec3 eye;                        // Augpunkt in der Welt
    vec3 forward{1.0f, 0.0f, 0.0f};  // Blickrichtung in der Welt, normiert
    int width = 0, height = 0;       // Fläche in logischen Pixeln
};

// Ansicht aus einer Pose für die logische Fläche width x height (Renderer::display()). Augpunkt pose.eye,
// Blickrichtung aus pose.look_yaw und pose.look_pitch (Kameraobjekt +0x44/+0x4c, camera_apply_view_47be00; die
// Zuordnung der Winkel belegt w5-kamera). Nach GameCamera::follow ohne CameraFree und CameraLook liegt pose.target
// in der Mitte der Fläche.
CameraView make_camera_view(const input::CameraPose& pose, int width, int height);

// Werte des Einsatzes aus der Leveltabelle 0x596478 (Ergänzung w5-kamera). fn_4edb00 kopiert den Eintrag nach
// 0x5b7f28 und übergibt +0x58 (0x5b7f80) als ferne Ebene an view_create_535680; Eintrag 6 der Tabelle 0x560990 liefert
// nur nah, Tiefe und Priorität. view_driver_call_74_534d80 setzt je Bild fern = sqrt(Augpunkt z² + Sichtweite²) und die
// Nebelfarbe aus Level +0x24 (über 0x5b7f4c und field58_exchange_5365d0, umgerechnet wie mission_fog_colour).
// make_camera_view mit drei Argumenten nimmt die Vorgaben dieser Struktur.
struct MissionViewSettings {
    float view_distance =
        500.0f;                // Level +0x58 (C1M1A 1200, häufigster Wert 500 bei 12 von 25); Vorgabe = Eintrag 6 fern
    float fov = kMissionHfov;  // vertical, in radians; the sniper scope narrows it (view_fov_set_46b860)
    render::Argb fog_colour = render::kDefaultFogColour;  // Feld 22 des Blocks; mission_fog_colour(Level +0x24)
};
CameraView make_camera_view(const input::CameraPose& pose, int width, int height, const MissionViewSettings& settings);
// Nebelfarbe aus der Levelfarbe wie view_driver_call_74_534d80: je Kanal trunc(sqrt(c / 255) · 255), Alpha 0.
render::Argb mission_fog_colour(render::Argb level_colour);

// Bodenhöhe mit Kartenobjekten (Brücken, ground_height_max_5061e0) an (x, y); leer außerhalb der Karte.
using GroundHeightFn = std::function<std::optional<float>(float x, float y)>;

class GameCamera final : public input::CameraWorld {
public:
    // ground lebt länger als die Kamera (Besitzer: world::World).
    explicit GameCamera(const Heightfield& ground);

    // Bodenhöhe mit Kartenobjekten (world::World::ground_height); ohne: nur das Höhenfeld.
    void set_ground_height(GroundHeightFn fn);

    // Kartengrenzen der Kamera wie camera_points_4f02a0 STTA 0x4f02a0 (min = Versatz, max = Punkte · Gitterschritt
    // plus Versatz, z + 1000; ein Gitterschritt über den letzten Punkt hinaus, welt-terrain.md 3.4).
    Box bounds() const;

    // Startpose ohne Einheiten (Entscheidung 13.9, architektur.md 13): Ziel über target_xy auf Bodenhöhe, Winkel und
    // Abstand aus den Vorgaben von input::CameraPose, Augpunkt und Blickwinkel wie nach einem follow ohne Gruppe.
    input::CameraPose start_pose(vec2 target_xy) const;

    // Ergänzung der Vorbereitung von Welle 6 (Umsetzung Paket w6-einsatzeinheiten in world/camera.cpp): Mitglieder der
    // Kameragruppen. Das Original sammelt die Einheiten mit Flag 23 (list_collect_flag23_47a860) und bildet daraus
    // Gruppen (cluster_groups_47a930); die Kamera folgt dem Schwerpunkt der gewählten Gruppe (camera_update_47bfa0).
    // Die Quelle liefert je Tick die Einheiten, die dafür zählen (game::units::UnitCameraGroup); ohne Quelle gibt es
    // keine Gruppen (Verhalten wie in Welle 5).
    struct Member {
        uint32_t unit = 0;  // game::units::UnitId
        vec3 position;
        vec3 direction{1.0f, 0.0f, 0.0f};  // Blickrichtung der Einheit (list_avg_vec3_47bb20)
        bool selected = false;
    };
    using MembersFn = std::function<void(std::vector<Member>& out)>;
    void set_members(MembersFn fn);

    // ---------------------------------------------------------------- input::CameraWorld
    // Ohne Quelle der Mitglieder gibt es keine Gruppen: next_group liefert -1 und setzt created nicht, group_direction
    // liefert false. Mit Quelle (set_members) bildet next_group die Gruppen wie das Original.
    int next_group(int current, bool& created) override;
    bool group_direction(int group, vec3& out) const override;
    // camera_update_47bfa0 ohne Auswahl: Augpunkt aus Ziel, Orbit und Abstand (orbit_pos_47c790), Blickwinkel aus
    // dem Orbit ohne CameraFree und CameraLook (orbit_target_offset_47bd50, orbit_pitch_47bda0), Ziel und Augpunkt in
    // die Kartengrenzen (clamp_xy_camera_points_47c310, Rand kCameraBoundsMargin), Augpunkt mindestens
    // kCameraGroundClearance über dem Boden (obj_raise_to_ground_47c390).
    void follow(input::CameraPose& pose, uint32_t flags, int group, double dt) override;

    // ---------------------------------------------------------------- Skriptfahrten
    // Ergänzung der Vorbereitung von Welle 7 (Umsetzung Paket w7-hud-ton in world/camera_script.cpp; Befund Integration
    // Welle 6: mission::ScriptHost::camera_move und camera_release hatten keine Wirkung). Fahrt wie
    // camera_control_setup_4f18b0 (Ziel und Augpunkt von, nach, Dauer in s; Verlauf und Blickwinkel belegt das Paket am
    // Nachbau), Ende nach der Dauer oder über camera_control_end_4f1bc0 (end_script). Solange eine Fahrt läuft, setzt
    // step_script die Pose statt follow; die Engine sperrt dann die Eingabe (Entscheidung 16 h).
    void begin_script(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, float seconds);
    void end_script();
    bool script_active() const;
    // Ein Tick der Fahrt mit der Dauer dt: schreibt pose. true genau im Tick, in dem die Fahrt endet (danach meldet
    // die Steuerung ScriptSignal "camera", mission/script.h kSignalCamera). Ohne Fahrt: nichts, false.
    bool step_script(input::CameraPose& pose, double dt);
    // Integration Welle 9 (w9-sequenzen, 13.28): Kamera einer Skriptsequenz je Tick auf eine Pose halten. Ohne laufende
    // Fahrt beginnt eine ohne Weg (sie endet nie von selbst, nur über end_script); sonst nur Ziel und Augpunkt
    // ersetzen, ohne Logzeile und ohne Ende-Meldung (begin_script je Tick schriebe je Tick eine Zeile und meldete
    // "camera").
    void hold_script(vec3 target, vec3 eye);

private:
    const Heightfield& ground_;
    GroundHeightFn ground_height_;
    MembersFn members_;  // Vorbereitung Welle 6 (w6-einsatzeinheiten)

    // Zustand der Skriptfahrt (w7-hud-ton, world/camera_script.cpp; im Original der Block 0x5b859c bis 0x5b8604).
    // Nur private Mitglieder mit Vorgabewerten, damit der Konstruktor in world/camera.cpp unverändert bleibt.
    struct ScriptRide {
        bool active = false;  // Bit 0 von 0x5b859c: Skript führt die Kamera (bis end_script)
        bool moving = false;  // Bit 3: Fahrt läuft (Weg > 0 und Dauer > 0, camera_control_flag1_set_4f19e0)
        bool done = false;    // Ende gemeldet, die Kamera hält die letzte Pose bis end_script
        vec3 target_from, eye_from, target_to, eye_to;
        vec4 rotation_from{0.0f, 0.0f, 0.0f, 1.0f};  // 0x5b85c0 (Quaternion x, y, z, w)
        vec4 rotation_to{0.0f, 0.0f, 0.0f, 1.0f};    // 0x5b85dc
        float target_distance_from = 0.0f, target_distance_to = 0.0f;
        vec3 direction;          // 0x5b85ec: Augpunkt von -> nach, normiert
        float length = 0.0f;     // 0x5b85f8
        float seconds = 0.0f;    // 0x5b8600
        float elapsed = 0.0f;    // 0x5b85fc
        float progress = 0.0f;   // letzter Anteil 0..1
        input::CameraPose pose;  // zuletzt geschriebene Pose
        uint64_t rides = 0, ends = 0, aborts = 0, steps = 0;
    };
    ScriptRide script_{};
    // Debug-Befehl "camera" (meldet sich beim ersten Aufruf einer Skriptfunktion an, wenn debug::active() gesetzt ist).
    mutable debug::Registration script_debug_{};
    mutable bool script_debug_tried_ = false;
    void script_debug_register() const;
};

}  // namespace restta::world
