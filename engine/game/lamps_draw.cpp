#include "game/lamps_draw.h"

#include <array>
#include <cstdint>
#include <optional>
#include <utility>

namespace restta::game {

namespace {

// Quad in the world with uv from 0 to uv_far: corners 0 and 3 at v = 0, corners 2 and 3 at u = uv_far.
void flare_quad(render::SceneSink& sink, const mat4& world_to_view, const std::array<vec3, 4>& corners,
                std::pair<render::Argb, float> colour_and_uv, render::TextureId texture) {
    const auto [colour, uv_far] = colour_and_uv;
    std::array<render::PolyVertex, 4> v{};
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = {transform_point(world_to_view, corners[i]), colour, i >= 2 ? uv_far : 0.0f,
                i == 1 || i == 2 ? uv_far : 0.0f};
    sink.submit_polygon(render::PolyKind::Additive, v, texture);
}

// A ribbon of 1 m along the beam that fades when seen along it, and a small upright quad. assumption: at the lamp
// position, the original takes the model node "e" where there is one.
void draw_flare(render::SceneSink& sink, const mat4& world_to_view, const render::Lamp& lamp, const LampLook& look) {
    const float* m = world_to_view.m;
    const vec3 ahead{-m[2], -m[6], -m[10]};  // view direction in the world
    const vec3 f{lamp.direction.x, lamp.direction.y, 0.0f};
    const vec3 across = cross(ahead, f);
    if (length(across) > 0.0f) {
        const vec3 side = normalize(across) * 0.3f;
        const vec3 base = lamp.position + vec3{0.0f, 0.0f, 0.2f};
        const float along = dot(ahead, f);
        const auto grey = static_cast<uint32_t>((1.0f - along * along) * 255.0f);
        flare_quad(sink, world_to_view, {base + side, base - side, base + f - side * 1.5f, base + f + side * 1.5f},
                   {0xff000000u + grey * 0x10101u, 1.0f}, look.beam);
    }
    const vec3 half = vec3{-ahead.y, ahead.x, 0.0f} * 0.16f;
    const vec3 up{0.0f, 0.0f, 0.4f};
    flare_quad(sink, world_to_view,
               {lamp.position + half, lamp.position - half, lamp.position + up - half, lamp.position + up + half},
               {0xffffffffu, 0.5f}, look.glow);
}

}  // namespace

void add_lamp_lights(std::vector<render::Light>& out, const LampLook& look, const mat4& world_to_view, vec3 centre,
                     float radius) {
    for (const render::Lamp& l : look.lamps) {
        if (const std::optional<float> i = render::lamp_intensity(l, centre, radius))
            out.push_back({transform_dir(world_to_view, normalize(centre - l.position)), *i, render::kLampColour});
    }
}

void draw_flares(render::SceneSink& sink, const mat4& world_to_view, const LampLook& look) {
    for (const render::Lamp& l : look.lamps) draw_flare(sink, world_to_view, l, look);
}

}  // namespace restta::game
