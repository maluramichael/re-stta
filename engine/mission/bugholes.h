// Wanzenlöcher des Einsatzes: Anlegen an Typ-9-Knoten, Modi, Zeitgeber in ms, Ausbruch, Erzeugen von Bugs nach der
// Typverteilung, Grenzen, Zerstören (docs/engine/ki-missionen.md 2.6, 2.9, 3.1 Schritt 7, 3.3, 3.7; Paket w6-bugs,
// Phase B des Ticks).
//
// Belege (Nvidia-Stand, Basis 0x400000, Nachbau src/re/game/text_43*.cpp, text_w23_1.cpp, text_w24_2.cpp, text_4f.cpp):
// - Anlegen misscont_spawn_uber_bugholes_4f1330 (aus fn_4edb00 nach den Features): je Typ-9-Knoten mit Bit 24
//   (0x1000000) eine Einheit Typ 0x22 der Partei "Computer"; mit Bit 26 (0x4000000) ein Uber-Loch: Notiz "%d %d %d"
//   (0x585714), zweite Zahl k; Kandidaten sind Nachbarknoten ohne Bit 26, höchstens 39 (node_collect_4f1300); unter k
//   Kandidaten Logzeile 0x58568c, sonst k-mal rand() % Kandidaten (Kandidat entfernt) und je eine Einheit am
//   Uber-Knoten. Unmittelbar davor setzt fn_4edb00 den Zähler lebender Bugs 0x5b851c auf 0 und die Grenze 0x5b8520 auf
//   Level +0xc4 (text_w24_9.cpp, "mov eax, [0x5b7fec]"; 0x5b7fec - 0x5b7f28 = 0xc4).
// - Nachrichtenfunktion entry_b5_message_439d20 (Klasse 0xb5, naked asm, Befehl für Befehl gelesen):
//   Nachricht 1 (Anlegen): bughole_init_43ca20 (Richtungsknoten: erster Nachbar vom Typ 9 ohne Bit 24,
//   node_find_type9_43ce00; ohne ihn Richtung (0, 0, 1) und Bit 0x100000 "Hopper"; Weltobjekte "Bug Hole" und
//   "BugHoleClosed" am Knoten: Art 0 Feature mit link_pair_43ce60 = offen, Radius 150; sonst Art 1 dynamisch mit
//   reset_state_43ce30 = zu, Radius 60), bughole_init_43cba0 (Vorgaben aus dem Level, Zeitgeber 2000 ms), die Datei
//   bh_<Notiz>.txt (send_300_mission_text_43cf10), dann Zeitgeber +0x20 mit der Zeit des Startmodus, Zone
//   (spawn_marker_43ae40), Logzeilen 0x563e18/0x563e44/0x563e70 je Art.
//   Nachricht 6 (Zeitgeber): +0x20 erzeugt einen Bug (fn_4395c0) bei aktivem, offenem Loch; +0x24 (2000 ms) rechnet bei
//   dynamischen, nicht schlafenden Löchern den Einfluss (influence_sum_434b00) und hebt den Alarm +0xb4.
//   Nachricht 0x213 (je Bild): timer_step_43cf80 (Alarm hält 40 s, 0x55c4c4, dann -0,2/s, 0x55c32c, nicht unter den
//   Einfluss), Zustand 0 zu: Ausbruch bei Alarm > Schwelle (dispatch_123_cmp_43b3c0), 2 offen: Nähe des Spielers
//   (near_check_toggle_43ac00) und Modus passiv/alarmiert nach der Zone (timer_slot_sync_43b400).
//   Nachricht 0x219 (Treffer): Bit 0x10000 (Einfluss + 5 beim nächsten Zeitgeber), bei Gesundheit <= 0 Abbau.
//   Nachrichten 0x341 bis 0x35f: erzeugen, aktiv, wecken (0x344), Zeit und Zahl je Modus (0x345, 0x346), Tod eines
//   Kindes (0x349), Typverteilung (0x34a, 0x34b), Modus setzen (0x353), Abfragen.
// - Erzeugen fn_4395c0 mit add_target_439b00, weighted_pick_439bd0, spawn_pos_random_439940; Ausbruch
// erupt_start_43afc0,
//   Ende des Ausbruchs event_bug_spawn_439550 mit limit_scale_439c20.
//
// Steuerung durch Missionsskripte (Welle 10, w10-wanzenloecher; EventKind::BugholeControl, 13.73):
// - a = Datei-id: der Schlüssel "id" der bh-Datei, ohne Zeile 0. Das Loch antwortet damit auf 0x34e (L_43a801 in
//   entry_b5_message_439d20, Feld +0x04); alle Skripte suchen ihre Löcher so (computer_state3_send_353_4b2d30,
//   computer_state2_send_35b_4b8030, collect_type_22_by_34e_4e3430, Schleife von C1M4 vor 0x358).
// - b = Modus 0 bis 2 (Nachricht 0x353, wie kSignalBugholeMode) oder die Nummer der Nachricht (kHoleMsg...), value =
//   Wert der Nachricht, pos = Ziel (nur kHoleMsgTankerTo).
// - Bis zur Integration von Welle 10 liest Bugholes auch die Marken je Level (c1m4_bugholes, c1m5_bugholes,
//   c1m6_bugholes, c2m1_bughole, c2m3_bughole, c2m4_bughole, c2m7_bughole, c3m1_bugholes, c3m2_bugholes) und
//   übersetzt sie in dieselben Nachrichten (13.73: Leser verstehen beide).
// - Dauerhaft als Marke, weil BugholeControl kein einzelnes Loch ansprechen kann: c3m3_hole (unit = Loch; a = 0 neue
//   Datei-id b, a = 0x341 b Bugs vom Typ value, a = 0x342 aktivieren und wecken) und c3m4_consort_spawn (ein
//   zufälliges der Löcher mit Datei-id 5 erzeugt einen Consort).
//
// Löcher sind Einheiten (Art Structure, Typ 0x22, Partei Computer) wie im Original: Waffen treffen sie, ihr Tod kommt
// über die UnitList, BugSpawned nennt das Loch als Einheit. Den Zustand des Lochs hält Bugholes je Einheit. Legt ein
// anderes System die Einheiten der Knoten schon an (mission/units, Schritt 7 von fn_4edb00), übernimmt create sie
// (gleiche Lage in der Ebene, Typ 0x22), sonst legt es sie selbst an.
#pragma once

