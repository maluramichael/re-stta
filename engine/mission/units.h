// Einheiten des Einsatzes anlegen (docs/engine/ki-missionen.md 2.3 bis 2.5 und 3.1 Schritte 5 bis 8,
// docs/engine/objekte-einheiten.md 3.1 bis 3.4 und 3.9; Paket w6-einsatzeinheiten, architektur.md 14).
//
// Herkunft der Einheiten im Original (Nvidia-Stand, Basis 0x400000; Nachbau src/re/game/*.cpp), Reihenfolge wie im
// Ladeteil von fn_4edb00 (src/re/game/text_w24_9.cpp):
//   5. placement_file_import_487a90: P-Zeilen der placement.txt (mission/mission_files.h), F-Zeile = Datendatei mit
//      Label, SetDormant, Visible, HPScale (PLParser). c1m1a und endgame haben keine placement.txt.
//   6. mission_object_callbacks_register_4f0df0 (nur wenn table_58cd38_get4(1) == 0 oder table_58cd38_entry(2)+4 == 0,
//      vermutet Einzelspieler): je Kartenobjekt einer Klasse über tree_call_by_name1c_field_ec_54ac20 eine Einheit an
//      seiner Lage (misscont_feature_create_4f0d40, Nachricht 0x113): "TelePort Gate" -> 0x3f (Computer),
//      "Twin50 Base" -> 0xc6, "Twin80 Base" -> 0xc7, "GeoThermalGenerator" -> 0x47 (alle drei Mensch, send_11b),
//      "Target Red" -> 0x2c, "Target Green" -> 0x2b, "Target Blue" -> 0x2a (Computer). Das sind die Klappziele des
//      Schießstands von C1M1A (c1m1a_find_special_units_4e81b0 zählt sie über Nachricht 0x135). "WindMillShaft" bekommt
//      nur einen Rückruf (0x4f0cf0), keine Einheit. Fehlschlag: "[MISSCONT] Error: Failed to auto-create Feature".
//      Danach nodes_type_8_params_msg_4fe6e0 (Effekte an Typ-8-Knoten) und nodes_type_c_cwarm_spawn_4fabd0 (Objekte an
//      Typ-0xc-Knoten): keine Einheiten, nicht hier.
//   7. misscont_spawn_uber_bugholes_4f1330: je Typ-9-Knoten mit Schalter 0x1000000 ein Wanzenloch Typ 0x22 (Computer)
//      an der Lage des Knotens; mit 0x4000000 ein Uber-Wanzenloch (Notiz "%d %d %d", zweite Zahl = Anzahl, Kandidaten
//      sind die Nachbarn ohne 0x4000000, höchstens 39, node_collect_4f1300). In der Installation hat kein Knoten
//      0x4000000 (alle 25 bstarnetwork.txt geprüft).
//   8. misscont_create_units_4f00e0: Strike-Team aus den Zugplätzen 36 bis 56 (Zug +0x1f4 = +0x164 + 36 * 4,
//      21 Plätze), je belegtem Platz Logzeile "MISSCONT: Creating Unit [%d]: [%s],[%d]" (0x5854a0: Platz, Name,
//      Soldat +0x40), Typ = wirksamer Typ (last_not_minus1_of3_at48_4aea90), Werte = add_slot_block_4b1470 (Nachricht
//      0x233), Waffen Soldat +0x88/+0x8c (0x23c), Technik +0x90/+0x94 (0x240). Die Beschreibung der Nachricht 0x113
//      hat keine Lage (Wörter 2 bis 4 bleiben 0) und Blick (0, 1, 0) (Wort 12 = 1.0). Danach Nachricht 0x11f an UNIMAN
//      (L_498c92): Einheiten mit Flag 0x10000000, deren Antwort auf 0x21c 0 ist, bekommen Flag 23 (0x800000); nur sie
//      sammelt die Kamera (list_collect_flag23_47a860) und nur sie stellt formation_apply_492390 auf.
//   Das Missionsskript setzt das Strike-Team erst beim Missionsbeginn ab: c1m1a_begin_mission_4e7ab0 schickt 0x915 mit
//   der Lage des Knotens "SS1" (foreach_result_488110); der Handler des Skripts (c1m1a_message_4e6b20, L_4e71ef,
//   "C1M1A: Dropship landed" 0x57ae20) ruft dispatch_133_497b60("launch_v", Lage, Blick (0, 1, 0)), UNIMAN 0x133
//   (L_49910f) ruft formation_apply_492390 mit der Formation Launch_V aus formations.txt. land_strike_team unten.
//
// Sonderfiguren: Skripte suchen Einheiten über das Label (+0x100, PLParser-Schlüssel Label, strcpy_at_100_49b310)
// und Flag 0x10000 (c1m1a_special_unit_reid_4e82a0: Label "Reid" 0x57b2d8). Major Reid steht nur in der Platzierung von
// c1m1d (Datendatei c1m1d_reidstats.txt); c1m1a hat keine placement.txt, darum findet "C1M1A: Find Special Units"
// dort keinen Reid und c1m1a_enable_major_reid_4e87f0 wirkt auf keine Einheit (send_11a_49ad60(0) liefert 0). Die
// Sonderfigur von c1m1a über Nachricht 0x71d an den HUD (+0x68) ist eine Einheit des Strike-Teams (vermutet der
// Leutnant). Andere Skripte legen ihre Figuren selbst an (fn_4f2740, z.B. c3m5_spawn_cheng_4e22a0 mit Label "Cheng"),
// dafür spawn_unit.
//
// Typbereiche (Kategorien des Typkatalogs 0x58e9f0, game/units/type_catalog.h; Zuordnung zu UnitKind hier):
//   13..28 Bugs -> Bug; 92..109 Anzüge, 110..142 und 211..213 Terraner -> Soldier (wirksamer Typ eines Soldaten);
//   201 Fahrzeug und 198/199 Geschütze Twin50/Twin80 -> Vehicle; alles andere (Kulisse 29..71 mit Wanzenloch 0x22 und
//   Klappzielen 0x2a..0x2c, Kamera 202, Munition, Geschosse, Waffen, Technik) -> Structure.
//
// Werte aus st_db_attr (game/units/attr_table.h): Die Laufzeiteinheit trägt ab +0x40 die Attributwerte mit Versatz
// +0x40 (objekte-einheiten.md 3.9, vermutet): HP +0x44 -> +0x84 (Gesundheit; plparse_scale_493570 multipliziert genau
// +0x84 mit HPScale, das bestätigt die Zuordnung), SIZE +0x64 -> +0xa4 (unit_refill_in_range_46d0d0 nimmt +0xa4 als
// Radius: Radius = SIZE, vermutet), SPD +0x50 -> +0x90 (Einheit offen; Unit::max_speed setzt die Bewegung, hier 0).
// Flags +0x18 = Attribut +0x94 (Flag 0x10000 Terraner). Beim Strike-Team ersetzt Nachricht 0x233 die Werte durch den
// wirksamen Block des Soldaten (game::units::effective_stats).
#pragma once

