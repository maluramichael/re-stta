// Values of the bug AI a mod can set per bug type (tables/bugs.ini, mods/mod_bugs.h). The original has them in its
// code. An empty value keeps what ai::BugAi does without a mod.
#pragma once

#include "game/units/unit.h"

#include <map>
#include <optional>

namespace restta::game {

struct BugRules {
    std::optional<float> detection;  // m: how far the type notices an enemy
    std::optional<float> pursuit;    // m: how far it follows a target or an attacker
    std::optional<int> attackers;    // it prefers a target that fewer bugs than this are after
};

using BugRuleMap = std::map<units::TypeId, BugRules>;

}  // namespace restta::game
