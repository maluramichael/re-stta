// The sniper scope, see sniper.h.
#include "game/sniper.h"

#include "core/files.h"
#include "core/log.h"
#include "core/text.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr float kDegree = kPi / 180.0f;
constexpr float kFullTurn = 2.0f * kPi;
constexpr float kFovDegrees = 40.0f;
constexpr float kFovDegreesPerZoom = 10.0f;
constexpr float kHalf = 0.5f;
constexpr int kLookTicks = 10;
constexpr int kMaxLookTicks = 1000;
constexpr uint32_t kTracerTicks = 1;
constexpr uint32_t kImpactTicks = 15;

// Points of the rifle at scale 1. Eye: point "p" of the soldier in "H1_fire1", where the point "H1" of the rifle sits,
// relative to the body (forward, left, up). Muzzle: "g" of h1_wsniper1m.pdo relative to "H1" (along the barrel, left,
// up).
constexpr vec3 kEye{0.35f, -0.23f, 1.62f};
constexpr vec3 kMuzzle{1.258f, 0.042f, 0.098f};

bool can_open(const Unit* u) {
    return u && u->alive() && u->side == units::Side::Human && snipes(u->type) &&
           !u->has(units::UnitScripted | units::UnitHidden) && SniperRifle::slot(*u) >= 0;
}

float wrap_angle(float a) {
    return a - kFullTurn * std::floor((a + kPi) / kFullTurn);
}

vec3 eye_of(const Unit& soldier, float scale) {
    const float c = std::cos(soldier.yaw), s = std::sin(soldier.yaw);
    return soldier.position + vec3{c * kEye.x - s * kEye.y, s * kEye.x + c * kEye.y, kEye.z} * scale;
}

}  // namespace

float scope_fov(float zoom) {
    return (kFovDegrees - kFovDegreesPerZoom * zoom) * kDegree;
}

SniperSystem::SniperSystem(WeaponSystem& weapons, ProjectileSystem& projectiles, MsvcRand& rng, float scale)
    : weapons_(weapons), rifle_(weapons), projectiles_(projectiles), rng_(rng), scale_(scale) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

bool SniperSystem::open(UnitList& units, UnitId id) {
    Unit* u = units.find(id);
    if (scope_ || !can_open(u) || weapons_.down(id)) return false;
    units.clear_selection();
    (void)units.select(id);
    Scope s;
    s.unit = id;
    s.body = u->yaw;
    s.restore_slot = u->active_weapon;
    u->active_weapon = SniperRifle::slot(*u);
    u->order = units::UnitOrder{};
    u->target = units::kNoUnit;
    rifle_.set_user(id);
    scope_ = s;
    shot_wanted_ = false;
    hand_ = Hand{};
    log::info("sniper: unit %u opens the scope, %d rounds", id, rifle_.clip(*u).rounds);
    return true;
}

void SniperSystem::close(UnitList& units) {
    if (!scope_) return;
    if (Unit* u = units.find(scope_->unit)) u->active_weapon = scope_->restore_slot;
    rifle_.set_user(units::kNoUnit);
    log::info("sniper: unit %u closes the scope", scope_->unit);
    scope_.reset();
}

vec3 SniperSystem::direction() const {
    const float heading = opened().body + opened().yaw;
    const float flat = std::cos(opened().pitch);
    return {std::cos(heading) * flat, std::sin(heading) * flat, std::sin(opened().pitch)};
}

std::optional<SniperSystem::Eye> SniperSystem::eye(const UnitList& units) const {
    const Unit* u = scope_ ? units.find(scope_->unit) : nullptr;
    if (!u) return std::nullopt;
    return Eye{eye_of(*u, scale_), direction()};
}

vec3 SniperSystem::muzzle(const Unit& soldier) const {
    const vec3 along = direction();
    const float heading = opened().body + opened().yaw;
    const vec3 left{-std::sin(heading), std::cos(heading), 0.0f};
    const vec3 up = cross(along, left);
    return eye_of(soldier, scale_) + (along * kMuzzle.x + left * kMuzzle.y + up * kMuzzle.z) * scale_;
}

SniperRifle::Clip SniperSystem::clip(const UnitList& units) const {
    const Unit* u = scope_ ? units.find(scope_->unit) : nullptr;
    return u ? rifle_.clip(*u) : SniperRifle::Clip{};
}

void SniperSystem::turn(Unit& soldier, float dx, float dy, uint64_t tick) {
    Scope& s = edit();
    const float per_count = 1.0f / (kScopeCountsPerRadian * s.zoom);
    s.pitch = std::clamp(s.pitch - dy * per_count, -kScopeMaxAngle, kScopeMaxAngle);
    const float yaw = s.yaw - dx * per_count;
    s.yaw = std::clamp(yaw, -kScopeMaxAngle, kScopeMaxAngle);
    if (yaw == s.yaw) return;
    s.body = wrap_angle(s.body + yaw - s.yaw);
    soldier.yaw = s.body;
    soldier.draw_yaw.store(tick, units::Heading{soldier.yaw});
}

