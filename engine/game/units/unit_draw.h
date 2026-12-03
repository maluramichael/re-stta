// Laufzeiteinheiten zeichnen (docs/engine/objekte-einheiten.md 2.6, 3.8, 3.9; Paket w6-einheit): je Einheit das Modell
// ihres Typs (gfx::ModelLibrary), die Animation zu ihrem Zustand (Unit::anim, game/units/unit_anim_table.h,
// game::anim::AnimationPlayer), Lage und Richtung aus den Zwischenbildern (Unit::draw_position, draw_yaw), gezeichnet als
// Polygone über render::draw_mesh und render::SceneSink wie die Kartenobjekte (architektur.md 10). Kein OpenGL.
//
// Belege (Nvidia-Stand, Nachbau src/re/game):
// - Lage des Objekts: yaw_sincos_set_420980 (0x420980) setzt je Bild die Drehung als Quaternion um z mit dem halben
//   Winkel h = (atan2(-dx, dy) + pi) · 0.5 (0x53c590, 0x55c338 = pi, 0x55c308 = 0.5; z = sin h 0x53c9e0, w = cos h
//   0x53c9d0) aus der Blickrichtung (dx, dy) und die Lage der Einheit. Mit Unit::yaw (0 = +x) ist das die Drehung um
//   yaw + pi/2: die Modelle blicken in ihrem eigenen Raum nach -y (unit_model_to_world).
// - Detailstufe: fn_540eb0 (0x540eb0) nimmt für ein dynamisches Objekt mit mindestens zwei Abschnitten
//   level_by_threshold_535860(Ansicht, Abstand² Augpunkt 0x862850 zur Objektlage, Abschnitte - 1), sonst Abschnitt 0;
//   Schwellen wie die Kartenobjekte (world/map_objects.h, unit_lod_level).
// - Modell und Maßstab: Soldaten laden das Animationsmodell ihrer Klasse (anims_rule, model_names.h) mit dem Maßstab
//   der Einheit +0xa4 (entry_c8_message_413930: pow_path_by_unit_type_49b850, dann 0x545ca0 mit +0xa4); Bugs ihr festes
//   Modell (BugAnimTable) mit +0xa4 (Warrior 0x44fcc0, Klasse 0x8c mal 0.4). +0xa4 ist SIZE der Attributzeile
//   (Attribut +0x64, Einheit ab +0x40, objekte-einheiten.md 3.9; Warrior 1.4, Arbeiter 0.61, Soldaten 1.1).
// - Waffe: unit_weapon_model_load_42d7d0 (0x42d7d0) lädt "h<n>_<kürzel><stufe>m[L|R]" (mission_weapon_path) mit dem
//   Maßstab des Trägers; die Waffenklassen hängen sie mit spw_attach_by_locator_541c60 (0x541c60) an: Anhängepunkt "p"
//   (0x561258) des Trägers bzw. "pL" (0x565394) und "pR" (0x565398) bei zwei Waffen (gemeinsame Bits genau 8), an den
//   Punkt mit dem Tragepunktnamen in der Waffe ("H1".."H4", Vergleich ohne Groß-/Kleinschreibung über 0x14 Zeichen;
//   Beleg der Paarung am Ausrüstungsbildschirm 0x524420..0x5244a0, im Einsatz 0x45e5aa ff.). Gezeichnet wird die Waffe
//   so, dass ihr Punkt auf dem des Trägers liegt (vermutet aus 0x541c60: Platz und Gegenplatz der beiden Objekte).
// - Hüllkugel: PdoModel::extent (Kopf +0x38) ist die Mitte, PdoModel::radius (+0x34) der Radius einer Kugel um das Modell
//   (Daten: Soldat Mitte z 1.08, Radius 1.62; Befund gegen "vermutet Halbachsen" in assets/pdo.h).
//
// Ablauf (architektur.md 3): prepare nach dem Anlegen und nach Änderungen der Einheiten (lädt fehlende Modelle, gibt
// Spieler entfernter Einheiten frei), tick einmal je Logik-Tick nach den Systemen, die Unit::anim setzen (Phase E),
// draw je Bild nach Terrain und Kartenobjekten (set_view und flush macht die Szene).
//
// Besitz: Der Zeichner gehört der Szene des Einsatzes; die Modelle bleiben in der ModelLibrary. Vor
// ModelLibrary::release_all muss clear() laufen (die Spieler zeigen auf die Modelle).
#pragma once

