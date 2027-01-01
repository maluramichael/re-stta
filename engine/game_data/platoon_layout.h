// Roles of the platoon slots, the unit lines of a .plt save. Original: reserve 0..35, troopers 36..53, specialists
// 54..56. Mods may ask for more (tables/limits.ini); the added slots start at 57 and each keeps its role whatever a mod
// asks for, so a save stays valid when the numbers change: 57 the fourth specialist, 58..84 troopers, 85..123 reserve.
// A role is not one range: loop over the slot lists and convert with strike_slot and strike_place instead of adding
// offsets. PlatoonLayout says which of the added slots the loaded mods use.
#pragma once

#include "game_data/platoon_file.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace restta::game_data {

// The original.
inline constexpr int kReserveSlotCount = 36;    // 0x4b0190, 0x4b0210
inline constexpr int kTrooperSlotCount = 18;    // 0x12 (count_slots_4b0590)
inline constexpr int kSpecialistSlotCount = 3;  // 0x36..0x38 in fn_4afa00 and 0x496f30
inline constexpr int kStrikeTeamSlots = kTrooperSlotCount + kSpecialistSlotCount;  // 0x15
static_assert(kReserveSlotCount + kStrikeTeamSlots == kPlatoonUnitSlots);

// The most a mod can ask for.
inline constexpr int kMaxPlatoon = 96;
inline constexpr int kMaxStrikeTeam = 48;  // specialists included
inline constexpr int kMaxSpecialists = 4;
inline constexpr int kMaxSquads = 4;

inline constexpr int kFourthSpecialistSlot = kPlatoonUnitSlots;
inline constexpr int kFirstAddedTrooperSlot = kFourthSpecialistSlot + 1;
inline constexpr int kMaxAddedTroopers = kMaxStrikeTeam - kStrikeTeamSlots;
inline constexpr int kFirstAddedReserveSlot = kFirstAddedTrooperSlot + kMaxAddedTroopers;
inline constexpr int kMaxAddedReserve = kMaxPlatoon - kStrikeTeamSlots - kReserveSlotCount;
// Size of everything that holds a soldier per slot.
inline constexpr int kPlatoonSlotCapacity = kFirstAddedReserveSlot + kMaxAddedReserve;
static_assert(kPlatoonSlotCapacity == kPlatoonFileSlots);
// Places in the strike team: the original's 21, then the fourth specialist, then the added troopers.
inline constexpr int kMaxStrikePlaces = kStrikeTeamSlots + 1 + kMaxAddedTroopers;

namespace detail {

template <size_t N>
constexpr std::array<int, N> slot_run(int first) {
    std::array<int, N> out{};
    for (size_t i = 0; i < N; ++i) out[i] = first + static_cast<int>(i);
    return out;
}

}  // namespace detail

namespace detail {

// `count` slots from `first`, then the added ones from `added`.
template <size_t N>
constexpr std::array<int, N> role_run(int first, int count, int added) {
    std::array<int, N> out{};
    for (int i = 0; i < static_cast<int>(N); ++i)
        out[static_cast<size_t>(i)] = i < count ? first + i : added + i - count;
    return out;
}

inline constexpr auto kReserveRun =
    role_run<kReserveSlotCount + kMaxAddedReserve>(0, kReserveSlotCount, kFirstAddedReserveSlot);
inline constexpr auto kTrooperRun =
    role_run<kTrooperSlotCount + kMaxAddedTroopers>(kReserveSlotCount, kTrooperSlotCount, kFirstAddedTrooperSlot);
inline constexpr auto kSpecialistRun =
    role_run<kMaxSpecialists>(kReserveSlotCount + kTrooperSlotCount, kSpecialistSlotCount, kFourthSpecialistSlot);

}  // namespace detail

// The places of the original, as its screens show them.
inline constexpr auto kReserveSlots = detail::slot_run<kReserveSlotCount>(0);
// Strike team by place 0..20, troopers first. 0x24: +0x1f4 = +0x164 + 36 * 4.
inline constexpr auto kStrikeSlots = detail::slot_run<kStrikeTeamSlots>(kReserveSlotCount);
inline constexpr std::span<const int> kTrooperSlots = std::span(kStrikeSlots).first<kTrooperSlotCount>();
inline constexpr std::span<const int> kSpecialistSlots = std::span(kStrikeSlots).last<kSpecialistSlotCount>();

// The first trooper slot: the campaign templates put the lieutenant there.
inline constexpr int kLieutenantSlot = kStrikeSlots[0];

constexpr int strike_slot(int place) {
    if (place < kStrikeTeamSlots) return kStrikeSlots[static_cast<size_t>(place)];
    if (place == kStrikeTeamSlots) return kFourthSpecialistSlot;
    return kFirstAddedTrooperSlot + place - kStrikeTeamSlots - 1;
}

