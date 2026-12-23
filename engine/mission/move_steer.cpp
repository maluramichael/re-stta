// Werte des Bewegers, Trennen zweier Einheiten und Steuern (mission/move.h; Belege im Kopf von move.cpp).
#include "mission/move.h"
#include "mission/move_detail.h"

#include <algorithm>
#include <cmath>

namespace restta::mission {

using game::units::Unit;
using game::units::UnitKind;
using move_detail::kPi;
using move_detail::normalize_plane;
using move_detail::plane_len;

namespace {

constexpr float kGoldenAngle = 2.39996323f;  // verteilt die Ausweichrichtungen von Einheiten auf einem Punkt

}  // namespace

// Werte

MoveParams move_params_from_attr(const game::units::AttrRecord& rec, float spd) {
    const game::units::AttrStats& s = rec.stats;
    MoveParams p;
    p.max_speed = (spd >= 0.0f ? spd : s.spd) * kSpeedFromSpd;
    // +0x18 = 1 / MASS (0x55c30c / Beschreibung +0x34), Beschleunigung = +0x40 * +0x18.
    // ABWEICHUNG: MASS 0 ergäbe im Original 1/0 (unendlich bzw. NaN mit FORCE 0); hier gilt dann FORCE selbst.
    p.acceleration = s.mass != 0.0f ? s.force * (1.0f / s.mass) : s.force;
    p.turn_rate = s.nhr;
    p.follow.radius = s.size;
    p.follow.advance_radius = s.intel;
    p.follow.arrive_radius = s.gnt;
    p.follow.brake_distance = s.arrival;
    p.mass = s.mass;
    const bool mover = (rec.flags & kTypeFlagMover) != 0;
    p.avoids = mover && (rec.flags & kTypeFlagAvoids) != 0;
    p.pushes = mover && (rec.flags & kTypeFlagObstacle) != 0 && (rec.flags & kTypeFlagPushes) != 0;
    p.mover = mover;
    return p;
}

MoveParams default_move_params(const Unit& u) {
    MoveParams p;
    // Annahme: Werte der Soldatentypen 118 bis 130 (st_db_attr.txt: SPD 30, MASS 85, FORCE 1120, SIZE 1,1,
    // NHR 6,94, INT 0,1, GNT 1,2, ARRIVAL 2,5); Unit::max_speed und Unit::radius gehen vor.
    p.max_speed = u.max_speed > 0.0f ? u.max_speed : 30.0f * kSpeedFromSpd;
    p.acceleration = 1120.0f / 85.0f;
    p.turn_rate = 6.94444444f;
    p.follow.radius = u.radius;
    p.follow.advance_radius = 0.1f;
    p.follow.arrive_radius = 1.2f;
    p.follow.brake_distance = 2.5f;
    p.mass = u.kind == UnitKind::Bug ? 200.0f : 85.0f;
    p.avoids = p.pushes = u.kind != UnitKind::Vehicle;
    return p;
}

// Trennen

vec3 separation_push(const Disc& a, const Disc& b, uint32_t tie) {
    const vec3 d{b.position.x - a.position.x, b.position.y - a.position.y, b.position.z - a.position.z};
    const float d2 = d.x * d.x + d.y * d.y + d.z * d.z;
    const float r = a.radius + b.radius;
    if (!(d2 < r * r)) return vec3{};
    const float len = std::sqrt(d2);
    if (d.x * d.x + d.y * d.y < 1e-8f) {
        // ABWEICHUNG: Auf einem Punkt schiebt das Original gar nicht (0x49cb30 bei d == 0), zwei dort angelegte oder
        // dorthin befohlene Einheiten blieben ineinander. Hier eine Richtung je tie.
        const float angle = static_cast<float>(tie) * kGoldenAngle;
        const float s = (r - len) * kSeparationFactor;
        return vec3{std::cos(angle) * s, std::sin(angle) * s, 0.0f};
    }
    // (d - ra - rb) * 0,5 / d mal Vektor zum Nachbarn; z entfällt (Beweger +0x7c Bit 0).
    const float f = (len - a.radius - b.radius) * kSeparationFactor / len;
    return vec3{f * d.x, f * d.y, 0.0f};
}

bool yields_to(const Unit& a, float mass_a, const Unit& b, float mass_b) {
    // Soldaten weichen Freunden immer (0x413f06 gibt außerhalb der Gegnermaske 0 zurück).
    if (a.kind != UnitKind::Bug && a.side == b.side) return true;
    // Bugs (0x432068) und Soldaten gegen Gegner (0x413f06): Leichteren weicht niemand.
    // ABWEICHUNG: Gleich schweren Gegnern weicht der Soldat im Original auch nicht (beide blieben ineinander), hier
    // schon. Außerdem weicht ein Bug dort nur in den Zuständen 1 und 2 (+0x60); die Zustände kennt die Engine nicht,
    // die Massenregel gilt immer, damit Bugs nicht ineinander stehen bleiben.
    return mass_b >= mass_a;
}

// Steuern

vec3 rotate_toward(vec3 a, vec3 b, float angle) {
    // 0x53c3e0: Winkel auf -pi..pi begrenzt; reicht er bis b (cos(Winkel) <= a·b), wird b übernommen.
    angle = std::clamp(angle, -kPi, kPi);
    const float c = std::cos(angle);
    const float dot = a.x * b.x + a.y * b.y;
    if (c <= dot) return vec3{b.x, b.y, 0.0f};
    // Drehsinn nach dem Kreuzprodukt; genau entgegengesetzt dreht links herum (im Original wählt die Drehung in 3D
    // eine eigene Achse, für Richtungen in der Ebene vermutet gleichwertig).
    const float cr = a.x * b.y - a.y * b.x;
    const float s = cr < 0.0f ? -std::sin(angle) : std::sin(angle);
    return vec3{a.x * c - a.y * s, a.x * s + a.y * c, 0.0f};
}

void steer_toward(Mover& m, const SteerFrame& f, vec3 target) {
    const MoveParams& p = f.params;
    const vec3 dir = normalize_plane(vec3{target.x - f.pos.x, target.y - f.pos.y, 0.0f});
    const vec3 nd = rotate_toward(m.heading, dir, f.dt * p.turn_rate);
    const float dot = nd.x * dir.x + nd.y * dir.y;
    float speed = std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z);
    const float a = p.acceleration * f.dt;
    if (dot > 0.0f) {
        // Richtung passt: bis zur Höchstgeschwindigkeit beschleunigen, darüber auf sie bremsen.
        if (speed < p.max_speed) {
            speed += a;
            if (!(speed <= p.max_speed)) speed = p.max_speed;
        } else {
            speed -= a;
            if (speed < p.max_speed) speed = p.max_speed;
        }
    } else {
        // Ziel seitlich oder hinten: bremsen; im Stand die Ausrichtung übernehmen (object_set_heading_49c470).
        speed -= a;
        if (speed <= 0.0f) {
            m.heading = nd;
            speed = 0.0f;
        }
    }
    m.velocity = vec3{speed * nd.x, speed * nd.y, 0.0f};
}

