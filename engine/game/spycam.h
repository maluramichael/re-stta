// The spy cam of the scout suit: "spy cam" (E) sends out a flying camera and the player looks through it.
//
// Read in the original (Nvidia build):
//   Offer    slot_flags_collect_4acf70: types 104 to 107 (the scout suits of level 0 and 1).
//   Open     command_buttons_update_4a98f0, button 14: selects only this unit, sends 0x256 to it (toggles), input state
//            0x10. suit_scout_message_41b920 creates the object of type 202 (class 0xf5) at the soldier.
//   Input    state_input_messages_47dfe0: left button held flies forward, right button back (0x258), raw motion turns
//            (0x257, 0.002 rad per count, 0x55c3d8). Space or Esc leaves (command 0x1e).
//   Flight   scout_cam_message_41e420: speed SPD and battery HP of type 202, starts 10 m above the soldier. A wall on
//            the way stops it (ray_or_ground_check_41ebe0). Each step it is kept inside the map minus the border of
//            the level (+0xa0), below the ceiling and 5 m above the ground (clamp_to_bounds_ground_41ed80).
//   Battery  drains while a button is held or not, by the suit (table in spy_cam_drain); empty ends the flight. The
//            death or knockdown of the soldier ends it too (suit_scout_message_41b920, 0x219).
//   View     vertical field of view 89 degrees (0x3fc6d3f2), HUD of its own (snooper_hud_draw_41eed0).
//
// DEVIATIONS: the pitch stops at 89 degrees, the original turns over. The flight moves per logic tick, the original per
// frame.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace restta::game {

inline constexpr int32_t kSpecialSpyCam = 17;  // ui::ingame::SpecialCommand::SpyCam
inline constexpr units::TypeId kSpyCamType = 202;
inline constexpr float kSpyCamStartHeight = 10.0f;       // 0x55c3ec
inline constexpr float kSpyCamClearance = 5.0f;          // 0x55c344
inline constexpr float kSpyCamProbe = 4.0f;              // 0x55c3b0: how far above the camera ground still counts
inline constexpr float kSpyCamRadiansPerCount = 0.002f;  // 0x55c3d8
inline constexpr float kSpyCamMaxPitch = 1.553f;         // DEVIATION: 89 degrees
inline constexpr float kSpyCamFov = 1.5533f;             // 0x3fc6d3f2
inline constexpr int kSpyCamSound = 0x19e;

// Does this type carry the camera?
constexpr bool carries_spy_cam(units::TypeId type) {
    return type >= 104 && type <= 107;
}

// Battery per second while a button is held and while none is.
struct SpyCamDrain {
    float moving = 15.0f;
    float idle = 2.0f;
};
constexpr SpyCamDrain spy_cam_drain(units::TypeId type) {
    if (type == 104 || type == 105) return {7.5f, 1.0f};
    if (type == 108 || type == 109) return {30.0f, 4.0f};
    return {15.0f, 2.0f};
}

// Input of one tick while the camera flies.
struct SpyCamInput {
    int dx = 0;  // raw motion of the mouse in counts, right and down positive
    int dy = 0;
    bool forward = false;  // left button held
    bool back = false;     // right button held
};

class SpyCamSystem {
public:
    // What the flight asks of the map.
    struct Map {
        std::function<bool(vec3 from, vec3 to)> blocked;                        // terrain or an object in between
        std::function<std::optional<float>(float x, float y, float z)> ground;  // highest ground below z
        vec2 min{0.0f, 0.0f};                                                   // area of the camera
        vec2 max{1000.0f, 1000.0f};
        float ceiling = 100.0f;  // highest z
    };
    // Values of type 202.
    struct Specs {
        float speed = 0.0f;    // SPD, m/s
        float battery = 0.0f;  // HP
    };
    struct Step {
        units::UnitList& units;
        const EventQueue& events;
        double seconds;
    };
    struct Camera {
        units::UnitId owner = units::kNoUnit;
        vec3 position;
        float yaw = 0.0f;    // heading in radians, 0 = +x
        float pitch = 0.0f;  // up positive
        float battery = 0.0f;
    };

    SpyCamSystem(Specs specs, Map map);
    SpyCamSystem(const SpyCamSystem&) = delete;
    SpyCamSystem& operator=(const SpyCamSystem&) = delete;
    SpyCamSystem(SpyCamSystem&&) = delete;
    SpyCamSystem& operator=(SpyCamSystem&&) = delete;
    ~SpyCamSystem() = default;

    // Loop at the camera; without a position it ends.
    void set_sound(std::function<void(std::optional<vec3> position)> sound) { sound_ = std::move(sound); }
    // Is the soldier knocked down?
    void set_down(std::function<bool(units::UnitId id)> down) { down_ = std::move(down); }

    // Sends the camera out from a scout who can act; he becomes the only selected unit.
    bool open(units::UnitList& units, units::UnitId id);
    void close();
    const std::optional<Camera>& camera() const { return camera_; }
    // The flying camera, only while camera() has a value.
    const Camera& flying() const { return *camera_; }  // NOLINT(bugprone-unchecked-optional-access)
    vec3 direction() const;                            // of the view, only while camera() has a value
    float capacity() const { return specs_.battery; }

    // Phase Input: the mouse turns at once, the buttons fly in the tick.
    void steer(const SpyCamInput& in);
    // Phase C: takes SpecialCommand events (a second one closes), flies, drains the battery.
    void tick(const Step& step);

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    struct Hand {  // motion queued by the debug command "spycam"
        vec2 counts;
        int turn_ticks = 0;
        int fly = 0;  // 1 forward, -1 back
        int fly_ticks = 0;
    };

    Camera& edit() { return *camera_; }  // NOLINT(bugprone-unchecked-optional-access)
    bool can_fly(const units::Unit* u) const;
    void take_commands(units::UnitList& units, const EventQueue& events);
    void turn(float dx, float dy);
    void fly(float way, bool backwards);
    float lowest_at(float x, float y, float z) const;
    debug::Outcome command(const debug::Args& args, debug::Output& out);

    Specs specs_;
    Map map_;
    std::function<void(std::optional<vec3>)> sound_;
    std::function<bool(units::UnitId)> down_;
    std::optional<Camera> camera_;
    SpyCamDrain drain_;
    int buttons_ = 0;  // 1 forward, -1 back, 0 none
    Hand hand_;
    uint64_t cursor_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game
