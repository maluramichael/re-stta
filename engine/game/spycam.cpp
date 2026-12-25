// The spy cam of the scout suit, see spycam.h.
#include "game/spycam.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr int kDefaultTicks = 10;
constexpr int kMaxTicks = 6000;

}  // namespace

SpyCamSystem::SpyCamSystem(Specs specs, Map map) : specs_(specs), map_(std::move(map)) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

bool SpyCamSystem::can_fly(const Unit* u) const {
    return u && u->alive() && u->side == units::Side::Human && carries_spy_cam(u->type) &&
           !u->has(units::UnitScripted | units::UnitHidden) && !(down_ && down_(u->id));
}

bool SpyCamSystem::open(UnitList& units, UnitId id) {
    Unit* u = units.find(id);
    if (camera_ || !can_fly(u)) return false;
    units.clear_selection();
    (void)units.select(id);
    Camera c;
    c.owner = id;
    c.position = u->position + vec3{0.0f, 0.0f, kSpyCamStartHeight};
    c.yaw = u->yaw;
    c.battery = specs_.battery;
    camera_ = c;
    drain_ = spy_cam_drain(u->type);
    buttons_ = 0;
    hand_ = Hand{};
    if (sound_) sound_(c.position);
    log::info("spy cam: unit %u sends the camera out, battery %.0f", id, static_cast<double>(c.battery));
    return true;
}

void SpyCamSystem::close() {
    if (!camera_) return;
    log::info("spy cam: unit %u takes the camera back, battery %.0f", camera_->owner,
              static_cast<double>(camera_->battery));
    camera_.reset();
    if (sound_) sound_(std::nullopt);
}

vec3 SpyCamSystem::direction() const {
    const float flat = std::cos(flying().pitch);
    return {std::cos(flying().yaw) * flat, std::sin(flying().yaw) * flat, std::sin(flying().pitch)};
}

void SpyCamSystem::turn(float dx, float dy) {
    Camera& c = edit();
    c.yaw -= dx * kSpyCamRadiansPerCount;
    c.yaw -= 2.0f * kPi * std::floor((c.yaw + kPi) / (2.0f * kPi));
    c.pitch = std::clamp(c.pitch - dy * kSpyCamRadiansPerCount, -kSpyCamMaxPitch, kSpyCamMaxPitch);
}

void SpyCamSystem::steer(const SpyCamInput& in) {
    if (!camera_) return;
    vec2 by{static_cast<float>(in.dx), static_cast<float>(in.dy)};
    if (hand_.turn_ticks > 0) {
        --hand_.turn_ticks;
        by.x += hand_.counts.x;
        by.y += hand_.counts.y;
    }
    if (by.x != 0.0f || by.y != 0.0f) turn(by.x, by.y);
    // The left button wins over the right one (state_input_messages_47dfe0).
    buttons_ = in.forward ? 1 : in.back ? -1 : 0;
}

// Highest point the camera may not go below at (x, y).
float SpyCamSystem::lowest_at(float x, float y, float z) const {
    const std::optional<float> ground = map_.ground ? map_.ground(x, y, z + kSpyCamProbe) : std::nullopt;
    return ground ? *ground + kSpyCamClearance : -1e9f;
}

void SpyCamSystem::fly(float way, bool backwards) {
    Camera& c = edit();
    const vec3 along = backwards ? direction() * -1.0f : direction();
    const vec3 end = c.position + along * way;
    if (map_.blocked) {
        const float flat = std::hypot(along.x, along.y);
        const vec3 level = flat > 0.0f ? vec3{along.x / flat, along.y / flat, 0.0f} : vec3{};
        if (map_.blocked(c.position, end) || map_.blocked(c.position, c.position + level * way)) return;
    }
    vec3 p{std::clamp(end.x, map_.min.x, map_.max.x), std::clamp(end.y, map_.min.y, map_.max.y),
           std::min(end.z, map_.ceiling)};
    p.z = std::min(std::max(p.z, lowest_at(p.x, p.y, p.z)), map_.ceiling);
    c.position = p;
}

void SpyCamSystem::take_commands(UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0 || e.a != kSpecialSpyCam) return;
        if (camera_ && camera_->owner == e.unit) return close();
        if (!open(units, e.unit)) log::info("spy cam: unit %u cannot send the camera out", e.unit);
    });
}

void SpyCamSystem::tick(const Step& step) {
    take_commands(step.units, step.events);
    if (!camera_) return;
    if (!can_fly(step.units.find(camera_->owner))) return close();
    int way = buttons_;
    if (hand_.fly_ticks > 0) {
        --hand_.fly_ticks;
        way = hand_.fly;
    }
    const float dt = static_cast<float>(step.seconds);
    if (way != 0) fly(specs_.speed * dt, way < 0);
    Camera& c = edit();
    c.battery -= dt * (way != 0 ? drain_.moving : drain_.idle);
    if (c.battery <= 0.0f) {
        c.battery = 0.0f;
        return close();
    }
    if (sound_) sound_(c.position);
}

std::vector<std::string> SpyCamSystem::debug_lines() const {
    if (!camera_) return {"spycam: closed"};
    const Camera& c = *camera_;
    char line[200];
    std::snprintf(line, sizeof line, "spycam: unit %u at %.1f,%.1f,%.1f yaw %.2f pitch %.2f battery %.1f/%.0f", c.owner,
                  static_cast<double>(c.position.x), static_cast<double>(c.position.y),
                  static_cast<double>(c.position.z), static_cast<double>(c.yaw), static_cast<double>(c.pitch),
                  static_cast<double>(c.battery), static_cast<double>(specs_.battery));
    return {line};
}

debug::Outcome SpyCamSystem::command(const debug::Args& args, debug::Output& out) {
    const std::string usage = "spycam [turn DX,DY [TICKS] | fly forward|back|stop [TICKS]]";
    if (args.empty()) {
        for (const std::string& l : debug_lines()) out.line(l);
        return debug::Outcome::done();
    }
    if (args.size() < 2 || args.size() > 3) return debug::Outcome::failed(usage);
    const std::optional<int> ticks = args.size() == 3 ? args.integer(2) : std::optional(kDefaultTicks);
    if (!ticks || *ticks < 1 || *ticks > kMaxTicks) return debug::Outcome::failed(usage);
    if (!camera_) return debug::Outcome::failed("spycam: no camera out");
    if (args[0] == "turn") {
        const auto counts = args.point(1);
        if (!counts) return debug::Outcome::failed(usage);
        const float share = 1.0f / static_cast<float>(*ticks);
        hand_.counts = {static_cast<float>(counts->x) * share, static_cast<float>(counts->y) * share};
        hand_.turn_ticks = *ticks;
    } else if (args[0] == "fly" && (args[1] == "forward" || args[1] == "back" || args[1] == "stop")) {
        hand_.fly = args[1] == "forward" ? 1 : -1;
        hand_.fly_ticks = args[1] == "stop" ? 0 : *ticks;
    } else {
        return debug::Outcome::failed(usage);
    }
    out.print("spycam: %s %s for %d ticks", args[0].c_str(), args[1].c_str(), *ticks);
    return debug::Outcome::done();
}

void SpyCamSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry,
        registry.add("spycam", "spycam [turn DX,DY [TICKS] | fly forward|back|stop [TICKS]]: the camera of the scout",
                     [this](const debug::Args& a, debug::Output& out) { return command(a, out); }));
}

}  // namespace restta::game