#include "ai/formation_file.h"
#include "core/debug_commands.h"
#include "core/math.h"
#include "core/random.h"
#include "core/result.h"
#include "game/units/attr_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "mission/mission_files.h"
#include "mission/script.h"
#include "world/camera.h"
#include "world/terrain_file.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::nav {
class NavMesh;
}

namespace restta::mission {

// Bodenhöhe an (x, y), leer außerhalb der Karte (world::World::ground_height in der Engine).
using GroundFn = std::function<std::optional<float>(float x, float y)>;

// Plätze des Strike-Teams im Zug (misscont_create_units_4f00e0: ebx von 0x24 bis 0x38).
inline constexpr int kStrikeTeamFirstSlot = 36;
inline constexpr int kStrikeTeamSlots = 21;
// Platz des Leutnants: Vorlage des Kampagnenzugs setzt LtName und Gesicht auf Platz 36
// (platoon_new_from_template_4af050, game::units::kTemplateLeaderSlot), training.plt hat dort "Unit36" mit dem Namen
// aus LtName, und der Führer der vier Trainingsvorlagen (best_slot_le6_4affd0, game::units::preset_leader_slot) ist in
// allen vier Platz 36 (Datentest). Dass das Spiel den Leutnant an diesem Platz erkennt, ist vermutet (Ausgang "Leutnant
// tot" liest w6-missionsskript).
inline constexpr int kLieutenantSlot = 36;

// Typen der Kartenobjekte (mission_object_callbacks_register_4f0df0) und der Wanzenlöcher (0x4f1330).
inline constexpr game::units::TypeId kTypeBughole = 0x22;      // ST_UNIT_TYPE_PE_BUGHOLE
inline constexpr game::units::TypeId kTypeTargetBlue = 0x2a;   // ST_UNIT_TYPE_PE_POPTARGET_BLUE
inline constexpr game::units::TypeId kTypeTargetGreen = 0x2b;  // ST_UNIT_TYPE_PE_POPTARGET_GREEN
inline constexpr game::units::TypeId kTypeTargetRed = 0x2c;    // ST_UNIT_TYPE_PE_POPTARGET_RED

// Kartenobjekt mit Einheit (Schritt 6): Klassenname des Kartenobjekts -> Typ und Partei.
struct FeatureRule {
    std::string_view class_name;
    game::units::TypeId type = game::units::kNoType;
    game::units::Side side = game::units::Side::Computer;
};
// Die sieben Regeln in der Reihenfolge von 0x4f0df0.
std::span<const FeatureRule> feature_rules();

// Ein Kartenobjekt mit Klasse und Lage (FOBI-Instanz; Lage = Verschiebung von to_world, im Original Knoten +0xc).
struct MapFeature {
    std::string class_name;  // Klassenname des Modells (FOBJ+0x14), wie tree_call_by_name1c_field_ec_54ac20 vergleicht
    std::string name;        // Instanzname (FOBI+0x00), nur für Log und Debug
    vec3 position;
    uint32_t instance = 0;  // Index in MapFile::instances
};
// Alle Instanzen der Karte in Dateireihenfolge. Vergleich der Klasse wie strcmp (genaue Schreibung, vermutet).
std::vector<MapFeature> map_features(const world::MapFile& map);

// Art aus dem Typbereich (Kopf).
game::units::UnitKind unit_kind(game::units::TypeId type);
// Partei aus einer Platzmaske (1 Mensch, 2 Computer; niedrigstes gesetztes Bit wie lowest_set_bit 0x53c5e0); 0 und
// höhere Bits ergeben Computer.
game::units::Side side_from_mask(uint32_t mask);
// Blickrichtung als Winkel um z (0 = +x) aus einem Vektor in der Ebene; Nullvektor ergibt 0.
float yaw_from_direction(vec3 dir);

// Was das Anlegen braucht. Alles außer types und attr ist optional.
struct SpawnContext {
    const game::units::TypeCatalog& types;
    const game::units::AttrTable& attr;
    // Die 57 Plätze des Zugs (game::units::PlatoonSoldiers bzw. soldiers_from_platoon); leer: kein Strike-Team.
    std::span<const std::optional<game::units::Soldier>> platoon{};
    const nav::NavMesh* nav = nullptr;       // Knoten (Wanzenlöcher); nullptr: keine
    const MissionFiles* files = nullptr;     // Platzierung und Datendateien; nullptr: keine
    std::span<const MapFeature> features{};  // Kartenobjekte (map_features)
    GroundFn ground;                         // Bodenhöhe; leer: z aus der Quelle
    MsvcRand* rng = nullptr;                 // Zufall des Einsatzes (nur Uber-Wanzenlöcher)
    Diagnostics* diag = nullptr;
    // Logzeilen wie das Original (ohne Zeilenumbruch); leer: restta::log::info.
    std::function<void(std::string_view)> log;
};

// Ergebnis eines Anlegens.
struct SpawnReport {
    int placement = 0;                                    // aus placement.txt
    int features = 0;                                     // an Kartenobjekten
    int bugholes = 0;                                     // an Typ-9-Knoten
    int strike_team = 0;                                  // aus dem Zug
    int scripted = 0;                                     // über spawn_unit
    int failed = 0;                                       // nicht angelegt (Typ unbekannt)
    std::array<int, game::units::kTypeCount> per_type{};  // angelegte Einheiten je Typ
    // Name des Soldaten je Einheit des Strike-Teams (Debug-Ausgabe; das Original setzt kein Label für sie).
    std::vector<std::pair<game::units::UnitId, std::string>> names;
    // Seit w7-einsatzstart: Index in Placement::units (= MissionFiles::unit_bug_data) je angelegter Einheit der
    // Platzierung, in Anlegereihenfolge (spawn_placement). Grundlage für apply_placement_bug_data.
    std::vector<std::pair<size_t, game::units::UnitId>> placement_units;
    int total() const { return placement + features + bugholes + strike_team + scripted; }
};

// Neue Einheit eines Typs mit den Werten aus Typkatalog und st_db_attr (Kopf), Lage über Unit::place (z aus ground,
// wenn gesetzt und auf der Karte, sonst p.z), ohne sie in eine Liste zu legen. Modell: Animationsmodell des Typs
// (game::units::anims_rule), sonst leer (unit_draw wählt aus dem Typkatalog). Structure bekommt UnitNoSelect.
game::units::Unit make_unit(game::units::TypeId type, game::units::Side side, vec3 p, float yaw,
                            const SpawnContext& ctx);

// Schritt 5: Einheiten der Platzierung (ctx.files). Datendatei: Label, SetDormant -> UnitAsleep, Visible=false ->
// UnitHidden, HPScale (nur mit PlacementUnit::runs_hp_scale, Faktor auf Gesundheit). Gibt die Zahl zurück.
int spawn_placement(game::units::UnitList& units, const SpawnContext& ctx, SpawnReport* report = nullptr);
// Schritt 6: Einheiten an Kartenobjekten (ctx.features, feature_rules).
int spawn_features(game::units::UnitList& units, const SpawnContext& ctx, SpawnReport* report = nullptr);
// Schritt 7: Wanzenlöcher an Typ-9-Knoten (ctx.nav). Label = Notiz des Knotens (für bh_<Notiz>.txt).
int spawn_nav_objects(game::units::UnitList& units, const SpawnContext& ctx, SpawnReport* report = nullptr);
// Schritt 8: Strike-Team aus ctx.platoon, Plätze 36..56, Lage (0, 0, Boden), Blick +y wie das Original; Flags
// UnitStrikeTeam | UnitCameraGroup, Platz 36 zusätzlich UnitLeader; platoon_slot = Platz.
int spawn_strike_team(game::units::UnitList& units, const SpawnContext& ctx, SpawnReport* report = nullptr);

// Für ScriptHost::spawn der Missionssteuerung: Typ über type oder type_name ("ST_UNIT_TYPE_..."); ohne Typ mit model
// ein Objekt (UnitKind::Object). kNoUnit bei unbekanntem Typ (Diagnose mission.spawn_type).
game::units::UnitId spawn_unit(game::units::UnitList& units, const SpawnRequest& req, const SpawnContext& ctx,
                               SpawnReport* report = nullptr);

// Alles in der Reihenfolge von fn_4edb00 (Schritte 5 bis 8), danach eine Logzeile je Typ ("MISSCONT: Units [Typ]: n",
// eigene Zeile) und die Summe.
SpawnReport spawn_mission_units(game::units::UnitList& units, const SpawnContext& ctx);

// Formation, mit der das Training absetzt: c1m1a_message_4e6b20 (L_4e71ef) übergibt "launch_v" (0x57513c) klein
// geschrieben, formations.txt heißt den Abschnitt "[ Launch_V ]". Die Suche des Originals (UNIMAN Nachricht 0x12f,
// Liste aus named_array_add_499cd0) vergleicht darum vermutet ohne Groß-/Kleinschreibung (nicht gelesen).
inline constexpr std::string_view kLandingFormation = "launch_v";
// Formation nach Namen ohne Groß-/Kleinschreibung bei A bis Z (ai::FormationFile::find vergleicht genau); nullptr ohne.
const ai::Formation* find_formation(const ai::FormationFile& file, std::string_view name);

// Strike-Team absetzen wie dispatch_133_497b60 -> formation_apply_492390 (Formation aus formations.txt, im Training
// "Launch_V"): Führer (UnitLeader, sonst die erste Einheit) genau an position, die übrigen in Reihenfolge der Kennung
// an die Plätze 1.. der Formation (Versatz relativ zu Platz 0, gedreht von der Blickrichtung des Platzes 0 auf facing,
// Drehung um z), höchstens Count und 24 Einheiten. Nur Einheiten mit UnitCameraGroup (Flag 23 im Original).
// ABWEICHUNG: Das Original schickt jeder Einheit Nachricht 0x24b (Ziel, Blick) und prüft das Ziel mit
// trace_point_move_4a0350; hier wird jede Einheit sofort dorthin gesetzt (Unit::place), ohne Strahltest. Ohne Formation
// stehen alle an position. Rückgabe: Zahl der gesetzten Einheiten.
int land_strike_team(game::units::UnitList& units, vec3 position, vec3 facing, const ai::Formation* formation,
                     const GroundFn& ground);
// Dasselbe mit Prüfung der Plätze gegen das Wegnetz (seit w7-einsatzstart, additiv): formation_apply_492390 schickt
// jede Einheit an den Endpunkt von trace_point_move_4a0350 (Bewegungstest vom Führer aus um den Versatz des Platzes
// durch die Regionen des Netzes, find_entry_containing_point_488dc0 und ground_height_objects_488fd0); liegt der Führer
// in keiner Region, gilt Führer + Versatz ungeprüft. Näherung (vermutet, der Bewegungstest ist nicht nachgebaut): liegt
// der Platz außerhalb des Netzes, nimmt die Engine den letzten Punkt der Strecke vom Führer zum Platz, der noch in
// einer Region liegt (Halbierung, 16 Schritte). nav == nullptr verhält sich wie die Fassung oben.
int land_strike_team(game::units::UnitList& units, vec3 position, vec3 facing, const ai::Formation* formation,
                     const GroundFn& ground, const nav::NavMesh* nav);

// Schwerpunkt (x, y) der lebenden Einheiten mit UnitStrikeTeam, leer ohne (Startpose der Kamera, Entscheidung 13.9).
std::optional<vec2> strike_team_centre(const game::units::UnitList& units);

// ---------------------------------------------------------------------------------------------------------------
// Seit w7-einsatzstart (additiv)

// Bug-Daten der Platzierung an die angelegten Bugs (ki-missionen.md 2.5; im Original liest parse_state_lines_43e670
// beim Anlegen einer Einheit mit Datendatei, uniman_create_unit_497420, die gebundene Datei). Für jede Einheit aus
// report.placement_units, deren Index in files.unit_bug_data Daten hat, ruft die Funktion configure (Integration:
// mission::configure_bug aus mission/bugholes.h mit der Bug-KI des Einsatzes; ai::BugAi baut in diesem Modul nicht
// mit, darum als Rückruf). Rückgabe: Zahl der versorgten Einheiten.
using BugConfigFn = std::function<void(game::units::Unit& unit, const BugData& data)>;
int apply_placement_bug_data(game::units::UnitList& units, const MissionFiles& files, const SpawnReport& report,
                             const BugConfigFn& configure);

// Lage des Strike-Teams für Log, Debug und Durchlauf (13.19): lebende Einheiten mit UnitStrikeTeam, davon im Wegnetz
// (nav::NavMesh::region_at liefert eine Region) und auf der Karte (ground liefert eine Höhe; ohne ground zählt jede).
struct StrikeTeamCheck {
    int units = 0;
    int in_nav = 0;
    int on_map = 0;
};
StrikeTeamCheck check_strike_team(const game::units::UnitList& units, const nav::NavMesh* nav, const GroundFn& ground);

// Absetzen nach der Startplatz-Tabelle (Entscheidung 13.20; Tabelle und resolve_start in mission/start_positions.h,
// umgesetzt in mission/start_positions.cpp). Hier nur deklariert, weil start_positions.h diesen Header einbindet.
struct StartPlacement;
struct StartLanding {
    bool landed = false;  // false: kein brauchbarer Startplatz (Unknown, Knoten fehlt und kein Punkt, außerhalb)
    int units = 0;        // von land_strike_team gesetzt
    vec3 position;        // Ort des Führers (z auf dem Boden)
    vec3 facing;
    std::string formation;  // Name wie in formations.txt ("Launch_V"), leer ohne Formation
    std::string how;        // ResolvedStart::how ("knoten SS1", "punkt", "ersatzpunkt")
    std::string log_line;   // "Strike-Team abgesetzt: n Einheiten bei (x, y, z), Formation F (quelle)"
};
// resolve_start, Formation über find_formation (formations darf nullptr sein: alle an einem Punkt), dann
// land_strike_team. source steht in der Klammer der Logzeile ("Startplatz Tabelle").
StartLanding land_at_start(game::units::UnitList& units, const StartPlacement& start, const nav::NavMesh* nav,
                           const GroundFn& ground, const ai::FormationFile* formations,
                           std::string_view source = "Startplatz Tabelle");

// Debug-Befehl "start" (docs/engine.md Debug-Schnittstelle, Entscheidung 13.13: nur lesen): Startplatz des Levels
// aus der Tabelle und, nach dem Absetzen, Lage und Zählung des Strike-Teams. Umsetzung in mission/start_positions.cpp.
class StartDebug {
public:
    // level: Levelname wie Leveltabelle +0x04; nav darf nullptr sein. Meldet sich am aktiven Register an.
    StartDebug(const game::units::UnitList& units, const nav::NavMesh* nav, std::string_view level);
    StartDebug(const StartDebug&) = delete;
    StartDebug& operator=(const StartDebug&) = delete;