#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/math.h"
#include "core/result.h"
#include "game/anim/animation.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/unit_anim_table.h"
#include "gfx/model_library.h"
#include "render/lighting.h"
#include "render/mesh_draw.h"
#include "render/types.h"
#include "world/camera.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::render {
class SceneSink;
}

namespace restta::game::units {

// Anhängepunkte der Waffen am Träger (Zeichenketten 0x561258, 0x565394, 0x565398).
inline constexpr std::string_view kWeaponPointSingle = "p";
inline constexpr std::string_view kWeaponPointLeft = "pL";
inline constexpr std::string_view kWeaponPointRight = "pR";

// Auswahlmarkierung (ABWEICHUNG: Das Original zeigt gewählte Einheiten über HUD-Grafik; die Engine zeichnet einen
// schlichten Ring aus Vierecken flach über dem Boden, bis das HUD-Paket eine belegte Markierung liefert.)
inline constexpr int kSelectionSegments = 16;
inline constexpr render::Argb kSelectionColour = 0xff40ff40u;
inline constexpr float kSelectionWidth = 0.12f;   // m
inline constexpr float kSelectionLift = 0.05f;    // m über der Lage der Einheit

struct UnitDrawStats {
    uint32_t units = 0;         // Einheiten in der Liste
    uint32_t drawn = 0;         // gezeichnet
    uint32_t culled = 0;        // von der Sichtpyramide verworfen
    uint32_t hidden = 0;        // UnitHidden
    uint32_t no_model = 0;      // ohne geladenes Modell (nicht vorbereitet oder Datei fehlt)
    uint32_t polygons = 0;      // vom Sink angenommen (Modelle, Waffen, Markierungen)
    uint32_t rejected = 0;      // vom Sink abgelehnt
    uint32_t weapons = 0;       // gezeichnete Waffenmodelle
    uint32_t markers = 0;       // Auswahlmarkierungen
    uint32_t nodes_hidden = 0;  // Knoten nah an der Kamera (render::MeshDrawStats)
    uint32_t nodes_faded = 0;
};

// Zustand einer Einheit im Zeichner (Debug, Tests).
struct UnitDrawInfo {
    UnitId id = kNoUnit;
    std::string label;
    std::string model;            // Modellpfad (leer ohne)
    bool loaded = false;
    AnimClass anim_class = AnimClass::Object;
    UnitAnim anim = UnitAnim::Idle;  // zuletzt umgesetzter Wunsch
    std::string animation;        // Name der laufenden Animation im Modell, leer ohne
    int animation_index = -1;     // Index im Modell
    int table_index = -1;         // Index der Namensliste (AnimChoice::index)
    int group = 0;                // Soldaten: Gruppe der Namensliste
    float time = 0.0f;            // Animationszeit nach dem letzten Tick (Ticks zu 1/4800 s)
    float length = 0.0f;
    float speed = 0.0f;
    anim::EndMode mode = anim::EndMode::Loop;
    uint32_t level = 0;           // zuletzt gezeichneter Abschnitt
    size_t weapons = 0;           // Waffenmodelle
    bool drawn = false;           // im letzten draw gezeichnet
};

// Modell nach Welt einer Einheit: Lage und Drehung um z mit yaw + pi/2 (0x420980).
mat4 unit_model_to_world(vec3 position, float yaw);
// Detailstufe wie fn_540eb0: unter zwei Abschnitten 0, sonst level_by_threshold_535860 mit dem Abstand² und dem festen
// Sichtfeld des Einsatzes (Faktor tan(20°) · 2.7474775 = 1).
uint32_t unit_lod_level(float distance_sq, size_t levels);

class UnitDrawer {
public:
    // models und types leben länger als der Zeichner. types: in der Engine type_table().
    UnitDrawer(gfx::ModelLibrary& models, std::span<const TypeEntry> types);
    ~UnitDrawer();
    UnitDrawer(const UnitDrawer&) = delete;
    UnitDrawer& operator=(const UnitDrawer&) = delete;

