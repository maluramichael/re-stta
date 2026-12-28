// tables/bugs.ini of the mods: the values of game/bug_rules.h per bug type, key by key (docs/modding.md, "Bug
// values").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kBugTablePath = "tables/bugs.ini";

// Takes the keys of one mod into set.bugs. claim(what) is true if no mod above has set it. A key that is unknown or out
// of its bounds goes to set.skipped with its line, the rest of the file still counts.
void merge_bugs(ModSet& set, const std::string& mod, std::string_view content,
                const std::function<bool(const std::string& what)>& claim);

}  // namespace restta::mods
