// What mods change about the equipment of a soldier (tables/equipment.ini, docs/modding.md, "Equipment"): more places,
// new passive devices and limits per strike team. Not in the original; without mods everything here is empty.
//
// Places of a soldier: 0 and 1 weapons, 2 and 3 devices (the original's, +0x88..+0x94), 4 and 5 more devices, 6 and 7
// more weapons.
#pragma once

#include "game/units/unit_types.h"
#include "game_data/platoon_layout.h"

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game::units {

inline constexpr int kBasePlaces = 4;  // saved in the Unit line, as the original writes it
inline constexpr int kPlaceCount = 8;
inline constexpr int kFirstExtraDevicePlace = 4;
inline constexpr int kFirstExtraWeaponPlace = 6;
inline constexpr int kMaxWeaponPlaces = 4;
inline constexpr int kMaxDevicePlaces = 4;

// The places in the order of the weapon slots and tech slots of a unit (unit.h).
inline constexpr std::array<int, kMaxWeaponPlaces> kWeaponPlaceOrder{0, 1, kFirstExtraWeaponPlace,
                                                                     kFirstExtraWeaponPlace + 1};
inline constexpr std::array<int, kMaxDevicePlaces> kDevicePlaceOrder{2, 3, kFirstExtraDevicePlace,
                                                                     kFirstExtraDevicePlace + 1};

constexpr bool is_weapon_place(int place) {
    return place == 0 || place == 1 || (place >= kFirstExtraWeaponPlace && place < kPlaceCount);
}
constexpr bool is_device_place(int place) {
    return place >= 2 && place < kFirstExtraWeaponPlace;
}

// New devices get a number above every unit type. The number is per run of the program; the save keeps the key
// "<mod folder>:<id>" (mod_data section), so it survives a mod that is switched off.
inline constexpr TypeId kFirstModItem = 1000;
constexpr bool is_mod_item(TypeId t) {
    return t >= kFirstModItem;
}
// The number of a key, a new one the first time. kNoType when the table is full.
TypeId mod_item_id(std::string_view key);
// The number of a key already known, else kNoType.
TypeId find_mod_item(std::string_view key);
// Empty for every other number.
std::string_view mod_item_key(TypeId id);

// The trooper places of the strike team are three squads of six (0x4ec690), the squad leader is the first of each
// (HUD slots 36, 42, 48). The specialists behind them are in no squad.
inline constexpr int kSquadSize = 6;
static_assert(game_data::kTrooperSlotCount % kSquadSize == 0);
// squads: how many the loaded mods have (PlatoonLayout::squads), the original has three.
constexpr int squad_of_place(int place, int squads = 3) {  // strike team place; -1: no squad
    const int trooper = game_data::trooper_index(place);
    return trooper >= 0 && trooper < squads * kSquadSize ? trooper / kSquadSize : -1;
}
constexpr bool is_squad_leader_place(int place, int squads = 3) {
    return squad_of_place(place, squads) >= 0 && game_data::trooper_index(place) % kSquadSize == 0;
}
constexpr bool is_squad_leader(int platoon_slot, int squads = 3) {
    return is_squad_leader_place(game_data::strike_place(platoon_slot), squads);
}
constexpr int squad_of(int platoon_slot, int squads = 3) {
    return squad_of_place(game_data::strike_place(platoon_slot), squads);
}

struct ModDevice {
    TypeId id = kNoType;
    std::string name;  // shown to the player, UTF-8 or "@line<n>"
    std::string icon;  // game path of a PPM, "textures/dev_comm.ppm"
    int rank_min = 0;
    int rank_max = 8;
    bool leader_only = false;   // only a squad leader may carry it, elsewhere it has no effect
    float squad_radius = 0.0f;  // metres: acc and range also reach the squad mates within, 0 = the carrier only
    // Percent added to the stats of the carrier in SoldierStat order: str acc range hp spd psi arm.
    std::array<float, 7> percent{};
    int limit = -1;  // pieces in the strike team, -1: any number

    bool fits(int rank, int platoon_slot, int squads = 3) const {
        return rank >= rank_min && rank <= rank_max && (!leader_only || is_squad_leader(platoon_slot, squads));
    }
};

struct EquipmentRules {
    int weapon_places = 2;
    int device_places = 2;
    int squads = 3;                  // of the platoon (tables/limits.ini)
    std::vector<ModDevice> devices;  // the strongest mod first
    std::map<TypeId, int> limits;    // pieces of a unit type in the strike team

    const ModDevice* device(TypeId t) const;
    // Has the soldier this place at all?
    bool open(int place) const;
    // Pieces of t the strike team may take, -1: any number.
    int limit_of(TypeId t) const;
};

}  // namespace restta::game::units
