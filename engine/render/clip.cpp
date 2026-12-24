// Clipping der CPU-Pipeline (Belege in clip.h). Rechnungen in float in der Reihenfolge des Originals; das Original
// rechnet x87 mit einfacher Genauigkeit (fpu_set_render_mode STTA 0x533f80), float je Schritt kommt dem am nächsten.
#include "render/clip.h"

#include <cmath>
#include <utility>

namespace restta::render {

namespace {

// Abstand in der Reihenfolge von clip_line_plane_x87 (Ebenenschleife von 0x10001000): ((n2·p2 + n1·p1) + n0·p0) - d.
float line_plane_distance(const Plane& pl, vec3 p) {
    return ((p.z * pl.normal.z + p.y * pl.normal.y) + p.x * pl.normal.x) - pl.dist;
}

// (c - p) · t + p wie lerp_x87.
float lerp_orig(float p, float c, float t) {
    return (c - p) * t + p;
}

vec3 lerp_orig(vec3 p, vec3 c, float t) {
    return {lerp_orig(p.x, c.x, t), lerp_orig(p.y, c.y, t), lerp_orig(p.z, c.z, t)};
}

uint32_t channel_byte(float c) {
    if (!(c > 0.0f)) return 0;  // auch NaN
    if (c >= 255.0f) return 255;
    return static_cast<uint32_t>(std::nearbyint(c));  // Standard-Rundung: nächste, .5 zur geraden wie 2^23-Trick
}

bool plane_selected(uint32_t mask, std::size_t i) {
    return (mask >> i) & 1u;
}

}  // namespace

Plane plane_through(vec3 normal, vec3 point) {
    return {normal, (normal.x * point.x + normal.y * point.y) + normal.z * point.z};
}

float plane_distance(const Plane& pl, vec3 p) {
    return ((pl.normal.y * p.y + p.x * pl.normal.x) + p.z * pl.normal.z) - pl.dist;
}

void channels_from_argb(Argb c, float rgba[4]) {
    rgba[0] = static_cast<float>(argb_r(c));
    rgba[1] = static_cast<float>(argb_g(c));
    rgba[2] = static_cast<float>(argb_b(c));
    rgba[3] = static_cast<float>(argb_a(c));
}

Argb argb_from_channels(const float rgba[4]) {
    return (channel_byte(rgba[3]) << 24) | (channel_byte(rgba[0]) << 16) | (channel_byte(rgba[1]) << 8) |
           channel_byte(rgba[2]);
}

std::optional<LineSegment> clip_line(const LineSegment& line, std::span<const Plane> planes, uint32_t mask) {
    vec3 a = line.a, b = line.b;
    float ca[4], cb[4];
    channels_from_argb(line.colour_a, ca);
    channels_from_argb(line.colour_b, cb);
    const std::size_t count = planes.size() < kMaxClipPlanes ? planes.size() : kMaxClipPlanes;
    for (std::size_t i = 0; i < count; ++i) {
        if (!plane_selected(mask, i)) continue;
        const float da = line_plane_distance(planes[i], a);
        const float db = line_plane_distance(planes[i], b);
        const bool a_out = !plane_inside(da), b_out = !plane_inside(db);
        if (a_out && b_out) return std::nullopt;
        if (!a_out && !b_out) continue;
        const float t = da / (da - db);
        const vec3 p = lerp_orig(a, b, t);
        float c[4];
        for (int k = 0; k < 4; ++k) c[k] = lerp_orig(ca[k], cb[k], t);
        if (a_out) {
            a = p;
            for (int k = 0; k < 4; ++k) ca[k] = c[k];
        } else {
            b = p;
            for (int k = 0; k < 4; ++k) cb[k] = c[k];
        }
    }
    return LineSegment{a, b, argb_from_channels(ca), argb_from_channels(cb)};
}

std::optional<std::size_t> PolygonClipper::clip_plane(const Plane& plane, std::span<const Work> in, Work* out) {
    const std::size_t n = in.size();
    std::size_t count = 0;
    for (std::size_t j = 0; j < n; ++j) {
        const Work& prev = in[j ? j - 1 : n - 1];
        const Work& c = in[j];
        const float dp = plane_distance(plane, prev.pos);
        const float dc = plane_distance(plane, c.pos);
        const bool prev_in = plane_inside(dp), cur_in = plane_inside(dc);
        if (!prev_in && !cur_in) continue;
        const std::size_t need = prev_in && cur_in ? 1 : (cur_in ? 2 : 1);
        if (count + need > static_cast<std::size_t>(kMaxClipVertices)) return std::nullopt;
        if (prev_in && cur_in) {
            out[count++] = c;
            continue;
        }
        const float t = dp / (dp - dc);
        Work& s = out[count++];
        s.pos = lerp_orig(prev.pos, c.pos, t);
        for (int k = 0; k < 4; ++k) s.rgba[k] = lerp_orig(prev.rgba[k], c.rgba[k], t);
        s.u = lerp_orig(prev.u, c.u, t);
        s.v = lerp_orig(prev.v, c.v, t);
        if (cur_in) out[count++] = c;
    }
    return count;
}

std::span<const PolyVertex> PolygonClipper::clip(std::span<const PolyVertex> in, std::span<const Plane> planes,
                                                 uint32_t mask) {
    overflow_ = false;
    if (in.size() > static_cast<std::size_t>(kMaxClipVertices)) {
        overflow_ = true;
        return {};
    }
    Work* cur = a_.data();
    Work* other = b_.data();
    std::size_t n = in.size();
    for (std::size_t k = 0; k < n; ++k) {
        cur[k].pos = in[k].pos;
        channels_from_argb(in[k].colour, cur[k].rgba);
        cur[k].u = in[k].u;
        cur[k].v = in[k].v;
    }
    const std::size_t count = planes.size() < kMaxClipPlanes ? planes.size() : kMaxClipPlanes;
    for (std::size_t i = 0; i < count; ++i) {
        if (!plane_selected(mask, i)) continue;
        const std::optional<std::size_t> out = clip_plane(planes[i], std::span<const Work>(cur, n), other);
        if (!out) {
            overflow_ = true;
            return {};
        }
        std::swap(cur, other);
        n = *out;
    }
    if (n < 3) return {};
    for (std::size_t k = 0; k < n; ++k) {
        out_[k].pos = cur[k].pos;
        out_[k].colour = argb_from_channels(cur[k].rgba);
        out_[k].u = cur[k].u;
        out_[k].v = cur[k].v;
    }
    return {out_.data(), n};
}

}  // namespace restta::render
