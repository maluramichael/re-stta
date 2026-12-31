// What a click on the ground means for the commands Attack, Artillery and Micro Rocket (docs/engine/attack-ground.md).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"

#include <cstdint>

namespace restta::game {

inline constexpr float kGroundSnap = 5.0f;  // m, 0x4a98f0 pushes 0x40a00000 for the search 0x4ad190

// Rocks, wrecks, drums and fungus (is_33_36_or_39_3b_4a5730): never a target without an order on them.
constexpr bool is_scenery(units::TypeId t) {
    return (t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b);
}

// The enemy a click at this point of the ground means: the nearest within kGroundSnap; kNoUnit for the ground itself,
// also when the nearest is scenery (0x4aa9b7).
units::UnitId enemy_near(const units::UnitList& units, vec3 point);

// Special command Artillery (ui::ingame::SpecialCommand), key F or the middle mouse button.
inline constexpr int32_t kSpecialArtillery = 19;
// Grenade, missile and nuke launcher: ContextSensitiveValue 1, they bring the button Artillery (0x4a98f0) and are the
// only ones that take its order onto a unit (dispatch_248_entries_42b3f0 with flag 4).
constexpr bool is_artillery_weapon(int32_t t) {
    return t == 0xa0 || t == 0xa1 || (t >= 0xaa && t <= 0xad);
}
// What takes the order onto a point (0x42b3f0 with flag 8): the flamers as well.
constexpr bool shoots_at_ground(int32_t t) {
    return is_artillery_weapon(t) || t == 0x9e || t == 0x9f;
}
// The target of the order onto a point lies this far above the clicked ground (0x425a14, 0x55c30c = 1.0).
inline constexpr float kGroundAimLift = 1.0f;

// What a shot is aimed at: the point at, and the unit there or nullptr for the ground.
struct ShotAim {
    units::Unit* target = nullptr;
    vec3 at{};
};

// The button Artillery for a selection: nobody has a launcher in hand, all of them are empty, or it can be pressed.
enum class ArtilleryOffer : uint8_t { None, Empty, Ready };

}  // namespace restta::game
