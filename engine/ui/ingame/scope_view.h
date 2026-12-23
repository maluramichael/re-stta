// Picture of the open sniper scope (game/sniper.h): panel_draw_46a9c0 (Nvidia build), message 0x10 of class 0xec.
//
// In shares of the display (W wide, H high): "sprites/effects/sight.ppm" in the middle (120 x 100 at 640 x 480), black
// "sprites/effects/sniper_frame.ppm" mirrored into the four quarters, two pulsing bars at 0.1 H and 0.9 H with nine
// ticks each, five lines of numbers from (0.15 W, 0.15 H), one cartridge per round at the bottom right
// ("sprites/effects/muzzlf03.ppm"), the box that closes in on a target.
//
// DEVIATION: a quad has one colour here, so the gradient of a bar is two halves.
#pragma once

#include "game/sniper.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <string>
#include <vector>

namespace restta::ui::ingame {

struct ScopeTextures {
    TextureId sight = kNoTexture;
    TextureId frame = kNoTexture;
    TextureId rounds = kNoTexture;
};
ScopeTextures load_scope_textures(const TextureLookup& lookup);

struct ScopePicture {
    const game::SniperSystem::Scope& scope;
    game::SniperRifle::Clip clip;
    double seconds = 0.0;  // running time of the mission, drives the pulse
    float width = 0.0f;
    float height = 0.0f;
};

// The numbers at the top left: aim z, aim x, target, zoom, aim y.
std::vector<std::string> scope_numbers(const game::SniperSystem::Scope& scope);

void draw_scope(Canvas& canvas, const TextRenderer& text, const ScopeTextures& textures, const ScopePicture& picture);

}  // namespace restta::ui::ingame