#include "ai/bug_ai.h"
#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/math.h"
#include "core/random.h"
#include "core/result.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/bughole_file.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission {

// ---------------------------------------------------------------------------------------------------------------
// Bug-Datendateien an die KI (ai liegt unter mission und kennt BugData nicht, architektur.md 2).

inline ai::BugSettings bug_settings(const BugData& d) {
    ai::BugSettings s;
    s.state = d.state;
    s.groups = d.groups;
    s.aggression = d.level_54;
    s.psi_level = d.psi_level;
    return s;
}
inline void configure_bug(ai::BugAi& ai, game::units::Unit& u, const BugData& d) {
    ai.configure(u, bug_settings(d));
}

// ---------------------------------------------------------------------------------------------------------------

inline constexpr game::units::TypeId kBugholeUnitType = 0x22;  // misscont_spawn_uber_bugholes_4f1330
inline constexpr int kBugholeMaxChildren = 0x28;               // Liste +0x148, Zähler +0x144
inline constexpr uint32_t kNodeBughole = 0x1000000;            // Knotenbit 24: Wanzenloch anlegen
inline constexpr uint32_t kNodeUberBughole = 0x4000000;        // Knotenbit 26: Uber-Wanzenloch

// Nachricht 0x353 eines Missionsskripts an alle Löcher mit einer Datei-id (computer_state3_send_353_4b2d30, C1M2 an
// Knoten SS2): ScriptSignal mit diesem Text, a = Datei-id (+0x04), b = HoleMode. Bugholes::tick wertet sie aus; eine
// Marke für alle Level statt einer je Level (Entscheidung 13.27 a).
inline constexpr std::string_view kSignalBugholeMode = "bughole_mode";

