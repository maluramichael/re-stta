// Gemeinsame Kleinigkeiten der Dateien des Waffensystems (weapons.cpp, weapons_fire.cpp, weapons_artillery.cpp); nicht
// für andere Pakete.
#pragma once

#include "game/units/unit.h"
#include "game/weapons.h"

#include <vector>

namespace restta::game::weapons_detail {

// Takt einer Nahkampfwaffe ohne Eintrag in bug_timing (keine in den Daten).
inline constexpr float kMeleeIntervalSeconds = 1.0f;

// Unterwegs: Auftrag Move oder Follow, or Artillery on the way to its point (Artillery::engage handles the rest).
inline bool moving_order(const units::Unit& u) {
    return u.order.kind == units::OrderKind::Move || u.order.kind == units::OrderKind::Follow ||
           u.order.kind == units::OrderKind::Artillery;
}

}  // namespace restta::game::weapons_detail

namespace restta::game {

// The order Artillery (weapons_artillery.cpp).
struct WeaponSystem::Artillery {
    // The event of the HUD for the selection.
    static void take(WeaponSystem& ws, units::UnitList& units, const EventQueue& events);
    // Orders the shot at order.target, or at order.point without one. Returns how many soldiers took it.
    static int give(WeaponSystem& ws, units::UnitList& units, const std::vector<units::UnitId>& actors,
                    const units::UnitOrder& order);
    static bool slot_loaded(const WeaponSystem& ws, const units::Unit& u, int slot);
    // The shot. False when the soldier is still on his way or has no such order.
    static bool engage(WeaponSystem& ws, const Step& step, units::Unit& u, UnitSlots& s);
};

}  // namespace restta::game
