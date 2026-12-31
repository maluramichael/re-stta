// Gemeinsame Kleinigkeiten der Dateien des Waffensystems (weapons.cpp, weapons_fire.cpp); nicht für andere Pakete.
#pragma once

#include "game/units/unit.h"

namespace restta::game::weapons_detail {

// Takt einer Nahkampfwaffe ohne Eintrag in bug_timing (keine in den Daten).
inline constexpr float kMeleeIntervalSeconds = 1.0f;

// Unterwegs: Auftrag Move oder Follow, or Artillery on the way to its point (engage_point handles the rest).
inline bool moving_order(const units::Unit& u) {
    return u.order.kind == units::OrderKind::Move || u.order.kind == units::OrderKind::Follow ||
           u.order.kind == units::OrderKind::Artillery;
}

}  // namespace restta::game::weapons_detail
