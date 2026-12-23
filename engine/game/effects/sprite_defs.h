// Sprite definitions of the original effects: the table spritedefs_message_4fec30 (0x4fec30, class 0x84) builds at
// mission start, 43 entries read with index by table_5bb148_int (0x4febf0). Each is a sprite sheet: first frame at
// (u, v), the next one step further, wrapping at the limits, `frames` in total (sprite_anim_step 0x536900).
#pragma once

#include <array>
#include <string_view>

namespace restta::game::effects {

struct SpriteDef {
    std::string_view texture;
    float u, v;
    float step_u, step_v;
    float size_u, size_v;
    float lim_u, lim_v;
    int frames;
};

// clang-format off: one definition per line, in the order of the original table
inline constexpr std::array<SpriteDef, 43> kSpriteDefs = {{
    {"sprites/effects/BUGblood1.ppm", 0.015625f, 0.015625f, 0.140625f, 0.140625f, 0.140625f, 0.140625f, 1.0f, 1.0f, 10},  // 0x00
    {"sprites/effects/BUGblood1.ppm", 0.015625f, 0.296875f, 0.140625f, 0.140625f, 0.140625f, 0.140625f, 1.0f, 1.0f, 10},  // 0x01
    {"sprites/effects/BUGblood1.ppm", 0.015625f, 0.578125f, 0.140625f, 0.140625f, 0.140625f, 0.140625f, 1.0f, 1.0f, 10},  // 0x02
    {"sprites/effects/bloodGroundSplatB.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 4},  // 0x03
    {"sprites/effects/bloodGroundSplat.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 4},  // 0x04
    {"sprites/effects/bloodGroundSplatO.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 4},  // 0x05
    {"sprites/effects/AlphaSmoke2.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 16},  // 0x06
    {"sprites/effects/fx_01.ppm", 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 16},  // 0x07
    {"sprites/effects/smoke2.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 15},  // 0x08
    {"sprites/effects/smoke.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 1},  // 0x09
    {"sprites/effects/smoky.ppm", 0.0f, 0.0f, 0.25f, 0.1875f, 0.25f, 0.1875f, 1.0f, 1.0f, 16},  // 0x0a
    {"sprites/effects/smoke.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 16},  // 0x0b
    {"sprites/effects/smoke.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 4},  // 0x0c
    {"sprites/effects/Dust.ppm", 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1},  // 0x0d
    {"sprites/effects/Dust.ppm", 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 16},  // 0x0e
    {"sprites/effects/TankerFlame.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 16},  // 0x0f
    {"sprites/effects/spotfire_nofade.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 15},  // 0x10
    {"sprites/effects/plasmathrower.ppm", 0.0f, 0.0f, 0.25f, 0.248062015f, 0.25f, 0.248062015f, 1.0f, 1.0f, 16},  // 0x11
    {"sprites/effects/fx_01.ppm", 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 2},  // 0x12
    {"sprites/effects/fx_01.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 2},  // 0x13
    {"sprites/effects/fx_01.ppm", 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 2},  // 0x14
    {"sprites/effects/TeleGlow.ppm", 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 15},  // 0x15
    {"sprites/effects/laserhits02.ppm", 0.0f, 0.5625f, 0.14453125f, 0.14453125f, 0.14453125f, 0.14453125f, 0.8671875f, 1.0f, 16},  // 0x16
    {"sprites/effects/laserhits02.ppm", 0.0f, 0.0f, 0.1875f, 0.1875f, 0.1875f, 0.1875f, 0.9375f, 1.0f, 15},  // 0x17
    {"sprites/effects/laserhits02.ppm", 0.0f, 0.5625f, 0.14453125f, 0.14453125f, 0.14453125f, 0.14453125f, 0.8671875f, 1.0f, 5},  // 0x18
    {"sprites/effects/Cons_lightningDest.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 4},  // 0x19
    {"sprites/effects/globule_impact.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 7},  // 0x1a
    {"sprites/effects/mistmiss.ppm", 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 4},  // 0x1b
    {"sprites/effects/lemon64.ppm", 0.5f, 0.25f, 0.0f, 0.0f, 0.25f, 0.25f, 0.75f, 0.5f, 1},  // 0x1c
    {"sprites/effects/plasma_trail.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 15},  // 0x1d
    {"sprites/effects/bugplasma.ppm", 0.0f, 0.0f, 0.333333343f, 0.200000003f, 0.333333343f, 0.200000003f, 1.0f, 1.0f, 16},  // 0x1e
    {"sprites/effects/plasmaair.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 16},  // 0x1f
    {"sprites/effects/globule.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 16},  // 0x20
    {"sprites/effects/mushstart.ppm", 0.00390625f, 0.00390625f, 0.25f, 0.25f, 0.2421875f, 0.2421875f, 1.0f, 1.0f, 16},  // 0x21
    {"sprites/effects/AirExplode.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 16},  // 0x22
    {"sprites/effects/airexplode2.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.25f, 0.25f, 1.0f, 1.0f, 15},  // 0x23
    {"sprites/effects/airexplode3.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.2421875f, 0.2421875f, 1.0f, 1.0f, 16},  // 0x24
    {"sprites/effects/airexplode4.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.2421875f, 0.2421875f, 1.0f, 1.0f, 16},  // 0x25
    {"sprites/effects/airexplode5.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.2421875f, 0.2421875f, 1.0f, 1.0f, 16},  // 0x26
    {"sprites/effects/airexplode6.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.2421875f, 0.2421875f, 1.0f, 1.0f, 16},  // 0x27
    {"sprites/effects/airexplode7.ppm", 0.0f, 0.0f, 0.25f, 0.25f, 0.2421875f, 0.2421875f, 1.0f, 1.0f, 16},  // 0x28
    {"sprites/effects/Rain.ppm", 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1},  // 0x29
    {"sprites/effects/LENSGlow.ppm", 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1},  // 0x2a
}};
// clang-format on

}  // namespace restta::game::effects
