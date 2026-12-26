// Where a landing puts the strike team, without moving anyone: the dropship sequence lets the soldiers walk there one
// by one (RST-6183), land_strike_team (mission/units.h) sets them there at once.
#pragma once

#include "mission/units.h"

#include <vector>

namespace restta::mission {

// The arguments of land_strike_team as one value.
struct LandingSite {
    vec3 position;
    vec3 facing;
    const ai::Formation* formation = nullptr;
    GroundFn ground;
    const nav::NavMesh* nav = nullptr;
};

struct TeamPlace {
    game::units::UnitId id = game::units::kNoUnit;
    vec3 position;
    float yaw = 0.0f;
};

// The places in the order of the team, the leader first.
std::vector<TeamPlace> strike_team_places(game::units::UnitList& units, const LandingSite& site);

}  // namespace restta::mission
