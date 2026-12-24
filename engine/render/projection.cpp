// Projektion, Tiefe, Nebel (Belege in projection.h). float je Schritt in der Reihenfolge des Originals.
#include "render/projection.h"

#include "render/clip.h"

#include <cmath>

namespace restta::render {

ScreenVertex project(const ProjectionTerms& t, vec3 view_pos) {
    const float w = -1.0f / view_pos.z;
    ScreenVertex s;
    s.x = (t.scale_x * view_pos.x) * w + t.center_x;
    s.y = (t.scale_y * view_pos.y) * w + t.center_y;
    s.depth = t.depth_offset - t.depth_scale * w;
    s.rhw = w;
    return s;
}

float depth_at_distance(const ProjectionTerms& t, float distance) {
    return t.depth_offset - (1.0f / distance) * t.depth_scale;
}

uint8_t fog_factor(float depth) {
    if (!(depth > kFogThreshold)) return kNoFog;
    const float f = (1.0f - depth) * kFogScale;
    if (!(f > 0.0f)) return 0;  // ABWEICHUNG, siehe Header
    if (f >= 255.0f) return kNoFog;
    return static_cast<uint8_t>(f);  // abgeschnitten wie __ftol
}

uint8_t node_fog(const ProjectionTerms& t, float distance) {
    if (!(distance > t.near_z)) return kNoFog;
    if (distance > t.far_z) return 0;
    return fog_factor(depth_at_distance(t, distance));
}

float additive_fade(float depth) {
    if (!(depth > kFogThreshold)) return 1.0f;
    const float k = (1.0f - depth) * kAdditiveFadeScale;
    return k > 0.0f ? k : 0.0f;  // ABWEICHUNG, siehe Header
}

Argb additive_colour(Argb colour, float depth) {
    if (!(depth > kFogThreshold)) return colour;
    const float k = additive_fade(depth);
    float c[4];
    channels_from_argb(colour, c);
    for (float& x : c) x *= k;
    return argb_from_channels(c);
}

float depth_bias(BlendMode mode) {
    switch (mode) {
        case BlendMode::Additive2:
            return kDepthBiasAdditive2;
        case BlendMode::Alpha7:
            return kDepthBiasAlpha7;
        default:
            return 0.0f;
    }
}

float biased_depth(float depth, BlendMode mode) {
    const float bias = depth_bias(mode);
    return depth > bias ? depth - bias : 0.0f;
}

ScreenVertex screen_vertex(const ProjectionTerms& t, vec3 p) {
    const float w = 1.0f / p.z;
    ScreenVertex s;
    s.x = std::trunc(p.x) - 0.5f;
    s.y = std::trunc(p.y) - 0.5f;
    s.depth = t.depth_offset - t.depth_scale * w;
    s.rhw = w;
    return s;
}

ScreenVertex polygon_vertex(const ProjectionTerms& t, const PolyVertex& v, bool fog) {
    ScreenVertex s = project(t, v.pos);
    s.colour = v.colour;
    s.fog = fog ? fog_factor(s.depth) : kNoFog;
    s.u = v.u;
    s.v = v.v;
    return s;
}

ScreenVertex additive_vertex(const ProjectionTerms& t, const PolyVertex& v) {
    ScreenVertex s = project(t, v.pos);
    s.colour = additive_colour(v.colour, s.depth);
    s.fog = kNoFog;
    s.u = v.u;
    s.v = v.v;
    return s;
}

ScreenVertex layer_vertex(const ProjectionTerms& t, const PolyVertex& v, BlendMode mode) {
    ScreenVertex s = project(t, v.pos);
    s.depth = biased_depth(s.depth, mode);
    s.colour = v.colour;
    s.fog = kNoFog;
    s.u = v.u;
    s.v = v.v;
    return s;
}

ScreenVertex hud_vertex(const ProjectionTerms& t, const PolyVertex& v) {
    ScreenVertex s = screen_vertex(t, v.pos);
    s.colour = v.colour;
    s.fog = kNoFog;
    s.u = v.u;
    s.v = v.v;
    return s;
}

ScreenVertex line_vertex(const ProjectionTerms& t, vec3 view_pos, Argb colour) {
    ScreenVertex s = project(t, view_pos);
    s.colour = colour;
    s.fog = kNoFog;
    return s;
}

}  // namespace restta::render
