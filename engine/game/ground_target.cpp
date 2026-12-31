#include "game/ground_target.h"

namespace restta::game {

using units::kNoUnit;
using units::Unit;
using units::UnitId;

UnitId enemy_near(const units::UnitList& units, vec3 point) {
    const Unit* best = nullptr;
    float best_distance = kGroundSnap;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || units::allegiance(u) != units::Side::Computer || u.has(units::UnitHidden)) return;
        const float d = length(u.position - point);
        if (d < best_distance) {
            best = &u;
            best_distance = d;
        }
    });
    return best && !is_scenery(best->type) ? best->id : kNoUnit;
}

}  // namespace restta::game
