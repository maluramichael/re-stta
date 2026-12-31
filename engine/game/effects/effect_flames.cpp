// Fire: the flames of a flamer and of a tanker (0x48f550, 0x48fc80), the burning ground they leave
// (game/burning_ground.h) and units on fire (0x42eb90).
#include "game/effects/effects.h"
#include "game/weapon_table.h"

#include <algorithm>
#include <cmath>

namespace restta::game::effects {

namespace {

constexpr uint8_t kFlameDef = 0x0f;  // TankerFlame
constexpr uint8_t kFireDef = 0x10;   // spotfire_nofade
constexpr float kFireRate = 21.0f;   // speed 0.7 of the 30 frames a second

// Half size at d metres: base + d * 0.1 * growth. Assumption: the second flamer type grows twice as fast; the shot
// picture does not say which type fired, so every flamer uses the first.
float flame_half(bool tanker, float d) {
    return tanker ? 0.7f + d * 0.2f : 0.5f + d * 0.05f;
}

}  // namespace

void EffectSystem::flame(const ShotVisual& v) {
    // The shot ends where the flame of the simulation does (BurningGround::shoot), scatter included.
    const vec3 to = v.to - v.from;
    const float len = length(to);
    if (len < 0.1f) return;
    const vec3 dir = to / len;
    const float start = random(0.0f, 2.0f);
    const bool tanker = v.weapon_class == kTankerFlameClass;
    Particle* p = spawn({kFlameDef, flame_half(tanker, start), 0.0f, kFrameRate, Blend::Additive, 0xffffffff, v.owner},
                        v.from + dir * start);
    if (!p) return;
    p->motion = Motion::Flame;
    p->rule = tanker ? 1 : 0;
    p->travel = start;
    p->reach = len;
    p->velocity = dir;
    p->spin = random(-1.5f, 1.5f);
}

bool EffectSystem::stream(Particle& p, float dt) {
    p.travel += kFlameSpeed * dt;
    if (p.travel >= p.reach) return false;
    p.position += p.velocity * (kFlameSpeed * dt);
    p.half = flame_half(p.rule != 0, p.travel);
    p.half_h = p.half;
    p.frame = std::fmod(p.frame, static_cast<float>(kSpriteDefs[p.def].frames));
    // The colour is divided by the whole metres flown.
    p.colour = grey(1.0f / std::max(1.0f, std::floor(p.travel)));
    return true;
}

void EffectSystem::burning_ground(std::span<const FirePatch> fires) {
    std::erase_if(particles_, [&](const Particle& p) {
        return p.motion == Motion::Fire &&
               std::none_of(fires.begin(), fires.end(), [&](const FirePatch& f) { return f.id == p.patch; });
    });
    for (const FirePatch& f : fires) {
        if (std::any_of(particles_.begin(), particles_.end(),
                        [&](const Particle& p) { return p.motion == Motion::Fire && p.patch == f.id; }))
            continue;
        Particle* p = spawn({kFireDef, f.radius, 0.0f, kFireRate, Blend::Additive, 0xffffffff, f.owner}, f.centre);
        if (!p) return;
        p->motion = Motion::Fire;
        p->patch = f.id;
        p->frame = random(0.0f, static_cast<float>(kSpriteDefs[kFireDef].frames - 1));
    }
}

void EffectSystem::ignite(const units::Unit& victim) {
    // gib_fire_part_create_42eb90: each frame of damage adds the frame time times the SIZE of the victim.
    const float fuel = dt_ * attr_[victim.type].stats.size;
    for (Emitter& e : emitters_) {
        if (e.follow != victim.id) continue;
        e.fuel += fuel;
        return;
    }
    emitters_.push_back({victim.position, EmitterKind::Burning, 0.0f, -1.0f, victim.id, fuel});
}

}  // namespace restta::game::effects