// Nachrichten an die Löcher einer Datei-id als BugholeControl::b (neben den Modi 0 bis 2 für 0x353), Nummern wie in
// entry_b5_message_439d20.
inline constexpr int32_t kHoleMsgUnitAtHole = 0x113;  // C1M6 (id 4): neue Einheit vom Typ value am Loch (UNIMAN)
inline constexpr int32_t kHoleMsgSpawn = 0x341;       // einen Bug erzeugen, value = Typ (0: nach den Regeln)
inline constexpr int32_t kHoleMsgActivate = 0x342;
inline constexpr int32_t kHoleMsgDeactivate = 0x343;
inline constexpr int32_t kHoleMsgWake = 0x344;      // Schlaf aus, Modus speziell, Ausbruch
inline constexpr int32_t kHoleMsgTime = 0x345;      // value = Takt im Modus speziell in ms
inline constexpr int32_t kHoleMsgCount = 0x346;     // value = Zahl im Modus speziell
inline constexpr int32_t kHoleMsgDestroy = 0x348;   // Abbau
inline constexpr int32_t kHoleMsgMode = 0x353;      // value = Modus
inline constexpr int32_t kHoleMsgDormant = 0x358;   // value != 0: schläft, 0: wach ohne Ausbruch (C1M4)
inline constexpr int32_t kHoleMsgImmune = 0x35b;    // value != 0: nimmt keinen Schaden (C1M5)
inline constexpr int32_t kHoleMsgRetreat = 0x35c;   // die Bugs des Lochs zurück zum Loch (C1M6)
inline constexpr int32_t kHoleMsgTankerTo = 0x35e;  // den Tanker des Lochs nach pos schicken (C2M1)
// Zusatz zu b, wenn das Original nur ein Loch der Datei-id kennt (mehrere Knoten mit derselben bh-Datei):
inline constexpr int32_t kHoleOnlyFirst = 0x10000;  // das erste nicht zerstörte (C3M1, computer_spawn_markers_4d48f0)
// das zuletzt angelegte (C2M1: computer_register_units_352_4ce980 trägt je Datei-id ein Loch ein, das spätere
// überschreibt; Reihenfolge der Einheitenliste wie beim Anlegen vermutet)
inline constexpr int32_t kHoleOnlyLast = 0x20000;
inline constexpr game::units::TypeId kTankerBugType = 0x19;   // ST_UNIT_TYPE_BUG_TANKER (fn_43c3a0)
inline constexpr float kTankerOffset = 16.0f;                 // 0x55c568: Abstand des Tankers vom Loch
inline constexpr int32_t kConsortHoleId = 5;                  // c3m4_consort_bug_holes_4dfc30: Datei-id der Löcher
inline constexpr size_t kConsortHoles = 3;                    // dort höchstens drei
inline constexpr game::units::TypeId kConsortBugType = 0x12;  // c3m4_send_341_random_consort_4dfcd0

enum class HoleKind : uint8_t { Feature = 0, Dynamic = 1, SpawningPoint = 2 };         // +0x10
enum class HoleState : uint8_t { Closed = 0, Erupting = 1, Open = 2, Destroyed = 3 };  // +0xc
enum class HoleMode : uint8_t { Passive = 0, Alert = 1, Special = 2 };                 // +0x90

// Bits in +0x18 zusätzlich zu BugholeFlag (mission/bughole_file.h).
enum BugholeStateFlag : uint32_t {
    kHoleFixedType = 0x200,         // Nachricht 0x350: fester Typ +0x74 statt der Verteilung
    kHoleHit = 0x10000,             // Nachricht 0x219: getroffen, Einfluss + 5 (0x55c344) beim nächsten Zeitgeber
    kHoleNoDirection = 0x100000,    // kein Richtungsknoten (bughole_init_43ca20, "Creating Hopper Bughole")
    kHoleImmune = 0x400000,         // Nachricht 0x35b: nimmt keinen Schaden
    kHoleFar = 0x1000000,           // Spieler fern (near_check_toggle_43ac00): nur Arbeiter-Bugs
    kHoleCage = 0x2000000,          // Bezeichner cage
    kHoleHopperCage = 0x4000000,    // hopper_cage
    kHoleTrainingCage = 0x8000000,  // training_cage
    kHoleQueen = 0x10000000,        // queen
    kHoleWall = 0x20000000,         // wall
};

