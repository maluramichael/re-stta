// KI der Bugs im Einsatz: Zielwahl, Zustände annähern, warten, angreifen, ohne Ziel wandern
// (docs/engine/ki-missionen.md 3.4, 3.7; Paket w6-bugs, Phase B des Ticks, architektur.md 3 und 14).
//
// Belege (Nvidia-Stand, Basis 0x400000, Nachbau src/re/game/text_42.cpp, text_43*.cpp):
// - Zielwahl target_find_nearest_423260: Kandidaten der anderen Partei, Typen 0x1d, 0x1e, 0x2d, 0x33..0x36, 0x39..0x3b
//   ausgeschlossen, bei Modus (Block +0x64 & 3) <= 1 zusätzlich 0x10 und 0x1b (field1c_not_10_1b), in Reichweite
//   (Einheit +0x88 mal Faktor aus Nachricht 0x250, Abstand im Quadrat, 3D). Das bisherige Ziel bleibt sofort, wenn der
//   Block im Modus 3 ist oder die Haltezeit +0x84 > 0; sonst gewinnt das nächste (bei Gleichstand das erste der Liste).
//   Ein neues Ziel setzt ohne Modus 3 die Haltezeit auf 0,4 s (0x3ecccccd), ohne Ziel wird sie -1.
// - Reichweite der Bugs: state_reset_433750 setzt Einheit +0x88 = 15,0 (0x41700000) und zieht dabei einmal rand()
//   für +0xc8 (rand % 15), das am Ende der Funktion wieder auf 0 gesetzt wird. Derselbe Block bekommt einen Zeitgeber
//   von 200 ms (+0xc4).
// - Zustände +0xf8 in target_state_step_4361e0: 1 wählen (Abstand im Quadrat über 900 = 0x55c438: 2, sonst 4),
//   2 annähern (kleinster Abstand +0x17c, Berührung bei Radius + Radius + 10 = 0x55c3ec; Rückfall mit + 8 = 0x55c380;
//   nahe dran Satz nach vorn leap_forward_436080 und Zustand 3), 3 warten (bis die Bewegung des Satzes endet, Rest
//   unter 0,5 m = 0x55c308), 4 angreifen (approach_target_435c10: in Reichweite anhalten, sonst Weg zum Ziel).
// - Ohne Ziel laufen Bugs über ihren Zielstapel (fn_435240, 45 Arten), z.B. den Knotenlauf node_walk_state_438e40
//   (Knoten anlaufen, warten, Elternknoten) und Zufallsschritte (random_pick_1_2_5_6_433eb0, state_7_random_advance
//   _433d70).
//
// Seit Welle 9 (w9-gefecht):
// - Vergeltung: Nachricht 0x219 (msg_335_handle_43db70) zählt den Schaden und schickt dem Bug und seiner Gruppe
//   (Schlüssel +0xb8, keyed_list_broadcast_49b460) das Ereignis 0x12 (0x335), das ein Ziel seines Zielstapels
//   aktiviert. Welches Ziel hinter 0x12 liegt, steht in Tabellen am UNIMAN, die nicht gelesen sind; hier (vermutet):
//   ein Bug ohne Ziel nimmt den Angreifer, die Gruppenmitglieder ohne Ziel auch. Er behält ihn bis
//   BugAiParams::alarm_range (Gültigkeit eines Ziels nach RANGE des Typs, within_range_43d730; Krieger 50 m), solange
//   in Sichtweite kein anderer Gegner steht.
// - Reichweite der Klaue: Der Bug hält an, sobald die Klaue trifft (approach_target_435c10 fragt sie mit 0x23f):
//   SIZE + RANGE der Klaue + Radius des Ziels. Vorher lief er bis auf RANGE (2 m) an sein Opfer heran und stand darauf.
//
// The royal warrior does not run these states: its rule "has a target" starts pursue_4369f0, which leaps at a target
// farther than 20 m that no other bug is after (ai/bug_pounce.cpp, game/pounce.h).
//
// Vereinfachungen (ABWEICHUNG, Begründung jeweils im Code): Kandidaten aus der UnitList statt der Sichtliste +0xf0
// (Sichtlinie als übergebene Funktion), kein kurzer Satz nach vorn beim Rhino (leap_forward_436080; Zustand 3 wartet
// nur, bis der Bug das Ziel erreicht), ohne Ziel Wandern um den Startpunkt statt Zielstapel und Knotenlauf,
// Arbeiter-Bugs (Typ 0x1b) kämpfen nicht und bleiben stehen.
//
// Die KI erteilt nur Aufträge (Unit::order, Move und Attack, Stop beim Verlust des Ziels); Bewegung (mission/move) und
// Waffen (game/weapons) führen sie aus. Sie liest Lage, Waffenplätze und Flags und schreibt order und target.
#pragma once

