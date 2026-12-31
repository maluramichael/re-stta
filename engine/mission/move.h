// Bewegung der Einheiten im Einsatz (Paket w6-bewegung; docs/engine/ki-missionen.md 3.2, 3.4, 3.7;
// docs/engine/objekte-einheiten.md 3.9).
//
// Belege (Beweger, Teilschritte, Region, Halt, Formationen, Trennen, Hinderniskugeln, Steuerblock 0x20): Kopf von
// move.cpp.
//
// Bugs bekommen ihre Aufträge von der KI (ai/bug_ai) und laufen über dasselbe System. Einheiten mit UnitDead, Art
// Structure oder Object bewegen sich nicht. Das System schreibt je Einheit position, yaw, velocity, state (nur
// Idle/Moving), anim (nur Idle/Walk/Run), order (Ankunft, Stop) und die Zwischenbilder (unit.h, Tabelle im Kopf).
//
// Debug (docs/engine.md, Debug-Schnittstelle; liest nur, Entscheidung 13.13):
//   orders [all]            je Einheit mit Auftrag, Bewegung oder Überlappung eine Zeile (Auftrag, Ziel, Fortschritt
//                           der Route, Geschwindigkeit, Lage, Knoten der Region, mit set_object_ground Gitterhöhe und
//                           Zahl der Objekte, Hinderniskugel, nächster Nachbar mit Abstand und Summe der Radien); mit
//                           all jede bewegliche Einheit
//   path X,Y,Z X,Y,Z [KLASSE] [BREITE]
//                           Wegsuche auf dem geladenen Netz wie fn_48b3c0 (Regionen, Knoten, Länge, Kosten)
#pragma once

#include "ai/formation_file.h"
#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/math.h"
#include "game/events.h"
#include "game/specialists.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "game/units/unit_index.h"
#include "mission/move_steer.h"
#include "nav/nav_mesh.h"
#include "nav/path.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace restta::world {
class World;
}

namespace restta::mission {

// Zustand des Systems je Einheit (für Tests und Debug).
struct UnitMove {
    uint32_t serial = 0;  // zuletzt übernommener Auftrag (UnitOrder::serial)
    game::units::OrderKind kind = game::units::OrderKind::None;
    vec3 order_point;           // Punkt des übernommenen Auftrags (KI schreibt Aufträge evtl. ohne neue serial)
    bool active = false;        // fährt einen Auftrag ab
    bool straight = false;      // ohne Route geradeaus (kein Netz oder Punkt außerhalb)
    bool moving = false;        // war seit dem letzten Halt schneller als die Grenze
    bool charging = false;      // Unit::charging the params were computed with
    float speed_factor = 1.0f;  // UnitStat::Speed the params were computed with
    vec3 target;                // eigenes Ziel (Formationsplatz)
    vec3 facing;                // Blickrichtung am Formationsplatz (0x24b, Nullvektor = keine)
    nav::Route route;
    uint32_t progress = 0;                    // Eintrag der Route, dessen Portal angesteuert wird
    nav::RegionIndex region = nav::kNoIndex;  // Region unter der Einheit (Beweger +0x9c)
    nav::Steer steer = nav::Steer::Arrived;
    vec3 steer_point;
    Mover mover;
    MoveParams params;
    uint64_t follow_tick = 0;  // Follow: Tick der letzten Zielnahme
    bool no_path = false;      // Suche fand keinen Weg
    // Trennen
    bool blocked = false;         // lehnt an einer stehenden Einheit, die das Ziel besetzt (Auftrag bleibt)
    bool returning = false;       // läuft an den Platz zurück, von dem sie verdrängt wurde
    std::optional<vec3> home;     // Platz vor der Verdrängung (+0x7c Bit 0x80 mit route +0xc)
    vec3 left_at;                 // Lage nach dem letzten Tick (setzt jemand anders die Einheit, verfällt home)
    float best_distance = 1e30f;  // kleinster Abstand zum Ziel seit dem Befehl
    int stall = 0;                // Ticks ohne Fortschritt an einer stehenden Einheit
    // Hinderniskugeln
    int avoiding = 0;  // Teilschritte seit der letzten Berührung, abwärts gezählt (kAvoidMemory)
    int orbit = 0;     // Teilschritte ohne Fortschritt vor einer Kugel, die das Ziel verdeckt
    float orbit_best = 1e30f;
};

class MovementSystem {
public:
    using GroundFn = std::function<std::optional<float>(float x, float y)>;
    using ParamsFn = std::function<MoveParams(const game::units::Unit&)>;
    // Hält die Einheit unterwegs an, ohne den Auftrag aufzugeben? (zum Kämpfen anhalten, dispatch_by_mode64_429e90)
    using HoldFn = std::function<bool(const game::units::Unit&)>;
    // Reichweite der Waffe in der Hand (game::WeaponSystem::attack_range), 0 ohne Waffe.
    using RangeFn = std::function<float(const game::units::Unit&)>;
    // Bodenhöhe unter (x, y) ab der Höhe z (Decken darüber zählen nicht), z. B. world::World::ground_below.
    using GroundBelowFn = std::function<std::optional<float>(float x, float y, float z)>;

