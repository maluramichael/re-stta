// Flight of the hopper bug (type 19), ported from the flight controller at hopper +0x190 (docs/engine/bug-flight.md).
// Pure state and math, no unit, no engine: ai/bug_flight.cpp connects it to the mission.
//
// The original builds its orientation as a quaternion from pitch (+0x48) and heading (+0x4c); here the three axes come
// straight from the two angles. The cosmetic roll of orientation_update_42f860 is not ported.
#pragma once

#include "core/math.h"
#include "core/random.h"

#include <cstdint>
#include <functional>
#include <optional>

namespace restta::ai {

using GroundHeight = std::function<std::optional<float>(float x, float y)>;

// +0x24c of the hopper (+0xbc of the controller, motion_mode_setup_4309e0).
enum class FlightMode : uint8_t {
    Idle = 0,
    Chase = 2,  // the target unit, 2 m above it (approach_step_430800)
    Climb = 3,  // no goal: up until 60 m above ground (mode_select_438990)
    Fall = 4,   // wounded: no lift, no thrust
    GoTo = 7,   // a point, e.g. 40 m above the own hole (approach_params_4308a0)
    Glide = 8,  // down to land, no probes (set_defaults_4309b0)
};

// Controller flags (+0x190), original bit values.
enum FlightFlag : uint32_t {
    kFlightAvoid = 0x2,
    kFlightClimbing = 0x4,  // thrust 12 after the launch
    kFlightCoast = 0x10,    // swoop: no gravity, no lift
    kFlightNear = 0x20,
    kFlightDrift = 0x40,
    kFlightStruck = 0x80,  // one strike per pass
    kFlightNoLift = 0x100,
    kFlightAimPitch = 0x200,
    kFlightNoProbe = 0x400,
};

struct FlightState {
    vec3 position;
    vec3 previous;
    vec3 velocity;
    float speed = 0.0f;
    float pitch = 0.0f;    // +0x48, positive up
    float heading = 0.0f;  // +0x4c, engine convention (0 = +x, counterclockwise)
    float pitch_rate = 0.0f;
    float yaw_rate = 0.0f;
    float lift_boost = 0.0f;  // +0xa4
    float drift = 0.0f;       // +0xa8
    float yaw_limit = 1.2f;   // +0xac
    float pitch_limit = 1.2f;
    float last_distance = 10000.0f;  // +0x9c
    float climb_left = 0.0f;         // s until kFlightClimbing ends (assumption: one launch clip)
    FlightMode mode = FlightMode::Idle;
    uint32_t flags = 0;
    vec3 target;  // +0x90
};

// Start of a flight: 10 m/s upwards (entity_init_430d60).
FlightState launch_flight(vec3 position, float heading, double climb_seconds);

struct FlightResult {
    bool strike = false;  // message 0x21b: the claw hits now
    bool landed = false;  // message 0x360: on the ground again
};

struct FlightEnv {
    const GroundHeight& ground;  // empty result: outside the map
    MsvcRand& rand;
    float body_size = 1.0f;  // +0xa4 of the hopper: that close it strikes
};

// One tick (motion_init_430ec0). target: unit position for Chase, the point for GoTo, unused otherwise.
FlightResult step_flight(FlightState& s, const FlightEnv& env, float dt);

// Mode change keeps the flags the mode setup keeps.
inline void set_flight_mode(FlightState& s, FlightMode mode, vec3 target = {}) {
    s.mode = mode;
    s.target = target;
}

}  // namespace restta::ai
