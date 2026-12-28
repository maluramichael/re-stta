// tables/combat.ini of the mods: the values of game/combat_rules.h and single damage factors, key by key
// (docs/modding.md, "Combat values").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kCombatTablePath = "tables/combat.ini";

// Takes the keys of one mod into set.combat. claim(what) is true if no mod above has set it. A key that is unknown or
// out of its bounds goes to set.skipped with its line, the rest of the file still counts.
void merge_combat(ModSet& set, const std::string& mod, std::string_view content,
                  const std::function<bool(const std::string& what)>& claim);

}  // namespace restta::mods
