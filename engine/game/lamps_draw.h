// What the search lights add to the picture: the light on models and the flare at the helmet (game/lamps.h,
// docs/engine/lampen.md). The patch on the ground is in the terrain shader (render/gl_terrain.cpp).
#pragma once

#include "render/lighting.h"
#include "render/scene_sink.h"
#include "world/frustum.h"

#include <vector>

namespace restta::game {

struct LampLook {
    std::vector<render::Lamp> lamps;                                         // of this frame
    render::TextureId beam = render::kNoTexture, glow = render::kNoTexture;  // light.ppm, fx_01.ppm
};

// Appends one directional light per lamp that reaches the bounding sphere of a model.
void add_lamp_lights(std::vector<render::Light>& out, const LampLook& look, const mat4& world_to_view,
                     const world::Sphere& model);

// The white glare at every lamp (draw_anchor_quads_4087c0, additive).
void draw_flares(render::SceneSink& sink, const mat4& world_to_view, const LampLook& look);

}  // namespace restta::game