const char* hole_kind_name(HoleKind k);
const char* hole_state_name(HoleState s);
const char* hole_mode_name(HoleMode m);

// Wunsch an den Erzeuger (Integration: mission/units). Rückgabe der neuen Einheit, kNoUnit bei Fehlschlag.
struct BugSpawnRequest {
    game::units::TypeId type = game::units::kNoType;
    vec3 position;
    float yaw = 0.0f;                                 // Blick entlang der Richtung des Lochs (+0x58)
    game::units::UnitId hole = game::units::kNoUnit;  // Einheit des Lochs (Unit::owner)
    game::units::Side side = game::units::Side::Computer;
};
using BugSpawner = std::function<game::units::UnitId(const BugSpawnRequest&)>;

struct BugholeParams {
    // ABWEICHUNG: Im Original endet der Ausbruch mit einem Ereignis der Animation (event_bug_spawn_439550 am
    // Animationspunkt von dynamicbughole.pow); ohne Animation gilt diese Dauer (Annahme).
    float erupt_seconds = 3.0f;
    // Zone des Lochs (spawn_marker_43ae40, fn_43eb90 mit Radius 25,0): Ist ein Gegner so nah, gilt die Zone als
    // alarmiert (Bit 0 in +0x20 der Zone; wer es im Original setzt, ist nicht gelesen, vermutet).
    float zone_radius = 25.0f;
    float near_unit_radius = 100.0f;  // 0x55c318: Mindestradius der Einheiten in near_check_toggle_43ac00
    float near_period_s = 10.0f;      // 0x55c3ec: Prüftakt, solange der Spieler nah ist
    // Punkt der Kamera (global_5b7f18 + 0x18 in near_check_toggle_43ac00); leer: nur Einheiten zählen.
    std::function<std::optional<vec3>()> camera_point;
    // Weltobjekte der Klassen "Bug Hole" und "BugHoleClosed" (0x5645ac, 0x56459c) unter den F-Objekten des Knotens
    // (bughole_init_43ca20 vergleicht per _strcmpi den Klassennamen der Objekte, Objekt +0xb4, dort +0x1c); im Spiel
    // bughole_feature_check(Karte). Leer: Faustregel "mindestens zwei F-Objekte" (trifft in den Daten 106 Löcher
    // richtig und hält zwei Eiersäcke "Egg Fall" fälschlich für Feature-Löcher).
    std::function<bool(const nav::NavNode&)> is_feature;
    // 0x21a (L_43a59e): Das Original nimmt Schaden nur am offenen Loch (hole_immune); zu und ausbrechend ist es auch
    // kein Ziel (Einheit-Bit 0x400000 setzt erst erupt_start_43afc0). Erzeugungspunkte, Königinnen und 0x35b sind
    // hier immer geschützt. ABWEICHUNG (Vorgabe false): geschlossene Löcher nehmen Schaden, solange die Waffen sie
    // noch als Ziel wählen (game/weapons); sonst verschießen Soldaten ganze Magazine in unverwundbare Löcher.
    bool shield_closed = false;
    // fn_43c3a0: Ein Tanker-Loch bringt beim ersten Ausbruch einen Tanker-Bug (Typ 0x19) mit.
    bool tanker_bug = true;
};

// is_feature aus der Karte des Einsatzes: Feature-Loch, wenn unter den F-Objekten eine Instanz der Klasse "Bug Hole"
// und eine der Klasse "BugHoleClosed" ist (Namen ohne Groß-/Kleinschreibung). Nur eine von beiden: kein Feature
// (Logzeile 0x56451c "Only one feature object linked to bughole, dynamic hole will be created"). map muss leben,
// solange die Funktion benutzt wird.
std::function<bool(const nav::NavNode&)> bughole_feature_check(const world::MapFile& map);

