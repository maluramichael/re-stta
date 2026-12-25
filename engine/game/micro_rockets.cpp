// Micro rockets of the Marauder suits, see micro_rockets.h.
#include "game/micro_rockets.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using units::kNoUnit;
using units::OrderKind;
using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr float kTiny = 1e-4f;

bool can_fire(const Unit* u) {
    return u && u->alive() && u->side == units::Side::Human && !u->has(units::UnitScripted) && fires_rockets(u->type);
}

vec3 aim_point(const Unit& u) {
    return u.position + vec3{0.0f, 0.0f, u.height * 0.5f};
}

// spawn_effect_1313_4554e0 and message 0x213: cubic Bezier curve.
vec3 on_curve(const MicroRocketSystem::Rocket& r, vec3 target, float t) {
    const float s = 1.0f - t;
    return r.start * (s * s * s) + r.pull_start * (3.0f * s * s * t) + r.pull_end * (3.0f * s * t * t) +
           target * (t * t * t);
}

UnitId enemy_at(const UnitList& units, vec3 point) {
    UnitId best = kNoUnit;
    float best_distance = kMicroRocketSnap;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || units::allegiance(u) != units::Side::Computer || u.has(units::UnitHidden)) return;
        const float d = length(u.position - point);
        if (d < best_distance) {
            best = u.id;
            best_distance = d;
        }
    });
    return best;
}

}  // namespace

MicroRocketSystem::MicroRocketSystem(MsvcRand& rng, const MicroRocketSpecs& specs) : rng_(rng), specs_(specs) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

int MicroRocketSystem::left(const Unit& soldier) const {
    if (!fires_rockets(soldier.type)) return 0;
    const auto it = spent_.find(soldier.id);
    return specs_.salvos - (it == spent_.end() ? 0 : it->second);
}

int MicroRocketSystem::refill(UnitId soldier, float& stock) {
    const auto it = spent_.find(soldier);
    if (it == spent_.end() || !(specs_.pack_price > 0.0f)) return 0;
    const int packs = std::min(it->second, static_cast<int>(stock / specs_.pack_price));
    if (packs <= 0) return 0;
    it->second -= packs;
    stock -= static_cast<float>(packs) * specs_.pack_price;
    log::info("rockets: unit %u refilled with %d packs", soldier, packs);
    return packs;
}

int MicroRocketSystem::order(UnitList& units, const std::vector<UnitId>& actors, vec3 point, UnitId target) {
    ++serial_;
    int n = 0;
    for (const UnitId id : actors) {
        Unit* u = units.find(id);
        if (!can_fire(u) || left(*u) <= 0 || id == target) continue;
        units::UnitOrder o;
        o.kind = OrderKind::MicroRockets;
        o.point = point;
        o.target = target;
        o.serial = serial_;
        u->order = o;
        u->target = kNoUnit;
        ++n;
    }
    return n;
}

void MicroRocketSystem::take_commands(UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0 || e.a != kSpecialMicroRockets) return;
        std::vector<UnitId> actors = units.selected();
        if (e.unit != kNoUnit && std::find(actors.begin(), actors.end(), e.unit) == actors.end()) actors = {e.unit};
        const UnitId target = e.other != kNoUnit ? e.other : enemy_at(units, e.pos);
        const Unit* t = units.find(target);
        const int n = order(units, actors, t ? t->position : e.pos, t ? target : kNoUnit);
        log::info("rockets: %d soldiers ordered to fire at unit %u", n, t ? target : kNoUnit);
    });
}

void MicroRocketSystem::aim(Unit& soldier, const Step& step) {
    if (soldier.order.kind != OrderKind::MicroRockets || !soldier.alive()) return;
    const Unit* t = soldier.order.target == kNoUnit ? nullptr : step.units.find(soldier.order.target);
    const bool lost = soldier.order.target != kNoUnit && (!t || !t->alive());
    if (lost || left(soldier) <= 0) {
        soldier.order = units::UnitOrder{};
        return;
    }
    const vec3 target = t ? aim_point(*t) : soldier.order.point;
    // The same test as MovementSystem::approach_target, so that he never stands short of a shot.
    if (units::distance_xy(soldier.position, t ? t->position : soldier.order.point) > specs_.reach) return;
    const vec3 way = target - soldier.position;
    if (std::hypot(way.x, way.y) > kTiny) {
        soldier.yaw = std::atan2(way.y, way.x);
        soldier.draw_yaw.store(step.tick, units::Heading{soldier.yaw});
    }
    fire(soldier, target);
    ++spent_[soldier.id];
    soldier.order = units::UnitOrder{};
    log::info("rockets: unit %u fired %d rockets, %d salvos left", soldier.id, rockets_per_salvo(soldier.type),
              left(soldier));
}

float MicroRocketSystem::random_step(int range, float scale, float base) {
    return static_cast<float>(rng_.next() % range) * scale + base;
}

