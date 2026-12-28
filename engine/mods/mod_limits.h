// tables/limits.ini of the mods: platoon size, strike team, specialists, squads, level limits and the bug nests of a
// mission, key by key (docs/modding.md, "Platoon size" and "Swarms").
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
// The nest rules of a level: [mission.*], each key replaced by the level's own.
game::SwarmRules swarm_for(const ModSet& set, std::string_view level);

}  // namespace restta::mods
