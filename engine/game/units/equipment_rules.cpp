#include "game/units/equipment_rules.h"

#include <algorithm>
#include <limits>

namespace restta::game::units {
namespace {

// Keys of the run, index = number - kFirstModItem. Only the game thread reads saves and tables.
std::vector<std::string>& mod_item_keys() {
    static std::vector<std::string> keys;
    return keys;
}

constexpr size_t kMaxModItems = std::numeric_limits<TypeId>::max() - kFirstModItem;

}  // namespace

TypeId find_mod_item(std::string_view key) {
    const std::vector<std::string>& keys = mod_item_keys();
    const auto it = std::find(keys.begin(), keys.end(), key);
    return it == keys.end() ? kNoType : static_cast<TypeId>(kFirstModItem + (it - keys.begin()));
}

TypeId mod_item_id(std::string_view key) {
    std::vector<std::string>& keys = mod_item_keys();
    if (const TypeId known = find_mod_item(key); known != kNoType) return known;
    if (keys.size() >= kMaxModItems) return kNoType;
    keys.emplace_back(key);
    return static_cast<TypeId>(kFirstModItem + keys.size() - 1);
}

std::string_view mod_item_key(TypeId id) {
    const std::vector<std::string>& keys = mod_item_keys();
    const int at = id - kFirstModItem;
    if (at < 0 || static_cast<size_t>(at) >= keys.size()) return {};
    return keys[static_cast<size_t>(at)];
}

const ModDevice* EquipmentRules::device(TypeId t) const {
    for (const ModDevice& d : devices)
        if (d.id == t) return &d;
    return nullptr;
}

bool EquipmentRules::open(int place) const {
    if (place < 0 || place >= kPlaceCount) return false;
    if (place < kBasePlaces) return true;
    if (place < kFirstExtraWeaponPlace) return place - kFirstExtraDevicePlace < device_places - 2;
    return place - kFirstExtraWeaponPlace < weapon_places - 2;
}

int EquipmentRules::limit_of(TypeId t) const {
    if (const ModDevice* d = device(t)) return d->limit;
    const auto it = limits.find(t);
    return it == limits.end() ? -1 : it->second;
}

}  // namespace restta::game::units
