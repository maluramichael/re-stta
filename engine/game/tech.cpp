// Tech items, see tech.h.
#include "game/tech.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr float kTickSeconds = 1.0f / 30.0f;  // the logic ticks at a fixed 30 Hz

float plane_distance(vec3 a, vec3 b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

}  // namespace

TechBonus tech_bonus(units::TypeId first, units::TypeId second, const units::AttrTable& attr) {
    TechBonus bonus;
    for (const units::TypeId t : {first, second}) {
        if (t < 0xcc || t > 0xcf) continue;  // targeting systems 204, 205 and binoculars 206, 207
        if (const units::AttrRecord* r = attr.find(t)) {
            bonus.acc += r->stats.acc;
            bonus.range += r->stats.range;
        }
    }
    return bonus;
}

TechBonus tech_bonus(const units::Soldier& s, const units::EquipmentRules* equipment, const units::AttrTable& attr) {
    TechBonus sum;
    for (const int place : units::kDevicePlaceOrder) {
        const TechBonus one = tech_bonus(units::item_in_use(s, place, equipment), units::kNoType, attr);
        sum.acc += one.acc;
        sum.range += one.range;
    }
    return sum;
}

void TechSystem::tick(UnitList& units, EventQueue& events, uint64_t tick) {
    std::vector<GameEvent> commands;
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind == EventKind::TechCommand) commands.push_back(e);
    });
    for (const GameEvent& e : commands) command(units, events, e);
    use_ordered(units, events, tick);
    act_gas(units, events, tick);
}

void TechSystem::command(UnitList& units, EventQueue& events, const GameEvent& e) {
    Unit* u = units.find(e.unit);
    if (!u || !u->alive() || !tech_ready(*u, e.a)) return;
    units::TechSlot& slot = u->tech[static_cast<size_t>(e.a)];
    if (is_booster(slot.type)) {
        const units::AttrRecord* r = attr_.find(slot.type);
        const float percent = r ? r->stats.hp : 0.0f;
        u->health = std::min(u->max_health, u->health + u->max_health * percent * 0.01f);  // 0x55c370
        slot.used = true;
        events.push(EventKind::TechUsed, u->id, units::kNoUnit, slot.type);
        log::info("Booster %d: Einheit %u auf %.1f von %.1f", slot.type, u->id, static_cast<double>(u->health),
                  static_cast<double>(u->max_health));
        return;
    }
    const bool gas = slot.type == kNerveGasType;
    if (gas && !(hooks_.open_hole && hooks_.open_hole(e.other))) return;  // only an open bug hole
    units::UnitOrder o;
    o.kind = units::OrderKind::UseTech;
    o.point = e.pos;
    o.target = gas ? e.other : units::kNoUnit;
    o.serial = static_cast<uint32_t>(e.b);
    o.tech_slot = e.a;
    u->order = o;
    events.push(EventKind::OrderIssued, u->id, o.target, static_cast<int32_t>(o.kind), e.b);
}

void TechSystem::use_ordered(UnitList& units, EventQueue& events, uint64_t tick) {
    std::vector<UnitId> users;
    units.for_each([&](const Unit& u) {
        if (u.alive() && u.order.kind == units::OrderKind::UseTech) users.push_back(u.id);
    });
    for (const UnitId id : users) {
        Unit* u = units.find(id);
        const int slot = u->order.tech_slot;
        const Unit* hole = units.find(u->order.target);
        bool drop = !tech_ready(*u, slot);
        const bool gas = !drop && u->tech[static_cast<size_t>(slot)].type == kNerveGasType;
        if (gas && !(hole && hooks_.open_hole && hooks_.open_hole(hole->id))) drop = true;
        if (!drop) {
            const vec3 goal = gas ? hole->position : u->order.point;
            if (plane_distance(goal, u->position) > tech_reach(*u)) continue;  // still on the way
            if (gas) {
                u->tech[static_cast<size_t>(slot)].used = true;
                events.push(EventKind::TechUsed, u->id, units::kNoUnit, kNerveGasType);
                throw_gas(*u, *hole);
            } else {
                (void)nova_.lay(units, events, id, tick);
            }
        }
        if (Unit* done = units.find(id)) {
            done->order.kind = units::OrderKind::None;
            done->order.target = units::kNoUnit;
        }
    }
}

void TechSystem::throw_gas(const Unit& thrower, const Unit& hole) {
    Gas g;
    g.owner = thrower.id;
    g.hole = hole.id;
    g.from = thrower.position + vec3{0.0f, 0.0f, kGasLaunchHeight};
    const vec3 d = hole.position - g.from;
    const float flight = std::max(plane_distance(hole.position, g.from) / kGasSpeed, kTickSeconds);
    g.flight = flight;
    g.velocity = {d.x / flight, d.y / flight, d.z / flight + kGasGravity * flight};  // launch_vel_464180
    g.position = g.from;
    gas_.push_back(g);
    log::info("Nervengas: Einheit %u wirft auf Loch %u, Flug %.2f s", thrower.id, hole.id, g.flight);
}

void TechSystem::act_gas(UnitList& units, EventQueue& events, uint64_t tick) {
    const units::AttrRecord* record = attr_.find(kNerveGasType);
    const float radius = record ? record->stats.range : 0.0f;
    std::erase_if(gas_, [&](Gas& g) {
        if (!g.landed) {
            g.time = std::min(g.time + kTickSeconds, g.flight);
            const auto time = static_cast<float>(g.time);
            g.position = g.from + g.velocity * time;
            g.position.z -= kGasGravity * time * time;
            if (g.time < g.flight) return false;
            const Unit* hole = units.find(g.hole);
            if (!hole) return true;
            g.landed = true;
            g.position = hole->position;
            if (hooks_.close_hole) hooks_.close_hole(g.hole, g.owner);
            if (hooks_.sound) hooks_.sound(kGasSound, g.position);
            log::info("Nervengas: Loch %u geschlossen", g.hole);
            return false;
        }
        if (!units.find(g.hole)) return true;
        std::vector<AreaHit> hits;
        units.for_each([&](const Unit& u) {
            if (!u.alive() || u.has(units::UnitHidden) || length(u.position - g.position) > radius) return;
            AreaHit h;
            h.target = u.id;
            h.owner = g.owner;
            h.center = g.position;
            h.source = kNerveGasType;
            hits.push_back(h);  // distance 0 as in grid_in_range_4641f0
        });
        if (hooks_.damage)
            for (const AreaHit& h : hits) hooks_.damage(units, events, h, tick);
        return false;
    });
}

}  // namespace restta::game