#include "ai/bug_hive.h"
#include "ai/hopper_flight.h"
#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/math.h"
#include "core/random.h"
#include "game/bug_rules.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "game/units/unit_index.h"

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace restta::nav {
class NavMesh;
}

namespace restta::ai {

// Werte einer Bug-Datendatei (mission::BugData, ki-missionen.md 2.5). Eigene Struktur, weil ai unter mission liegt
// (architektur.md 2); die Umrechnung aus mission::BugData steht in mission/bugholes.h (bug_settings, configure_bug).
struct BugSettings {
    std::optional<int32_t> state;        // +0x18 der Datei, nur 1 oder 2; Wirkung offen (gespeichert, nicht genutzt)
    std::vector<int32_t> groups;         // Gruppenschlüssel (keyed_list_add_49b340), der letzte steht in +0xb8
    std::optional<int32_t> aggression;   // +0x54 (aggression bzw. psi_level); Wirkung offen (gespeichert)
    std::optional<int32_t> psi_level;    // höchstens 5
    std::optional<int32_t> brain_group;  // brain_bughole_group: file id of the holes a brain opens (+0x30c)
};

// What the AI needs from the mission beyond the units. Empty functions: no ground (nobody flies), sight_range for
// everyone, the default clip lengths.
struct BugWorld {
    GroundHeight ground;
    std::function<float(const game::units::Unit&)> attr_range;  // RANGE of the type (+0x48 of st_db_attr)
    std::function<float(const game::units::Unit&, const char* clip)> clip_seconds;  // 0: unknown
    // A new chariot bug (message 0x113); empty: a brain gets no escort.
    std::function<game::units::UnitId(game::units::UnitList&, game::EventQueue&, vec3)> spawn_chariot;
    std::function<std::vector<vec3>()> open_holes;               // positions of the open bug holes
    std::function<game::units::UnitId(vec3 from)> nearest_hole;  // unit of the nearest bug hole, open or not
    std::function<void(int effect, vec3 at)> sound;
    std::function<void(game::units::UnitId)> remove;  // a bug that has gone into a hole
    game::BugRuleMap rules;                           // of the mods (tables/bugs.ini)
};

// Zustände wie target_state_step_4361e0 (Wählen 1, Annähern 2, Warten 3, Angreifen 4) und ohne Ziel.
enum class BugAiState : uint8_t { Idle, Choose, Approach, Wait, Attack, Wander, Pounce };
const char* bug_ai_state_name(BugAiState s);

struct BugAiParams {
    float sight_range = 15.0f;     // Einheit +0x88 = 15,0 (state_reset_433750)
    float choose_far_sq = 900.0f;  // 0x55c438: darüber annähern, sonst angreifen
    float contact_extra = 10.0f;   // 0x55c3ec: Berührung bei Radius + Radius + 10
    float leave_extra = 8.0f;      // 0x55c380: Rückfall, wenn der Abstand wieder darüber liegt
    float retain_seconds = 0.4f;   // 0x3ecccccd: Haltezeit eines neuen Ziels (target_find_nearest_423260)
    uint32_t think_ms = 200;       // Zeitgeber des Blocks (state_reset_433750); Zielwahl je Ablauf
    // Eigene Werte (keine Stelle im Original, ABWEICHUNG Wandern statt Zielstapel):
    float repath_distance = 2.0f;  // neuer Move-Auftrag erst, wenn das Ziel so weit vom Auftragspunkt weg ist
    float melee_extra = 1.0f;      // Reichweite ohne Waffe: Radius + Radius + melee_extra
    bool wander = true;            // ohne Ziel um den Startpunkt laufen
    float wander_radius = 10.0f;   // m um den Startpunkt
    uint32_t wander_pause_min_ms = 2000;
    uint32_t wander_pause_max_ms = 6000;
    // Seit Welle 9: bis dahin bleibt ein Bug am Angreifer (RANGE des Kriegers in st_db_attr.txt; ABWEICHUNG: ein Wert
    // für alle Bugs, die KI kennt die Attributzeilen nicht).
    float alarm_range = 50.0f;
    float brain_sight = 30.0f;  // object_init_4410d0: +0x88 = 30.0
};

// The royal warrior's pounce (ai/bug_pounce.cpp).
struct Pounce {
    enum class Phase : uint8_t { Windup, Air, Land };
    Phase phase = Phase::Windup;
    float left = 0.0f;  // s of the wind-up or of the landing clip
    float age = 0.0f;   // s since the wind-up began
    vec3 velocity;
};

// Zustand der KI je Bug (das Original hält ihn im Block an der Einheit).
struct BugBrain {
    game::units::UnitId unit = game::units::kNoUnit;
    BugAiState state = BugAiState::Idle;
    game::units::UnitId target = game::units::kNoUnit;
    float target_dist = -1.0f;    // m (3D), -1 ohne Ziel
    float retain = -1.0f;         // Haltezeit in s (+0x84)
    float min_dist_sq = 1e17f;    // kleinster Abstand beim Annähern (+0x17c, Startwert 1e17)
    uint32_t think_left_ms = 0;   // bis zur nächsten Zielwahl
    uint32_t wander_left_ms = 0;  // Pause vor dem nächsten Wanderschritt
    vec3 home;                    // Lage beim ersten Tick
    BugSettings settings;
    bool configured = false;
    uint32_t orders = 0;       // erteilte Aufträge
    uint32_t last_serial = 0;  // serial des letzten eigenen Auftrags
    // Seit Welle 9: Vergeltung.
    uint64_t seen_hit_tick = 0;                        // zuletzt ausgewerteter Unit::last_hit_tick
    game::units::UnitId alarm = game::units::kNoUnit;  // Angreifer, dem dieser Bug oder seine Gruppe nachgeht
    // Hopper (ai/bug_flight.cpp).
    std::optional<FlightState> flight;
    float takeoff_left = 0.0f;  // s of the launch clip still to play
    float chase_left = 0.0f;    // s the last sighting keeps it hunting in the air
    bool climbed = false;       // reached the height, now gliding down
    bool group_opened = false;  // brain: its holes are told to open
    std::optional<Pounce> pounce;
    // Bugs of a brain (ai/bug_hive.cpp).
    game::units::UnitId master = game::units::kNoUnit;    // the brain a chariot or drafted bug serves (+0xfc)
    game::units::UnitId report = game::units::kNoUnit;    // chariot: the enemy it is running to its brain with
    game::units::UnitId reported = game::units::kNoUnit;  // chariot: the last one it has delivered
    double communicate_left = 0.0;
    bool going_home = false;   // its brain is dead: it walks to the hole at home and vanishes there
    std::optional<Hive> hive;  // brain bugs
};

// Ausschluss eines Zieltyps wie target_find_nearest_423260 (mode_le_1: Modus des Blocks <= 1).
bool excluded_target_type(game::units::TypeId type, bool mode_le_1 = true);
// Arbeiter-Bug (Typ 0x1b, c1m1a_respawn_worker_bug_4e8c30, Zählung +0x120/+0x124 der Wanzenlöcher).
inline constexpr game::units::TypeId kWorkerBugType = 0x1b;
inline constexpr game::units::TypeId kChariotBugType = 0x10;
// BUG_BRAIN and BUG_HOLLAND (class 0x8c): they run the same code.
constexpr bool is_brain_type(game::units::TypeId type) {
    return type == 0x0d || type == 0x0e;
}

using LineOfSight = std::function<bool(const game::units::Unit& from, const game::units::Unit& to)>;

// Suche von find_target. keep_current: current bleibt, wenn erfasst. los (leer: immer frei) prüft die Sichtlinie.
struct TargetQuery {
    float range = 0.0f;
    game::units::UnitId current = game::units::kNoUnit;
    bool keep_current = false;
    const LineOfSight* los = nullptr;
    const game::units::UnitIndex* index = nullptr;  // without it the whole list is walked
};

// candidate_valid_43e5d0, dc_target_validate_43d6b0: a cloaked soldier has sight factor 0, no range reaches him.
bool can_be_target(const game::units::Unit& u);

// Zielwahl wie target_find_nearest_423260 für self: nächste lebende, sichtbare gegnerische Einheit (hostile) mit
// erlaubtem Typ, Abstand (3D) im Quadrat unter range². out_dist_sq: Abstand im Quadrat, 1e17 ohne Ziel.
std::optional<game::units::UnitId> find_target(const game::units::UnitList& units, const game::units::Unit& self,
                                               const TargetQuery& query, float* out_dist_sq = nullptr);

class BugAi {
public:
    // rand: eine Instanz je Einsatz (13.12). nav: Wanderziele nur in Regionen (nullptr: ohne Prüfung). los leer: frei.
    explicit BugAi(MsvcRand& rand, const nav::NavMesh* nav = nullptr, LineOfSight los = {}, BugAiParams params = {});
    ~BugAi() = default;
    BugAi(const BugAi&) = delete;
    BugAi& operator=(const BugAi&) = delete;
    BugAi(BugAi&&) = delete;
    BugAi& operator=(BugAi&&) = delete;

