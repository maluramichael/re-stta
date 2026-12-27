// Camera of the video recording (-showcase-record, playbook 42): follows the squad and turns slowly, so that figures
// are in the picture and nothing stands still. Pictures only: input, scripts and the simulation keep the camera of the
// tick.
#pragma once

#include "core/frame_clock.h"
#include "core/math.h"
#include "game/units/unit.h"
#include "input/camera_control.h"
#include "world/camera.h"

#include <functional>
#include <optional>
#include <span>

namespace restta::app {

class DirectorCamera {
public:
    struct Subject {
        game::units::UnitId id = game::units::kNoUnit;
        vec3 position;
        bool selected = false;
    };
    using Ground = std::function<float(vec3 at)>;  // ground height below a point

    // Replaces pose by the follow camera. seconds: time of the video. No subjects: stays where it was, or keeps pose if
    // it never had one.
    void aim(input::CameraPose& pose, std::span<const Subject> squad, double seconds, const Ground& ground);
    game::units::UnitId anchor() const { return anchor_; }

private:
    game::units::UnitId anchor_ = game::units::kNoUnit;
    vec3 target_;
    float pitch_ = 0.0f;
    double last_ = 0.0;
    double logged_ = 0.0;
    bool placed_ = false;
};

// The follow camera of one mission scene. The recorder sets video_seconds before each picture.
struct FollowShot {
    std::optional<double> video_seconds;
    DirectorCamera camera;
    world::CameraView view;  // of the last picture while on
    bool on = false;
    // What the picture shows: the follow view while on, else the view of the tick.
    const world::CameraView* view_or(const world::CameraView* of_tick) const { return on ? &view : of_tick; }
    // Replaces pose by the follow camera on the soldiers of the player.
    void aim(input::CameraPose& pose, const game::units::UnitList& units, const DrawTime& t,
             const DirectorCamera::Ground& ground);
};

}  // namespace restta::app
