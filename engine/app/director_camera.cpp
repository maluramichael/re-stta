#include "app/director_camera.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace restta::app {

namespace {

constexpr float kPitches[] = {0.6f, 0.8f, 1.0f, 1.2f, 1.4f};  // looking down, radians, flattest first
constexpr float kDistance = 28.0f;                            // m from the followed soldier
constexpr double kTurn = 0.035;                               // radians per second of video: about 2 degrees
constexpr double kEase = 0.5;                                 // seconds until the camera has made most of a move
constexpr float kGroup = 12.0f;                               // m: soldiers this close belong to one group
constexpr float kCut = 60.0f;                                 // m: further away is a cut, not a ride
constexpr float kClearance = 3.0f;                            // eye above the ground

// Orbit like the camera of the game (orbit_pos_47c790).
vec3 orbit(vec3 target, float yaw, float pitch) {
    return target +
           vec3{-std::sin(yaw) * std::cos(pitch), std::cos(yaw) * std::cos(pitch), std::sin(pitch)} * kDistance;
}

// The flattest look from which no ground hides the target.
float clear_pitch(vec3 target, float yaw, const DirectorCamera::Ground& ground) {
    for (const float pitch : kPitches) {
        const vec3 ray = orbit(target, yaw, pitch) - target;
        bool clear = true;
        for (int i = 1; i <= 10 && clear && ground; ++i) {
            const vec3 p = target + ray * (static_cast<float>(i) * 0.1f);
            clear = ground(p) < p.z - 0.5f;
        }
        if (clear) return pitch;
    }
    return std::end(kPitches)[-1];
}

using Subject = DirectorCamera::Subject;

// The soldier to follow. The selected ones are where the player acts, without a selection the whole squad; the densest
// group is where things happen, not a straggler near the middle of a split squad. nullptr: no soldiers.
const Subject* pick(std::span<const Subject> squad, game::units::UnitId followed) {
    const bool any_selected = std::ranges::any_of(squad, &Subject::selected);
    std::vector<const Subject*> pool;
    vec3 middle{};
    for (const Subject& s : squad) {
        if (any_selected && !s.selected) continue;
        pool.push_back(&s);
        middle = middle + s.position;
    }
    if (pool.empty()) return nullptr;
    middle = middle / static_cast<float>(pool.size());
    const auto group = [&pool](const Subject* of) {
        return std::ranges::count_if(pool,
                                     [of](const Subject* s) { return distance(s->position, of->position) < kGroup; });
    };
    const Subject* best = pool.front();
    const Subject* kept = nullptr;
    for (const Subject* s : pool) {
        const auto size = group(s), top = group(best);
        if (size > top || (size == top && distance(s->position, middle) < distance(best->position, middle))) best = s;
        if (s->id == followed) kept = s;
    }
    return kept && group(kept) + 1 >= group(best) ? kept : best;
}

}  // namespace

void DirectorCamera::aim(input::CameraPose& pose, std::span<const Subject> squad, double seconds,
                         const Ground& ground) {
    const double dt = std::max(0.0, seconds - last_);
    bool cut = false;
    if (const Subject* goal = pick(squad, anchor_)) {
        anchor_ = goal->id;
        cut = !placed_ || distance(goal->position, target_) > kCut;
        if (cut)
            target_ = goal->position;
        else
            target_ = target_ + (goal->position - target_) * static_cast<float>(1.0 - std::exp(-dt / kEase));
        placed_ = true;
    }
    last_ = seconds;
    if (!placed_) return;

    const float yaw = static_cast<float>(std::fmod(seconds * kTurn, 2.0 * static_cast<double>(kPi)));
    const vec3 target = target_ + vec3{0.0f, 0.0f, 1.5f};
    const float want = clear_pitch(target, yaw, ground);
    pitch_ = cut ? want : pitch_ + (want - pitch_) * static_cast<float>(1.0 - std::exp(-dt / kEase));
    vec3 eye = orbit(target, yaw, pitch_);
    if (ground) eye.z = std::max(eye.z, ground(eye) + kClearance);
    if (seconds - logged_ >= 2.0 || cut) {
        logged_ = seconds;
        log::debug("Aufnahme: Kamera bei %.1f s auf Einheit %u (%.0f, %.0f, %.0f), Auge z %.0f, Nicken %.2f", seconds,
                   static_cast<unsigned>(anchor_), static_cast<double>(target.x), static_cast<double>(target.y),
                   static_cast<double>(target.z), static_cast<double>(eye.z), static_cast<double>(pitch_));
    }
    const vec3 forward = normalize(target - eye);
    pose.target = target;
    pose.eye = eye;
    pose.yaw = yaw;
    pose.pitch = pitch_;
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