void MicroRocketSystem::fire(const Unit& soldier, vec3 target) {
    const int count = rockets_per_salvo(soldier.type);
    const vec3 forward{std::cos(soldier.yaw), std::sin(soldier.yaw), 0.0f};
    const vec3 right{forward.y, -forward.x, 0.0f};
    const std::array<vec3, 2>& launchers = count == 10 ? kMicroRocketLaunchers0 : kMicroRocketLaunchers1;
    std::array<vec3, 2> muzzle;
    for (size_t i = 0; i < muzzle.size(); ++i)
        muzzle[i] =
            soldier.position + right * launchers[i].x + forward * launchers[i].y + vec3{0.0f, 0.0f, launchers[i].z};
    Salvo s;
    s.owner = soldier.id;
    s.target = target;
    s.duration = std::max(length(target - muzzle[0]) / kMicroRocketSpeed, kTiny);
    for (int i = 0; i < count; ++i) {
        Rocket r;
        r.start = r.position = muzzle[i > count / 2 ? 1 : 0];
        r.draw_position.reset(r.position);
        const vec3 way = target - r.start;
        // Three offsets of the second control point, then the two shares of the way. The factor of the offsets is
        // negative, so the third one bends the curve downwards.
        const float x = random_step(200, 1.0f / 30.0f, -100.0f / 30.0f);
        const float y = random_step(200, 1.0f / 30.0f, -100.0f / 30.0f);
        const float z = random_step(200, 1.0f / 30.0f, 0.0f);
        r.pull_start = r.start + way * random_step(20, 0.01f, 0.01f);
        const float k = -random_step(80, 0.01f, 0.6f);
        r.pull_end = r.start + way * random_step(80, 0.01f, 0.2f) + vec3{x, y, z} * k;
        s.rockets.push_back(std::move(r));
    }
    salvos_.push_back(std::move(s));
    if (hooks_.sound) hooks_.sound(kMicroRocketLaunchSound, soldier.position);
}

void MicroRocketSystem::explode(const Salvo& salvo, vec3 at, const Step& step) {
    ++explosions_;
    if (hooks_.explosion) hooks_.explosion(at, kMicroRocketBlastSize, step.tick);
    if (!hooks_.damage) return;
    std::vector<AreaHit> hits;
    step.units.for_each([&](const Unit& u) {
        if (!u.alive() || u.has(units::UnitHidden) || (hooks_.targetable && !hooks_.targetable(u))) return;
        const vec3 d = u.position + vec3{0.0f, 0.0f, kMicroRocketAimLift} - at;
        const float distance = length(d);
        if (distance >= specs_.blast + u.radius) return;
        AreaHit h;
        h.target = u.id;
        h.owner = salvo.owner;
        h.source = kMicroRocketType;
        h.center = at;
        h.distance = std::sqrt(distance);
        if (distance > kTiny) h.direction = d / distance;
        hits.push_back(h);
    });
    for (const AreaHit& h : hits) hooks_.damage(step.units, step.events, h, step.tick);
}

// Is the salvo used up after this step?
bool MicroRocketSystem::fly(Salvo& salvo, const Step& step) {
    salvo.t += static_cast<float>(step.seconds) / salvo.duration;
    if (salvo.t > 1.0f) salvo.t = kMicroRocketOvershoot;
    int flying = 0;
    for (Rocket& r : salvo.rockets) {
        if (!r.flying) continue;
        const vec3 from = r.position;
        r.trail.insert(r.trail.begin(), from);
        if (r.trail.size() > kMicroRocketTrail) r.trail.pop_back();
        r.position = on_curve(r, salvo.target, salvo.t);
        r.draw_position.store(step.tick, r.position);
        if (hooks_.blocked && hooks_.blocked(from, r.position)) {
            r.flying = false;
            explode(salvo, r.position, step);
            const size_t pick = static_cast<size_t>(rng_.next()) % kMicroRocketBlastSounds.size();
            if (hooks_.sound) hooks_.sound(kMicroRocketBlastSounds[pick], r.position);
            continue;
        }
        ++flying;
    }
    if (flying == 0) return true;
    if (salvo.t <= 1.0f) return false;
    for (int i = 0; i < flying; ++i) explode(salvo, salvo.target, step);
    if (hooks_.sound) hooks_.sound(kMicroRocketBlastSounds[1 + static_cast<size_t>(rng_.next() % 2)], salvo.target);
    return true;
}

void MicroRocketSystem::tick(const Step& step) {
    take_commands(step.units, step.events);
    step.units.for_each([&](Unit& u) { aim(u, step); });
    std::erase_if(salvos_, [&](Salvo& s) { return fly(s, step); });
}

std::vector<std::string> MicroRocketSystem::debug_lines() const {
    std::vector<std::string> out = {"salvos_flying: " + std::to_string(salvos_.size()),
                                    "rockets_exploded: " + std::to_string(explosions_)};
    for (const auto& [id, spent] : spent_)
        out.push_back("salvos_left: unit " + std::to_string(id) + " " + std::to_string(specs_.salvos - spent));
    char buf[160];
    for (const Salvo& s : salvos_) {
        std::snprintf(buf, sizeof buf, "salvo: owner=%u to=%.1f,%.1f,%.1f t=%.2f", s.owner,
                      static_cast<double>(s.target.x), static_cast<double>(s.target.y), static_cast<double>(s.target.z),
                      static_cast<double>(s.t));
        out.emplace_back(buf);
    }
    return out;
}

void MicroRocketSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(registry,
                               registry.add("salvos", "salvos: micro rockets in flight, exploded and left per soldier",
                                            [this](const debug::Args&, debug::Output& out) {
                                                for (const std::string& l : debug_lines()) out.line(l);
                                                return debug::Outcome::done();
                                            }));
}

}  // namespace restta::game
