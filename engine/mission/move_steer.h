// Values of a unit's mover, separation of two units and steering (part of mission/move.h, evidence at the top of
// move.cpp). Open for tests.
#pragma once

#include "core/math.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "nav/path.h"

#include <cstdint>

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

// Hüllkreis einer Einheit.
struct Disc {
    vec3 position;
    float radius = 0.0f;
};
// Verschiebung der Einheit a gegenüber dem Nachbarn b (repel_accumulate_49cb30): die halbe Überlappung der
// Hüllkugeln, nur in der Ebene; Nullvektor ohne Überlappung. tie wählt die Richtung, wenn beide in der Ebene auf einem
// Punkt stehen (z.B. die Kennung von a).
vec3 separation_push(const Disc& a, const Disc& b, uint32_t tie);
// Weicht a (Masse mass_a) vor b (Masse mass_b)? Veto der Nachricht 0x2f (Kopf oben).
bool yields_to(const game::units::Unit& a, float mass_a, const game::units::Unit& b, float mass_b);

// Steuern wie im Original (alles in der Ebene; heading und velocity mit z = 0). Für Tests offen.
struct Mover {
    vec3 velocity;          // +0x34
    vec3 heading{1, 0, 0};  // +0x54, Länge 1
};
// One steering sub-step: position of the unit, values of its mover, duration in seconds.
struct SteerFrame {
    vec3 pos;
    const MoveParams& params;
    float dt = 0.0f;
};
// Obstacle spheres touching the unit: count spheres with the summed push; centre is the middle of the only sphere.
struct ObstaclePush {
    int count = 0;
    vec3 push;
    vec3 centre;
};
// Lenken um die Hinderniskugeln (object_steer_avoid_49cc60, Kopf oben). f.pos ist die Lage der Einheit vor dem Schub.
void steer_around(Mover& m, const SteerFrame& f, const ObstaclePush& o);
// object_steer_toward_49c720.
void steer_toward(Mover& m, const SteerFrame& f, vec3 target);
// object_steer_arrive_49c880 (Bremsweg f.params.follow.brake_distance; <= 0 wie steer_toward).
void steer_arrive(Mover& m, const SteerFrame& f, vec3 target);
// vec3_decay_length_49c690: Betrag um acceleration * dt kürzen, nicht unter 0.
void decay_velocity(Mover& m, const MoveParams& p, float dt);
// vec3_rotate_toward_53c3e0 STTA 0x53c3e0 in der Ebene: a höchstens um angle zu b drehen (reicht der Winkel, b).
vec3 rotate_toward(vec3 a, vec3 b, float angle);

}  // namespace restta::mission
