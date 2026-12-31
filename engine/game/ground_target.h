// What a click on the ground means for the commands Attack, Artillery and Micro Rocket (docs/engine/attack-ground.md).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"

namespace restta::game {

inline constexpr float kGroundSnap = 5.0f;  // m, 0x4a98f0 pushes 0x40a00000 for the search 0x4ad190

// Rocks, wrecks, drums and fungus (is_33_36_or_39_3b_4a5730): never a target without an order on them.
constexpr bool is_scenery(units::TypeId t) {
    return (t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b);
}

// The enemy a click at this point of the ground means: the nearest within kGroundSnap; kNoUnit for the ground itself,
// also when the nearest is scenery (0x4aa9b7).
units::UnitId enemy_near(const units::UnitList& units, vec3 point);

}  // namespace restta::game
