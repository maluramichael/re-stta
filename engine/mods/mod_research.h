// tables/research.ini of the mods: the entries of the research tree (game/research.h), key by key
// (docs/modding.md, "Research").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kResearchTablePath = "tables/research.ini";

// Takes the keys of one mod into set.research. claim(what) is true if no mod above has set it. A key that is unknown or
// out of its bounds goes to set.skipped with its line, the rest of the file still counts. A new entry without a cost
// is left out. set.equipment has to hold the devices of every mod: unlocks = device:<id> names one of them.
void merge_research(ModSet& set, const ModInfo& mod, std::string_view content,
                    const std::function<bool(const std::string& what)>& claim);

}  // namespace restta::mods
