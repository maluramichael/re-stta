// Vertexlicht und Rückseitentest (Belege in lighting.h). float je Schritt in der Reihenfolge des Originals.
#include "render/lighting.h"

#include "render/clip.h"

namespace restta::render {

namespace {

// (c.z · n.z + c.y · n.y) + c.x · n.x wie x87_ambient_minus und x87_light_add.
float dot_zyx(vec3 c, vec3 n) {
    return (c.z * n.z + c.y * n.y) + c.x * n.x;
}

}  // namespace

std::optional<float> lamp_intensity(const Lamp& lamp, vec3 centre, float radius) {
    const vec3 to = centre - lamp.position;
    const float d = length(to);
    if (!(d > 0.0f) || radius >= kLampRange) return std::nullopt;
    const float fade = d <= radius ? 1.0f : 1.0f - (d - radius) / (kLampRange - radius);
    const float cone = (to.x * lamp.direction.x + to.y * lamp.direction.y) / d;
    if (fade <= 0.0f || cone <= kLampConeCos) return std::nullopt;
    return (cone - kLampConeCos) / (1.0f - kLampConeCos) * fade;
}

Argb lamp_vertex_colour(Argb colour, std::span<const Lamp> lamps, vec3 p) {
    constexpr float kCos2 = kLampConeCos * kLampConeCos;
    float add = 0.0f;
    for (const Lamp& lamp : lamps) {
        const vec3 to = p - lamp.position;
        const float d2 = dot(to, to);
        const float along = to.x * lamp.direction.x + to.y * lamp.direction.y;
        if (d2 < kLampRange * kLampRange && along > 0.0f && along * along > d2 * kCos2)
            add += (along * along / d2 - kCos2) / (1.0f - kCos2) * (1.0f - d2 / (kLampRange * kLampRange));
    }
    if (add <= 0.0f) return colour;
    const auto channel = [&](int shift, float lamp) {
        const float v = static_cast<float>((colour >> shift) & 0xffu) + add * lamp;
        return static_cast<Argb>(v < 255.0f ? v : 255.0f) << shift;
    };
    return (colour & 0xff000000u) | channel(16, kLampColour.x) | channel(8, kLampColour.y) | channel(0, kLampColour.z);
}

vec3 view_to_model_negated(const mat4& model_view, vec3 v) {
    const float* m = model_view.m;
    vec3 r;
    r.x = -((v.x * m[0] + v.y * m[1]) + v.z * m[2]);
    r.y = -((v.x * m[4] + v.y * m[5]) + v.z * m[6]);
    r.z = -((v.x * m[8] + v.y * m[9]) + v.z * m[10]);
    return r;
}

vec3 eye_in_model(const mat4& model_view) {
    return view_to_model_negated(model_view, vec3{model_view.m[12], model_view.m[13], model_view.m[14]});
}

ModelLight light_to_model(const mat4& model_view, const Light& light) {
    return ModelLight{view_to_model_negated(model_view, light.direction), light.intensity, light.colour};
}

Argb vertex_colour(const NodeLighting& l, vec3 n) {
    float col[4] = {l.ambient.x, l.ambient.y, l.ambient.z, l.ambient.w};
    const float back = dot_zyx(l.back_direction, n);
    if (!(back >= 0.0f)) {
        col[0] = col[0] - back * l.back_colour.x;
        col[1] = col[1] - back * l.back_colour.y;
        col[2] = col[2] - back * l.back_colour.z;
    }
    for (const ModelLight& light : l.lights) {
        float d = dot_zyx(light.to_light, n);
        if (!(d > 0.0f)) continue;
        d = d * light.intensity;
        col[0] = d * light.colour.x + col[0];
        col[1] = d * light.colour.y + col[1];
        col[2] = d * light.colour.z + col[2];
    }
    for (int k = 0; k < 3; ++k) {
        if (col[k] > 255.0f) col[k] = 255.0f;
    }
    return argb_from_channels(col);  // klemmt nach unten und Alpha (ABWEICHUNG, siehe Header)
}

bool face_visible(vec3 face_normal, vec3 vertex0, vec3 eye_model, bool two_sided) {
    if (two_sided) return true;
    const vec3 e{eye_model.x - vertex0.x, eye_model.y - vertex0.y, eye_model.z - vertex0.z};
    return dot_zyx(e, face_normal) > 0.0f;
}

}  // namespace restta::render
