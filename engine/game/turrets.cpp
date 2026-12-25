// See turrets.h. Addresses are those of the Nvidia build.
#include "game/turrets.h"

#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/unit.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>

namespace restta::game {

using units::OrderKind;
using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

constexpr float kYaw50 = 0.6981317f;     // 40 degrees (+0x18 = 0x3f32b8c2)
constexpr float kYaw80 = 2.0943951f;     // 120 degrees (0x1c22)
constexpr float kPitch50 = 1.3962634f;   // 80 degrees (+0x14 = 0x3fb2b8c2)
constexpr float kPitch80 = 1.0471976f;   // 60 degrees
constexpr float kRate50Yaw = 1.0f;       // rad/s, the operator's own turn (0x42ad40)
constexpr float kRate = 0.5f;            // 0x55c308: pitch, and both axes of the Twin80
constexpr float kWindow50 = 0.0174533f;  // 1 degree (0x55c368)
constexpr float kWindow80 = 0.0349066f;  // 2 degrees (0x55c74c)
constexpr float kAimHeight = 0.5f;       // of the target's height
constexpr uint32_t kFlashTicks = 2;

float wrap(float a) {
    return std::remainder(a, 2.0f * kPi);
}
vec3 flat(float heading) {
    return {std::cos(heading), std::sin(heading), 0.0f};
}
vec3 barrel(float heading, float pitch) {
    return {std::cos(heading) * std::cos(pitch), std::sin(heading) * std::cos(pitch), std::sin(pitch)};
}
float plane_dist_sq(const vec3& a, const vec3& b) {
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

vec3 pivot_of(const Unit& turret) {
    return turret.position + vec3{0.0f, 0.0f, turret.type == kTwin50Type ? kTwin50Lift : kTwin80Lift};
}

// Not a target of a turret: 0x33 to 0x36 and 0x39 to 0x3b (is_33_36_or_39_3b_4a5730).
bool excluded(units::TypeId t) {
    return (t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b);
}

vec3 aim_at(const Unit& t) {
    return t.position + vec3{0.0f, 0.0f, t.height * kAimHeight};
}

bool gunner_anim(units::UnitAnim a) {
    return a == units::UnitAnim::TurretHold || a == units::UnitAnim::ShuffleLeft || a == units::UnitAnim::ShuffleRight;
}

void release(UnitList& units, TurretSystem::Turret& t, uint64_t tick) {
    Unit* soldier = units.find(t.operator_id);
    if (soldier && t.seated) soldier->flags &= ~static_cast<uint32_t>(units::UnitHidden);
    if (soldier && soldier->alive() && gunner_anim(soldier->anim)) soldier->set_anim(units::UnitAnim::Idle, tick);
    t.operator_id = units::kNoUnit;
    t.target = units::kNoUnit;
    t.seated = false;
}

// The soldier goes with the seat: behind the Twin50 he circles with the gun.
void hold_seat(Unit& soldier, const Unit& turret, const TurretSystem::Turret& t, uint64_t tick) {
    const vec3 at = turret_seat(turret.type, turret.position, t.base, t.yaw);
    soldier.position = {at.x, at.y, soldier.position.z};
    soldier.yaw = wrap(t.base + (turret.type == kTwin50Type ? t.yaw : 0.0f));
    soldier.velocity = {};
    soldier.draw_position.store(tick, soldier.position);
    soldier.draw_yaw.store(tick, units::Heading{soldier.yaw});
}

// The gunner's pose: the seat circles behind the gun, so a turn to the left is a step to his right.
units::UnitAnim pose(float turned) {
    if (turned > 0.0f) return units::UnitAnim::ShuffleRight;
    return turned < 0.0f ? units::UnitAnim::ShuffleLeft : units::UnitAnim::TurretHold;
}

// Elevates the guns towards d (from the pivot) by at most step and returns the turn still missing.
float track(TurretSystem::Turret& t, const vec3& d, float step, float limit) {
    const float elevation = std::atan2(d.z, std::hypot(d.x, d.y));
    t.pitch = std::clamp(t.pitch + std::clamp(elevation - t.pitch, -step, step), -limit, limit);
    return wrap(std::atan2(d.y, d.x) - (t.base + t.yaw));
}

bool may_aim(const Unit& by, const Unit& t) {
    return t.alive() && !t.has(units::UnitHidden) && !t.unseen && t.kind != units::UnitKind::Object &&
           !excluded(t.type) && !is_turret(t.type) && units::hostile(by, t);
}

}  // namespace

vec3 turret_seat(units::TypeId type, const vec3& position, float base, float yaw) {
    const bool twin50 = type == kTwin50Type;
    return position - flat(twin50 ? base + yaw : base) * (twin50 ? kTwin50Seat : kTwin80Seat);
}

TurretSystem::TurretSystem(ProjectileSystem& projectiles, const TurretSpecs& specs, Hooks hooks)
    : projectiles_(projectiles), specs_(specs), hooks_(std::move(hooks)) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

void TurretSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(registry, registry.add("turrets", "turrets: manned and fired turrets",
                                                      [this](const debug::Args&, debug::Output& out) {
                                                          for (const std::string& l : debug_lines()) out.line(l);
                                                          return debug::Outcome::done();
                                                      }));
}

