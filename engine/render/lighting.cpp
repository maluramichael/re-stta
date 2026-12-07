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

vec3 view_to_model_negated(const mat4& mv, vec3 v) {
    const float* m = mv.m;
    vec3 r;
    r.x = -((v.x * m[0] + v.y * m[1]) + v.z * m[2]);
    r.y = -((v.x * m[4] + v.y * m[5]) + v.z * m[6]);
    r.z = -((v.x * m[8] + v.y * m[9]) + v.z * m[10]);
    return r;
}

vec3 eye_in_model(const mat4& mv) {
    return view_to_model_negated(mv, vec3{mv.m[12], mv.m[13], mv.m[14]});
}

ModelLight light_to_model(const mat4& mv, const Light& light) {
    return ModelLight{view_to_model_negated(mv, light.direction), light.intensity, light.colour};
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

bool face_visible(vec3 n, vec3 v0, vec3 eye, bool two_sided) {
    if (two_sided) return true;
    const vec3 e{eye.x - v0.x, eye.y - v0.y, eye.z - v0.z};
    return dot_zyx(e, n) > 0.0f;
}

}  // namespace restta::render