    // mesh: Wegnetz des Einsatzes (nullptr: geradeaus ohne Netz). ground: Bodenhöhe (World::ground_height); leer oder
    // ohne Wert bleibt z. formations: formations.txt, wird kopiert und wie nach dem Laden vorbereitet
    // (ai::prepare_formation). Meldet die Debug-Befehle an, wenn debug::active() gesetzt ist.
    MovementSystem(const nav::NavMesh* mesh, GroundFn ground, const ai::FormationFile* formations = nullptr);
    ~MovementSystem() = default;
    MovementSystem(const MovementSystem&) = delete;
    MovementSystem& operator=(const MovementSystem&) = delete;
    MovementSystem(MovementSystem&&) = delete;
    MovementSystem& operator=(MovementSystem&&) = delete;

    // Typsätze für die Werte des Bewegers (move_params_from_attr mit Unit::max_speed / 0,2777778 als SPD, wenn
    // gesetzt). Ohne Tabelle oder ohne Satz: default_move_params.
    void set_attr_table(const game::units::AttrTable* table) { attr_ = table; }
    // Eigene Quelle für die Werte (geht vor der Tabelle; Tests).
    void set_params_source(ParamsFn fn) { params_fn_ = std::move(fn); }
    // Sichtlinie für Vorausschau und Direktprüfung; Vorgabe mit Netz nav::mesh_line_of_sight.
    void set_line_of_sight(nav::LineOfSight los) { los_ = std::move(los); }
    // Namen der Formationen 0..3 (input::Action::Formation) in formations.txt. Vorgabe leer: siehe move.cpp.
    void set_formation_names(std::vector<std::string> names) { formation_names_ = std::move(names); }
    // Integration Welle 9 (w9-gefecht): Quelle "hält an" (game::WeaponSystem::halted). Solange sie true liefert, rollt
    // die Einheit aus und steuert nicht, der Auftrag Move bleibt und läuft danach weiter. Leer: niemand hält.
    void set_hold_source(HoldFn fn) { hold_fn_ = std::move(fn); }
    // Integration Welle 9: Auftrag Attack eines Soldaten des Spielers auf eine Einheit führt ihn in Reichweite seiner
    // Waffe (range_flag_update_4235f0: RANGE - 2) und hält ihn dort; das Ziel wird wie beim Folgen nachgeführt. Ohne
    // Quelle bewegt Attack wie bisher nicht.
    void set_attack_range_source(RangeFn fn) { range_fn_ = std::move(fn); }
    void set_treat_range(float metres) { treat_range_ = metres; }  // mods
    // Integration Welle 9 (Befund w9-c1m6, Tunnel in C1M7): Boden je Teilschritt von der Lage plus kStepUp nach unten
    // statt der höchsten Fläche an (x, y); ohne Quelle gilt GroundFn.
    void set_ground_below(GroundBelowFn fn) { ground_below_ = std::move(fn); }
    // Bodenhöhe wie das Original (ground_height_objects_488fd0): je Region die Weltobjekte der F-Zeilen ihres Knotens,
    // sonst das Gitter. world muss geladen sein und so lange leben wie das System. Geht vor set_ground_below und der
    // GroundFn des Konstruktors; nullptr schaltet zurück.
    void set_object_ground(const world::World* world);
    // Höchste Kostenklasse der Wegsuche einer Einheit (route +0x38) setzen: Steuerblock 0x20 der Skripte (Kopf oben,
    // C1M7 Sigma 5 mit 4). Werte über kMaxCostClassSetting werden kCostClassFallback. Gilt sofort und für spätere
    // Aufträge.
    void set_max_cost_class(game::units::UnitId id, uint32_t cls);