    // Nach dem Absetzen: Ergebnis und Herkunft ("tabelle" oder "skript launch_v").
    void set_landing(const StartLanding& landing, std::string source);
    void register_debug(debug::Registry& registry);
    debug::Outcome cmd_start(const debug::Args& args, debug::Output& out) const;

private:
    const game::units::UnitList& units_;
    const nav::NavMesh* nav_;
    std::string level_;
    const StartPlacement* entry_ = nullptr;
    std::optional<StartLanding> landing_;
    std::string landing_source_;
    debug::Registration reg_;
};

// Quelle der Kameragruppen für world::GameCamera::set_members: lebende Einheiten mit UnitCameraGroup in Reihenfolge
// der Kennung, Lage nach dem Tick, Blickrichtung (cos yaw, sin yaw, 0). units muss länger leben als die Kamera.
world::GameCamera::MembersFn camera_members(const game::units::UnitList& units);

// Namen für die Debug-Ausgabe.
std::string_view unit_kind_name(game::units::UnitKind kind);
std::string_view side_name(game::units::Side side);
std::string_view order_name(game::units::OrderKind kind);
std::string unit_flag_names(uint32_t flags);

// Debug-Befehle "units", "unit ID|LABEL" und Klickziel "unit:LABEL|ID" (docs/engine.md Debug-Schnittstelle,
// Entscheidung 13.13: nur lesen). Meldet sich beim Anlegen am aktiven Register an (debug::active()), beim Zerstören ab.
class UnitDebug {
public:
    // Quelle der zuletzt gezeichneten Ansicht (setzt die Integration); leer ohne Bild.
    using ViewSource = std::function<std::optional<world::CameraView>()>;

