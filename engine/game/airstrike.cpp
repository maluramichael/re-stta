// Air strike, see airstrike.h.
#include "game/airstrike.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr float kTiny = 1e-4f;

// slot_spawn_effects_45aa20: offset to the right and along the flight per fighter (0x55c3ec, 0x55c680, 0x55c310,
// 0x55c67c).
struct Slot {
    float right, along;
};
constexpr std::array<Slot, kAirstrikeFighters> kSlots = {
    {{0.0f, 0.0f}, {10.0f, -8.0f}, {-10.0f, -8.0f}, {20.0f, -16.0f}, {-20.0f, -16.0f}}};

// The selected lieutenant, for orders without a unit (debug command).
UnitId selected_leader(const UnitList& units) {
    for (const UnitId id : units.selected())
        if (const Unit* u = units.find(id); u && u->has(units::UnitLeader)) return id;
    return units::kNoUnit;
}

}  // namespace

void push_air_support(EventQueue& events, bool on) {
    events.push(EventKind::HudSpecialMode, units::kNoUnit, units::kNoUnit, kSpecialAirstrike, on ? 1 : 0);
}

AirstrikeSystem::AirstrikeSystem(MsvcRand& rng, int limit, float range) : rng_(rng), limit_(limit), range_(range) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

bool AirstrikeSystem::offered(const Unit& unit) const {
    return enabled_ && unit.alive() && unit.side == units::Side::Human && unit.has(units::UnitLeader);
}

bool AirstrikeSystem::order(const UnitList& units, UnitId caller, vec3 target) {
    const Unit* u = units.find(caller);
    if (!u || !ready(*u)) return false;
    ++used_;
    if (hooks_.sound) hooks_.sound(kAirstrikeCallSound, std::nullopt);

    Strike s;
    s.caller = caller;
    s.target = target;
    // Without a direction (target in the origin) the original would divide by 0; any direction will do.
    const float len = std::hypot(target.x, target.y);
    s.direction = len > kTiny ? vec3{target.x / len, target.y / len, 0.0f} : vec3{1.0f, 0.0f, 0.0f};
    s.floor = target.z + kAirstrikeHeight;
    const vec3 right{s.direction.y, -s.direction.x, 0.0f};
    const vec3 start =
        target - s.direction * (kAirstrikeSpeed * kAirstrikeApproach) + vec3{0.0f, 0.0f, kAirstrikeHeight};
    for (const Slot& slot : kSlots) {
        Fighter f;
        f.position = start + right * slot.right + s.direction * slot.along;
        f.draw_position.reset(f.position);
        f.sound = kAirstrikeEngineSound + rng_.next() % 3;
        s.fighters.push_back(f);
    }
    strikes_.push_back(std::move(s));
    log::info("airstrike: unit %u calls a strike on (%.1f, %.1f, %.1f), %d of %d used", caller,
              static_cast<double>(target.x), static_cast<double>(target.y), static_cast<double>(target.z), used_,
              limit_);
    return true;
}

void AirstrikeSystem::take_commands(const UnitList& units, EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.a != kSpecialAirstrike || e.b == 0) return;
        const UnitId caller = e.unit != units::kNoUnit ? e.unit : selected_leader(units);
        const Unit* at = units.find(e.other);
        if (!order(units, caller, at ? at->position : e.pos)) log::info("airstrike: order refused for unit %u", caller);
    });
}

void AirstrikeSystem::fly(Strike& s, float dt, uint64_t tick) const {
    for (Fighter& f : s.fighters) {
        const vec3 ahead = f.position + s.direction * kAirstrikeLookAhead;
        const std::optional<float> ground = hooks_.ground ? hooks_.ground(ahead.x, ahead.y) : std::nullopt;
        if (ground) s.floor = std::max(s.floor, *ground + kAirstrikeHeight);
        if (!ground || s.floor <= f.position.z)
            f.climb = 0.0f;
        else if (f.climb < kAirstrikeHeight)
            f.climb += dt * dt * kAirstrikeClimb;  // ORIGINAL: depends on the frame rate
        f.position = f.position + s.direction * (kAirstrikeSpeed * dt) + vec3{0.0f, 0.0f, f.climb * dt};
        f.draw_position.store(tick, f.position);
        if (hooks_.engine_sound) f.channel = hooks_.engine_sound(f.channel, f.sound, f.position);
    }
}

void AirstrikeSystem::end_flight(Strike& s) const {
    s.flying = false;
    for (Fighter& f : s.fighters)
        if (hooks_.engine_sound) f.channel = hooks_.engine_sound(f.channel, f.sound, std::nullopt);
}

