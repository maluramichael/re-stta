#include "audio/spatial.h"

#include <cmath>

namespace restta::audio {

namespace {

constexpr float kMinMinDistance = 1e-4f;

}  // namespace

float distance_gain(float distance, float min_distance, float rolloff) {
    const float min_d = min_distance > kMinMinDistance ? min_distance : kMinMinDistance;
    if (!(distance > min_d)) return 1.0f;  // auch NaN: volle Lautstärke
    const float r = rolloff > 0.0f ? rolloff : 0.0f;
    return min_d / (min_d + r * (distance - min_d));
}

float direction_pan(const Listener& l, const vec3& src) {
    const vec3 d = src - l.pos;
    const float len = length(d);
    if (!(len > 0.0f)) return 0.0f;  // Quelle im Hörer: Mitte
    const vec3 right = normalize(cross(l.forward, l.up));
    const float p = dot(d, right) / len;
    return clamp(p, -1.0f, 1.0f);
}

PanGains pan_gains(float pan) {
    if (!(pan == pan)) pan = 0.0f;  // NaN
    const float p = clamp(pan, -1.0f, 1.0f);
    return {p > 0.0f ? 1.0f - p : 1.0f, p < 0.0f ? 1.0f + p : 1.0f};
}

float doppler_pitch(const Listener& l, const vec3& src, const vec3& src_velocity, float speed_of_sound) {
    const vec3 d = src - l.pos;
    const float len = length(d);
    if (!(len > 0.0f) || !(speed_of_sound > 0.0f)) return 1.0f;
    const vec3 dir = d / len;  // vom Hörer zur Quelle
    const float limit = speed_of_sound * kDopplerSpeedLimit;
    // vl > 0: Hörer bewegt sich auf die Quelle zu; vs > 0: Quelle entfernt sich.
    const float vl = clamp(dot(l.velocity, dir), -limit, limit);
    const float vs = clamp(dot(src_velocity, dir), -limit, limit);
    if (!(vl == vl) || !(vs == vs)) return 1.0f;
    return (speed_of_sound + vl) / (speed_of_sound + vs);
}

Spatial compute_spatial(const Listener& l, const vec3& src, const vec3& src_velocity, float min_distance,
                        float rolloff) {
    Spatial s;
    s.gain = distance_gain(distance(l.pos, src), min_distance, rolloff);
    s.pan = direction_pan(l, src);
    s.pitch = doppler_pitch(l, src, src_velocity);
    return s;
}

bool culled(const Listener& l, const vec3& src, float max_distance) {
    if (max_distance == 0.0f) return false;
    return distance(l.pos, src) > max_distance;
}

}  // namespace restta::audio
