// Trennen der Einheiten, Anlehnen am besetzten Ziel und Hinderniskugeln (mission/move.h; Belege im Kopf von
// move.cpp, Abschnitte "Trennen der Einheiten" und "Hinderniskugeln").
#include "core/zones.h"
#include "game/weapons.h"
#include "mission/move.h"
#include "mission/move_detail.h"
#include "nav/obstacles.h"

#include <cmath>

namespace restta::mission {

using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitKind;
using move_detail::normalize_plane;
using move_detail::plane_len;
using move_detail::tangible;
using move_detail::walker_of;

namespace {

// Spielraum, in dem eine Einheit vor einer Kugel über dem Ziel als so nah wie möglich gilt (eigene Zahl).
constexpr float kObstacleReach = 0.5f;

// Too steep to bite: the bug pushes on like in the original, else both would stand here for good (RST-6191).
bool pushes_victim(const Unit& bug, const Unit& victim) {
    return victim.side != bug.side && game::claw_blocked_by_slope(bug, victim);
}

}  // namespace

bool MovementSystem::hold_at_occupied_target(const Body& self, game::EventQueue& events, float dt) {
    const prof::Scope zone(prof::Zone::Separation);
    const Unit& u = *self.unit;
    UnitMove& m = *self.move;
    m.blocked = false;
    if (u.has(game::units::UnitScripted) || !tangible(u)) return false;  // Skript lenkt: wie ohne Trennen
    const float remaining = game::units::distance_xy(u.position, m.target);
    const TargetContact contact = contact_at_target(self, remaining);
    if (remaining < m.best_distance - 0.1f) {
        m.best_distance = remaining;
        m.stall = 0;
    } else if (contact.queue) {
        ++m.stall;
    }
    const Body* by = contact.occupant ? contact.occupant : (m.stall >= kStallTicks ? contact.queue : nullptr);
    if (!by || pushes_victim(u, *by->unit)) return false;
    lean_on(self, *by->unit, events, dt);
    return true;
}

MovementSystem::TargetContact MovementSystem::contact_at_target(const Body& self, float remaining) const {
    const Unit& u = *self.unit;
    const UnitMove& m = *self.move;
    TargetContact contact;
    near_bodies(u.position, u.radius + kContactSlack, [&](const Body& o) {
        if (o.unit == &u || !o.pushes || (o.move->active && !o.move->blocked)) return;
        const float rr = u.radius + o.unit->radius;
        if (game::units::distance_xy(u.position, o.unit->position) > rr + kContactSlack) return;
        const float to_target = game::units::distance_xy(o.unit->position, m.target);
        // Näher als so kommt die Einheit dem Ziel nie, solange o dort steht.
        if (to_target <= rr - m.params.follow.arrive_radius)
            contact.occupant = &o;
        else if (to_target < remaining && remaining <= 4.0f * rr)
            contact.queue = &o;
    });
    return contact;
}

// ABWEICHUNG: Das Original läuft weiter gegen die Einheit am Ziel an und schiebt sie vor sich her (Bugs hält dort die
// KI an, sobald die Klaue reicht). Hier bleibt die Einheit angelehnt stehen: ein Krieger steht neben seinem Opfer, und
// ein Befehl auf einen belegten Platz endet.
void MovementSystem::lean_on(const Body& self, const Unit& by, game::EventQueue& events, float dt) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    m.mover.velocity = vec3{};
    // Wie beim Weiterlaufen (0x49c720) dreht sie sich dabei zum Ziel; die Klaue trifft nur im Kegel davor.
    const vec3 to = normalize_plane(vec3{by.position.x - u.position.x, by.position.y - u.position.y, 0.0f});
    if (to.x != 0.0f || to.y != 0.0f) m.mover.heading = rotate_toward(m.mover.heading, to, dt * m.params.turn_rate);
    if (m.returning) {
        m.active = false;
        m.returning = false;
        m.route = nav::Route{};
    } else if (u.order.kind == OrderKind::Move && u.kind != UnitKind::Bug && by.side == u.side) {
        finish_route(u, m, events);
    } else {
        m.blocked = true;  // Gegner am Ziel, Folgen oder Bug: Auftrag bleibt
    }
}

vec3 MovementSystem::avoid_obstacles(const Body& self, float dt) {
    const Unit& u = *self.unit;
    UnitMove& m = *self.move;
    if (m.avoiding > 0) --m.avoiding;
    // Veto 0x30: Soldaten nicht verladen oder sterbend; Skripteinheiten lenkt wie beim Trennen nichts.
    if (!mesh_ || !m.params.mover || !tangible(u) || u.has(game::units::UnitScripted)) return vec3{};
    const nav::ObstacleRepel r = nav::obstacle_repel(*mesh_, u.position, u.radius, walker_of(u));
    if (r.count == 0) return vec3{};
    m.avoiding = kAvoidMemory;
    // ABWEICHUNG: Im Stand nur der Schub. Das Original dreht auch eine stehende Einheit quer zur Kugel, hier gehört
    // ihre Richtung dann den Waffen.
    if (plane_len(m.mover.velocity) > 0.0f)
        steer_around(m.mover, {u.position, m.params, dt}, {r.count, r.push, mesh_->node(r.last).pos});
    return r.push;
}

