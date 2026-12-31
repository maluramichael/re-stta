// The order Artillery: one shot of the weapon in hand at a point of the ground (docs/engine/attack-ground.md).
//
// Read in the original (Nvidia build): the click is command 0x20 of command_buttons_update_4a98f0, key F or the middle
// mouse button. Beside an enemy it sends the attack 0x264, else 0x265 with the point, both with flag 4;
// dispatch_248_entries_42b3f0 decides who takes it. unit_command_update_424f70 (case 2) and move_to_point_step_424940
// carry it out.
#include "game/ground_target.h"
#include "game/weapons.h"
#include "game/weapons_internal.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

using namespace units;

namespace {

constexpr float kWalkOn = 0.1f;        // m, as for an attack without a line of sight
constexpr float kReachMargin = 0.05f;  // m, the movement stops inside the range, not on its edge

vec3 aim_of(const UnitOrder& order) {
    return order.point + vec3{0.0f, 0.0f, kGroundAimLift};
}

bool takes_orders(const Unit* u) {
    return u && u->alive() && u->kind == UnitKind::Soldier && u->side == Side::Human && !u->has(UnitScripted) &&
           !u->held();
}

// range_flag_update_4235f0 with its fourth argument 0: closer than the root of RANGE² - 1, in three dimensions.
float range_sq(const Unit& u) {
    const float range = u.weapons[static_cast<size_t>(WeaponSystem::active_slot(u))].range;
    return range * range - 1.0f;
}

}  // namespace

void WeaponSystem::Artillery::take(WeaponSystem& ws, UnitList& units, const EventQueue& events) {
    events.read(ws.artillery_cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0 || e.a != kSpecialArtillery) return;
        std::vector<UnitId> actors = units.selected();
        if (e.unit != kNoUnit && std::find(actors.begin(), actors.end(), e.unit) == actors.end()) actors = {e.unit};
        UnitOrder order;
        order.point = e.pos;
        order.target = e.other != kNoUnit ? e.other : enemy_near(units, e.pos);
        const int n = give(ws, units, actors, order);
        log::info("artillery: %d soldiers ordered to fire at unit %u or %.1f,%.1f", n, order.target,
                  static_cast<double>(e.pos.x), static_cast<double>(e.pos.y));
    });
}

int WeaponSystem::Artillery::give(WeaponSystem& ws, UnitList& units, const std::vector<UnitId>& actors,
                                  const UnitOrder& order) {
    const Unit* t = units.find(order.target);
    int n = 0;
    for (const UnitId id : actors) {
        Unit* u = units.find(id);
        if (!takes_orders(u) || WeaponSystem::active_slot(*u) < 0) continue;
        // A comrade ends the command, no order.
        if (order.target != kNoUnit && (!t || !units::hostile(*u, *t))) continue;
        UnitSlots& s = ws.units_[id];
        // A launcher put away after a hit counts as the one in hand and is drawn again (bit 0x100 of +0x2c, 0x42b3f0).
        const int slot = s.switched_from >= 0 ? s.switched_from : WeaponSystem::active_slot(*u);
        const TypeId weapon = u->weapons[static_cast<size_t>(slot)].type;
        if (!(t ? is_artillery_weapon(weapon) : shoots_at_ground(weapon)) || !slot_loaded(ws, *u, slot)) continue;
        ws.switch_weapon(*u, slot);
        s.switched_from = -1;
        s.point_blocked = false;
        UnitOrder o = order;
        o.kind = t ? OrderKind::Attack : OrderKind::Artillery;
        if (t) o.point = t->position;
        o.serial = u->order.serial + 1;
        u->order = o;
        ++n;
    }
    return n;
}

bool WeaponSystem::Artillery::slot_loaded(const WeaponSystem& ws, const Unit& u, int slot) {
    const WeaponRuntime* rt = ws.runtime(u.id, slot);
    if (!rt || rt->class_id < 0) return u.weapons[static_cast<size_t>(slot)].ammo != 0;  // before its first tick
    return rt->ammo != 0.0f;
}

bool WeaponSystem::Artillery::engage(WeaponSystem& ws, const Step& step, Unit& u, UnitSlots& s) {
    if (u.order.kind != OrderKind::Artillery) return false;
    const int slot = WeaponSystem::active_slot(u);
    // DEVIATION: with the weapon empty the original goes on with the next one that has ammunition, a rifle too
    // (list_select_next_423a40 in 0x424940). Here the order ends, a rifle has no shot at a point.
    if (!shoots_at_ground(u.weapons[static_cast<size_t>(slot)].type) || !slot_loaded(ws, u, slot)) {
        u.order.kind = OrderKind::None;
        return false;
    }
    const vec3 aim = aim_of(u.order);
    const vec3 way = aim - u.position;
    if (dot(way, way) >= range_sq(u)) {
        s.point_blocked = false;
        return false;  // on the way: a flamer fights, a launcher does not (0x429e90, 0x42cfa0)
    }
    ws.fire(step, u, slot, ShotAim{nullptr, aim});
    const WeaponRuntime& shot = s.slots[static_cast<size_t>(slot)];
    s.point_blocked = (shot.last_check & (FireNoSight | FireOutOfRange)) != 0;
    if (s.point_blocked) return false;
    u.target = kNoUnit;
    s.engaged = true;
    if (u.state == UnitState::Idle) u.state = UnitState::Attacking;
    // ORIGINAL: one shot per order, for the flamer one picture of its flame (flag 2 of +0x28 in 0x424940, the next
    // tick removes the order). Closer than the minimum range or while the weapon reloads he stands and waits.
    if (shot.last_check == 0 && shot.last_fire_tick == step.tick) u.order.kind = OrderKind::None;
    return true;
}

float WeaponSystem::ground_reach(const Unit& u) const {
    if (active_slot(u) < 0) return 0.0f;
    const auto it = units_.find(u.id);
    if (it != units_.end() && it->second.point_blocked) return kWalkOn;
    const float dz = aim_of(u.order).z - u.position.z;
    const float level_sq = range_sq(u) - dz * dz;
    return level_sq > 0.0f ? std::max(kWalkOn, std::sqrt(level_sq) - kReachMargin) : kWalkOn;
}

ArtilleryOffer WeaponSystem::artillery_offer(const UnitList& units) const {
    ArtilleryOffer offer = ArtilleryOffer::None;
    for (const UnitId id : units.selected()) {
        const Unit* u = units.find(id);
        if (!takes_orders(u) || active_slot(*u) < 0 || !is_artillery_weapon(active_weapon(*u))) continue;
        if (Artillery::slot_loaded(*this, *u, active_slot(*u))) return ArtilleryOffer::Ready;
        offer = ArtilleryOffer::Empty;
    }
    return offer;
}

}  // namespace restta::game