    // Phase A: Aufträge übernehmen, Routen bauen, je Einheit bewegen, Ereignisse UnitArrived und UnitStopped.
    void tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& time, uint64_t tick);

    const UnitMove* state(game::units::UnitId id) const;
    // UnitList des letzten tick (für die Debug-Befehle); nullptr vergessen lassen, bevor die Liste endet.
    void set_units(const game::units::UnitList* units) { units_ = units; }

    // Debug-Befehle "orders" und "path" an reg anmelden (Tests; die Engine meldet über debug::active() an).
    void register_debug(debug::Registry& reg);
    debug::Outcome debug_orders(const debug::Args& args, debug::Output& out) const;
    debug::Outcome debug_path(const debug::Args& args, debug::Output& out) const;

private:
    // Einheit eines Ticks für das Trennen.
    struct Body {
        game::units::Unit* unit = nullptr;
        UnitMove* move = nullptr;
        bool pushes = false;  // schiebt andere
        bool avoids = false;  // weicht anderen
    };
    // Summe der Schübe der Nachbarn in einem Teilschritt (separate).
    struct Push {
        vec3 sum;
        bool pushed = false;     // ein Nachbar schiebt
        bool by_passer = false;  // einer davon fährt
    };

    // Bodies and the position index of this tick, in id order.
    void collect_bodies(game::units::UnitList& units);
    // fn(const Body&) in id order for every body within reach of at, or whose radius is above the index's wide limit.
    template <typename Fn>
    void near_bodies(vec3 at, float reach, Fn&& fn) const {
        // A body wider than the grid limit comes anyway; drift_: how far a body moved since the index was built.
        const float r = reach + game::units::UnitIndex::kWideRadius + drift_;
        index_.each_in(*units_, game::units::IndexBox::around(at, r), std::nullopt, [&](const game::units::Unit& o) {
            if (o.id < body_of_.size() && body_of_[o.id] >= 0) fn(bodies_[static_cast<size_t>(body_of_[o.id])]);
        });
    }
    MoveParams params_for(const game::units::Unit& u) const;  // params_base mit set_max_cost_class
    MoveParams params_base(const game::units::Unit& u) const;
    void take_orders(game::units::UnitList& units, uint64_t tick);
    // One unit of take_orders: take over a new order (Move goes into groups_), follow or approach.
    void take_order(game::units::Unit& u, const game::units::UnitList& units, uint64_t tick);
    // New entry or params of a known one (charging, moved by others).
    void refresh_move(const game::units::Unit& u, UnitMove& m, bool fresh) const;
    void keep_following(game::units::Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick);
    void begin_order(game::units::Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick);
    void add_to_group(game::units::Unit& u);
    // Places of a group of new Move orders (formation or present arrangement), then start each unit.
    void start_group(std::vector<game::units::Unit*>& group);
    // Anmarsch beim Auftrag Attack (set_attack_range_source): außer Reichweite zum Ziel fahren, in Reichweite anhalten.
    bool approaches(const game::units::Unit& u) const;
    void approach_target(game::units::Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick);
    void start_move(game::units::Unit& u, UnitMove& m, vec3 target, vec3 facing);
    void build_route(const game::units::Unit& u, UnitMove& m);
    // Plätze einer Gruppe um den Befehlspunkt: wanted, wenn vom Punkt aus frei begehbar, sonst der Punkt bzw. der
    // nächste freie Platz daneben (nullopt: Einheit ohne eigenen Platz).
    std::vector<vec3> fit_slots(vec3 point, const std::vector<std::optional<vec3>>& wanted,
                                const std::vector<float>& radii) const;
    // Nearest vacant, walkable spot on the rings around point for a unit of radius; nullopt: none.
    std::optional<vec3> free_spot(vec3 point, float radius, const std::vector<Disc>& taken) const;
    bool walkable(vec3 from, vec3 to) const;
    bool fits(vec3 p, vec3 step) const;  // walkable from p by step in the plane
    vec3 edge_direction(const nav::NavRegion& r, size_t i) const;
    // Versatz anwenden, an Wänden entlang gleitend (fn_49fc60). Rückgabe: der ausgeführte Versatz.
    vec3 shift(game::units::Unit& u, const UnitMove& m, vec3 step) const;
    // The part of step that slides along a wall of the unit's region (or along an axis); zero if none fits.
    vec3 wall_slide(vec3 p, const UnitMove& m, vec3 step) const;
    // Wie shift für den eigenen Fahrschritt: klemmt er in einer Ecke, zur Seite ausweichen.
    vec3 drive_step(game::units::Unit& u, const UnitMove& m, vec3 step) const;
    void keep_cost_class(game::units::Unit& u, const UnitMove& m, vec3 before) const;
    // Region unter der Einheit (Kopf oben); kNoIndex ohne Netz oder ohne je eine Region.
    nav::RegionIndex region_under(const UnitMove& m, vec3 pos) const;
    void settle_ground(game::units::Unit& u, const UnitMove& m) const;
    // Hinderniskugeln: Veto, Lenken (nur in Fahrt) und Schub für diesen Teilschritt.
    vec3 avoid_obstacles(const Body& self, float dt);
    // Verdeckt eine Kugel das Ziel und ist die Einheit so nah, wie es geht? Dann anhalten wie am besetzten Ziel.
    bool hold_before_obstacle(const Body& self, game::EventQueue& events);
    // Steht an p (Radius radius) eine Hinderniskugel im Weg dieser Einheit?
    bool inside_obstacle(const game::units::Unit& u, vec3 p) const;
    // Am besetzten Ziel anlehnen statt weiterzuschieben; true, wenn die Einheit in diesem Schritt nicht steuert.
    bool hold_at_occupied_target(const Body& self, game::EventQueue& events, float dt);
    // Who touches the unit near its target (remaining: its distance from there).
    struct TargetContact {
        const Body* occupant = nullptr;  // steht am Ziel und an der Einheit
        const Body* queue = nullptr;     // steht zwischen Einheit und nahem Ziel
    };
    TargetContact contact_at_target(const Body& self, float remaining) const;
    // Stand still against by, turned towards it, and end or keep the order.
    static void lean_on(game::units::Unit& u, UnitMove& m, const game::units::Unit& by, game::EventQueue& events,
                        float dt);
    void separate(const Body& self, float dt);
    Push neighbour_push(const Body& self) const;
    // Back to the remembered place once nobody touches the unit.
    void return_home(game::units::Unit& u, UnitMove& m);
    static void finish_route(game::units::Unit& u, UnitMove& m, game::EventQueue& events);
    void step_unit(const Body& self, game::EventQueue& events, float dt);
    // Drive the order along its route for one sub-step.
    void follow(game::units::Unit& u, UnitMove& m, game::EventQueue& events, float dt);
    nav::FollowStep next_follow_step(const game::units::Unit& u, UnitMove& m);
    // New route from the unit's region to the last entry; index 0, or kNoIndex without a way.
    uint32_t reroute(const game::units::Unit& u, UnitMove& m);
    // Move the unit by its velocity for one sub-step.
    void drive(game::units::Unit& u, UnitMove& m, float dt) const;
    static void finish_unit(game::units::Unit& u, UnitMove& m, game::EventQueue& events, uint64_t tick);
    const ai::Formation* formation_by_index(int index) const;