float TurretSystem::pitch(UnitId id) const {
    const Turret* t = find(id);
    return t ? t->pitch : 0.0f;
}

const TurretSystem::Turret* TurretSystem::find(UnitId id) const {
    const auto it = turrets_.find(id);
    return it == turrets_.end() ? nullptr : &it->second;
}

void TurretSystem::tick(const Step& step) {
    discover(step.units);
    read_signals(step);
    claim(step.units);
    for (auto& [id, t] : turrets_) {
        Unit* turret = step.units.find(id);
        if (!turret) continue;
        run(step, *turret, t);
    }
}

void TurretSystem::discover(UnitList& units) {
    units.for_each([&](Unit& u) {
        if (!is_turret(u.type) || turrets_.contains(u.id)) return;
        Turret t;
        t.base = u.yaw;
        // misscont_feature_create_4f0d40: every Twin80 starts locked (all of them come from the map).
        t.locked = u.type == kTwin80Type;
        turrets_.emplace(u.id, t);
        // The class answers no damage message, and a click mans it instead of selecting it.
        u.flags |= units::UnitInvulnerable | units::UnitNoSelect;
    });
}

void TurretSystem::read_signals(const Step& step) {
    step.events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::ScriptSignal) return;
        if (e.text == kSignalC2m1Turret) {
            if (const auto it = turrets_.find(e.unit); it != turrets_.end()) it->second.locked = false;
        } else if (e.text == kSignalC2m7Zombies) {
            step.units.for_each([&](Unit& u) {
                if (u.alive() && (u.type == 135 || u.type == 136) && u.order.kind != OrderKind::Man)
                    man_nearest(step.units, u);
            });
        }
    });
}

// find_nearest_416410: the nearest free turret, closer than 20 m.
void TurretSystem::man_nearest(UnitList& units, Unit& soldier) {
    float best = kTurretSearchRange * kTurretSearchRange;
    const Unit* found = nullptr;
    for (const auto& [id, t] : turrets_) {
        const Unit* turret = units.find(id);
        if (!turret || t.locked || t.operator_id != units::kNoUnit) continue;
        const float d2 = plane_dist_sq(turret->position, soldier.position);
        if (d2 < best) {
            best = d2;
            found = turret;
        }
    }
    if (!found) return;
    soldier.order = {};
    soldier.order.kind = OrderKind::Man;
    soldier.order.target = found->id;
    soldier.order.point = found->position;
    turrets_[found->id].operator_id = soldier.id;
}