bool MovementSystem::inside_obstacle(const Unit& u, vec3 p) const {
    if (!mesh_) return false;
    return nav::obstacle_repel(*mesh_, p, u.radius, walker_of(u)).count > 0;
}

bool MovementSystem::hold_before_obstacle(const Body& self, game::EventQueue& events) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    if (!mesh_ || m.avoiding == 0 || !m.params.mover || !tangible(u) || u.has(game::units::UnitScripted)) return false;
    const float remaining = game::units::distance_xy(u.position, m.target);
    for (const nav::NodeIndex n : nav::obstacles_in_range(*mesh_, u.position, u.radius + kObstacleReach)) {
        const nav::NavNode& node = mesh_->node(n);
        if (u.kind == UnitKind::Bug && nav::bugs_ignore_obstacle(node)) continue;
        // So tief liegt das Ziel in der Kugel (samt Hüllkreis der Einheit): näher kommt sie nicht.
        const float dx = m.target.x - node.pos.x, dy = m.target.y - node.pos.y, dz = u.position.z - node.pos.z;
        const float covered = node.radius + u.radius - std::sqrt(dx * dx + dy * dy + dz * dz);
        if (covered <= m.params.follow.arrive_radius) continue;
        if (remaining < m.orbit_best - 0.1f) {
            m.orbit_best = remaining;
            m.orbit = 0;
        } else {
            ++m.orbit;
        }
        if (remaining > covered + m.params.follow.arrive_radius + kObstacleReach && m.orbit < kObstacleStallSteps)
            return false;
        // ABWEICHUNG: Das Original kreist um die Kugel, solange der Auftrag das Ziel in ihr nennt.
        m.mover.velocity = vec3{};
        if (m.returning) {
            m.active = false;
            m.returning = false;
            m.route = nav::Route{};
        } else if (u.order.kind == OrderKind::Move && u.kind != UnitKind::Bug) {
            finish_route(u, m, events);
        } else {
            m.blocked = true;  // Folgen oder Bug: Auftrag bleibt
        }
        return true;
    }
    return false;
}

MovementSystem::Push MovementSystem::neighbour_push(const Body& self) const {
    const prof::Scope zone(prof::Zone::Separation);
    const Unit& u = *self.unit;
    const UnitMove& m = *self.move;
    Push push;
    near_bodies(u.position, u.radius, [&](const Body& o) {
        if (o.unit == &u || !o.pushes) return;
        const vec3 d = separation_push({u.position, u.radius}, {o.unit->position, o.unit->radius}, u.id);
        if (d.x == 0.0f && d.y == 0.0f) return;
        if (!yields_to(u, m.params.mass, *o.unit, o.move->params.mass)) return;
        push.sum = push.sum + d;
        push.pushed = true;
        push.by_passer = push.by_passer || (o.move->active && !o.move->blocked);
    });
    return push;
}

void MovementSystem::separate(const Body& self, float dt) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    const Push push = self.avoids ? neighbour_push(self) : Push{};
    // Die Kugeln des Wegnetzes an derselben Lage; beide Schübe gehen zusammen zur Lage (0x49d710).
    const vec3 obstacle = avoid_obstacles(self, dt);
    const vec3 total = push.sum + obstacle;
    // ABWEICHUNG: Merken nur bei Verdrängung durch eine fahrende Einheit; das Original merkt sich auch den Platz im
    // Gedränge und läuft dann dorthin zurück, wo die anderen noch stehen.
    // ABWEICHUNG: Schübe der Kugeln merken keinen Platz, sonst liefe die Einheit in die Kugel zurück.
    if (push.pushed && push.by_passer && !m.active && !m.home) m.home = u.position;
    if (total.x != 0.0f || total.y != 0.0f) shift(u, m, total);
    if (push.pushed || !m.home || m.active) return;
    return_home(u, m);
}

void MovementSystem::return_home(Unit& u, UnitMove& m) {
    const prof::Scope zone(prof::Zone::Separation);
    // Niemand berührt sie mehr: zurück an den gemerkten Platz (0x49e08c, node_list_rebuild_49cef0).
    const vec3 home = *m.home;
    if (game::units::distance_xy(u.position, home) < m.params.follow.arrive_radius) {
        m.home.reset();
        return;
    }
    if (inside_obstacle(u, home)) {
        m.home.reset();
        return;
    }
    // ABWEICHUNG: Erst, wenn der Platz frei ist; das Original läuft sofort los und drängt gegen den, der dort steht.
    bool taken = false;
    near_bodies(home, u.radius, [&](const Body& o) {
        taken = taken || (o.unit != &u && o.pushes &&
                          game::units::distance_xy(home, o.unit->position) < u.radius + o.unit->radius);
    });
    if (taken) return;
    start_move(u, m, home, vec3{});
    m.returning = m.active;
}

}  // namespace restta::mission
