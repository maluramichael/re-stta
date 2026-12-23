// Tech items and the nova bomb of the running mission (RST-5860): what MissionSystems keeps for them. The wiring
// (MissionSystems::make_tech) is in mission_systems_tech.cpp.
#pragma once

#include "app/mission_scene.h"
#include "game/nova_bomb.h"
#include "game/tech.h"
#include "game/tech_draw.h"

#include <memory>
#include <vector>

namespace restta::app {

struct MissionTech {
    std::unique_ptr<game::NovaBombSystem> nova;
    std::unique_ptr<game::TechSystem> items;
    std::unique_ptr<game::TechDrawer> drawer;  // models from the model library of the mission
    double frame_seconds = 1.0 / 30.0;         // of the tick in phase C, for the damage over time of the nerve gas

    // Phase C, before the weapons.
    void tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& t);
    // Where the nerve gas has landed, for the particle effects.
    std::vector<vec3> clouds() const;
    void draw(render::SceneSink& sink, const world::CameraView& view) const;
};

}  // namespace restta::app
