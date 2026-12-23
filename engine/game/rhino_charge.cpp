#include "game/rhino_charge.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

using units::Unit;
using units::UnitId;

bool in_charge_corridor(vec3 from, float yaw, float half_width, float range, vec3 point) {
    const vec3 d = point - from;
    const float ahead = d.x * std::cos(yaw) + d.y * std::sin(yaw);
    const float side = d.x * std::sin(yaw) - d.y * std::cos(yaw);
    return ahead >= 0.0f && std::fabs(side) < half_width && dot(d, d) <= range * range;
}

void RhinoCharge::tick(const Context& c) {
    for (Hit& h : hits_)
        h.age += c.dt;
    std::erase_if(hits_, [](const Hit& h) { return h.age > kChargeMemorySeconds; });
    std::vector<UnitId> charging;
    c.units.for_each([&](const Unit& u) {
        if (u.charging && u.alive()) charging.push_back(u.id);
    });
    for (const UnitId id : charging)
        strike(c, *c.units.find(id));
}

void RhinoCharge::strike(const Context& c, const Unit& rhino) {
    const units::AttrRecord* own = c.attr.find(rhino.type);
    if (!own) return;
    units::TypeId weapon = units::kNoType;
    for (const units::TypeId link : own->links) {
        const units::TypeEntry* e = c.catalog.entry(link);
        if (e && e->class_id == kRhinoChargeClass) weapon = link;
    }
    const units::AttrRecord* row = weapon == units::kNoType ? nullptr : c.attr.find(weapon);
    if (!row) return;
    std::vector<UnitId> victims;
    c.units.for_each([&](const Unit& v) {
        if (!v.alive() || v.has(units::UnitHidden) || !units::hostile(rhino, v)) return;
        if (!in_charge_corridor(rhino.position, rhino.yaw, own->stats.size, row->stats.range, v.position)) return;
        const bool known = std::any_of(hits_.begin(), hits_.end(),
                                       [&](const Hit& h) { return h.by == rhino.id && h.victim == v.id; });
        if (!known) victims.push_back(v.id);
    });
    // Direction of the hit: the facing, raised to z = 0.5 and normalised again.
    const vec3 push = normalize(vec3{std::cos(rhino.yaw), std::sin(rhino.yaw), 0.5f});
    for (const UnitId id : victims) {
        hits_.push_back({rhino.id, id, 0.0f});
        Unit& v = *c.units.find(id);
        c.projectiles.apply_damage(c.units, c.events, weapon, rhino.id, rhino.position, v, 0.0f, v.position, push, c.dt,
                                   c.tick);
    }
}

}  // namespace restta::game
