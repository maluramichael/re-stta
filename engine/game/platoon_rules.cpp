#include "game/platoon_rules.h"

#include "core/text.h"

#include <algorithm>

namespace restta::game {

SquadSize PlatoonRules::raised(std::string_view level, SquadSize own) const {
    const auto it = levels.find(text::upper(level));
    if (it == levels.end()) return own;
    return {std::max(own.troopers, it->second.troopers), std::max(own.specialists, it->second.specialists)};
}

}  // namespace restta::game