    // Werte einer Bug-Datendatei für diesen Bug (vor oder nach dem ersten Tick). Die Werte werden gespeichert und im
    // Debug gezeigt; ihre Wirkung im Original ist offen (Bericht w6-bugs), die KI nutzt sie noch nicht.
    void configure(game::units::Unit& u, const BugSettings& settings);
    void set_world(BugWorld world) { world_ = std::move(world); }

    // Phase B: alle lebenden Einheiten der Art Bug ohne UnitScripted, UnitAsleep und UnitHidden.
    void tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& time, uint64_t tick);

    const BugBrain* brain(game::units::UnitId id) const;
    size_t brain_count() const { return brains_.size(); }
    const BugAiParams& params() const { return params_; }

    // Debug: eine Zeile je Bug (Zustand der KI, Ziel, Abstand, Auftrag). units: zuletzt im Tick gesehene Liste.
    void debug_lines(debug::Output& out) const;
    // Befehl "bugs" nur mit der KI (Tests; im Spiel meldet mission::Bugholes "bugs" mit KI und Löchern an).
    debug::Registration register_debug(debug::Registry& registry);

private:
    BugBrain& brain_for(game::units::Unit& u);
    void think(game::units::UnitList& units, game::units::Unit& u, BugBrain& b);
    void step(game::units::UnitList& units, game::EventQueue& events, game::units::Unit& u, BugBrain& b);
    // State after the choice of a way to t; Pounce: the leap has begun.
    BugAiState choose(game::units::Unit& u, BugBrain& b, const game::units::Unit& t, float d2);
    void wander(game::EventQueue& events, game::units::Unit& u, BugBrain& b);
    // State 2; true: the state changed, step goes on with it.
    bool approach(game::EventQueue& events, game::units::Unit& u, BugBrain& b, const game::units::Unit& t);
    float reach(const game::units::Unit& u, const game::units::Unit& t) const;
    // Schadensmeldung seit dem letzten Tick auswerten: Alarm für den Bug und seine Gruppe.
    void retaliate(const game::units::UnitList& units, const game::units::Unit& u, BugBrain& b);
    // One living or falling bug of a tick.
    void tick_unit(game::units::UnitList& units, game::EventQueue& events, game::units::Unit& u, BugBrain& b);
    float sight_of(const game::units::Unit& u) const;
    const game::BugRules* rules_of(game::units::TypeId type) const;
    // find_target in sight; with a mod's "attackers" first among the targets that are not full.
    std::optional<game::units::UnitId> search(const game::units::UnitList& units, const game::units::Unit& u,
                                              const BugBrain& b, float* out_dist_sq) const;
    void retarget(BugBrain& b, game::units::UnitId target);  // keeps the count of attackers right
    // Think timer (+0xc4); true when the target search is due.
    bool countdown_think(BugBrain& b) const;
    // Brain bug: stands, strikes what is in reach and opens its holes at the first sighting.
    void brain_step(game::units::UnitList& units, game::EventQueue& events, game::units::Unit& u, BugBrain& b);
    // Chariot bug (0x443890): wanders, runs to its brain on a sighting, never attacks.
    void chariot_step(game::units::UnitList& units, game::EventQueue& events, game::units::Unit& u, BugBrain& b);
    // Escort, swarm and mind control of every brain, after the units.
    void run_hives(game::units::UnitList& units, game::EventQueue& events);
    void run_hive(game::units::UnitList& units, game::EventQueue& events, game::units::UnitId brain, Hive& h);
    // Escorts and swarm without the dead, soldiers forgotten after their time.
    static void forget_lost(const game::units::UnitList& units, Hive& h);
    // Every think a chariot may walk to a random open hole.
    void send_visitor(game::units::UnitList& units, game::EventQueue& events, Hive& h, const std::vector<vec3>& holes);
    void spawn_escorts(game::units::UnitList& units, game::EventQueue& events, game::units::UnitId brain, Hive& h,
                       const std::vector<vec3>& holes);
    void listen(const game::units::UnitList& units, const game::units::Unit& brain, Hive& h) const;
    void run_swarm(game::units::UnitList& units, game::EventQueue& events, const game::units::Unit& brain, Hive& h);
    void send(game::EventQueue& events, game::units::Unit& u, BugBrain& b, vec3 point);
    void start_possession(game::units::UnitList& units, game::units::Unit& brain, Hive& h);
    void finish_psy(game::units::UnitList& units, game::units::Unit& brain, Hive& h);
    void tick_possessions(game::units::UnitList& units);
    bool step_possession(game::units::Unit& v, Possession& p);
    bool in_reach(const game::units::Unit& brain, const game::units::Unit& o) const;
    double clip_time(const game::units::Unit& u, const char* clip) const;
    game::units::Unit* draft_bug(game::units::UnitList& units, const game::units::Unit& brain) const;
    void disband(game::units::UnitList& units, game::EventQueue& events, const Hive& h);
    // Tanker in its eruption; true while it lasts.
    bool emerging(game::units::Unit& u, uint64_t tick) const;
    // Hopper: true while it takes off or flies (no ground behaviour then).
    bool hopper(game::units::UnitList& units, game::units::Unit& u, BugBrain& b, uint64_t tick);
    void fly(game::units::UnitList& units, game::units::Unit& u, BugBrain& b, uint64_t tick);
    // Flight mode and goal of this tick (rule list 2 of the hopper).
    void steer_flight(game::units::UnitList& units, game::units::Unit& u, BugBrain& b);
    static void alarm(BugBrain& b, game::units::UnitId attacker);
    // pursue_4369f0: farther than 20 m and no other bug is after t.
    bool may_pounce(const game::units::Unit& u, const game::units::Unit& t) const;
    static void start_pounce(game::units::Unit& u, BugBrain& b, const game::units::Unit& t, uint64_t tick);
    // One tick of a running pounce.
    void pounce_step(game::units::UnitList& units, game::units::Unit& u, BugBrain& b, uint64_t tick);
    void wind_up(game::units::UnitList& units, game::units::Unit& u, BugBrain& b, uint64_t tick) const;
    void pounce_flight(game::units::Unit& u, BugBrain& b, uint64_t tick);
    static void end_pounce(game::units::Unit& u, BugBrain& b, uint64_t tick);
    // Ziel verloren: eigenen Auftrag beenden, dann ohne Ziel weiter.
    void lose_target(game::EventQueue& events, game::units::Unit& u, BugBrain& b);
    struct OrderRequest {
        game::units::OrderKind kind{};
        vec3 point;
        game::units::UnitId target = game::units::kNoUnit;
    };
    // Auftrag nur bei Änderung (neues serial lässt die Bewegung die Route neu bauen).
    void order(game::EventQueue& events, game::units::Unit& u, BugBrain& b, const OrderRequest& request);

    MsvcRand& rand_;
    const nav::NavMesh* nav_ = nullptr;
    LineOfSight los_;
    game::units::UnitIndex index_;  // built for the bugs' turns of tick()
    BugAiParams params_;
    BugWorld world_;
    std::map<game::units::UnitId, BugBrain> brains_;
    std::map<game::units::UnitId, int> attackers_;  // bugs per target, only counted when a mod limits them
    std::map<game::units::UnitId, Possession> possessed_;
    const game::units::UnitList* last_units_ = nullptr;
    uint64_t last_total_ms_ = 0;
    uint64_t tick_ = 0;
    bool have_total_ = false;
    uint32_t elapsed_ms_ = 0;
    float elapsed_s_ = 0.0f;
    static constexpr uint32_t kSerialBase = 0x80000000u;  // Aufträge der KI: serial ab hier
    uint32_t serial_ = kSerialBase;
};

}  // namespace restta::ai