float AirstrikeSystem::floor_below(vec3 from) const {
    // nearest_hit_42d320 straight down; 0 without a hit.
    if (hooks_.below)
        if (const std::optional<float> z = hooks_.below(from)) return *z;
    if (hooks_.ground)
        if (const std::optional<float> z = hooks_.ground(from.x, from.y)) return *z;
    return 0.0f;
}

void AirstrikeSystem::drop(Strike& s, float dt) {
    if (s.elapsed <= kAirstrikeApproach || s.drops >= kAirstrikeBombsPerFighter) return;
    s.drop_timer += static_cast<double>(dt);
    if (s.drop_timer <= static_cast<double>(kAirstrikeDropInterval)) return;
    s.drop_timer = 0.0;
    ++s.drops;
    for (const Fighter& f : s.fighters) {
        Bomb b;
        b.position = f.position;
        b.draw_position.reset(b.position);
        b.speed = -static_cast<float>(rng_.next() % 200) * 0.05f;
        b.floor = floor_below(b.position);
        s.bombs.push_back(b);
    }
}

void AirstrikeSystem::fall(const Step& step, Strike& s) {
    std::vector<vec3> hits;
    std::erase_if(s.bombs, [&](Bomb& b) {
        b.speed -= kAirstrikeGravity * step.dt;
        b.position.z += b.speed * step.dt;
        b.draw_position.store(step.tick, b.position);
        if (b.position.z >= b.floor) return false;
        hits.push_back({b.position.x, b.position.y, b.floor});
        return true;
    });
    for (const vec3& at : hits) explode(step, s.caller, at);
}

void AirstrikeSystem::explode(const Step& step, UnitId caller, vec3 at) {
    ++impacts_;
    std::vector<AirstrikeHit> hits;
    step.units.for_each([&](const Unit& u) {
        if (!u.alive() || u.has(units::UnitHidden) || (hooks_.targetable && !hooks_.targetable(u))) return;
        const vec3 d = u.position + vec3{0.0f, 0.0f, kAirstrikeTargetHeight} - at;
        AirstrikeHit h;
        h.target = u.id;
        h.caller = caller;
        h.center = at;
        h.distance = length(d);
        if (h.distance > range_) return;
        if (h.distance > kTiny) h.direction = d / h.distance;
        hits.push_back(h);
    });
    // Collected first: the damage may change the list of units.
    if (hooks_.damage)
        for (const AirstrikeHit& h : hits) hooks_.damage(step.units, step.events, h, step.tick);
    const size_t pick = static_cast<size_t>(rng_.next()) % kAirstrikeImpactSounds.size();
    if (hooks_.sound) hooks_.sound(kAirstrikeImpactSounds[pick], at);
    const float size = kAirstrikeBlastSize * (1.0f + static_cast<float>(rng_.next() % 100) * 0.01f);
    const float lift = 2.0f * (1.0f + static_cast<float>(rng_.next() % 100) * 0.01f);
    if (hooks_.explosion) hooks_.explosion(at + vec3{0.0f, 0.0f, lift}, size, step.tick);
}

void AirstrikeSystem::tick(UnitList& units, EventQueue& events, float dt, uint64_t tick) {
    take_commands(units, events);
    const Step step{units, events, dt, tick};
    for (Strike& s : strikes_) {
        s.elapsed += dt;
        if (s.flying) fly(s, dt, tick);
        fall(step, s);
        if (s.flying) drop(s, dt);
        if (s.flying && s.elapsed > kAirstrikeFlight) end_flight(s);
    }
    std::erase_if(strikes_, [](const Strike& s) { return !s.flying && s.bombs.empty(); });
}

std::vector<std::string> AirstrikeSystem::debug_lines() const {
    std::vector<std::string> out = {
        std::string("airstrike_enabled: ") + (enabled_ ? "yes" : "no"), "airstrike_limit: " + std::to_string(limit_),
        "airstrike_used: " + std::to_string(used_), "airstrike_impacts: " + std::to_string(impacts_),
        "airstrike_active: " + std::to_string(strikes_.size())};
    char buf[200];
    for (const Strike& s : strikes_) {
        const vec3 p = s.fighters.front().position;
        std::snprintf(buf, sizeof buf, "airstrike: caller=%u target=%.1f,%.1f time=%.2f lead=%.1f,%.1f,%.1f bombs=%zu",
                      s.caller, static_cast<double>(s.target.x), static_cast<double>(s.target.y),
                      static_cast<double>(s.elapsed), static_cast<double>(p.x), static_cast<double>(p.y),
                      static_cast<double>(p.z), s.bombs.size());
        out.emplace_back(buf);
    }
    return out;
}

void AirstrikeSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("airstrikes", "airstrikes: limit, used and running air strikes of the mission",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game
