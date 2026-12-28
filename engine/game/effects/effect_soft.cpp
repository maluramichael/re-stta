// Picture of a particle (see effects.h): the camera facing quad of quad_draw_539920 0x539920, faded out towards the
// ground. The original leaves the straight line where the ground cuts the flat quad (docs/engine/effects.md).
#include "game/effects/effects.h"

#include <cmath>

namespace restta::game::effects {

namespace {

constexpr float kFadeHeight = 0.35f;  // of the half height of the picture, measured from the ground
constexpr int kCells = 4;             // per side, for a picture that reaches the fade

// A vertex and its height above the ground in shares of the fade height.
struct Point {
    render::PolyVertex v;
    float height = 1.0f;
};

Point between(const Point& a, const Point& b, float t) {
    return {{lerp(a.v.pos, b.v.pos, t), a.v.colour, lerp(a.v.u, b.v.u, t), lerp(a.v.v, b.v.v, t)},
            lerp(a.height, b.height, t)};
}

// Colour of a vertex k of the way from the ground (0) to the fade height (1): an additive picture loses brightness,
// an alpha blended one opacity.
render::Argb faded(render::Argb colour, float k, Blend blend) {
    k = clamp(k, 0.0f, 1.0f);
    k = k * k * (3.0f - 2.0f * k);
    const auto scaled = [&](int shift) {
        return static_cast<uint32_t>(std::lround(static_cast<float>((colour >> shift) & 0xffu) * k)) << shift;
    };
    if (blend == Blend::Additive) return (colour & 0xff000000u) | scaled(16) | scaled(8) | scaled(0);
    return (colour & 0x00ffffffu) | scaled(24);
}

render::PolyKind kind_of(Blend blend) {
    return blend == Blend::Additive ? render::PolyKind::Additive : render::PolyKind::Alpha;
}

// Submits the part of a cell that is above the ground. Cut there, so that the colour is 0 exactly on the line where the
// ground hides the picture, and not only at the next vertex below it.
void submit_above(render::SceneSink& sink, render::TextureId texture, Blend blend, const std::array<Point, 4>& cell) {
    std::array<render::PolyVertex, 6> out;  // two corners and four cuts at most
    size_t n = 0;
    const auto put = [&](const Point& a) {
        out[n] = a.v;
        out[n++].colour = faded(a.v.colour, a.height, blend);
    };
    for (size_t i = 0; i < cell.size(); ++i) {
        const Point &a = cell[i], &b = cell[(i + 1) % cell.size()];
        if (a.height >= 0.0f) put(a);
        if ((a.height < 0.0f) != (b.height < 0.0f)) put(between(a, b, a.height / (a.height - b.height)));
    }
    if (n >= 3) sink.submit_polygon(kind_of(blend), std::span(out).first(n), texture);
}

}  // namespace

void EffectSystem::draw_particle(render::SceneSink& sink, const DrawCamera& camera, const Particle& p,
                                 float alpha) const {
    const vec3 c = transform_point(camera.view, p.previous + (p.position - p.previous) * alpha);
    const float cs = std::cos(p.angle), sn = std::sin(p.angle);
    const UvRect uv = frame_uv(p.def, static_cast<int>(p.frame));
    const float fade = kFadeHeight * p.half_h;
    // s to the right and t downwards, both 0 to 1 over the picture.
    const auto vertex = [&](float s, float t) {
        const float x = (2.0f * s - 1.0f) * p.half, y = (1.0f - 2.0f * t) * p.half_h;
        return render::PolyVertex{
            {c.x + x * cs - y * sn, c.y + x * sn + y * cs, c.z}, p.colour, uv.u + uv.du * s, uv.v + uv.dv * t};
    };
    // Height above the ground in shares of the fade height; full where the ground is unknown.
    const auto point = [&](float s, float t) {
        Point out{vertex(s, t)};
        const vec3 w = transform_point(camera.world, out.v.pos);
        if (const auto z = ground_ ? ground_(w.x, w.y) : std::nullopt) out.height = (w.z - *z) / fade;
        return out;
    };

    bool low = false;
    for (const auto [s, t] : {vec2{0, 0}, vec2{1, 0}, vec2{0, 1}, vec2{1, 1}}) low = low || point(s, t).height < 1.0f;
    if (!low) {
        const std::array<render::PolyVertex, 4> v = {vertex(0.0f, 0.0f), vertex(1.0f, 0.0f), vertex(1.0f, 1.0f),
                                                     vertex(0.0f, 1.0f)};
        sink.submit_polygon(kind_of(p.blend), v, textures_[p.def]);
        return;
    }
    std::array<Point, (kCells + 1) * (kCells + 1)> grid;
    for (size_t i = 0; i < grid.size(); ++i) {
        const size_t col = i % (kCells + 1), row = i / (kCells + 1);
        grid[i] = point(static_cast<float>(col) / kCells, static_cast<float>(row) / kCells);
    }
    for (size_t row = 0; row < kCells; ++row) {
        for (size_t col = 0; col < kCells; ++col) {
            const size_t at = row * (kCells + 1) + col, below = at + kCells + 1;
            submit_above(sink, textures_[p.def], p.blend, {grid[at], grid[at + 1], grid[below + 1], grid[below]});
        }
    }
}

}  // namespace restta::game::effects
