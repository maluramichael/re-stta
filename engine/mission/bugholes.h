// Wanzenlöcher des Einsatzes: Anlegen an Typ-9-Knoten, Modi, Zeitgeber in ms, Ausbruch, Erzeugen von Bugs nach der
// Typverteilung, Grenzen, Zerstören (docs/engine/ki-missionen.md 2.6, 2.9, 3.1 Schritt 7, 3.3, 3.7; Paket w6-bugs,
// Phase B des Ticks).
//
// Belege der Nachrichtenfunktion entry_b5_message_439d20 und des Anlegens: Kopf von bugholes.cpp.
//
// Steuerung durch Missionsskripte (Welle 10, w10-wanzenloecher; EventKind::BugholeControl, 13.73):
// - a = Datei-id: der Schlüssel "id" der bh-Datei, ohne Zeile 0. Das Loch antwortet damit auf 0x34e (L_43a801 in
//   entry_b5_message_439d20, Feld +0x04); alle Skripte suchen ihre Löcher so (computer_state3_send_353_4b2d30,
//   computer_state2_send_35b_4b8030, collect_type_22_by_34e_4e3430, Schleife von C1M4 vor 0x358).
// - b = Modus 0 bis 2 (Nachricht 0x353) oder die Nummer der Nachricht (kHoleMsg...), value =
//   Wert der Nachricht, pos = Ziel (nur kHoleMsgTankerTo).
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
#include "game/swarm_rules.h"
#include "game/units/unit.h"
#include "mission/bughole_messages.h"
#include "mission/bughole_state.h"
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

// Bug-Datendateien an die KI (ai liegt unter mission und kennt BugData nicht, architektur.md 2).

inline ai::BugSettings bug_settings(const BugData& d) {
    ai::BugSettings s;
    s.state = d.state;
    s.groups = d.groups;
    s.aggression = d.level_54;
    s.psi_level = d.psi_level;
    s.brain_group = d.brain_bughole_group;
    return s;
}
inline void configure_bug(ai::BugAi& ai, game::units::Unit& u, const BugData& d) {
    ai.configure(u, bug_settings(d));
}

inline constexpr game::units::TypeId kBugholeUnitType = 0x22;  // misscont_spawn_uber_bugholes_4f1330
inline constexpr int kBugholeMaxChildren = 0x28;               // Liste +0x148, Zähler +0x144
// With nest rules of a mod (game/swarm_rules.h): insects of one nest, and living units of the mission above which
// the nests wait (docs/engine/scale.md).
inline constexpr int kModMaxChildren = 120;
inline constexpr int kModLivingUnitCap = 1000;
inline constexpr uint32_t kNodeBughole = 0x1000000;      // Knotenbit 24: Wanzenloch anlegen
inline constexpr uint32_t kNodeUberBughole = 0x4000000;  // Knotenbit 26: Uber-Wanzenloch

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
    double erupt_seconds = 3.0;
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
    // Mods: limits of this mission; they win over the level and the nest files.
    game::SwarmRules swarm;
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

// Typ eines neuen Bugs wie weighted_pick_439bd0: rand() % Summe, erster Index, bei dem die laufende Summe darüber
// liegt, ergibt Typ Index + 0xd (0x1b wird 0x1c); ohne Treffer 0x1a (warrior).
game::units::TypeId pick_bug_type(const std::array<int32_t, 15>& weights, int32_t sum, MsvcRand& rand);
// Notiz eines Uber-Knotens wie sscanf(note, "%d %d %d") in misscont_spawn_uber_bugholes_4f1330; Rückgabe die zweite
// Zahl (Zahl der Löcher), leer bei weniger als drei Feldern.
std::optional<int32_t> parse_uber_note(std::string_view note);
// Startpunkt eines neuen Bugs wie spawn_pos_random_439940 (zwei Züge rand(): Abstand, dann Winkel).
vec3 spawn_position(const Bughole& hole, MsvcRand& rand, const nav::NavMesh* nav);

