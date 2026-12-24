#include "ai/hopper_flight.h"

#include <algorithm>
#include <cmath>

namespace restta::ai {

namespace {

constexpr float kPi = 3.14159274f;
constexpr float kRandScale = 1.0f / 32767.0f;  // 0x55c4ac
constexpr float kHalfPi = 1.57079637f;         // 0x55c3c0
constexpr float kGravity = 9.8f;
constexpr float kMaxSpeed = 35.0f;     // 0x55c4d8
constexpr float kLift = 8.8f;          // 0x55c4d4, also the drag at full speed
constexpr float kRateEase = 4.0f;      // 0x55c3b0
constexpr float kSteepest = -1.1781f;  // 0x55c4f4

float wrap(float a) {
    while (a > kPi) a -= 2.0f * kPi;
    while (a < -kPi) a += 2.0f * kPi;
    return a;
}

vec3 forward_axis(const FlightState& s) {
    return {std::cos(s.pitch) * std::cos(s.heading), std::cos(s.pitch) * std::sin(s.heading), std::sin(s.pitch)};
}
vec3 up_axis(const FlightState& s) {
    return {-std::sin(s.pitch) * std::cos(s.heading), -std::sin(s.pitch) * std::sin(s.heading), std::cos(s.pitch)};
}
vec3 right_axis(const FlightState& s) {
    return {std::sin(s.heading), -std::cos(s.heading), 0.0f};
}

// Wanted angles and rate inputs of one tick (+0x50/+0x54 and +0x40/+0x44).
struct Steer {
    float want_pitch = 0.0f;
    float want_heading = 0.0f;
    float pitch_in = 0.0f;
    float yaw_in = 0.0f;
    float probe = 10.0f;  // +0xb4
};

float horizontal(vec3 a, vec3 b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

// (2 - error / pi)^2 - 1 + 0.02: the sharper the turn, the smaller the limit (state_blend_430450).
float turn_limit(float error) {
    const float f = 2.0f - error / kPi;
    return f * f - 1.0f + 0.02f;
}

// How far the goal is (flat) and whether the flyer is high enough for it.
struct Approach {
    float distance;
    bool above;
};

// Height or far approach (blend_params_4303a0 and approach_params_4308a0): boost and pitch.
void cruise(FlightState& s, Steer& st, const Approach& a, float dt) {
    const float f = std::min(std::max(a.distance - 30.0f, 0.0f) / 150.0f, 1.0f);
    if (a.above) {
        s.lift_boost = f * 0.5f;
        st.want_pitch = 0.1f;
        return;
    }
    s.lift_boost = 1.0f;
    st.want_pitch = 1.2f - f;
    if ((s.position.z - s.previous.z) < 2.0f * dt) s.flags |= kFlightAvoid;
}

// Swoop: aim the pitch at the target and strike when close (dist_flags_update_4305a0).
bool swoop(FlightState& s, Steer& st, float body_size) {
    st.probe = 2.0f;
    const vec3 d = s.target - s.position;
    const float dist = length(d);
    const float error = std::fabs(wrap(st.want_heading - s.heading));
    bool strike = false;
    if (dist < 8.0f) {
        if ((dist < body_size || s.last_distance < dist) && !(s.flags & kFlightStruck)) {
            strike = true;
            s.flags |= kFlightStruck;
        }
        s.flags |= kFlightNear;
    }
    if (error >= 0.3f) {
        st.want_pitch = 0.0f;
        s.yaw_limit = turn_limit(error);
    } else {
        s.flags |= kFlightAimPitch;
        if (dist > 0.0f) {
            // angle_from_velocity_430250: between the flat heading and the target, negative downwards.
            const float cosine = (std::cos(s.heading) * d.x + std::sin(s.heading) * d.y) / dist;
            float aim = std::acos(std::clamp(cosine, -1.0f, 1.0f));
            if (d.z < 0.0f) aim = -aim;
            const float height = std::max(s.position.z - s.target.z - 5.0f, 0.0f);
            aim -= std::min(height * 0.02f, 1.0f) * 0.2f;
            if (aim < -kHalfPi)
                aim = 0.0f;
            else if (aim < kSteepest)
                aim = kSteepest;
            st.want_pitch = aim;
        }
    }
    s.pitch_limit = 1.2f;
    // Passed and 15 m away (0x55c4e4): the next pass may strike again.
    if ((s.flags & kFlightStruck) && dist > 15.0f) s.flags &= ~(kFlightStruck | kFlightNear | kFlightCoast);
    s.last_distance = dist;
    return strike;
}

// Chase (approach_step_430800 + state_blend_430450).
bool chase(FlightState& s, Steer& st, float body_size, float dt) {
    s.lift_boost = 0.0f;
    s.yaw_limit = s.pitch_limit = 1.2f;
    const float flat = horizontal(s.position, s.target);
    if (flat == 0.0f) return false;
    st.want_heading = std::atan2(s.target.y - s.position.y, s.target.x - s.position.x);
    if (s.flags & kFlightCoast) return swoop(s, st, body_size);
    const float height = s.position.z - s.target.z;
    s.flags &= ~(kFlightStruck | kFlightNear);
    const float window_min = std::max(height, 8.0f);
    const float window_max = height * kRateEase < 25.0f ? 25.0f : height * kRateEase;
    const float error = std::fabs(wrap(st.want_heading - s.heading));
    if (height > 15.0f && window_min < flat && flat < window_max && error < 0.5f) {
        s.flags |= kFlightCoast;
        return false;
    }
    cruise(s, st, {flat, height >= 15.0f}, dt);
    s.yaw_limit = turn_limit(error);
    return false;
}

bool mode_setup(FlightState& s, Steer& st, float body_size, float dt) {
    s.flags &= ~(kFlightNoLift | kFlightAimPitch | kFlightNoProbe);
    if (s.mode != FlightMode::Chase) s.flags &= ~(kFlightCoast | kFlightNear);
    switch (s.mode) {
        case FlightMode::Idle:
            s.lift_boost = 0.0f;
            s.yaw_limit = s.pitch_limit = 1.2f;
            return false;
        case FlightMode::Chase:
            return chase(s, st, body_size, dt);
        case FlightMode::Climb:
            s.lift_boost = 1.0f;
            s.yaw_limit = s.pitch_limit = 1.2f;
            st.want_pitch = 0.0f;
            return false;
        case FlightMode::Fall:
            s.flags |= kFlightNoLift;
            s.flags &= ~(kFlightClimbing | kFlightAvoid);
            s.yaw_limit = s.pitch_limit = 1.2f;
            s.lift_boost = 0.0f;
            st.want_pitch = 0.0f;
            return false;
        case FlightMode::GoTo: {
            s.yaw_limit = s.pitch_limit = 1.2f;
            const float flat = horizontal(s.position, s.target);
            if (flat == 0.0f) return false;
            st.want_heading = std::atan2(s.target.y - s.position.y, s.target.x - s.position.x);
            cruise(s, st, {flat, s.target.z <= s.position.z}, dt);
            return false;
        }
        case FlightMode::Glide:
            st.want_pitch = -0.2f;
            // +0x54 = 0x3e99999a, an absolute yaw of the original, whose forward is (-sin, -cos)
            st.want_heading = -0.3f - kHalfPi;
            s.flags |= kFlightNoProbe;
            s.lift_boost = 0.0f;
            return false;
    }
    return false;
}

// Random drift of the heading (wander_angle_update_430b70).
void wander(FlightState& s, Steer& st, MsvcRand& rand, float dt) {
    if (static_cast<float>(rand.next()) * kRandScale < dt * 0.5f) s.flags ^= kFlightDrift;
    const float change = static_cast<float>(rand.next()) * kRandScale * 0.2f;
    s.drift = std::clamp(s.drift + ((s.flags & kFlightDrift) ? change : -change), -s.yaw_limit, s.yaw_limit);
    const float drifted = std::clamp(wrap(st.want_heading + s.drift - s.heading), -s.yaw_limit, s.yaw_limit);
    const float straight = std::clamp(wrap(st.want_heading - s.heading), -s.yaw_limit, s.yaw_limit);
    st.yaw_in += drifted * s.lift_boost + (1.0f - s.lift_boost) * straight;
    st.pitch_in += wrap(st.want_pitch - s.pitch);
}

// Distance to the ground along dir, up to reach; nothing without a hit.
// ponytail: terrain only, eight samples; objects and walls (ray_vs_bounds_54a280, sphere tree) when a flight needs
// them.
std::optional<float> ray_hit(const GroundHeight& ground, vec3 from, vec3 dir, float reach) {
    for (int i = 1; i <= 8; ++i) {
        const float t = reach * static_cast<float>(i) / 8.0f;
        const vec3 p = from + dir * t;
        const auto h = ground(p.x, p.y);
        if (h && p.z <= *h) return t;
    }
    return std::nullopt;
}

// Pull up over low ground and away from slopes ahead and beside (move_probe_rays_42f3a0).
void probe(FlightState& s, Steer& st, const GroundHeight& ground) {
    if (s.flags & kFlightNoProbe) return;
    float up = 0.0f;
    if (s.pitch < 0.3f) {
        const auto h = ground(s.position.x, s.position.y);
        if (h && s.position.z - *h < st.probe) up = (st.probe - (s.position.z - *h)) / st.probe * 0.4f;
    }
    const float reach = s.speed * (40.0f / 35.0f);
    if (reach <= 0.0f) return;
    float ahead = reach;
    if (s.flags & kFlightAimPitch) ahead *= s.pitch < 0.0f ? -s.pitch / kPi + 0.5f : (kHalfPi - s.pitch) / kPi;
    if (ahead > 0.0f)
        if (const auto t = ray_hit(ground, s.position, forward_axis(s), ahead)) up += (ahead - *t) / ahead;
    float side = 0.0f;
    for (const float sign : {-1.0f, 1.0f}) {
        const vec3 d = forward_axis(s) * (reach * 0.25f) + right_axis(s) * (6.0f * sign) - vec3{0.0f, 0.0f, st.probe};
        const float len = length(d);
        if (const auto t = ray_hit(ground, s.position, d / len, len)) side += sign * (len - *t) / len;
    }
    if (up != 0.0f) {
        st.pitch_in = up * kHalfPi + wrap(st.want_pitch - s.pitch);
        s.flags |= kFlightAvoid;
    }
    if (side != 0.0f) {
        st.yaw_in += side * kHalfPi;
        s.flags |= kFlightAvoid;
    }
}

// The velocity turns with the body (end of orientation_update_42f860): pitch about the right axis, then heading.
void turn_velocity(FlightState& s, float pitch, float yaw) {
    const vec3 k = right_axis(s);
    const vec3 v = s.velocity;
    const vec3 p = v * std::cos(pitch) + cross(k, v) * std::sin(pitch) + k * (dot(k, v) * (1.0f - std::cos(pitch)));
    s.velocity = {p.x * std::cos(yaw) - p.y * std::sin(yaw), p.x * std::sin(yaw) + p.y * std::cos(yaw), p.z};
}

// Rates follow the inputs with 4 rad/s^2, angles follow the rates (ease_angles_430030). Only the upper limit, as there.
void ease(FlightState& s, const Steer& st, float dt) {
    auto follow = [dt](float& rate, float to) {
        rate = rate < to ? std::min(rate + kRateEase * dt, to) : std::max(rate - kRateEase * dt, to);
    };
    follow(s.pitch_rate, std::min(st.pitch_in, s.pitch_limit));
    follow(s.yaw_rate, std::min(st.yaw_in, s.yaw_limit));
    turn_velocity(s, s.pitch_rate * dt, s.yaw_rate * dt);
    s.pitch = wrap(s.pitch + s.pitch_rate * dt);
    s.heading = wrap(s.heading + s.yaw_rate * dt);
}

// Lift, thrust, drag and gravity (motion_accel_42fac0).
vec3 acceleration(FlightState& s, const Steer& st, float dt) {
    const bool coast = (s.flags & kFlightCoast) != 0;
    const float turn = std::fabs(wrap(s.drift - st.yaw_in));
    const float flap = (90.0f - turn) * (90.0f - turn) * 0.00125f * s.lift_boost;
    if (s.speed > kMaxSpeed) s.velocity = s.velocity * (kMaxSpeed / s.speed);
    const vec3 dir = s.speed > 0.0f ? s.velocity / s.speed : vec3{};
    vec3 acc{0.0f, 0.0f, coast ? 0.0f : -kGravity};
    if (!(s.flags & kFlightNoLift)) {
        float keep = 1.0f - s.lift_boost;
        if (s.speed < kMaxSpeed) keep *= s.speed / kMaxSpeed;
        const float lift = coast ? 0.0f : keep * kLift + flap;
        float thrust = 12.0f;
        if (!(s.flags & (kFlightCoast | kFlightClimbing)))
            thrust = std::max((s.previous.z - s.position.z) / dt, 0.0f) * (1.0f - s.lift_boost);
        acc = acc + up_axis(s) * lift + forward_axis(s) * (flap * 0.6f + thrust);
    }
    float drag = s.speed / kMaxSpeed * kLift;
    if (s.flags & kFlightNear) drag *= 3.0f;
    return acc - dir * drag;
}

}  // namespace

FlightState launch_flight(vec3 position, float heading, double climb_seconds) {
    FlightState s;
    s.position = position;
    s.previous = position;
    s.velocity = {0.0f, 0.0f, 10.0f};
    s.speed = 10.0f;
    s.heading = heading;
    s.flags = kFlightClimbing;
    s.climb_left = static_cast<float>(climb_seconds);
    return s;
}

FlightResult step_flight(FlightState& s, const FlightEnv& env, float dt) {
    FlightResult result;
    if (dt <= 0.0f) return result;
    if (s.climb_left > 0.0f) {
        s.climb_left -= dt;
        if (s.climb_left <= 0.0f) s.flags &= ~kFlightClimbing;
    }
    Steer st;
    st.want_pitch = s.pitch;
    st.want_heading = s.heading;
    result.strike = mode_setup(s, st, env.body_size, dt);
    wander(s, st, env.rand, dt);
    probe(s, st, env.ground);
    ease(s, st, dt);
    // bounce_step_42fe10. ponytail: lands on any ground contact, no bounce off steep faces (normal.z <= 0.1 there).
    const vec3 acc = acceleration(s, st, dt);
    s.velocity = s.velocity + acc * dt;
    s.speed = length(s.velocity);
    vec3 next = s.position + s.velocity * dt;
    const auto h = env.ground(next.x, next.y);
    if (!h) {
        next = s.position;  // the map ends here: stay and turn round
        s.velocity = {};
        s.speed = 0.0f;
        s.heading = wrap(s.heading + kPi);
    } else if (next.z <= *h) {
        next.z = *h;
        result.landed = true;
    }
    s.previous = s.position;
    s.position = next;
    return result;
}

}  // namespace restta::ai