void SniperSystem::change_zoom(float by) {
    if (edit().run_up) return;
    edit().zoom = std::clamp(edit().zoom + by, kScopeMinZoom, kScopeMaxZoom);
}

vec2 SniperSystem::counts_to(const Unit& soldier, vec3 point) const {
    const vec3 way = point - muzzle(soldier);
    const float per_radian = kScopeCountsPerRadian * opened().zoom;
    return {-wrap_angle(std::atan2(way.y, way.x) - opened().body - opened().yaw) * per_radian,
            (opened().pitch - std::atan2(way.z, std::hypot(way.x, way.y))) * per_radian};
}

vec2 SniperSystem::hand_motion(const Unit& soldier) {
    const float share = 1.0f / static_cast<float>(hand_.ticks);
    --hand_.ticks;
    if (!hand_.at) return hand_.counts;
    const vec2 all = counts_to(soldier, *hand_.at);
    return {all.x * share, all.y * share};
}

void SniperSystem::steer(UnitList& units, const ScopeInput& in, uint64_t tick) {
    Unit* u = scope_ ? units.find(scope_->unit) : nullptr;
    if (!u) return;
    if (in.leave) return close(units);
    float dx = static_cast<float>(in.dx), dy = static_cast<float>(in.dy);
    if (hand_.ticks > 0) {
        const vec2 by = hand_motion(*u);
        dx += by.x;
        dy += by.y;
    }
    if (dx != 0.0f || dy != 0.0f) turn(*u, dx, dy, tick);
    if (in.wheel != 0) change_zoom(in.wheel > 0 ? kScopeWheelStep : -kScopeWheelStep);
    if (in.zoom_out) change_zoom(-kScopeKeyStep);
    if (in.zoom_in) change_zoom(kScopeKeyStep);
    if (in.shoot) shot_wanted_ = true;
}

void SniperSystem::take_commands(UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0 || e.a != kSpecialSnipe) return;
        if (!open(units, e.unit)) log::info("sniper: unit %u cannot open a scope", e.unit);
    });
}

SniperRifle::Hit SniperSystem::line(const UnitList& units, const Unit& soldier) const {
    const vec3 from = muzzle(soldier);
    return rifle_.first_hit(units, {soldier.id, from, from + direction() * kScopeRange});
}

void SniperSystem::shoot(Unit& soldier, const Step& step) {
    if (!rifle_.ready(soldier)) return;
    const SniperRifle::Hit hit = line(step.units, soldier);
    Unit* target = step.units.find(hit.unit);
    if (target && target->side == soldier.side) return;
    const vec3 from = muzzle(soldier);
    const int shot_sound = soldier.cloaked ? kScopeCloakedShotSound : kScopeShotSound;
    if (sound_) sound_(shot_sound + (rng_.next() % 2 == 0 ? 1 : 0), from);
    rifle_.spend_round(soldier, step.events, from, step.tick);
    ++shots_;
    projectiles_.add_visual({ShotVisualKind::Tracer, from, hit.at, step.tick, kTracerTicks});
    projectiles_.add_visual({ShotVisualKind::SniperHit, hit.at, hit.at, step.tick, kImpactTicks});
    if (!target) return;
    ++hits_;
    if (hit.head) ++heads_;
    const DamageResult r = projectiles_.apply_damage(
        step.units, step.events, kSniperRifleType, soldier.id, from, *target, 0.0f, hit.at, direction(),
        static_cast<float>(step.seconds), step.tick, hit.head ? kScopeHeadFactor : 1.0f);
    log::info("sniper: unit %u hits unit %u (type %d)%s, damage %.0f, health left %.0f", soldier.id, target->id,
              target->type, hit.head ? " in the head" : "", static_cast<double>(-r.d_health),
              static_cast<double>(target->health));
}

void SniperSystem::close_box(double seconds) {
    const float share = static_cast<float>(seconds);
    Scope& s = edit();
    if (!s.box) return;
    s.box->x += kScopeBoxPerSecond * share;
    s.box->y += kScopeBoxDownPerSecond * share;
    if (s.box->x < kHalf) return;
    s.box.reset();
    s.locked = true;
    s.glow = kScopeGlowSeconds;
}

void SniperSystem::track(const Unit& soldier, const Step& step) {
    Scope& s = edit();
    const SniperRifle::Hit hit = line(step.units, soldier);
    s.aim = hit.at;
    const Unit* target = step.units.find(hit.unit);
    const UnitId id = target && target->side != soldier.side ? target->id : units::kNoUnit;
    s.crosshair = id != units::kNoUnit && id == s.target ? Crosshair::Enemy : Crosshair::Idle;
    if (s.crosshair == Crosshair::Idle) {
        s.target = id;
        s.steady = s.glow = 0.0;
        s.locked = false;
        s.box.reset();
        return;
    }
    if (s.box) return close_box(step.seconds);
    if (s.locked) {
        s.glow = std::max(s.glow - step.seconds, 0.0);
        return;
    }
    s.steady += step.seconds;
    if (s.steady > kScopeLockSeconds) s.box = vec2{};
}

