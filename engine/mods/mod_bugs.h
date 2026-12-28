// tables/bugs.ini of the mods: the values of game/bug_rules.h per bug type, key by key (docs/modding.md, "Bug
// values").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kBugTablePath = "tables/bugs.ini";

// Takes the keys of one mod into set.bugs, like mods/mod_table.h.
void merge_bugs(ModSet& set, const std::string& mod, std::string_view content,
                const std::function<bool(const std::string& what)>& claim);

}  // namespace restta::mods
