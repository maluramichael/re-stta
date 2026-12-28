// Mines of the Combat Engineer, see mines.h.
#include "game/mines.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using units::OrderKind;
using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr float kTiny = 1e-4f;
constexpr float kRayLift = 30.0f;  // start of the ray down over the landing point

bool can_work(const Unit* u) {
    return u && u->alive() && u->side == units::Side::Human && !u->has(units::UnitScripted) && lays_mines(u->type);
}

vec3 throw_direction(const Unit& engineer, vec3 point) {
    const vec3 d{point.x - engineer.position.x, point.y - engineer.position.y, 0.0f};
    const float len = std::hypot(d.x, d.y);
    if (len < 1.0f) return {std::cos(engineer.yaw), std::sin(engineer.yaw), 0.0f};
    return d / len;
}

}  // namespace

float mine_throw_reach(float range) {
    return std::sqrt(std::max(range * range - 1.0f, 0.0f));
}

MineSystem::MineSystem(MsvcRand& rng, const MineSpecs& specs) : rng_(rng), specs_(specs) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

int MineSystem::left(UnitId engineer) const {
    const auto it = layers_.find(engineer);
    return it == layers_.end() ? specs_.supply : it->second.left;
}

int MineSystem::refill(UnitId engineer, float& stock) {
    const auto it = layers_.find(engineer);
    if (it == layers_.end() || specs_.clip <= 0 || !(specs_.clip_price > 0.0f)) return 0;
    int& left = it->second.left;
    const int missing = (specs_.supply - left + specs_.clip - 1) / specs_.clip;  // a partly used magazine counts
    const int clips = std::min(missing, static_cast<int>(stock / specs_.clip_price));
    if (clips <= 0) return 0;
    left = std::min(specs_.supply, left + clips * specs_.clip);
    stock -= static_cast<float>(clips) * specs_.clip_price;
    log::info("mines: unit %u refilled with %d magazines, %d left", engineer, clips, left);
    return clips;
}

int MineSystem::order_lay(UnitList& units, const std::vector<UnitId>& actors, vec3 point) {
    ++serial_;
    int n = 0;
    for (const UnitId id : actors) {
        Unit* u = units.find(id);
        if (!can_work(u) || left(id) < specs_.per_throw) continue;
        units::UnitOrder o;
        o.kind = OrderKind::LayMines;
        o.point = point;
        o.serial = serial_;
        u->order = o;
        u->target = units::kNoUnit;
        ++n;
    }
    return n;
}

int MineSystem::detonate(const UnitList& units, const std::vector<UnitId>& actors) {
    int n = 0;
    for (const UnitId id : actors) {
        if (!can_work(units.find(id))) continue;
        for (Mine& m : mines_) {
            if (m.owner != id || m.fuse) continue;
            m.fuse = (rng_.next() % 1000 + 100) * 0.001;
            ++n;
        }
    }
    return n;
}

void MineSystem::take_commands(UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0) return;
        if (e.a != kSpecialLayMines && e.a != kSpecialDetonateMines) return;
        std::vector<UnitId> actors = units.selected();
        if (e.unit != units::kNoUnit && std::find(actors.begin(), actors.end(), e.unit) == actors.end())
            actors = {e.unit};
        if (e.a == kSpecialLayMines) {
            const int n = order_lay(units, actors, e.pos);
            log::info("mines: %d engineers lay at (%.1f, %.1f)", n, static_cast<double>(e.pos.x),
                      static_cast<double>(e.pos.y));
        } else {
            log::info("mines: %d set to detonate", detonate(units, actors));
        }
    });
}

void MineSystem::work(Unit& engineer, const Step& step) {
    if (!lays_mines(engineer.type)) return;
    Layer& layer = layers_.try_emplace(engineer.id, Layer{specs_.supply, 0.0}).first->second;
    layer.wait = std::max(layer.wait - step.seconds, 0.0);
    if (engineer.order.kind != OrderKind::LayMines || !engineer.alive()) return;
    if (layer.left < specs_.per_throw) {  // used up since the order came
        engineer.order = units::UnitOrder{};
        return;
    }
    const vec3 point = engineer.order.point;
    if (units::distance_xy(engineer.position, point) > mine_throw_reach(specs_.throw_range)) return;
    const vec3 dir = throw_direction(engineer, point);
    engineer.yaw = std::atan2(dir.y, dir.x);
    engineer.draw_yaw.store(step.tick, units::Heading{engineer.yaw});
    if (layer.wait > 0.0) return;
    throw_line(engineer, point);
    layer.left -= specs_.per_throw;
    layer.wait = static_cast<double>(specs_.interval);
    engineer.order = units::UnitOrder{};
    log::info("mines: unit %u laid %d, %d left", engineer.id, specs_.per_throw, layer.left);
}

