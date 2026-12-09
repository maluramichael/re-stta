// Bewegung der Einheiten im Einsatz (Paket w6-bewegung; docs/engine/ki-missionen.md 3.2, 3.4, 3.7;
// docs/engine/objekte-einheiten.md 3.9).
//
// Im Original bewegt ein eigenes Objekt der Klasse 0x87 (Beweger, Nachrichtenfunktion entry_87_message_49d710 STTA
// 0x49d710, angelegt in uniman_create_unit_497420 STTA 0x497420) jede Einheit. Belegt aus dem Nachbau:
// - Zeit: Je Bild nimmt der Beweger die mittlere Bildzeit (store_frame_time_49ea60 STTA 0x49ea60 nach 0x5cee0c) und
//   zerlegt sie in Teilschritte von höchstens 1/15 s (time_step_5cee0c_49ea90 STTA 0x49ea90, dt nach 0x5cee10). Er
//   nutzt also Sekunden, nicht den Zeitfaktor g_time_scale. Hier: FrameTime::seconds_avg mit SubStepper(kLower15,
//   kUpper15, kStep15); bei 30 Ticks je Sekunde ein Teilschritt von 1/30 s. Das ist dieselbe Strecke wie max_speed mal
//   FrameTime::scale mal 0,03 (architektur.md 4).
// - Werte (Beschreibung des Bewegers in 0x497420, Spalten aus units/st_db_attr.txt): Höchstgeschwindigkeit +0x44 = SPD
//   der Einheit mal 0,2777778 (0x55c4a0, km/h zu m/s); Beschleunigung +0x40 mal +0x18 = FORCE / MASS des Typs; Drehrate
//   +0x84 = NHR (rad/s); Radius +0x10 = SIZE des Typs; +0x4c = INT, +0x50 = GNT, +0x48 = ARRIVAL (siehe nav/path.h).
// - Pro Teilschritt: Region unter der Einheit (find_entry_containing_point_488dc0), Route ab dieser Region abfahren
//   (nav::follow_route), Steuern (object_steer_toward_49c720 STTA 0x49c720, object_steer_arrive_49c880 STTA 0x49c880),
//   ohne Route die Geschwindigkeit um Beschleunigung mal dt verkürzen (vec3_decay_length_49c690 STTA 0x49c690), Lage +=
//   Geschwindigkeit mal dt, Ausrichtung aus der Geschwindigkeit (object_heading_from_velocity_49c650 STTA 0x49c650).
//   Gesteuert wird in der Ebene (Beweger +0x7c Bit 0 beim Anlegen gesetzt); die Höhe kommt nach den Teilschritten vom
//   Boden (ground_height_objects_488fd0 STTA 0x488fd0, Aufruf 0x49e527): Gitter und nur die Weltobjekte, die der
//   Knoten der Region unter der Einheit nennt (world/ground_height.h, set_object_ground).
// - Region unter der Einheit (Beweger +0x9c): Der Wandtest fn_49fc60 reicht den Knoten über die Portale weiter. Hier
//   gilt die bisherige Region, solange sie die Einheit enthält, dann eine Nachbarregion über ein Portal, erst dann die
//   Suche nach der Höhe (find_entry_containing_point_488dc0).
// - Halt: speed_sq_below_limit_4e83a0 STTA 0x4e83a0 (C1M1A "Player stopped") prüft das Quadrat der Geschwindigkeit
//   gegen 0,125 (0x55c55c). Darunter gilt die Einheit als stehend; das System meldet UnitStopped, sobald eine Einheit
//   nach einer Bewegung darunter fällt.
// - Formationen: formation_apply_492390 STTA 0x492390 (benannte Formation) und unitman_formation_create_492a40 STTA
//   0x492a40 (ohne Formation: Anordnung um den Anführer bzw. den Schwerpunkt bleibt erhalten).
//
// Trennen der Einheiten (Paket w9-trennen). Im Original schiebt der Beweger je Teilschritt: Lage += Geschwindigkeit mal
// dt, dann object_steer_avoid_49cc60 STTA 0x49cc60, dessen Summe sofort zur Lage addiert wird (0x49d710, Zweige mit und
// ohne Route), erst danach der Wandtest fn_49fc60. Die Geschwindigkeit bleibt, wie sie ist.
// - Wer: Das Raster liefert Einheiten, deren Typflags passen (uniman_create_unit_497420: Maske +0x38 = Flag 0x200000
// mal
//   2, also fragt nur ein Typ mit 0x200000 und findet nur Typen mit 0x400000; ohne Beweger, Flag 0x80000, ruft
//   node_pair_call_49c440 nichts). Flag 0x40000000 fehlt: Beweger +0x7c Bit 0x10, die Einheit schiebt niemanden.
// - Paar (repel_accumulate_49cb30 STTA 0x49cb30): Radien +0x10 = SIZE, Abstand d in 3D. Ist d < ra + rb, bekommt die
//   gerade bewegte Einheit (d - ra - rb) * 0,5 / d (0x55c308) mal Vektor zum Nachbarn, in der Ebene: die halbe
//   Überlappung vom Nachbarn weg. d == 0 schiebt dort gar nicht.
// - Veto (Nachricht 0x2f an das Gehirn der bewegten Einheit): Soldaten (0x413930, Zweig 0x413f06) weichen Freunden
//   immer, Gegnern nur, wenn deren MASS (Einheit +0x9c) größer als die eigene ist; Bugs (bug_message_431da0, Zweig
//   0x432068) weichen niemandem, der leichter ist. "Gegner" ist die Maske aus Antwort 0x123 (Deutung vermutet).
// - Verdrängt im Stand (0x49d710, Zweig 0x49e08c): Der Beweger merkt sich den Platz (+0x7c Bit 0x80) und läuft zurück,
//   sobald ihn niemand mehr berührt (node_list_rebuild_49cef0).
//
// Hinderniskugeln (Paket w10-wegnetz). object_steer_avoid_49cc60 holt außerdem den Schub der Kugeln des Wegnetzes
// (nav/obstacles.h, jeder Beweger) und lenkt um sie herum; der Schub wird mit dem der Einheiten zur Lage addiert.
// - Zwei und mehr Kugeln: Ausrichtung höchstens um Drehrate mal dt zur Schubrichtung drehen.
// - Genau eine Kugel: Ausrichtung sofort quer zur Richtung n von der Kugelmitte zur um den Schub versetzten Einheit,
//   Drehsinn nach cross(Schub, Ausrichtung): >= 0 ergibt (-n.y, n.x), sonst (n.y, -n.x). Die Seite liegt so von der
//   Kugel weg.
// - Der Betrag der Geschwindigkeit bleibt, sie zeigt entlang der neuen Ausrichtung.
// Steuerblock 0x20 der Skripte (belegt, Kostenklasse): c1m7_enable_sigma5_4d1c00 schickt Nachricht 0x20 mit 4 an den
// Beweger (Einheit +0xc8); in dessen Sprungtabelle 0x49e840 führt 0x20 nach L_49e774: Wert über 7 wird 4, dann nach
// route +0x38 (höchste Kostenklasse der Wegsuche). 0x21 (L_49e766) liest sie.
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
#include "game/units/attr_table.h"
#include "game/units/unit.h"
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