// The order Man takes the turret at once (0x1c15 on the click); a second soldier for the same one drops his order.
void TurretSystem::claim(UnitList& units) {
    units.for_each([&](Unit& u) {
        if (u.order.kind != OrderKind::Man) return;
        const auto it = turrets_.find(u.order.target);
        if (it != turrets_.end() && u.alive() && mans_turrets(u.type)) {
            Turret& t = it->second;
            if (t.operator_id == units::kNoUnit && !t.locked) t.operator_id = u.id;
            if (t.operator_id == u.id) {
                if (const Unit* turret = units.find(it->first))
                    u.order.point = turret_seat(turret->type, turret->position, t.base, t.yaw);
                return;
            }
        }
        u.order.kind = OrderKind::None;
        u.order.target = units::kNoUnit;
    });
}

void TurretSystem::run(const Step& step, Unit& turret, Turret& t) {
    const float dt = static_cast<float>(step.seconds);
    // Message 0x213; the shot needs a full interval.
    t.reload += dt;
    if (t.operator_id != units::kNoUnit) serve(step, turret, t);
    if (t.operator_id == units::kNoUnit && turret.type == kTwin80Type) {  // flag 0x100: back to rest
        t.yaw -= std::clamp(t.yaw, -kRate * dt, kRate * dt);
        t.pitch -= std::clamp(t.pitch, -kRate * dt, kRate * dt);
    }
    if (!t.locked && t.operator_id == units::kNoUnit)
        turret.flags |= units::UnitUsable;
    else
        turret.flags &= ~static_cast<uint32_t>(units::UnitUsable);
    turret.yaw = wrap(t.base + t.yaw);
    turret.draw_yaw.store(step.tick, units::Heading{turret.yaw});
}

// The operator: released when he is gone or has another order, else he takes his seat and works the guns.
void TurretSystem::serve(const Step& step, Unit& turret, Turret& t) {
    Unit* soldier = step.units.find(t.operator_id);
    if (!soldier || !soldier->alive() || soldier->order.kind != OrderKind::Man || soldier->order.target != turret.id) {
        release(step.units, t, step.tick);
        return;
    }
    const vec3 seat = turret_seat(turret.type, turret.position, t.base, t.yaw);
    if (!t.seated && plane_dist_sq(seat, soldier->position) < kTurretArrive * kTurretArrive) {
        t.seated = true;
        // 0x228(0) and the cleared bits of +0x18: inside the Twin80 nobody sees or meets him.
        if (turret.type == kTwin80Type) soldier->flags |= units::UnitHidden;
    }
    if (!t.seated) return;
    if (turret.type == kTwin50Type) {
        const float before = t.yaw;
        gunner(step, turret, t, *soldier);
        soldier->set_anim(pose(t.yaw - before), step.tick);
    } else {
        automatic(step, turret, t, *soldier);
    }
    hold_seat(*soldier, turret, t, step.tick);
}

// unit_aim_nearest_42ad40: the nearest enemy the soldier sees that the turret can turn to.
void TurretSystem::gunner(const Step& step, Unit& turret, Turret& t, Unit& soldier) {
    const vec3 pivot = pivot_of(turret);
    const float sight = projectiles_.values_of(soldier).sight_range;
    float best = sight * sight;
    Unit* target = nullptr;
    step.units.for_each([&](Unit& u) {
        if (!may_aim(soldier, u)) return;
        const vec3 d = u.position - soldier.position;
        const float d2 = dot(d, d);
        if (d2 >= best || d2 <= 1.0f) return;
        if (std::abs(wrap(std::atan2(d.y, d.x) - t.base)) >= kYaw50) return;  // 0x1c1d
        const vec3 muzzle = pivot + normalize(aim_at(u) - pivot) * kTwin50Muzzle;
        if (hooks_.blocked && hooks_.blocked(step.units, muzzle, aim_at(u), turret.id, u.id)) return;
        best = d2;
        target = &u;
    });
    t.target = target ? target->id : units::kNoUnit;
    if (!target) return;  // the turret stays as it is
    const float dt = static_cast<float>(step.seconds);
    const float error = track(t, aim_at(*target) - pivot, kRate * dt, kPitch50);
    if (std::abs(error) <= kWindow50)
        shoot(step, turret, t, {*target, pivot + barrel(t.base + t.yaw, t.pitch) * kTwin50Muzzle});
    else
        t.yaw = std::clamp(t.yaw + std::clamp(error, -kRate50Yaw * dt, kRate50Yaw * dt), -kYaw50, kYaw50);
}

