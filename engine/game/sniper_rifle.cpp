// The rifle in the sniper scope, see sniper_rifle.h.
#include "game/sniper_rifle.h"

#include "game/units/hit_volume.h"
#include "game/weapon_table.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

// Where the segment meets the unit: triangles of the model, without one the body cylinder.
std::optional<units::MeshHit> meets_unit(const Unit& u, const units::HitMesh* mesh, vec3 from, vec3 to) {
    if (mesh)
        return segment_mesh_part(*mesh, units::world_to_unit_model(from, u.position, u.yaw),
                                 units::world_to_unit_model(to, u.position, u.yaw));
    const std::optional<float> t = units::segment_cylinder(from, to, units::body_cylinder(u));
    return t ? std::optional(units::MeshHit{*t, false}) : std::nullopt;
}

}  // namespace

// nearest_hit_or_target_42d0a0: the world first, a unit only when it is nearer.
SniperRifle::Hit SniperRifle::first_hit(const UnitList& units, const Line& line) const {
    const auto& [shooter, from, to] = line;
    const vec3 way = to - from;
    const float len = length(way);
    Hit out;
    float best = 1.0f;
    if (weapons_.ray_ && len > 0.0f)
        if (const std::optional<float> d = weapons_.ray_(from, to)) best = std::min(*d / len, 1.0f);
    units.for_each([&](const Unit& u) {
        if (u.id == shooter || !u.alive() || u.has(units::UnitHidden) || u.kind == units::UnitKind::Object) return;
        if (weapons_.is_pop_target(u) && !weapons_.target_raised(u.id)) return;
        const std::optional<units::MeshHit> hit =
            meets_unit(u, weapons_.bodies_ ? weapons_.bodies_->mesh(u) : nullptr, from, to);
        if (!hit || hit->t >= best) return;
        best = hit->t;
        out.unit = u.id;
        out.head = hit->head;
    });
    out.at = from + way * best;
    return out;
}

int SniperRifle::slot(const Unit& u) {
    for (int i = 0; i < units::kWeaponSlots; ++i)
        if (u.weapons[static_cast<size_t>(i)].type == kSniperRifleType) return i;
    return -1;
}

bool SniperRifle::ready(const Unit& u) const {
    const WeaponRuntime* rt = weapons_.runtime(u.id, slot(u));
    return rt && rt->since_shot >= rt->interval && clip(u).rounds > 0;
}

SniperRifle::Clip SniperRifle::clip(const Unit& u) const {
    const WeaponRuntime* rt = weapons_.runtime(u.id, slot(u));
    if (!rt || rt->ammo < 1.0f || rt->clip < 1.0f) return {0, rt ? static_cast<int>(rt->clip) : 0};
    const int size = static_cast<int>(rt->clip);
    const int all = static_cast<int>(rt->ammo);
    return {(all - 1) % size + 1, size};
}

void SniperRifle::spend_round(Unit& u, EventQueue& events, vec3 muzzle, uint64_t tick) {
    const int at = slot(u);
    if (at < 0) return;
    WeaponRuntime& rt = weapons_.units_[u.id].slots[static_cast<size_t>(at)];
    rt.since_shot = 0.0f;
    rt.ammo = std::max(rt.ammo + rt.ammo_per_shot, 0.0f);
    rt.last_fire_tick = tick;
    ++u.weapons[static_cast<size_t>(at)].shots;
    ++weapons_.counters_.shots;
    u.set_anim(units::UnitAnim::Fire, tick);
    GameEvent e;
    e.kind = EventKind::WeaponFired;
    e.unit = u.id;
    e.a = at;
    e.b = kSniperRifleType;
    e.pos = muzzle;
    events.push(std::move(e));
}

}  // namespace restta::game
