#include "app/director_camera.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace restta::app {

namespace {

constexpr float kPitch = 0.6f;      // looking down, radians
constexpr float kDistance = 28.0f;  // m from the followed soldier
constexpr double kTurn = 0.035;     // radians per second of video: about 2 degrees
constexpr double kEase = 0.5;       // seconds until the camera has made most of a move
constexpr float kKeep = 12.0f;      // m the followed soldier may be further from the middle than the best one
constexpr float kCut = 60.0f;       // m: further away is a cut, not a ride
constexpr float kClearance = 3.0f;  // eye above the ground

}  // namespace

void DirectorCamera::aim(input::CameraPose& pose, std::span<const Subject> squad, double seconds,
                         const Ground& ground) {
    // The selected soldiers are where the player acts; without a selection the whole squad.
    const bool any_selected = std::ranges::any_of(squad, &Subject::selected);
    const auto counts = [any_selected](const Subject& s) { return s.selected || !any_selected; };
    vec3 middle{};
    float n = 0.0f;
    for (const Subject& s : squad) {
        if (!counts(s)) continue;
        middle = middle + s.position;
        n += 1.0f;
    }
    if (n > 0.0f) {
        middle = middle / n;
        const Subject* best = nullptr;
        const Subject* kept = nullptr;
        for (const Subject& s : squad) {
            if (!counts(s)) continue;
            if (!best || distance(s.position, middle) < distance(best->position, middle)) best = &s;
            if (s.id == anchor_) kept = &s;
        }
        const Subject& goal =
            kept && distance(kept->position, middle) <= distance(best->position, middle) + kKeep ? *kept : *best;
        anchor_ = goal.id;
        if (!placed_ || distance(goal.position, target_) > kCut)
            target_ = goal.position;
        else
            target_ = target_ + (goal.position - target_) *
                                    static_cast<float>(1.0 - std::exp(-std::max(0.0, seconds - last_) / kEase));
        placed_ = true;
    }
    last_ = seconds;
    if (!placed_) return;

    const float yaw = static_cast<float>(std::fmod(seconds * kTurn, 2.0 * static_cast<double>(kPi)));
    const vec3 target = target_ + vec3{0.0f, 0.0f, 1.5f};
    // Orbit like the camera of the game (orbit_pos_47c790).
    vec3 eye = target +
               vec3{-std::sin(yaw) * std::cos(kPitch), std::cos(yaw) * std::cos(kPitch), std::sin(kPitch)} * kDistance;
    if (ground) eye.z = std::max(eye.z, ground(eye) + kClearance);
    const vec3 forward = normalize(target - eye);
    pose.target = target;
    pose.eye = eye;
    pose.yaw = yaw;
    pose.pitch = kPitch;
    pose.look_yaw = yaw + kPi;
    pose.look_pitch = std::acos(std::clamp(-forward.z, -1.0f, 1.0f));
    pose.distance = distance(eye, target);
}

void FollowShot::aim(input::CameraPose& pose, const game::units::UnitList& units, const DrawTime& t,
                     const DirectorCamera::Ground& ground) {
    // The player's strike team; a mission without one follows every soldier of the player's side.
    std::vector<DirectorCamera::Subject> team, side;
    units.for_each([&](const game::units::Unit& u) {
        if (!u.alive() || u.has(game::units::UnitHidden) || u.kind != game::units::UnitKind::Soldier) return;
        if (game::units::allegiance(u) != game::units::Side::Human) return;
        (u.platoon_slot >= 0 ? team : side).push_back({u.id, u.draw_position.at(t), u.selected()});
    });
    camera.aim(pose, team.empty() ? side : team, *video_seconds, ground);
}

}  // namespace restta::app