// Where create puts the holes and what it reports to; events and diag may be empty.
struct BugholeWorld {
    game::units::UnitList& units;
    game::EventQueue* events = nullptr;
    Diagnostics* diag = nullptr;
};

// The level rules a single hole is set up with, and where add reports to.
struct BugholeRules {
    const LevelEntry& level;
    Diagnostics* diag = nullptr;
};

class Bugholes {
public:
    // rand: Zufall des Einsatzes; spawner legt die Bugs an (leer: Bugholes legt sie selbst in der UnitList an, für
    // Werkzeuge und Tests). Mit aktivem Debug-Register meldet der Konstruktor den Befehl "bugs" an.
    Bugholes(MsvcRand& rand, BugSpawner spawner, BugholeParams params = {});
    ~Bugholes() = default;
    Bugholes(const Bugholes&) = delete;
    Bugholes& operator=(const Bugholes&) = delete;
    Bugholes(Bugholes&&) = delete;
    Bugholes& operator=(Bugholes&&) = delete;

    // KI für die Debug-Ausgabe "bugs" (Zeilen der KI vor denen der Löcher).
    void set_ai(const ai::BugAi* ai) { ai_ = ai; }

    // Alle Löcher eines Einsatzes wie misscont_spawn_uber_bugholes_4f1330: Typ-9-Knoten mit Bit 24 in
    // Knotenreihenfolge, Datei aus bh_files (Notiz ohne Groß-/Kleinschreibung, MissionFiles::bugholes). Setzt Grenze
    // und Zähler lebender Bugs (Level +0xc4). Diagnosen: misscont.uber_note, misscont.uber_nodes, bughole.no_file
    // (eigene: Knoten ohne Datei, das Original bleibt still) und die aus add. Rückgabe: Zahl der Löcher.
    int create(const nav::NavMesh& nav, std::span<const MissionBughole> bh_files, const LevelEntry& level,
               const BugholeWorld& world);

    // Ein Loch auf der vorhandenen Einheit hole_unit anlegen (Nachricht 1 von entry_b5_message_439d20). file leer:
    // Vorgaben. Diagnosen: bughole.no_direction (0x5645b8), bughole.outside (0x564604), bughole.timer_zero (0x563f10),
    // bughole.designator (Bezeichner im falschen Zustand oder doppelt, 0x564380, 0x564268 ...), bughole.erupt.
    Bughole& add(game::units::Unit& hole_unit, const BugholeSite& site, const BugholeFile* file,
                 const BugholeRules& rules);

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
    // Nerve gas, 0x343 and 0x34f: the hole unit is gone for the mission like a destroyed one, without the explosion
    // (UnitKilled with b = 1). thrower counts as the killer.
    static void seal(game::units::UnitId hole, game::units::UnitId thrower, game::units::UnitList& units,
                     game::EventQueue& events);
    // BugholeControl: message (siehe HoleMessage) an alle nicht zerstörten Löcher mit der Datei-id, in
    // Anlegereihenfolge. Rückgabe: Zahl der Löcher; 0 auch bei unbekannter Nachricht oder Modus.
    int control(int32_t id, const HoleMessage& message, game::units::UnitList& units, game::EventQueue& events);

    const std::vector<Bughole>& holes() const { return holes_; }
    const Bughole* find(game::units::UnitId hole) const;
    std::vector<vec3> open_holes() const;               // positions of the holes in state Open
    game::units::UnitId nearest_hole(vec3 from) const;  // open or not; kNoUnit without holes
    int alive_bugs() const { return alive_bugs_; }      // 0x5b851c
    int bug_limit() const { return bug_limit_; }        // 0x5b8520 = Level +0xc4

    void debug_lines(debug::Output& out) const;
    // Befehl "bugs": Zeilen der KI (set_ai) und je Loch Modus, Zustand, Zeitgeber, erzeugt und übrig.
    debug::Registration register_debug(debug::Registry& registry);

private:
    // Ausbruch mit Animation (Alarm, 0x344) oder sofort offen (Bezeichner erupted), erupt_start_43afc0.
    enum class EruptStart : uint8_t { Animated, Open };
    // Zeit eines Ticks: Spiel-Uhr in ms und frame_seconds_avg, auf float gerundet wie im Original.
    struct HoleStep {
        uint32_t elapsed_ms = 0;
        double seconds = 0.0;
    };
    struct CreateRun;  // Zustand von create (bughole_create.cpp)