    const nav::NavMesh* mesh_ = nullptr;
    GroundFn ground_;
    ai::FormationFile formations_;
    std::vector<std::string> formation_names_;
    const game::units::AttrTable* attr_ = nullptr;
    ParamsFn params_fn_;
    HoldFn hold_fn_;
    RangeFn range_fn_;
    float treat_range_ = game::kTreatRange;
    GroundBelowFn ground_below_;
    const world::World* world_ = nullptr;                           // set_object_ground
    std::vector<std::vector<uint32_t>> region_objects_;             // je Region die Instanzen der F-Zeilen
    std::unordered_map<game::units::UnitId, uint32_t> cost_class_;  // set_max_cost_class
    nav::LineOfSight los_;
    nav::PathSearch search_;
    std::unordered_map<game::units::UnitId, UnitMove> moves_;
    std::vector<std::vector<game::units::Unit*>> groups_;  // new Move orders, only filled during take_orders
    std::vector<Body> bodies_;                             // nur während tick gefüllt
    std::vector<int32_t> body_of_;                         // unit id -> entry of bodies_, -1: none
    game::units::UnitIndex index_;                         // where the units stood at the start of the tick
    float drift_ = 0.0f;                                   // farthest a body moved since then
    const game::units::UnitList* units_ = nullptr;
    debug::Registration reg_orders_;
    debug::Registration reg_path_;
};

}  // namespace restta::mission