// Grenze "steht" im Quadrat der Geschwindigkeit (0x55c55c, speed_sq_below_limit_4e83a0).
inline constexpr float kStoppedSpeedSq = 0.125f;
// Umrechnung SPD (km/h) in m/s (0x55c4a0 = 0x3e8e38e4, uniman_create_unit_497420).
inline constexpr float kSpeedFromSpd = 0.2777778f;
// Höchste Kostenklasse, die Nachricht 0x20 annimmt; größere Werte werden zu kCostClassFallback (L_49e774).
inline constexpr uint32_t kMaxCostClassSetting = 7;
inline constexpr uint32_t kCostClassFallback = 4;
// So viele Teilschritte nach der letzten Berührung einer Hinderniskugel prüft die Fahrt die Wände (eigene Zahl).
inline constexpr int kAvoidMemory = 30;
// So viele Teilschritte ohne Fortschritt vor einer Kugel, die das Ziel verdeckt, dann gilt der Befehl als ausgeführt
// (eigene Zahl).
inline constexpr int kObstacleStallSteps = 90;
// Stufenhöhe, ab der set_ground_below nach unten sucht (Integration Welle 9, vermutet; höhere Kanten steigt keine
// Einheit in einem Teilschritt hinauf).
inline constexpr float kStepUp = 1.0f;
// Größte Gruppe einer Formation (formation_apply_492390 sammelt höchstens 24 Einheiten).
inline constexpr int kFormationGroupMax = 24;
// Anteil der Überlappung, um den die bewegte Einheit je Teilschritt weicht (0x55c308, repel_accumulate_49cb30).
inline constexpr float kSeparationFactor = 0.5f;
// Typflags (st_db_attr Spalte 29), die über das Trennen entscheiden (uniman_create_unit_497420, 0x49c440).
inline constexpr uint32_t kTypeFlagMover = 0x80000u;      // hat einen Beweger
inline constexpr uint32_t kTypeFlagAvoids = 0x200000u;    // sucht Überlappungen und weicht
inline constexpr uint32_t kTypeFlagObstacle = 0x400000u;  // wird von anderen gefunden
inline constexpr uint32_t kTypeFlagPushes = 0x40000000u;  // ohne das Flag Beweger +0x7c Bit 0x10: schiebt niemanden
// Bis zu diesem Spalt gelten zwei Hüllkreise als Berührung (eigene Zahl, für das Anlehnen am besetzten Ziel).
inline constexpr float kContactSlack = 0.05f;
// So viele Ticks ohne Fortschritt an einer stehenden eigenen Einheit, dann gilt der Befehl als ausgeführt (eigene
// Zahl).
inline constexpr int kStallTicks = 45;