// Lage eines Lochs, aus dem Wegnetz (create) oder vom Aufrufer (Tests).
struct BugholeSite {
    vec3 position;                       // Knoten bzw. Einheit
    std::optional<vec3> direction_node;  // Richtungsknoten (Typ 9 ohne Bit 24), leer: Hopper-Loch
    bool feature = false;                // Weltobjekte des Lochs gefunden
    bool in_region = true;               // Lage im Wegnetz (+0x70, find_entry_containing_point_488dc0)
    std::string note;                    // Notiz des Knotens (Name der bh-Datei)
};

struct BugholeChild {
    game::units::UnitId unit = game::units::kNoUnit;
    game::units::TypeId type = game::units::kNoType;
};

struct Bughole {
    game::units::UnitId unit = game::units::kNoUnit;
    std::string note;
    int32_t id = 0;  // +0x04 (Datei: id)
    HoleKind kind = HoleKind::Dynamic;
    HoleState state = HoleState::Closed;
    HoleMode mode = HoleMode::Passive;
    uint32_t flags = 0;  // +0x18: BugholeFlag und BugholeStateFlag
    vec3 position;
    vec3 direction{0.0f, 0.0f, 1.0f};     // +0x58
    vec3 direction_node;                  // +0x64
    bool in_region = true;                // +0x70
    float radius = 60.0f;                 // +0x88 der Einheit: 150 Feature (link_pair_43ce60), 60 dynamisch (0x43ce30)
    std::array<int32_t, 3> mode_count{};  // +0x134: Bugs je Modus (Nachricht 0x346)
    std::array<int32_t, 3> mode_time_ms{};  // +0x1e8: Takt je Modus (Nachricht 0x345)
    std::array<int32_t, 15> weights{};      // +0xe0: Anteile je Typname (Nachricht 0x34b)
    int32_t weight_sum = 0;                 // +0x11c
    int32_t workers_alive = 0;              // +0x120
    int32_t num_workers = 0;                // +0x124
    int32_t centre_alive = 0;               // +0x128
    int32_t centre_room = 0;                // +0x12c (Summe der Zone, tree_sum_9c_43f780; hier centre_bugs, vermutet)
    int32_t mode_alive = 0;                 // +0x130
    int32_t total_left = 0;                 // +0x140 (-1 unbegrenzt)
    int32_t centre_bugs = 1;                // +0x1f4
    game::units::TypeId fixed_type = 0x1b;  // +0x74
    float threshold = 1.0f;                 // +0xc0
    float influence = 0.0f;                 // +0xb0
    float alarm = 0.0f;                     // +0xb4
    float alarm_hold = 0.0f;                // +0xb8
    int32_t burst = 0;                      // +0xc4 (limit_scale_439c20)
    bool spawn_timer = false;               // +0x20 läuft
    uint32_t spawn_left_ms = 0;
    uint32_t influence_left_ms = 2000;                  // +0x24
    float near_time = 0.0f;                             // +0xdc
    float erupt_left = 0.0f;                            // Rest des Ausbruchs (ABWEICHUNG, siehe BugholeParams)
    float age = 0.0f;                                   // +0xa4 (höchstens 900 s)
    bool zone_alert = false;                            // Bit 0 in +0x20 der Zone
    float zone_quiet = 0.0f;                            // Zeit der Zone seit dem letzten Alarm (+0x38)
    std::vector<BugholeChild> children;                 // +0x148
    int32_t spawned = 0;                                // erzeugte Bugs (Debug)
    game::units::UnitId tanker = game::units::kNoUnit;  // +0x1f8: Antwort auf 0x35e
    bool tanker_due = false;                            // Ausbruch eines Tanker-Lochs, Tanker folgt im Tick
    bool shielded = false;                              // UnitInvulnerable der Einheit stammt von hier

    bool active() const { return (flags & kBugholeInactive) == 0; }
    bool dormant() const { return (flags & kBugholeDormant) != 0; }
};

// Antwort auf 0x21a wie L_43a59e: true = das Loch nimmt keinen Schaden. Nur ein offenes Loch ohne 0x35b, das weder
// Erzeugungspunkt noch Königin ist, ist verwundbar.
inline bool hole_immune(const Bughole& h) {
    return (h.flags & (kHoleImmune | kHoleQueen)) != 0 || h.state != HoleState::Open ||
           h.kind == HoleKind::SpawningPoint;
}