    // Attributtabelle (units/st_db_attr.txt) für Maßstab (SIZE), Geschlecht (Flag 2) und Ausbaustufe der Waffen.
    // Ohne: Maßstab 1, Geschlecht aus der Endung "_FEM" des Typnamens (vermutet), Stufe 0.
    void set_attributes(const AttrTable* attrs) { attrs_ = attrs; }
    // Licht der Modelle (Vorgabe: Grundfarbe 255, kein Licht, wie 0x53faa0 ohne Lichter).
    void set_lighting(const render::MeshLighting& lighting);
    // Textur mit Alpha (in der Engine TextureRegistry::is_alpha); leer: entscheidet der Renderer.
    void set_texture_alpha(std::function<bool(render::TextureId)> fn) { texture_alpha_ = std::move(fn); }
    // Auswahlmarkierung zeichnen (Vorgabe an).
    void set_selection_markers(bool on) { markers_ = on; }

    // Debug-Befehl "unitdraw" anmelden (im Konstruktor schon, wenn debug::active() gesetzt ist).
    void register_debug(debug::Registry& registry);

    // Lädt fehlende Modelle (Unit::model, sonst aus Typ und Art), legt je Einheit einen Spieler an, baut Waffenmodelle
    // für die erste Waffe neu, wenn sie sich geändert hat, und gibt Spieler entfernter Einheiten frei. Fehler beim Laden
    // gehen nach diag (Kennung "unitdraw.model"); die Einheit wird dann nicht gezeichnet.
    void prepare(const UnitList& units, Diagnostics* diag = nullptr);
    // Spieler einer Einheit freigeben (entfernte Einheit).
    void forget(UnitId id);
    // Alles freigeben (vor ModelLibrary::release_all).
    void clear();

    // Ein Logik-Tick: neuer Wunsch (Unit::anim oder Unit::anim_since_tick geändert) startet die Animation neu (Schleife
    // oder einmal, Die hält das letzte Bild, Dead beginnt dort), Tempo der Bewegung aus Unit::velocity, Zeit fortschreiben
    // (Interpolated::store unter tick).
    void tick(const UnitList& units, const FrameTime& time, uint64_t tick);

    // Zeichnet alle vorbereiteten Einheiten ohne UnitHidden: Lage und Richtung aus den Zwischenbildern, Hüllkugel gegen
    // view.frustum (Rest der Maske ist die Clip-Maske), Detailstufe nach Entfernung, Pose aus AnimationPlayer::pose_at,
    // Waffen an den Anhängepunkten, Auswahlmarkierung für UnitSelected. Ruft weder set_view noch flush.
    void draw(const UnitList& units, render::SceneSink& sink, const world::CameraView& view, const DrawTime& time,
              UnitDrawStats* stats = nullptr);

    const UnitDrawStats& last_stats() const { return last_stats_; }
    // Zustand einer Einheit; leer, wenn sie keinen Spieler hat.
    std::optional<UnitDrawInfo> info(UnitId id) const;
    std::vector<UnitDrawInfo> infos() const;
    size_t players() const;                       // Einheiten mit Spieler
    uint32_t model_loads() const { return loads_; }  // Aufrufe von ModelLibrary::load für neue Modelle

    // Modellpfad, den prepare für die Einheit nimmt (".pow" wie das Original), leer ohne.
    std::string model_path(const Unit& unit) const;
    // Maßstab beim Laden (SIZE der Attributzeile, Klasse 0x8c mal 0.4), 1 ohne Attribute.
    float model_scale(const Unit& unit) const;

private:
    struct Entry;
    Entry* entry(UnitId id);
    const Entry* entry(UnitId id) const;
    const TypeEntry* type_entry(TypeId t) const;
    void load_model(Entry& e, const Unit& u, Diagnostics* diag);
    void build_weapons(Entry& e, const Unit& u, Diagnostics* diag);
    void choose(Entry& e, const Unit& u, uint64_t tick);
    gfx::ModelId load(std::string_view path, float scale, Diagnostics* diag);
    void debug_lines(debug::Output& out) const;

    gfx::ModelLibrary& models_;
    std::span<const TypeEntry> types_;
    const AttrTable* attrs_ = nullptr;
    std::vector<render::Light> lights_;
    render::MeshLighting lighting_;
    anim::Pose pose_;  // Zwischenspeicher je Einheit in draw
    std::function<bool(render::TextureId)> texture_alpha_;
    bool markers_ = true;
    std::vector<std::unique_ptr<Entry>> entries_;  // Index = UnitId - 1
    UnitDrawStats last_stats_;
    uint32_t loads_ = 0;
    debug::Registration debug_reg_;
};

}  // namespace restta::game::units
