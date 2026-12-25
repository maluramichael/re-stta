// Draws the shield domes (game/shield.h) as dome_message_46e050 does: the sphere of Export/Pows/commandsheild.pow or
// psykersheild.pow, both sides, 600 times its file size (6 m radius), at the bearer's feet.
//
// Read in the original: the 40 triangles of the top stand at once, the other 80 follow two at a time (and go in the
// reverse order when the shield falls). The suit's texture scrolls (u 1 per second, v -0.1), the psychic's dome pulses
// between opacity 1 and 48/255 at 120 steps per second.
// DEVIATIONS: the original adds two triangles per frame, here per tick; the sparks of laserhits02.ppm at each new
// triangle are not drawn.
#pragma once

#include "game/shield.h"
#include "gfx/model_library.h"
#include "render/mesh_draw.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace restta::render {
class SceneSink;
}
namespace restta::world {
struct CameraView;
}

namespace restta::game {

inline constexpr float kDomeScale = 600.0f;  // 0x44160000

// Triangles of the dome (of total) not drawn after age ticks of rising, or of falling.
size_t dome_hidden_rising(size_t total, uint64_t age);
size_t dome_hidden_falling(size_t total, uint64_t age);
// Opacity of the psychic's dome at age ticks: down from 255 to 48, then from 96 up to 255 and so on.
float dome_pulse(uint64_t age);

class ShieldDrawer {
public:
    ShieldDrawer(gfx::ModelLibrary& models, std::function<bool(render::TextureId)> texture_alpha);
    void draw(const ShieldSystem& system, render::SceneSink& sink, const world::CameraView& view, uint64_t tick) const;

private:
    struct Model {
        const gfx::LoadedModel* model = nullptr;
        std::vector<mat4> pose;
    };
    Model power_, force_;
    std::function<bool(render::TextureId)> texture_alpha_;
};

}  // namespace restta::game
