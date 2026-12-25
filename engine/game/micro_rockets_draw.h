// Picture of the micro rockets: one fading trail per rocket.
#pragma once

#include "game/micro_rockets.h"

namespace restta::render {
class SceneSink;
}
namespace restta::world {
struct CameraView;
}

namespace restta::game {

void draw_micro_rockets(const std::vector<MicroRocketSystem::Salvo>& salvos, render::SceneSink& sink,
                        const world::CameraView& view, const DrawTime& time);

}  // namespace restta::game