// Werte des Bewegers einer Einheit.
struct MoveParams {
    float max_speed = 0.0f;                               // m/s (+0x44)
    float acceleration = 10.0f;                           // m/s² (+0x40 mal +0x18)
    float turn_rate = 3.14f;                              // rad/s (+0x84)
    uint32_t max_cost_class = nav::kDefaultMaxCostClass;  // route +0x38
    nav::FollowParams follow;                             // Radius, Weiterschalten, Ankunft, Bremsweg, Vorausschau
    // Trennen (Kopf oben). Der Radius des Hüllkreises ist Unit::radius (SIZE des Typs).
    float mass = 85.0f;  // MASS (Einheit +0x9c)
    bool avoids = true;  // weicht anderen (Typflags 0x80000 und 0x200000)
    bool pushes = true;  // schiebt andere (Typflags 0x80000, 0x400000 und 0x40000000)
    bool mover = true;   // hat einen Beweger und lenkt um Hinderniskugeln (Typflag 0x80000)
};

// Werte aus dem Satz des Typs wie 0x497420. speed: SPD der Einheit (im Original +0x90 der Einheit, kann vom Typ
// abweichen); negativ = SPD des Typs.
MoveParams move_params_from_attr(const game::units::AttrRecord& rec, float spd = -1.0f);
// Vorgabe ohne Typsatz: Unit::max_speed (m/s) und Unit::radius, übrige Werte wie die Soldatentypen 118 bis 130 von
// st_db_attr.txt (FORCE / MASS 1120 / 85, NHR 6,94, INT 0,1, GNT 1,2, ARRIVAL 2,5). Bugs wiegen wie der Krieger (200),
// Fahrzeuge trennen sich nicht (wie der Transporter, Typ 201). Annahme, nur für Einheiten ohne Typsatz.
MoveParams default_move_params(const game::units::Unit& u);

// Verschiebung der Einheit an a gegenüber dem Nachbarn an b (repel_accumulate_49cb30): die halbe Überlappung der
// Hüllkugeln, nur in der Ebene; Nullvektor ohne Überlappung. tie wählt die Richtung, wenn beide in der Ebene auf einem
// Punkt stehen (z.B. die Kennung von a).
vec3 separation_push(vec3 a, float radius_a, vec3 b, float radius_b, uint32_t tie);
// Weicht a (Masse mass_a) vor b (Masse mass_b)? Veto der Nachricht 0x2f (Kopf oben).
bool yields_to(const game::units::Unit& a, float mass_a, const game::units::Unit& b, float mass_b);

// Steuern wie im Original (alles in der Ebene; heading und velocity mit z = 0). Für Tests offen.
struct Mover {
    vec3 velocity;          // +0x34
    vec3 heading{1, 0, 0};  // +0x54, Länge 1
};
// Lenken um die Hinderniskugeln (object_steer_avoid_49cc60, Kopf oben). count Kugeln mit dem Schub push; centre ist die
// Mitte der einzigen Kugel, pos die Lage der Einheit vor dem Schub.
void steer_around(Mover& m, vec3 pos, int count, vec3 push, vec3 centre, const MoveParams& p, float dt);
// object_steer_toward_49c720.
void steer_toward(Mover& m, vec3 pos, vec3 target, const MoveParams& p, float dt);
// object_steer_arrive_49c880 (Bremsweg brake; brake <= 0 wie steer_toward).
void steer_arrive(Mover& m, vec3 pos, vec3 target, float brake, const MoveParams& p, float dt);
// vec3_decay_length_49c690: Betrag um acceleration * dt kürzen, nicht unter 0.
void decay_velocity(Mover& m, const MoveParams& p, float dt);
// vec3_rotate_toward_53c3e0 STTA 0x53c3e0 in der Ebene: a höchstens um angle zu b drehen (reicht der Winkel, b).
vec3 rotate_toward(vec3 a, vec3 b, float angle);

