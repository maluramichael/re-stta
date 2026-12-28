// tables/limits.ini of the mods: platoon size, strike team, specialists, squads and level limits, key by key
// (docs/modding.md, "Platoon size").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kLimitsTablePath = "tables/limits.ini";

// Takes the keys of one mod into set.limit_values. claim(what) is true if no mod above has set it.
void merge_limits(ModSet& set, const std::string& mod, std::string_view content,
                  const std::function<bool(const std::string& what)>& claim);
// After the last mod: set.platoon from the merged keys. Values that do not fit together go to set.skipped.
void finish_limits(ModSet& set);

}  // namespace restta::mods
