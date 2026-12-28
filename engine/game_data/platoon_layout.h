// Roles of the platoon slots, the unit lines of a .plt save: reserve 0..35, troopers 36..53, specialists 54..56.
// A later layout adds slots to troopers and specialists, so a role need not stay one range: loop over the slot lists
// and convert with strike_slot and strike_place instead of adding offsets.
#pragma once

#include "game_data/platoon_file.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

namespace restta::game_data {

inline constexpr int kReserveSlotCount = 36;    // 0x4b0190, 0x4b0210
inline constexpr int kTrooperSlotCount = 18;    // 0x12 (count_slots_4b0590)
inline constexpr int kSpecialistSlotCount = 3;  // 0x36..0x38 in fn_4afa00 and 0x496f30
inline constexpr int kStrikeTeamSlots = kTrooperSlotCount + kSpecialistSlotCount;  // 0x15
static_assert(kReserveSlotCount + kStrikeTeamSlots == kPlatoonUnitSlots);

namespace detail {

template <size_t N>
constexpr std::array<int, N> slot_run(int first) {
    std::array<int, N> out{};
    for (size_t i = 0; i < N; ++i) out[i] = first + static_cast<int>(i);
    return out;
}

}  // namespace detail

inline constexpr auto kReserveSlots = detail::slot_run<kReserveSlotCount>(0);
// Strike team by place 0..20, troopers first. 0x24: +0x1f4 = +0x164 + 36 * 4.
inline constexpr auto kStrikeSlots = detail::slot_run<kStrikeTeamSlots>(kReserveSlotCount);
inline constexpr std::span<const int> kTrooperSlots = std::span(kStrikeSlots).first<kTrooperSlotCount>();
inline constexpr std::span<const int> kSpecialistSlots = std::span(kStrikeSlots).last<kSpecialistSlotCount>();

// The first trooper slot: the campaign templates put the lieutenant there.
inline constexpr int kLieutenantSlot = kStrikeSlots[0];

constexpr int strike_slot(int place) {
    return kStrikeSlots[static_cast<size_t>(place)];
}

// Place 0..20 of a platoon slot in the strike team, -1 outside of it.
constexpr int strike_place(int slot) {
    const auto it = std::find(kStrikeSlots.begin(), kStrikeSlots.end(), slot);
    return it == kStrikeSlots.end() ? -1 : static_cast<int>(it - kStrikeSlots.begin());
}

// Place of a unit's platoon_slot, which holds a platoon slot (mission/units.cpp) or already a place (unit.h).
constexpr int unit_strike_place(int platoon_slot) {
    if (platoon_slot < 0) return -1;
    const int place = strike_place(platoon_slot);
    return place >= 0 ? place : platoon_slot;
}

constexpr bool is_reserve_slot(int slot) {
    return std::find(kReserveSlots.begin(), kReserveSlots.end(), slot) != kReserveSlots.end();
}

constexpr bool is_specialist_slot(int slot) {
    return std::find(kSpecialistSlots.begin(), kSpecialistSlots.end(), slot) != kSpecialistSlots.end();
}

constexpr bool is_strike_slot(int slot) {
    return strike_place(slot) >= 0;
}

static_assert(strike_place(strike_slot(kStrikeTeamSlots - 1)) == kStrikeTeamSlots - 1);
static_assert(strike_place(kReserveSlotCount - 1) == -1 && unit_strike_place(kReserveSlotCount - 1) == 35);
static_assert(unit_strike_place(kLieutenantSlot) == 0 && unit_strike_place(-1) == -1);

}  // namespace restta::game_data
