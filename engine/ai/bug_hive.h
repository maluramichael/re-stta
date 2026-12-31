// State of a brain bug's escort, swarm and mind control (ai/bug_hive.cpp, docs/engine/bug-flight.md).
#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "core/math.h"
#include "game/units/unit.h"

namespace restta::ai {

// What a brain bug runs besides its own body (ai/bug_hive.cpp).
struct Hive {
    std::vector<game::units::UnitId> escorts;  // chariots
    std::vector<game::units::UnitId> swarm;    // bugs drafted for an attack
    // Soldiers the brain has heard of and the seconds it still remembers them (+0x234).
    std::vector<std::pair<game::units::UnitId, double>> known;
    bool spawned = false;      // the first ten chariots are there
    bool alerted = false;      // +0x204 bit 0x40, stays
    bool attacking = false;    // the swarm is on its way
    double think_left = 0.0;   // s
    double visit_left = 10.0;  // s until a chariot visits a hole (timer 6)
    double psy_left = 0.0;     // s of the "psyattack" still to play
    game::units::UnitId psy_target = game::units::kNoUnit;
};

// Where a brain's new chariots come from, taken before a spawn may move the units in memory.
struct EscortOrigin {
    game::units::UnitId brain = game::units::kNoUnit;
    vec3 at;                   // the brain's place: the first ten come out here, and it is home to all of them
    std::optional<vec3> hole;  // the open hole nearest to the brain: every later one comes out there
};

// A soldier in the hands of a brain: going under, held, coming out.
struct Possession {
    game::units::UnitId brain = game::units::kNoUnit;
    int stage = 0;
    double stage_left = 0.0;  // s of the clip of stage 0 and 2
};

}  // namespace restta::ai