// Typ eines neuen Bugs wie weighted_pick_439bd0: rand() % Summe, erster Index, bei dem die laufende Summe darüber
// liegt, ergibt Typ Index + 0xd (0x1b wird 0x1c); ohne Treffer 0x1a (warrior).
game::units::TypeId pick_bug_type(const std::array<int32_t, 15>& weights, int32_t sum, MsvcRand& rand);
// Notiz eines Uber-Knotens wie sscanf(note, "%d %d %d") in misscont_spawn_uber_bugholes_4f1330; Rückgabe die zweite
// Zahl (Zahl der Löcher), leer bei weniger als drei Feldern.
std::optional<int32_t> parse_uber_note(std::string_view note);
// Startpunkt eines neuen Bugs wie spawn_pos_random_439940 (zwei Züge rand(): Abstand, dann Winkel).
vec3 spawn_position(const Bughole& hole, MsvcRand& rand, const nav::NavMesh* nav);

class Bugholes {
public:
    // rand: Zufall des Einsatzes; spawner legt die Bugs an (leer: Bugholes legt sie selbst in der UnitList an, für
    // Werkzeuge und Tests). Mit aktivem Debug-Register meldet der Konstruktor den Befehl "bugs" an.
    Bugholes(MsvcRand& rand, BugSpawner spawner, BugholeParams params = {});
    Bugholes(const Bugholes&) = delete;
    Bugholes& operator=(const Bugholes&) = delete;

    // KI für die Debug-Ausgabe "bugs" (Zeilen der KI vor denen der Löcher).
    void set_ai(const ai::BugAi* ai) { ai_ = ai; }

    // Alle Löcher eines Einsatzes wie misscont_spawn_uber_bugholes_4f1330: Typ-9-Knoten mit Bit 24 in
    // Knotenreihenfolge, Datei aus bh_files (Notiz ohne Groß-/Kleinschreibung, MissionFiles::bugholes). Setzt Grenze
    // und Zähler lebender Bugs (Level +0xc4). Diagnosen: misscont.uber_note, misscont.uber_nodes, bughole.no_file
    // (eigene: Knoten ohne Datei, das Original bleibt still) und die aus add. Rückgabe: Zahl der Löcher.
    int create(const nav::NavMesh& nav, std::span<const MissionBughole> bh_files, const LevelEntry& level,
               game::units::UnitList& units, game::EventQueue* events, Diagnostics* diag = nullptr);

    // Ein Loch auf der vorhandenen Einheit hole_unit anlegen (Nachricht 1 von entry_b5_message_439d20). file leer:
    // Vorgaben. Diagnosen: bughole.no_direction (0x5645b8), bughole.outside (0x564604), bughole.timer_zero (0x563f10),
    // bughole.designator (Bezeichner im falschen Zustand oder doppelt, 0x564380, 0x564268 ...), bughole.erupt.
    Bughole& add(game::units::Unit& hole_unit, const BugholeSite& site, const BugholeFile* file,
                 const LevelEntry& level, Diagnostics* diag = nullptr);

