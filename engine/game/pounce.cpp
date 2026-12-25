#include "game/pounce.h"

#include <cmath>
#include <vector>

namespace restta::game {

using units::Unit;
using units::UnitId;

vec3 pounce_velocity(vec3 from, vec3 to, float yaw) {
    const float d = length(to - from);
    const float denominator = 2.0f * std::cos(kPounceAngle) * (std::tan(kPounceAngle) * d - (to.z - from.z));
    if (!(denominator > 0.0f)) return {};
    // As in the original: cos once, not squared, so the bug comes down a little short.
    const float speed = std::sqrt(d * d * kPounceGravity / denominator);
    return normalize(vec3{std::cos(yaw), std::sin(yaw), std::tan(kPounceAngle)}) * speed;
}

void pounce_strikes(const RhinoCharge::Context& c) {
    std::vector<UnitId> landing;
    c.units.for_each([&](const Unit& u) {
        if (u.landing && u.alive()) landing.push_back(u.id);
    });
    for (const UnitId id : landing) {
        const Unit& bug = *c.units.find(id);
        const units::AttrRecord* own = c.attr.find(bug.type);
        if (!own || !c.attr.find(kPounceWeaponType)) continue;
        const float reach = kPounceReach * own->stats.size;
        std::vector<UnitId> victims;
        c.units.for_each([&](const Unit& v) {
            if (!v.alive() || v.has(units::UnitHidden) || !units::hostile(bug, v)) return;
            if (length(v.position - bug.position) < reach) victims.push_back(v.id);
        });
        const vec3 from = bug.position;
        for (const UnitId victim : victims) {
            Unit& v = *c.units.find(victim);
            const float distance = length(v.position - from);
            const vec3 dir = distance > 0.0f ? normalize(v.position - from) : vec3{1.0f, 0.0f, 0.0f};
            c.projectiles.apply_damage(c.units, c.events, kPounceWeaponType, id, from, v, distance, v.position, dir,
                                       c.dt, c.tick);
        }
    }
}

}  // namespace restta::game
