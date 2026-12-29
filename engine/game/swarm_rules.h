// Limits of the bug holes of one mission, from tables/limits.ini of the mods (mods/mod_limits.h). Unset keys keep what
// the level and the nest files give.
#pragma once

#include <cstdint>
#include <optional>

namespace restta::game {

struct SwarmRules {
    std::optional<int32_t> bugs_total;      // living insects of all nests together
    std::optional<int32_t> nest_passive;    // insects a quiet nest keeps alive
    std::optional<int32_t> nest_alert;      // and an alarmed one
    std::optional<int32_t> nest_total;      // insects a nest produces in all, -1 without end
    std::optional<double> passive_seconds;  // time between two insects of a quiet nest, 0 none
    std::optional<double> alert_seconds;
    std::optional<double> wake_radius;  // metres around a closed nest in which enemies wake it

    bool operator==(const SwarmRules&) const = default;
};

}  // namespace restta::game