    Bughole* find_mut(game::units::UnitId hole);

    // Anlegen (bughole_create.cpp).
    void create_at(CreateRun& run, nav::NodeIndex ni);
    void create_uber(CreateRun& run, nav::NodeIndex ni);
    BugholeSite site_at(const nav::NavMesh& nav, nav::NodeIndex ni, vec3 position) const;
    void apply_file(Bughole& h, const BugholeFile& f, Diagnostics* diag) const;
    void apply_designator(Bughole& h, const BugholeDesignator& d, Diagnostics* diag) const;
    void apply_swarm(Bughole& h) const;
    int bug_limit_of(const LevelEntry& level) const;
    bool too_many_units(const game::units::UnitList& units) const;

    // Ablauf je Tick (bugholes.cpp).
    uint32_t elapsed_ms(const FrameTime& time);
    void on_event(const game::GameEvent& e, game::units::UnitList& units, game::EventQueue& events);
    void tick_hole(Bughole& h, game::units::UnitList& units, game::EventQueue& events, const HoleStep& step);
    void reap(Bughole& h, const game::units::UnitList& units);
    void run_timers(Bughole& h, game::units::UnitList& units, game::EventQueue& events, uint32_t elapsed);
    static void step_alarm(Bughole& h, double seconds);
    void step_state(Bughole& h, game::units::UnitList& units, game::EventQueue& events, double seconds);
    void step_open(Bughole& h, const game::units::UnitList& units, double seconds);
    static void restart_spawn_timer(Bughole& h);
    static void switch_mode(Bughole& h, HoleMode m);
    void erupt(Bughole& h, EruptStart start) const;
    void finish_erupt(Bughole& h, game::units::UnitList& units, game::EventQueue& events);
    void near_check(Bughole& h, const game::units::UnitList& units, double seconds_avg) const;
    bool enemy_in_zone(const Bughole& h, const game::units::UnitList& units) const;
    void update_zone(Bughole& h, const game::units::UnitList& units, double seconds);
    static float influence_sum(const Bughole& h, const game::units::UnitList& units);
    bool spawn_bug(Bughole& h, game::units::TypeId type, game::units::UnitList& units, game::EventQueue& events);
    game::units::UnitId make_bug(const BugSpawnRequest& r, game::units::UnitList& units, game::EventQueue& events);
    void register_child(Bughole& h, game::units::UnitId id, game::units::TypeId type);
    static void report_spawn(Bughole& h, const BugholeChild& child, vec3 pos, game::EventQueue& events);
    void spawn_tanker(Bughole& h, game::units::UnitList& units, game::EventQueue& events);

    // Nachrichten der Skripte (bughole_control.cpp).
    void unit_at_hole(const Bughole& h, int32_t number, game::units::UnitList& units, game::EventQueue& events);
    void set_immune(Bughole& h, int32_t number, game::units::UnitList& units) const;
    void retreat(const Bughole& h, game::units::UnitList& units, game::EventQueue& events);
    // message.what ohne kHoleOnlyFirst und kHoleOnlyLast.
    bool apply_message(Bughole& h, const HoleMessage& message, game::units::UnitList& units, game::EventQueue& events);
    bool read_level_mark(const game::GameEvent& e, game::units::UnitList& units, game::EventQueue& events);
    void single_hole_message(const game::GameEvent& e, game::units::UnitList& units, game::EventQueue& events);
    void spawn_consort(game::units::UnitList& units, game::EventQueue& events);
    void order_move(game::units::UnitId unit, vec3 point, game::units::UnitList& units, game::EventQueue& events);
    void sync_shield(Bughole& h, game::units::Unit& u) const;
    void child_died(Bughole& h, const BugholeChild& c);
    static void cleanup(Bughole& h);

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