void steer_arrive(Mover& m, const SteerFrame& f, vec3 target) {
    const MoveParams& p = f.params;
    const float brake = p.follow.brake_distance;
    if (!(brake > 0.0f)) {
        steer_toward(m, f, target);
        return;
    }
    const vec3 d{target.x - f.pos.x, target.y - f.pos.y, 0.0f};
    const float dist = plane_len(d);
    if (dist == 0.0f) {
        m.velocity = vec3{};
        return;
    }
    float want = dist / brake * p.max_speed;
    if (want > p.max_speed) want = p.max_speed;
    const float cur =
        std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z);
    if (cur < want) want = std::min(want, cur + p.acceleration * f.dt);
    const vec3 dir{d.x / dist, d.y / dist, 0.0f};
    const vec3 nd = rotate_toward(m.heading, dir, f.dt * p.turn_rate);
    m.velocity = vec3{want * nd.x, want * nd.y, 0.0f};
}

void decay_velocity(Mover& m, const MoveParams& p, float dt) {
    const float len2 = m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z;
    if (!(len2 > 0.0f)) return;
    const float len = std::sqrt(len2);
    float nl = len - p.acceleration * dt;
    if (nl < 0.0f) nl = 0.0f;
    m.velocity = m.velocity * (nl / len);
}

void steer_around(Mover& m, const SteerFrame& f, const ObstaclePush& o) {
    if (o.count <= 0) return;
    const float speed = plane_len(m.velocity);
    vec3 heading = m.heading;
    if (o.count >= 2) {
        heading = rotate_toward(m.heading, normalize_plane(o.push), f.dt * f.params.turn_rate);
    } else {
        const vec3 n = normalize_plane(vec3{f.pos.x - o.centre.x + o.push.x, f.pos.y - o.centre.y + o.push.y, 0.0f});
        if (n.x == 0.0f && n.y == 0.0f) return;
        // cross(Schub, Ausrichtung) = Anteil des Schubs quer zur Fahrt, mit Vorzeichen (0x49cdba).
        const bool left = o.push.x * m.heading.y - o.push.y * m.heading.x >= 0.0f;
        heading = left ? vec3{-n.y, n.x, 0.0f} : vec3{n.y, -n.x, 0.0f};
    }
    m.heading = heading;
    m.velocity = vec3{speed * heading.x, speed * heading.y, 0.0f};
}

}  // namespace restta::mission