    // Phase B: Nachrichten der Skripte (BugholeControl und die Marken), Tod von Kindern und Löchern, Zeitgeber in ms
    // (Spiel-Uhr), Alarm, Ausbruch, Nähe, Modus, Erzeugen, Schutz und Tanker.
    void tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& time, uint64_t tick);

    // Nachrichten der Skripte wie im Original. Rückgabe false ohne passendes Loch.
    // 0x341: einen Bug erzeugen (type kNoType: nach den Regeln von fn_4395c0).
    bool spawn(game::units::UnitId hole, game::units::TypeId type, game::units::UnitList& units,
               game::EventQueue& events);
    bool set_active(game::units::UnitId hole, bool active);  // 0x342 / 0x343
    bool wake(game::units::UnitId hole);                     // 0x344: Schlaf aus, Modus speziell, Ausbruch
    bool set_mode(game::units::UnitId hole, HoleMode mode);  // 0x353
    int set_mode_by_id(int32_t id, HoleMode mode);           // 0x353 an alle Löcher mit Datei-id; Zahl der Löcher
    bool set_dormant(game::units::UnitId hole, bool on);     // 0x358
    bool destroy(game::units::UnitId hole);                  // 0x348: Abbau (cleanup_spawn_effects_43b540)
    // BugholeControl: what (Modus 0 bis 2 oder kHoleMsg..., dazu kHoleOnlyFirst bzw. kHoleOnlyLast) an alle nicht
    // zerstörten Löcher mit der Datei-id, in Anlegereihenfolge. Rückgabe: Zahl der Löcher; 0 auch bei unbekannter
    // Nachricht oder Modus.
    int control(int32_t id, int32_t what, float value, vec3 pos, game::units::UnitList& units,
                game::EventQueue& events);

    const std::vector<Bughole>& holes() const { return holes_; }
    const Bughole* find(game::units::UnitId hole) const;
    int alive_bugs() const { return alive_bugs_; }  // 0x5b851c
    int bug_limit() const { return bug_limit_; }    // 0x5b8520 = Level +0xc4

    void debug_lines(debug::Output& out) const;
    // Befehl "bugs": Zeilen der KI (set_ai) und je Loch Modus, Zustand, Zeitgeber, erzeugt und übrig.
    debug::Registration register_debug(debug::Registry& registry);

private:
    Bughole* find_mut(game::units::UnitId hole);
    void apply_file(Bughole& h, const BugholeFile& f, Diagnostics* diag);
    void restart_spawn_timer(Bughole& h);
    void switch_mode(Bughole& h, HoleMode m);
    void erupt(Bughole& h, bool open_now);
    void finish_erupt(Bughole& h, game::units::UnitList& units, game::EventQueue& events);
    void near_check(Bughole& h, const game::units::UnitList& units, float seconds_avg);
    bool enemy_in_zone(const Bughole& h, const game::units::UnitList& units) const;
    void update_zone(Bughole& h, const game::units::UnitList& units, float seconds);
    float influence_sum(const Bughole& h, const game::units::UnitList& units) const;
    bool spawn_bug(Bughole& h, game::units::TypeId type, game::units::UnitList& units, game::EventQueue& events);
    game::units::UnitId make_bug(const BugSpawnRequest& r, game::units::UnitList& units, game::EventQueue& events);
    void register_child(Bughole& h, game::units::UnitId id, game::units::TypeId type);
    void report_spawn(Bughole& h, game::units::UnitId id, game::units::TypeId type, vec3 pos, game::EventQueue& events);
    void spawn_tanker(Bughole& h, game::units::UnitList& units, game::EventQueue& events);
    bool apply_message(Bughole& h, int32_t what, float value, vec3 pos, game::units::UnitList& units,
                       game::EventQueue& events);
    bool read_level_mark(const game::GameEvent& e, game::units::UnitList& units, game::EventQueue& events);
    void single_hole_message(const game::GameEvent& e, game::units::UnitList& units, game::EventQueue& events);
    void spawn_consort(game::units::UnitList& units, game::EventQueue& events);
    void order_move(game::units::UnitId unit, vec3 point, game::units::UnitList& units, game::EventQueue& events);
    void sync_shield(Bughole& h, game::units::Unit& u) const;
    void child_died(Bughole& h, const BugholeChild& c);
    void cleanup(Bughole& h);

    MsvcRand& rand_;
    BugSpawner spawner_;
    BugholeParams params_;
    const ai::BugAi* ai_ = nullptr;
    const nav::NavMesh* nav_ = nullptr;
    std::vector<Bughole> holes_;
    int alive_bugs_ = 0;
    int bug_limit_ = 0;
    float view_distance_ = 500.0f;
    uint64_t cursor_ = 0;
    uint64_t last_total_ms_ = 0;
    bool have_total_ = false;
    // Aufträge an Bugs (0x35c, 0x35e): eigener Bereich der serial, getrennt von Skripten (ab 1) und Bug-KI
    // (kSerialBase).
    uint32_t order_serial_ = 0x40000000u;
    uint32_t controls_ = 0;  // Nachrichten über control (Debug)
    int32_t last_control_ = 0;
    int32_t last_control_id_ = 0;
    int last_control_holes_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::mission