    UnitDebug(const game::units::UnitList& units, const game::units::TypeCatalog& types);
    UnitDebug(const UnitDebug&) = delete;
    UnitDebug& operator=(const UnitDebug&) = delete;

    void set_view_source(ViewSource source) { view_ = std::move(source); }
    // Soldatennamen der Strike-Team-Einheiten (SpawnReport::names), nur für die Ausgabe und das Klickziel.
    void set_names(std::vector<std::pair<game::units::UnitId, std::string>> names) { names_ = std::move(names); }
    // Befehle und Klickziel an registry anmelden (ersetzt eine frühere Anmeldung). Tests rufen das mit eigenem
    // Register.
    void register_debug(debug::Registry& registry);

    // Die Handler (auch direkt für Tests).
    debug::Outcome cmd_units(const debug::Args& args, debug::Output& out) const;
    debug::Outcome cmd_unit(const debug::Args& args, debug::Output& out) const;
    // Bildschirmpunkt der Einheit "LABEL" bzw. "ID" (Mitte in halber Höhe) oder leer mit Grund.
    std::optional<debug::Point> resolve(std::string_view name, std::string& error) const;

private:
    const game::units::Unit* lookup(std::string_view name) const;
    std::string_view name_of(game::units::UnitId id) const;

    const game::units::UnitList& units_;
    const game::units::TypeCatalog& types_;
    ViewSource view_;
    std::vector<std::pair<game::units::UnitId, std::string>> names_;
    debug::Registration reg_units_, reg_unit_, reg_target_;
};

}  // namespace restta::mission