void SniperSystem::tick(const Step& step) {
    last_units_ = &step.units;
    take_commands(step.units, step.events);
    if (!scope_) return;
    Unit* u = step.units.find(scope_->unit);
    if (!can_open(u)) return close(step.units);  // dead, gone or taken over by a script
    if (scope_->run_up) {
        scope_->zoom += kScopeRunUpPerSecond * static_cast<float>(step.seconds);
        scope_->run_up = scope_->zoom < kScopeRunUpZoom;
        if (!scope_->run_up) scope_->zoom = kScopeRunUpZoom;
    }
    if (shot_wanted_) shoot(*u, step);
    shot_wanted_ = false;
    track(*u, step);
}

std::vector<std::string> SniperSystem::debug_lines() const {
    std::vector<std::string> out = {std::string("scope: ") + (scope_ ? "open" : "closed"),
                                    "scope_shots: " + std::to_string(shots_), "scope_hits: " + std::to_string(hits_),
                                    "scope_heads: " + std::to_string(heads_)};
    if (!scope_ || !last_units_) return out;
    char buf[200];
    const SniperRifle::Clip c = clip(*last_units_);
    std::snprintf(buf, sizeof buf, "scope_view: unit=%u zoom=%.2f heading=%.1f pitch=%.1f rounds=%d/%d", scope_->unit,
                  static_cast<double>(scope_->zoom), static_cast<double>((scope_->body + scope_->yaw) / kDegree),
                  static_cast<double>(scope_->pitch / kDegree), c.rounds, c.size);
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "scope_target: %u at=%.1f,%.1f,%.1f", scope_->target,
                  static_cast<double>(scope_->aim.x), static_cast<double>(scope_->aim.y),
                  static_cast<double>(scope_->aim.z));
    out.emplace_back(buf);
    return out;
}

std::optional<vec3> SniperSystem::point_of(const std::string& word) const {
    constexpr std::string_view kUnit = "unit:";
    if (word.starts_with(kUnit)) {
        const std::string name = word.substr(kUnit.size());
        std::optional<vec3> at;
        last_units_->for_each([&](const Unit& u) {
            if (at || !u.alive() || (std::to_string(u.id) != name && !files::iequals(u.label, name))) return;
            at = u.position + vec3{0.0f, 0.0f, u.height * kHalf};
        });
        return at;
    }
    const std::vector<std::string_view> parts = text::split(word, ',');
    vec3 p;
    if (parts.size() != 3 || !text::parse_float(parts[0], p.x) || !text::parse_float(parts[1], p.y) ||
        !text::parse_float(parts[2], p.z))
        return std::nullopt;
    return p;
}

// Motion of a player's hand, spread over some ticks: counts, or as many as it takes to bring a point into the
// crosshair.
debug::Outcome SniperSystem::look(const debug::Args& args, debug::Output& out) {
    const std::string usage = "look DX,DY|unit:ID|unit:LABEL|X,Y,Z [TICKS]";
    if (args.empty() || args.size() > 2) return debug::Outcome::failed(usage);
    const std::optional<int> ticks = args.size() == 2 ? args.integer(1) : std::optional(kLookTicks);
    if (!ticks || *ticks < 1 || *ticks > kMaxLookTicks) return debug::Outcome::failed(usage);
    const std::optional<Eye> from = last_units_ ? eye(*last_units_) : std::nullopt;
    if (!from) {
        out.line("scope: closed");
        return debug::Outcome::done();
    }
    Hand hand;
    hand.ticks = *ticks;
    vec2 all;
    if (const auto counts = args.point(0)) {
        const float share = 1.0f / static_cast<float>(*ticks);
        all = {static_cast<float>(counts->x), static_cast<float>(counts->y)};
        hand.counts = {all.x * share, all.y * share};
    } else if (hand.at = point_of(args[0]); hand.at) {
        all = counts_to(*last_units_->find(opened().unit), *hand.at);
    } else {
        return debug::Outcome::failed("look: " + args[0] + " not found, " + usage);
    }
    hand_ = hand;
    out.print("look: %.0f,%.0f in %d ticks", static_cast<double>(all.x), static_cast<double>(all.y), *ticks);
    return debug::Outcome::done();
}

void SniperSystem::register_debug(debug::Registry& registry) {
    reg_scope_ = debug::Registration(
        registry, registry.add("scope", "scope: sniper scope, aim, target, rounds, shots and hits (read only)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
    reg_look_ = debug::Registration(
        registry,
        registry.add("look",
                     "look DX,DY|unit:ID|unit:LABEL|X,Y,Z [TICKS]: move the mouse in the open sniper scope by "
                     "counts or onto a unit or point",
                     [this](const debug::Args& a, debug::Output& out) { return look(a, out); }));
}

}  // namespace restta::game