// Zustand des Systems je Einheit (für Tests und Debug).
struct UnitMove {
    uint32_t serial = 0;  // zuletzt übernommener Auftrag (UnitOrder::serial)
    game::units::OrderKind kind = game::units::OrderKind::None;
    vec3 order_point;       // Punkt des übernommenen Auftrags (KI schreibt Aufträge evtl. ohne neue serial)
    bool active = false;    // fährt einen Auftrag ab
    bool straight = false;  // ohne Route geradeaus (kein Netz oder Punkt außerhalb)
    bool moving = false;    // war seit dem letzten Halt schneller als die Grenze
    vec3 target;            // eigenes Ziel (Formationsplatz)
    vec3 facing;            // Blickrichtung am Formationsplatz (0x24b, Nullvektor = keine)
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
    MovementSystem(const MovementSystem&) = delete;
    MovementSystem& operator=(const MovementSystem&) = delete;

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

    MoveParams params_for(const game::units::Unit& u) const;  // params_base mit set_max_cost_class
    MoveParams params_base(const game::units::Unit& u) const;
    void take_orders(game::units::UnitList& units, uint64_t tick);
    // Anmarsch beim Auftrag Attack (set_attack_range_source): außer Reichweite zum Ziel fahren, in Reichweite anhalten.
    bool approaches(const game::units::Unit& u) const;
    void approach_target(game::units::Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick);
    void start_move(game::units::Unit& u, UnitMove& m, vec3 target, vec3 facing);
    void build_route(const game::units::Unit& u, UnitMove& m);
    // Plätze einer Gruppe um den Befehlspunkt: wanted, wenn vom Punkt aus frei begehbar, sonst der Punkt bzw. der
    // nächste freie Platz daneben (nullopt: Einheit ohne eigenen Platz).
    std::vector<vec3> fit_slots(vec3 point, const std::vector<std::optional<vec3>>& wanted,
                                const std::vector<float>& radii) const;
    bool walkable(vec3 from, vec3 to) const;
    // Versatz anwenden, an Wänden entlang gleitend (fn_49fc60). Rückgabe: der ausgeführte Versatz.
    vec3 shift(game::units::Unit& u, const UnitMove& m, vec3 step) const;
    // Wie shift für den eigenen Fahrschritt: klemmt er in einer Ecke, zur Seite ausweichen.
    vec3 drive_step(game::units::Unit& u, const UnitMove& m, vec3 step) const;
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
    void separate(const Body& self, float dt);
    void finish_route(game::units::Unit& u, UnitMove& m, game::EventQueue& events);
    void step_unit(const Body& self, game::EventQueue& events, float dt);
    void finish_unit(game::units::Unit& u, UnitMove& m, game::EventQueue& events, uint64_t tick, vec3 old_pos,
                     float old_yaw);
    const ai::Formation* formation_by_index(int index) const;

    const nav::NavMesh* mesh_ = nullptr;
    GroundFn ground_;
    ai::FormationFile formations_;
    std::vector<std::string> formation_names_;
    const game::units::AttrTable* attr_ = nullptr;
    ParamsFn params_fn_;
    HoldFn hold_fn_;
    RangeFn range_fn_;
    GroundBelowFn ground_below_;
    const world::World* world_ = nullptr;                           // set_object_ground
    std::vector<std::vector<uint32_t>> region_objects_;             // je Region die Instanzen der F-Zeilen
    std::unordered_map<game::units::UnitId, uint32_t> cost_class_;  // set_max_cost_class
    nav::LineOfSight los_;
    nav::PathSearch search_;
    std::unordered_map<game::units::UnitId, UnitMove> moves_;
    std::vector<Body> bodies_;  // nur während tick gefüllt
    const game::units::UnitList* units_ = nullptr;
    debug::Registration reg_orders_;
    debug::Registration reg_path_;
};

}  // namespace restta::mission
