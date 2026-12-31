// Aufträge übernehmen, Gruppen und Formationen, Folgen und Anmarsch (mission/move.h; Belege im Kopf von move.cpp).
#include "core/log.h"
#include "game/specialists.h"
#include "mission/move.h"
#include "mission/move_detail.h"

#include <algorithm>
#include <cmath>

namespace restta::mission {

using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitKind;
using move_detail::kPi;
using move_detail::movable;
using move_detail::normalize_plane;
using move_detail::plane_dist_sq;

namespace {

// Ringe der Platzsuche um den Befehlspunkt (reicht für kFormationGroupMax und enge Gänge).
constexpr int kSpotRings = 24;
// Weiter als so weit seit dem letzten Tick versetzt (Skript, Sequenz): Region neu nach der Höhe suchen.
constexpr float kMovedByOthers = 1.0f;

// Folgen: neues Ziel, wenn sich das verfolgte Ziel um mehr als so viele Ankunftsradien entfernt hat, spätestens alle
// kFollowTicks Ticks (eigene Regel, das Original folgt über die KI; Annahme).
constexpr float kFollowRetarget = 2.0f;
constexpr uint64_t kFollowTicks = 15;

// Wanted places and facings of the units of a group, in the order of the group.
struct GroupSlots {
    std::vector<std::optional<vec3>> wanted;
    std::vector<vec3> facings;
};

bool order_changed(const Unit& u, const UnitMove& m, bool fresh) {
    return fresh ? u.order.kind != OrderKind::None
                 : u.order.serial != m.serial || u.order.kind != m.kind ||
                       (u.order.kind == OrderKind::Move && !(u.order.point == m.order_point));
}

// The order ends without moving (target gone).
void drop_order(Unit& u, UnitMove& m) {
    u.order.kind = OrderKind::None;
    m.kind = OrderKind::None;
    m.active = false;
}

// formation_apply_492390: Plätze mit der Drehung von der Blickrichtung des Platzes 0 zur Blickrichtung facing; ohne
// facing die Richtung vom Anführer zum Ziel (vermutet, der HUD-Aufruf ist nicht gelesen).
void place_in_formation(const ai::Formation& f, const game::units::UnitOrder& o, const Unit& leader,
                        GroupSlots& slots) {
    const size_t n = slots.wanted.size();
    vec3 facing = normalize_plane(o.facing);
    if (facing.x == 0.0f && facing.y == 0.0f)
        facing = normalize_plane(vec3{o.point.x - leader.position.x, o.point.y - leader.position.y, 0.0f});
    const vec3 base = normalize_plane(f.slots[0].orientation);
    float angle = 0.0f;
    if ((facing.x != 0.0f || facing.y != 0.0f) && (base.x != 0.0f || base.y != 0.0f))
        angle = std::atan2(facing.y, facing.x) - std::atan2(base.y, base.x);
    const float co = std::cos(angle), si = std::sin(angle);
    const auto rot = [&](vec3 v) { return vec3{v.x * co - v.y * si, v.x * si + v.y * co, v.z}; };
    // ABWEICHUNG: Einheiten über der Platzzahl bekommen im Original keine Nachricht 0x24b; hier bekommen sie
    // einen Platz am Befehlspunkt.
    const size_t count =
        std::min<size_t>({n, static_cast<size_t>(f.count), f.slots.size(), static_cast<size_t>(kFormationGroupMax)});
    for (size_t i = 0; i < count; ++i) {
        const vec3 off = rot(f.slots[i].offset);
        slots.wanted[i] = vec3{o.point.x + off.x, o.point.y + off.y, o.point.z + off.z};
        slots.facings[i] = rot(f.slots[i].orientation);
    }
}

// unitman_formation_create_492a40: Anordnung um den Anführer (sonst um den Schwerpunkt) an den Zielpunkt
// übertragen; schlägt der Bewegungstest fehl, gilt der Zielpunkt selbst.
void keep_arrangement(const std::vector<Unit*>& group, const game::units::UnitOrder& o, GroupSlots& slots) {
    const Unit& leader = *group.front();
    const size_t n = group.size();
    vec3 centre;
    if (leader.has(game::units::UnitLeader)) {
        centre = leader.position;
    } else {
        for (const Unit* u : group) centre = centre + u->position;
        centre = centre * (1.0f / static_cast<float>(n));
    }
    for (size_t i = 0; i < std::min<size_t>(n, kFormationGroupMax); ++i) {
        const vec3 p = group[i]->position;
        slots.wanted[i] = vec3{o.point.x + p.x - centre.x, o.point.y + p.y - centre.y, o.point.z + p.z - centre.z};
    }
}

}  // namespace

bool MovementSystem::approaches(const Unit& u) const {
    if (!range_fn_ || u.kind != UnitKind::Soldier) return false;
    if (u.order.kind == OrderKind::Man) return true;  // to the seat, the zombies of C2M7 too
    if (u.side != game::units::Side::Human) return false;
    if (u.order.kind == OrderKind::LayMines) return true;      // to the point of the order
    if (u.order.kind == OrderKind::UseTech) return true;       // nova bomb: the point, nerve gas: the hole
    if (u.order.kind == OrderKind::MicroRockets) return true;  // the unit or the point of the order
    if (u.order.kind == OrderKind::Artillery) return true;     // the point of the order
    return (u.order.kind == OrderKind::Attack || game::units::is_treatment(u.order.kind)) &&
           u.order.target != game::units::kNoUnit;
}

namespace {

// Orders that go to a point of the ground, not to a unit.
bool order_at_point(const game::units::UnitOrder& o) {
    return o.kind == OrderKind::LayMines || o.kind == OrderKind::Man || o.kind == OrderKind::Artillery ||
           ((o.kind == OrderKind::UseTech || o.kind == OrderKind::MicroRockets) && o.target == game::units::kNoUnit);
}

}  // namespace

void MovementSystem::approach_target(Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick) {
    const bool at_point = order_at_point(u.order);
    const Unit* t = at_point ? nullptr : units.find(u.order.target);
    const bool treat = game::units::is_treatment(u.order.kind);
    const float range = treat ? treat_range_ : range_fn_(u);
    if ((!at_point && (!t || !t->alive())) || !(range > 0.0f)) {
        m.active = false;  // die Waffen verwerfen den Auftrag
        return;
    }
    // Behandeln verlangt wie dist2_less_4230e0 weniger als die Reichweite, Angreifen höchstens sie.
    const vec3 goal = t ? t->position : u.order.point;
    const float d2 = plane_dist_sq(goal, u.position);
    if (treat ? d2 < range * range : d2 <= range * range) {
        if (m.active) {
            m.active = false;  // in Reichweite: ausrollen, Auftrag bleibt (die Waffen feuern)
            m.route = nav::Route{};
        }
        return;
    }
    const float lim = kFollowRetarget * m.params.follow.arrive_radius;
    if (!m.active || plane_dist_sq(goal, m.target) > lim * lim || tick >= m.follow_tick + kFollowTicks) {
        m.follow_tick = tick;
        start_move(u, m, goal, vec3{});
    }
}

void MovementSystem::take_orders(game::units::UnitList& units, uint64_t tick) {
    // Neue Move-Aufträge, gruppiert nach serial, Punkt und Formation (mehrere CommandSinks zählen ihre serial je für
    // sich; serial 0 heißt ohne Befehl geschrieben, etwa von der KI, und bleibt einzeln).
    groups_.clear();
    units.for_each([&](Unit& u) { take_order(u, units, tick); });
    for (std::vector<Unit*>& group : groups_) start_group(group);
    groups_.clear();
}

void MovementSystem::add_to_group(Unit& u) {
    if (u.order.serial != 0) {
        for (std::vector<Unit*>& g : groups_) {
            const game::units::UnitOrder& o = g.front()->order;
            if (o.serial == u.order.serial && o.point == u.order.point && o.formation == u.order.formation) {
                g.push_back(&u);
                return;
            }
        }
    }
    groups_.push_back({&u});
}

void MovementSystem::take_order(Unit& u, const game::units::UnitList& units, uint64_t tick) {
    if (!movable(u)) {
        moves_.erase(u.id);
        if (!u.alive()) u.velocity = vec3{};
        return;
    }
    auto [it, fresh] = moves_.try_emplace(u.id);
    UnitMove& m = it->second;
    refresh_move(u, m, fresh);
    const bool changed = order_changed(u, m, fresh);
    // Folgen: Ziel nachführen.
    if (!changed && m.kind == OrderKind::Follow) {
        keep_following(u, m, units, tick);
        return;
    }
    if (!changed && approaches(u)) {
        approach_target(u, m, units, tick);
        return;
    }
    if (!changed) return;
    m.serial = u.order.serial;
    m.kind = u.order.kind;
    m.order_point = u.order.point;
    m.blocked = false;
    m.returning = false;
    m.home.reset();
    begin_order(u, m, units, tick);
}

void MovementSystem::refresh_move(const Unit& u, UnitMove& m, bool fresh) const {
    if (fresh) {
        m.serial = u.order.serial;
        m.kind = OrderKind::None;  // ein schon erteilter Auftrag wird unten übernommen
        m.mover.heading = vec3{std::cos(u.yaw), std::sin(u.yaw), 0.0f};
        m.mover.velocity = vec3{u.velocity.x, u.velocity.y, 0.0f};
        m.params = params_for(u);
    } else if (game::units::distance_xy(u.position, m.left_at) > kMovedByOthers) {
        m.region = nav::kNoIndex;
    }
    const float speed = u.factors.of(game::units::UnitStat::Speed);
    if (m.charging != u.charging || m.speed_factor != speed) {
        m.charging = u.charging;
        m.speed_factor = speed;
        m.params = params_for(u);
    }
}

void MovementSystem::keep_following(Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick) {
    const Unit* t = units.find(u.order.target);
    if (!t || !t->alive()) {
        drop_order(u, m);
        return;
    }
    const float lim = kFollowRetarget * m.params.follow.arrive_radius;
    if (plane_dist_sq(t->position, m.target) > lim * lim || tick >= m.follow_tick + kFollowTicks) {
        m.follow_tick = tick;
        if (plane_dist_sq(t->position, m.target) > 0.0001f) start_move(u, m, t->position, vec3{});
    }
}

void MovementSystem::begin_order(Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick) {
    switch (u.order.kind) {
        case OrderKind::Move:
            add_to_group(u);
            break;
        case OrderKind::Stop:
            // "Stop pressed": Route verwerfen, ausrollen (vec3_decay_length_49c690), Auftrag erledigt.
            m.active = false;
            m.route = nav::Route{};
            u.order.kind = OrderKind::None;
            m.kind = OrderKind::None;
            break;
        case OrderKind::Follow: {
            const Unit* t = units.find(u.order.target);
            m.follow_tick = tick;
            if (t && t->alive())
                start_move(u, m, t->position, vec3{});
            else
                drop_order(u, m);
            break;
        }
        case OrderKind::Heal:
        case OrderKind::Repair:
        case OrderKind::LayMines:
        case OrderKind::UseTech:
        case OrderKind::Man:
        case OrderKind::MicroRockets:
        case OrderKind::Artillery:
        case OrderKind::Attack:
            if (approaches(u)) {
                m.active = false;
                approach_target(u, m, units, tick);
                break;
            }
            m.active = false;
            m.route = nav::Route{};
            break;
        case OrderKind::Hold:
        case OrderKind::None:
            // Hold und Attack bewegen hier nicht (Waffen bzw. KI); eine laufende Fahrt rollt aus.
            m.active = false;
            m.route = nav::Route{};
            break;
    }
}

void MovementSystem::start_group(std::vector<Unit*>& group) {
    const game::units::UnitOrder o = group.front()->order;
    if (group.size() == 1) {
        // Ist der Punkt selbst besetzt, lehnt sich die Einheit an (hold_at_occupied_target).
        start_move(*group.front(), moves_[group.front()->id], o.point, o.facing);
        return;
    }
    // Anführer nach vorn. ABWEICHUNG: Das Original nimmt die Einheit mit dem Schlüssel des Aufrufers (HUD: 0) bzw.
    // dem größten Feld +0x58 (vermutet Rang) und sortiert die übrigen per qsort danach absteigend (0x492370); hier
    // der Leutnant (UnitLeader), sonst die kleinste Kennung, die übrigen nach Kennung.
    std::stable_sort(group.begin(), group.end(), [](const Unit* a, const Unit* b) { return a->id < b->id; });
    const auto lead =
        std::find_if(group.begin(), group.end(), [](const Unit* u) { return u->has(game::units::UnitLeader); });
    if (lead != group.end()) std::rotate(group.begin(), lead, lead + 1);
    const size_t n = group.size();
    GroupSlots slots{std::vector<std::optional<vec3>>(n), std::vector<vec3>(n, o.facing)};
    std::vector<float> radii(n);
    for (size_t i = 0; i < n; ++i) radii[i] = group[i]->radius;
    const ai::Formation* f = formation_by_index(o.formation);
    if (f && f->count > 0 && !f->slots.empty())
        place_in_formation(*f, o, *group.front(), slots);
    else
        keep_arrangement(group, o, slots);
    const std::vector<vec3> targets = fit_slots(o.point, slots.wanted, radii);
    for (size_t i = 0; i < n; ++i) start_move(*group[i], moves_[group[i]->id], targets[i], slots.facings[i]);
}

std::vector<vec3> MovementSystem::fit_slots(vec3 point, const std::vector<std::optional<vec3>>& wanted,
                                            const std::vector<float>& radii) const {
    std::vector<vec3> out(wanted.size(), point);
    std::vector<Disc> taken;
    std::vector<size_t> open;
    for (size_t i = 0; i < wanted.size(); ++i) {
        // Bewegungstest trace_point_move_4a0350 vom Befehlspunkt zum Platz.
        if (wanted[i] && walkable(point, *wanted[i])) {
            out[i] = *wanted[i];
            taken.push_back({out[i], radii[i]});
        } else {
            open.push_back(i);
        }
    }
    int blocked = 0;
    for (const size_t i : open) {
        if (wanted[i]) ++blocked;
        // Das Original nimmt für einen gesperrten Platz den Befehlspunkt selbst, auch für mehrere Einheiten; sie
        // schieben sich dort auseinander und keine außer der ersten kommt an.
        // ABWEICHUNG (ersetzt 13.40 d, das Halbieren des Versatzes): Der erste bekommt den Befehlspunkt, jeder weitere
        // den nächsten freien, begehbaren Platz auf Ringen um ihn, damit keine zwei Plätze zusammenfallen.
        if (const std::optional<vec3> spot = free_spot(point, radii[i], taken)) out[i] = *spot;
        taken.push_back({out[i], radii[i]});
    }
    if (blocked > 0)
        log::info("Bewegung: %d von %zu Plätzen nicht frei, Plätze am Befehlspunkt", blocked, wanted.size());
    return out;
}

std::optional<vec3> MovementSystem::free_spot(vec3 point, float radius, const std::vector<Disc>& taken) const {
    const auto vacant = [&](vec3 s) {
        for (const Disc& d : taken)
            if (game::units::distance_xy(s, d.position) < radius + d.radius - kContactSlack) return false;
        return true;
    };
    const float step = std::max(2.0f * radius, 0.5f);
    for (int ring = 0; ring <= kSpotRings; ++ring) {
        const int count = ring == 0 ? 1 : 6 * ring;
        for (int k = 0; k < count; ++k) {
            const float angle = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(count);
            const float dist = step * static_cast<float>(ring);
            const vec3 s{point.x + std::cos(angle) * dist, point.y + std::sin(angle) * dist, point.z};
            if (vacant(s) && (ring == 0 || walkable(point, s))) return s;
        }
    }
    return std::nullopt;
}

}  // namespace restta::mission
