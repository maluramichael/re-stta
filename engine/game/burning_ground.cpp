#include "game/burning_ground.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

namespace {

constexpr float kDegree = 0.01745329f;
constexpr float kMaxStart = 2.0f;  // m (0x48f550, without bit 4, which 0x45f7a0 sets)
constexpr float kMinRadius = 1.0f;
constexpr float kRadiusSpread = 2.0f;
constexpr int kOneIn = 5;  // flames per patch

float unit_random(MsvcRand& rng) {
    return static_cast<float>(rng.next()) / static_cast<float>(MsvcRand::kMax);
}

// 0x45f7a0 message 0x23b: up to 3 degrees to either side, in steps of a tenth.
vec3 scattered(vec3 dir, MsvcRand& rng) {
    const float a = (static_cast<float>(rng.next() % 60) * 0.1f - 3.0f) * kDegree;
    return {dir.x * std::cos(a) - dir.y * std::sin(a), dir.x * std::sin(a) + dir.y * std::cos(a), dir.z};
}

}  // namespace

vec3 BurningGround::shoot(const FlameShot& shot, MsvcRand& rng, const RayTest& ray) {
    const bool tanker = shot.source == FlameSource::Tanker;
    const vec3 dir = tanker ? shot.dir : scattered(shot.dir, rng);
    const float start = tanker ? kMaxStart * unit_random(rng) : 0.0f;
    const vec3 full = shot.from + dir * shot.range;
    const auto hit = ray ? ray(shot.from, full) : std::nullopt;
    if (!hit) return full;
    const vec3 end = shot.from + dir * *hit;
    if (rng.next() % kOneIn != 0) return end;
    FirePatch p;
    p.owner = shot.owner;
    p.weapon = shot.weapon;
    p.radius = kMinRadius + kRadiusSpread * unit_random(rng);
    p.centre = end + vec3{0.0f, 0.0f, p.radius};
    p.left = kBurningGroundSeconds;
    p.delay = std::max(0.0f, *hit - start) / kFlameSpeed;
    coming_.push_back(p);
    return end;
}

void BurningGround::arrive(double seconds) {
    std::erase_if(coming_, [&](FirePatch& p) {
        p.delay -= seconds;
        if (p.delay > 0.0) return false;
        const auto burning = std::count_if(patches_.begin(), patches_.end(), [&](const FirePatch& q) {
            return q.owner == p.owner && q.weapon == p.weapon;
        });
        if (burning < kMaxPatchesPerWeapon) {
            p.id = next_id_++;
            patches_.push_back(p);
        }
        return true;
    });
}

void BurningGround::burn(const Step& step, const FirePatch& patch) {
    step.units.for_each([&](units::Unit& u) {
        if (u.kind != units::UnitKind::Soldier && u.kind != units::UnitKind::Bug) return;
        if (!u.alive() || u.has(units::UnitHidden)) return;
        const float d = length(u.position - patch.centre);
        if (d > patch.radius) return;
        const units::UnitId before = u.last_attacker;
        // The original names the fire itself as the source and sends no credit (message 0x235), so no shooter here.
        step.projectiles.apply_damage(step.units, step.events, kBurningGroundType, units::kNoUnit, patch.centre, u, d,
                                      u.position, {}, step.seconds, step.tick);
        // Assumption: an alerted bug (0x43db70) goes for whoever lit the fire, as after any other hit.
        const units::Unit* owner = step.units.find(patch.owner);
        u.last_attacker = owner && units::hostile(u, *owner) ? owner->id : before;
    });
}

void BurningGround::tick(const Step& step) {
    std::erase_if(patches_, [&](FirePatch& p) { return (p.left -= step.seconds) <= 0.0; });
    arrive(step.seconds);
    for (const FirePatch& p : patches_) burn(step, p);
}

}  // namespace restta::game
