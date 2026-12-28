// tables/ranks.ini and tables/medals.ini of the mods: ranks, XP thresholds, limits, bonuses and new medals
// (game/units/career.h, docs/modding.md, "Careers").
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

inline constexpr const char* kRanksTablePath = "tables/ranks.ini";
inline constexpr const char* kMedalsTablePath = "tables/medals.ini";

// Takes one table of one mod into set.career; the mod's folder names its medals in the save. claim(what) is true if no
// mod above has set it. A key that is unknown or out of its bounds goes to set.skipped with its line, the rest of the
// file still counts.
void merge_ranks(ModSet& set, const ModInfo& mod, std::string_view content,
                 const std::function<bool(const std::string& what)>& claim);
void merge_medals(ModSet& set, const ModInfo& mod, std::string_view content,
                  const std::function<bool(const std::string& what)>& claim);
// After all mods: ranks above 8 without gaps and XP that only grows; what breaks that goes to set.skipped.
void finish_career(ModSet& set);

}  // namespace restta::mods