void MineSystem::throw_line(const Unit& engineer, vec3 point) {
    const vec3 dir = throw_direction(engineer, point);
    const vec3 across{dir.y, -dir.x, 0.0f};
    const float gap = specs_.line_width / static_cast<float>(specs_.per_throw);
    for (int i = 0; i < specs_.per_throw; ++i) {
        const float side = gap * static_cast<float>(i) - specs_.line_width * 0.5f;
        const float along = static_cast<float>(rng_.next() % 100) * specs_.scatter * 0.01f;
        vec3 at = point + across * side + dir * along;
        if (hooks_.below)
            if (const std::optional<float> z = hooks_.below({at.x, at.y, point.z + kRayLift})) at.z = *z;
        at.z += kMineLift;
        Mine m;
        m.owner = engineer.id;
        m.start = m.position = engineer.position;
        m.draw_position.reset(m.position);
        const vec3 way = at - m.start;
        m.duration = std::max(std::hypot(way.x, way.y) * kMineSecondsPerMeter, kTiny);
        m.velocity = way / m.duration;
        m.velocity.z += kMineHalfGravity * m.duration;
        mines_.push_back(m);
        if (hooks_.sound) hooks_.sound(kMineThrowSound, engineer.position);
    }
}

void MineSystem::land_or_fly(Mine& mine, const Step& step) const {
    mine.elapsed += static_cast<float>(step.seconds);
    const float t = std::min(mine.elapsed, mine.duration);
    mine.position = mine.start + mine.velocity * t - vec3{0.0f, 0.0f, kMineHalfGravity * t * t};
    mine.draw_position.store(step.tick, mine.position);
    if (mine.elapsed <= mine.duration) return;
    mine.armed = true;
    if (hooks_.sound) hooks_.sound(kMineLandSound, mine.position);
}

std::vector<MineHit> MineSystem::reached(const UnitList& units, const Mine& mine, float limit) const {
    std::vector<MineHit> hits;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || u.has(units::UnitHidden) || (hooks_.targetable && !hooks_.targetable(u))) return;
        const vec3 d = u.position - mine.position;
        const float distance = length(d);
        if (distance >= std::min(limit, specs_.range + u.radius)) return;
        MineHit h;
        h.target = u.id;
        h.owner = mine.owner;
        h.center = mine.position;
        h.distance = distance;
        if (distance > kTiny) h.direction = d / distance;
        hits.push_back(h);
    });
    return hits;
}

void MineSystem::explode(const Mine& mine, const std::vector<MineHit>& hits, const Step& step) {
    ++explosions_;
    blasts_.push_back({mine.position, step.tick});
    if (hooks_.damage && step.units.find(mine.owner))
        for (const MineHit& h : hits) hooks_.damage(step.units, step.events, h, step.tick);
    const size_t pick = static_cast<size_t>(rng_.next()) % kMineBlastSounds.size();
    if (hooks_.sound) hooks_.sound(kMineBlastSounds[pick], mine.position);
    log::info("mines: mine of unit %u explodes at (%.1f, %.1f), %zu hit", mine.owner,
              static_cast<double>(mine.position.x), static_cast<double>(mine.position.y), hits.size());
}

// Is the mine used up after this step?
bool MineSystem::goes_off(Mine& mine, const Step& step) {
    if (mine.fuse) *mine.fuse -= step.seconds;
    if (!mine.armed) {
        land_or_fly(mine, step);
        return false;
    }
    const bool fused = mine.fuse && *mine.fuse <= 0.0;
    std::vector<MineHit> hits = reached(step.units, mine, specs_.range * specs_.trigger);
    if (hits.empty() && !fused) {
        mine.blink += step.seconds;
        if (mine.blink > kMineBlinkSeconds) {
            mine.blink = 0.0;
            mine.blink_tick = step.tick;
        }
        return false;
    }
    if (hits.empty()) hits = reached(step.units, mine, specs_.range * 2.0f);
    explode(mine, hits, step);
    return true;
}

void MineSystem::tick(const Step& step) {
    take_commands(step.units, step.events);
    step.units.for_each([&](Unit& u) { work(u, step); });
    std::erase_if(blasts_, [&](const Blast& b) { return step.tick >= b.tick + kMineBlastTicks; });
    std::erase_if(mines_, [&](Mine& m) { return goes_off(m, step); });
}

std::vector<std::string> MineSystem::debug_lines() const {
    std::vector<std::string> out = {"mines_out: " + std::to_string(mines_.size()),
                                    "mines_exploded: " + std::to_string(explosions_)};
    for (const auto& [id, layer] : layers_)
        out.push_back("mines_left: unit " + std::to_string(id) + " " + std::to_string(layer.left));
    char buf[160];
    for (const Mine& m : mines_) {
        const char* state = "flying";
        if (m.armed) state = m.fuse ? "fused" : "armed";
        std::snprintf(buf, sizeof buf, "mine: owner=%u at=%.1f,%.1f,%.1f %s", m.owner,
                      static_cast<double>(m.position.x), static_cast<double>(m.position.y),
                      static_cast<double>(m.position.z), state);
        out.emplace_back(buf);
    }
    return out;
}

void MineSystem::register_debug(debug::Registry& registry) {
    reg_ =
        debug::Registration(registry, registry.add("minefield", "minefield: mines laid, left per engineer and exploded",
                                                   [this](const debug::Args&, debug::Output& out) {
                                                       for (const std::string& l : debug_lines()) out.line(l);
                                                       return debug::Outcome::done();
                                                   }));
}

}  // namespace restta::game