// Place of a platoon slot in the strike team, -1 outside of it.
constexpr int strike_place(int slot) {
    if (slot >= kReserveSlotCount && slot < kPlatoonUnitSlots) return slot - kReserveSlotCount;
    if (slot >= kFourthSpecialistSlot && slot < kFirstAddedReserveSlot)
        return kStrikeTeamSlots + slot - kFourthSpecialistSlot;
    return -1;
}

// Strike team place of the n-th trooper (the fourth specialist sits between the original 18 and the added ones), and
// back: -1 for a specialist's place. A squad is six troopers in a row.
constexpr int trooper_place(int index) {
    return index < kTrooperSlotCount ? index : index + kStrikeTeamSlots + 1 - kTrooperSlotCount;
}
constexpr int trooper_index(int place) {
    if (place >= 0 && place < kTrooperSlotCount) return place;
    return place > kStrikeTeamSlots ? place - kStrikeTeamSlots - 1 + kTrooperSlotCount : -1;
}

// Place of a unit's platoon_slot, which holds a platoon slot (mission/units.cpp) or already a place (unit.h).
constexpr int unit_strike_place(int platoon_slot) {
    if (platoon_slot < 0) return -1;
    const int place = strike_place(platoon_slot);
    return place >= 0 ? place : platoon_slot;
}

// The squads of the keys 1 to 9 a strike team place is in when the mission starts, bit n = squad n
// (progs_assign_units_48f270): six troopers and one specialist in 1 to 3, each specialist alone in 4 to 6.
constexpr uint32_t starting_squads(int place) {
    constexpr int kSquadSize = 6;
    constexpr int kSquads = kTrooperSlotCount / kSquadSize;
    if (place < 0 || place >= kStrikeTeamSlots) return 0;
    if (place < kTrooperSlotCount) return 1u << (place / kSquadSize + 1);
    const int specialist = place - kTrooperSlotCount;
    return 1u << (specialist + 1) | 1u << (kSquads + specialist + 1);
}

constexpr bool is_reserve_slot(int slot) {
    return (slot >= 0 && slot < kReserveSlotCount) || (slot >= kFirstAddedReserveSlot && slot < kPlatoonSlotCapacity);
}

constexpr bool is_specialist_slot(int slot) {
    return (slot >= kReserveSlotCount + kTrooperSlotCount && slot < kPlatoonUnitSlots) || slot == kFourthSpecialistSlot;
}

constexpr bool is_strike_slot(int slot) {
    return strike_place(slot) >= 0;
}

// The slots the platoon has with the loaded mods; default: the original. The limits come checked (mods/mod_limits.cpp).
struct PlatoonLayout {
    int reserve = kReserveSlotCount;         // ..kMaxPlatoon - kStrikeTeamSlots
    int troopers = kTrooperSlotCount;        // ..kMaxStrikeTeam - specialists
    int specialists = kSpecialistSlotCount;  // ..kMaxSpecialists
    int squads = 3;

    constexpr std::span<const int> reserve_slots() const {
        return std::span(detail::kReserveRun).first(static_cast<size_t>(reserve));
    }
    constexpr std::span<const int> trooper_slots() const {
        return std::span(detail::kTrooperRun).first(static_cast<size_t>(troopers));
    }
    constexpr std::span<const int> specialist_slots() const {
        return std::span(detail::kSpecialistRun).first(static_cast<size_t>(specialists));
    }
    constexpr bool has(int slot) const {
        const auto in = [slot](std::span<const int> slots) {
            return std::find(slots.begin(), slots.end(), slot) != slots.end();
        };
        return in(reserve_slots()) || in(trooper_slots()) || in(specialist_slots());
    }
    // Troopers and specialists by place, so the original's 36..56 come first.
    std::vector<int> strike_slots() const {
        std::vector<int> out;
        for (int place = 0; place < kMaxStrikePlaces; ++place)
            if (has(strike_slot(place))) out.push_back(strike_slot(place));
        return out;
    }

    bool operator==(const PlatoonLayout&) const = default;
};

static_assert(strike_place(strike_slot(kMaxStrikePlaces - 1)) == kMaxStrikePlaces - 1);
static_assert(strike_place(kReserveSlotCount - 1) == -1 && unit_strike_place(kReserveSlotCount - 1) == 35);
static_assert(strike_place(kFirstAddedTrooperSlot) == trooper_place(kTrooperSlotCount));
static_assert(trooper_index(trooper_place(20)) == 20 && trooper_index(kStrikeTeamSlots) == -1);
static_assert(unit_strike_place(kLieutenantSlot) == 0 && unit_strike_place(-1) == -1);
static_assert(starting_squads(5) == 1u << 1 && starting_squads(6) == 1u << 2 &&
              starting_squads(20) == (1u << 3 | 1u << 6));
static_assert(PlatoonLayout{}.has(56) && !PlatoonLayout{}.has(kFourthSpecialistSlot));
static_assert(is_reserve_slot(kPlatoonSlotCapacity - 1) && !is_strike_slot(kPlatoonSlotCapacity - 1));

}  // namespace restta::game_data
