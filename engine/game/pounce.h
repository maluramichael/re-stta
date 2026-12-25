// The royal warrior's leap. Nvidia build, base 0x400000.
//
//   Start    rule "has a target" (condition 8) starts command 12, pursue_4369f0, only for the royal warrior (the other
//            rule lists have 6 = approach or, the rhino, 9): at most one bug on the target (counter +0x20c, messages
//            0x22a/0x22b/0x229) and the target farther than 20 m (400 = 0x55c3b8).
//   Wind-up  the bug stops, faces the target and plays "pounceleap"; event of frame 57 (royalwarrior_message_44b840
//            registers it) throws it.
//   Flight   ballistic_launch_434680: 0.15 rad up, gravity 9.8 m/s² (0x5b7ebc, 0x55c464), "pounceloop".
//   Landing  message 0x336: "pounceland", and neighbor_contacts_44c5c0 hits every hostile unit within twice the bug's
//            SIZE with row 149 (ST_UNIT_TYPE_WEAPON_BUG_POUNCE_ROYALWARRIOR).
#pragma once

#include "core/math.h"
#include "game/rhino_charge.h"

namespace restta::game {

inline constexpr units::TypeId kRoyalWarriorType = 0x17;
inline constexpr units::TypeId kPounceWeaponType = 149;
inline constexpr float kPounceMinDistanceSq = 400.0f;      // 0x55c3b8
inline constexpr float kPounceWindupSeconds = 57.0f / 30;  // frame 57 at 30 frames per second
inline constexpr float kPounceAngle = 0.15f;               // rad, 0x3e19999a
inline constexpr float kPounceGravity = 9.8f;              // 0x55c464
inline constexpr float kPounceReach = 2.0f;                // landing hits within this many SIZEs

// Take-off velocity toward to for a bug at from that faces yaw. Zero when the target lies too high for the angle.
vec3 pounce_velocity(vec3 from, vec3 to, float yaw);

// Damage of every unit with Unit::landing (set by the bug AI for the tick it comes down).
void pounce_strikes(const RhinoCharge::Context& c);

}  // namespace restta::game
