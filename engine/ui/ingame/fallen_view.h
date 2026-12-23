// Marks over the fallen of the platoon: object_overlay_draw_495ea0 (Nvidia build), class 0xd6.
//
// Frame "unit_icons" of hud/uniticon.b2d, box = state code of status_code_by_key_496be0: 14 the boat is ordered, 15
// (skull) the limit runs, 16 (dog tags) lost. The point is the place of the body 4 m up (0x55c3b0); the picture starts
// 11 left and 25 above it (0x55c728, 0x55c43c), the number stands in the middle 35 above it (0x55c4d8): whole seconds
// divided by 3, so 10 down to 0, blue, font 1 at size 2, under the picture.
#pragma once

#include "assets/b2d.h"
#include "game/medevac.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <array>
#include <vector>

namespace restta::ui::ingame {

inline constexpr std::string_view kUnitIconB2d = "hud/uniticon.b2d";
inline constexpr float kFallenMarkHeight = 4.0f;  // m above the body

struct FallenIcon {
    TextureId texture = kNoTexture;
    RectF uv;
    float width = 0.0f, height = 0.0f;
};
using FallenIcons = std::array<FallenIcon, 3>;  // by game::Fate
FallenIcons load_fallen_icons(const assets::B2dDocument& doc, const TextureLookup& textures);

struct FallenMark {
    vec2 at;  // HUD points (ui_scale.h)
    game::Fate fate = game::Fate::Waiting;
    double left = 0.0;
};
void draw_fallen(Canvas& canvas, const TextRenderer& text, const FallenIcons& icons,
                 const std::vector<FallenMark>& marks);

}  // namespace restta::ui::ingame