// aim_track_target_477f50 with target_pick_in_cone_478310 and angle_inside_cone_478440.
void TurretSystem::automatic(const Step& step, Unit& turret, Turret& t, Unit& soldier) {
    const vec3 pivot = pivot_of(turret);
    float best = specs_.range80 * specs_.range80;
    Unit* target = nullptr;
    step.units.for_each([&](Unit& u) {
        if (u.type == 0x1e || u.type == 0x2d || !may_aim(soldier, u)) return;
        const vec3 d = u.position - turret.position;
        const float d2 = dot(d, d);
        if (d2 >= best || d2 <= 1.0f) return;
        if (std::abs(wrap(std::atan2(d.y, d.x) - t.base)) >= kYaw80) return;
        if (std::abs(d.z) >= std::sqrt(d2) * std::sin(kPitch80)) return;
        best = d2;
        target = &u;
    });
    t.target = target ? target->id : units::kNoUnit;
    if (!target) return;
    const float dt = static_cast<float>(step.seconds);
    const float error = track(t, aim_at(*target) - pivot, kRate * dt, kPitch80);
    if (std::abs(error) <= kWindow80) {
        const vec3 mount = pivot + flat(t.base + t.yaw) * kTwin80GunForward - vec3{0.0f, 0.0f, kTwin80GunDown};
        shoot(step, turret, t, {*target, mount + barrel(t.base + t.yaw, t.pitch) * kTwin80Muzzle});
    } else
        t.yaw = std::clamp(t.yaw + std::clamp(error, -kRate * dt, kRate * dt), -kYaw80, kYaw80);
}

// 0x1c1a (one gun pair of the Twin50) and 0x1c23 (both guns of the Twin80): one damage, muzzle flash, sound.
void TurretSystem::shoot(const Step& step, Unit& turret, Turret& t, const Shot& shot) {
    Unit& target = shot.target;
    const vec3 muzzle = shot.muzzle;
    const bool twin50 = turret.type == kTwin50Type;
    if (t.reload < (twin50 ? specs_.interval50 : specs_.interval80)) return;
    const vec3 aim = aim_at(target);
    if (hooks_.blocked && hooks_.blocked(step.units, muzzle, aim, turret.id, target.id)) return;
    projectiles_.apply_damage(step.units, step.events, turret.type, t.operator_id, muzzle, target, 0.0f, aim,
                              normalize(aim - muzzle), 0.0f, step.tick);
    t.reload = 0.0f;
    ++t.shots;
    const float heading = t.base + t.yaw;
    const vec3 side = flat(heading + 0.5f * kPi) * (twin50 ? 0.0f : kTwin80GunSide);
    for (int gun = 0; gun < (twin50 ? 1 : 2); ++gun) {
        const vec3 at = gun == 0 ? muzzle + side : muzzle - side;
        projectiles_.add_visual({ShotVisualKind::MuzzleFlash, at, at, step.tick, kFlashTicks, t.operator_id, -1});
    }
    if (!hooks_.sound || (rng_.next() & 1) == 0) return;
    const int effect =
        twin50 ? kTwin50Sound + (rng_.next() & 3) : ((rng_.next() & 1) != 0 ? kTwin80Sound : kTwin80Sound + 1);
    hooks_.sound(effect, pivot_of(turret));
}

std::vector<std::string> TurretSystem::debug_lines() const {
    std::vector<std::string> out;
    for (const auto& [id, t] : turrets_) {
        if (t.operator_id == units::kNoUnit && t.shots == 0) continue;
        char line[160];
        std::snprintf(line, sizeof line, "turret %u operator %u seated %d yaw %.2f pitch %.2f target %u shots %u",
                      static_cast<unsigned>(id), static_cast<unsigned>(t.operator_id), t.seated ? 1 : 0,
                      static_cast<double>(t.yaw), static_cast<double>(t.pitch), static_cast<unsigned>(t.target),
                      t.shots);
        out.emplace_back(line);
    }
    return out;
}

}  // namespace restta::game
