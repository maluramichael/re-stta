// The hopper in the mission: when it takes off, what it flies at and when it comes down (docs/engine/bug-flight.md).
// Rules of the original (hopper_rule_lists_init_446930), two behaviour lists:
// - on foot: seeing a target (cond 6, priority 6, fading with 2.5 per second) runs check_stop_or_chase_438a90: above
//   40 % health the launch clip starts, else it chases on foot (game::WeaponSystem swings the claw there);
// - in the air: the same sighting (priority 8, fading with 0.5 per second) keeps pick_or_follow_436930 going: the
//   target, else 40 m above the own hole; without it mode_select_438990 climbs to 60 m and glides down;
// - below 40 % health it falls (message 0x213), and ground contact ends the flight (0x360).
#include "ai/bug_ai.h"

#include "game/weapon_table.h"

#include <cmath>

namespace restta::ai {

using game::units::kNoUnit;
using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitList;

namespace {

constexpr float kFlyHealth = 0.4f;                    // 0x55c34c times the maximum
constexpr float kWalkMemory = (6.0f + 10.0f) / 2.5f;  // until the sighting fades below the default rule (-10)
constexpr float kAirMemory = (8.0f + 10.0f) / 0.5f;
constexpr float kLaunchSeconds = 1.3f;       // assumption: event at frame 39 of "launch" sets the flying flag
constexpr float kLaunchClimbSeconds = 1.0f;  // assumption: flag 4 for one clip after the launch
constexpr float kAboveHole = 40.0f;          // 0x55c4c4
constexpr float kCruiseHeight = 60.0f;       // 0x55c550
constexpr float kAboveTarget = 2.0f;         // 0x55c358

bool wounded(const Unit& u) {
    return u.health <= u.max_health * kFlyHealth;
}

UnitAnim air_anim(const FlightState& s) {
    if (s.mode == FlightMode::Fall) return UnitAnim::Fall;
    if (s.flags & kFlightCoast) return (s.flags & kFlightNear) ? UnitAnim::Strike : UnitAnim::Dive;
    return (s.flags & kFlightClimbing) ? UnitAnim::Flap : UnitAnim::Glide;
}

}  // namespace

bool BugAi::hopper(UnitList& units, Unit& u, BugBrain& b, uint64_t tick) {
    if (u.type != game::kHopperBugType || !world_.ground) return false;
    if (u.airborne) {
        fly(units, u, b, tick);
        return true;
    }
    // On foot: a sighting (or an alarm, assumption) makes it take off.
    if (countdown_think(b)) think(units, u, b);
    if (b.target != kNoUnit)
        b.chase_left = kWalkMemory;
    else
        b.chase_left = std::max(b.chase_left - elapsed_s_, 0.0f);
    if (b.takeoff_left <= 0.0f) {
        if (b.chase_left <= 0.0f || wounded(u)) return false;
        b.takeoff_left = kLaunchSeconds;
        u.set_anim(UnitAnim::Launch, tick);
    }
    u.order = {};
    b.takeoff_left -= elapsed_s_;
    if (b.takeoff_left > 0.0f) return true;
    b.takeoff_left = 0.0f;
    b.flight = launch_flight(u.position, u.yaw, kLaunchClimbSeconds);
    b.chase_left = kAirMemory;
    b.climbed = false;
    u.airborne = true;
    return true;
}

void BugAi::steer_flight(UnitList& units, Unit& u, BugBrain& b) {
    FlightState& s = *b.flight;
    if (!u.alive() || u.has(game::units::UnitScripted) || wounded(u)) {
        set_flight_mode(s, FlightMode::Fall);
        return;
    }
    if (find_target(units, u, {sight_of(u), kNoUnit, false, &los_}))
        b.chase_left = kAirMemory;
    else
        b.chase_left = std::max(b.chase_left - elapsed_s_, 0.0f);
    if (b.chase_left > 0.0f) {
        const Unit* t = b.target != kNoUnit ? units.find(b.target) : nullptr;
        if (!t || !can_be_target(*t)) {
            // pick_target_435180: in flight the search reaches RANGE of the type.
            const float range = world_.attr_range ? world_.attr_range(u) : params_.sight_range;
            const auto found = find_target(units, u, {range, kNoUnit, false, &los_});
            b.target = found.value_or(kNoUnit);
            t = found ? units.find(*found) : nullptr;
        }
        if (t) {
            b.climbed = false;
            set_flight_mode(s, FlightMode::Chase, t->position + vec3{0.0f, 0.0f, kAboveTarget});
            return;
        }
        if (const Unit* hole = units.find(u.owner); hole && hole->alive()) {
            set_flight_mode(s, FlightMode::GoTo, hole->position + vec3{0.0f, 0.0f, kAboveHole});
            return;
        }
    }
    b.target = kNoUnit;
    const auto ground = world_.ground(s.position.x, s.position.y);
    if (ground && s.position.z > *ground + kCruiseHeight) b.climbed = true;
    set_flight_mode(s, b.climbed ? FlightMode::Glide : FlightMode::Climb);
}

void BugAi::fly(UnitList& units, Unit& u, BugBrain& b, uint64_t tick) {
    if (!b.flight || !world_.ground) {
        u.airborne = false;
        return;
    }
    steer_flight(units, u, b);
    FlightState& s = *b.flight;
    const Unit* t = b.target != kNoUnit ? units.find(b.target) : nullptr;
    const FlightResult r = step_flight(s, FlightEnv{world_.ground, rand_, u.radius}, elapsed_s_);
    u.velocity = s.velocity;
    u.position = s.position;
    u.yaw = s.heading;
    u.draw_position.store(tick, u.position);
    u.draw_yaw.store(tick, game::units::Heading{u.yaw});
    u.order = {};
    u.target = t && u.alive() ? t->id : kNoUnit;
    if (u.alive()) {
        u.set_anim(air_anim(s), tick);
        if (r.strike && t) u.strike = t->id;
        b.state = BugAiState::Attack;
    }
    if (!r.landed) return;
    u.airborne = false;
    u.velocity = {};
    b.flight.reset();
    b.chase_left = 0.0f;
    b.state = BugAiState::Choose;
    if (u.alive()) u.set_anim(UnitAnim::Idle, tick);
}

}  // namespace restta::ai
