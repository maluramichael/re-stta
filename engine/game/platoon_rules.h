// Platoon size and level limits of the loaded mods (tables/limits.ini, mods/mod_limits.h). Default: the original.
#pragma once

#include "game_data/platoon_layout.h"

#include <map>
#include <string>
#include <string_view>

namespace restta::game {

// Soldiers a level lets deploy: troopers (level +0x90) and specialists (+0x94).
struct SquadSize {
    int troopers = 0;
    int specialists = 0;
    bool operator==(const SquadSize&) const = default;
};

struct PlatoonRules {
    game_data::PlatoonLayout layout;
    std::map<std::string, SquadSize> levels;  // [mission.<folder>], by level name in upper case

    // The level's own limits, raised where the mods ask for more.
    SquadSize raised(std::string_view level, SquadSize own) const;
};

}  // namespace restta::game
