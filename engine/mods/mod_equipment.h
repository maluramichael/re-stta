// tables/equipment.ini of the mods: more weapon and device places, new passive devices and limits per strike team
// (game/units/equipment_rules.h, docs/modding.md, "Equipment").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kEquipmentTablePath = "tables/equipment.ini";

// Takes one mod into set.equipment. [slots] and [limits] merge key by key: claim(what) is true if no mod above has set
// it. A [device.<id>] belongs to its mod ("<folder>:<id>"). What is unknown or out of bounds goes to set.skipped with
// its line, the rest of the file still counts.
void merge_equipment(ModSet& set, const ModInfo& mod, std::string_view content,
                     const std::function<bool(const std::string& what)>& claim);

}  // namespace restta::mods
