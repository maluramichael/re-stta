// How strongly bug holes and brain bugs notice a unit, before its sight factor (WeaponSystem::sight_factor).
#pragma once

#include "game/units/unit.h"

namespace restta::game::units {

// (+0x9c * 0.001 + 1) * 2 in influence_sum_434b00 and position_cluster_add_441660. +0x9c is MASS: 0x497390 copies 0x78
// bytes from +0x0c of the type row to +0x4c of the unit, so row +0x5c lands there.
inline float presence_weight(const Unit& u) {
    constexpr float kMassScale = 0.001f;  // 0x55c2f0
    return static_cast<float>((static_cast<double>(u.mass) * static_cast<double>(kMassScale) + 1.0) * 2.0);
}

}  // namespace restta::game::units
