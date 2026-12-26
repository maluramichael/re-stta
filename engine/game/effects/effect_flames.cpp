// Fire: the flames of a flamer and of a tanker (0x48f550, 0x48fc80), the burning ground they leave (class 0xb3,
// 0x4537c0) and units on fire (0x42eb90).
#include "game/effects/effects.h"
#include "game/weapon_table.h"

#include <algorithm>
#include <cmath>

namespace restta::game::effects {

namespace {

constexpr uint8_t kFlameDef = 0x0f;   // TankerFlame
constexpr uint8_t kFireDef = 0x10;    // spotfire_nofade
constexpr float kFlameSpeed = 12.0f;  // FORCE of the flame weapons
constexpr int kMaxFiresPerShooter = 10;
constexpr float kFireRate = 21.0f;  // speed 0.7 of the 30 frames a second

// Half size at d metres: base + d * 0.1 * growth. Assumption: the second flamer type grows twice as fast; the shot
// picture does not say which type fired, so every flamer uses the first.
float flame_half(bool tanker, float d) {
    return tanker ? 0.7f + d * 0.2f : 0.5f + d * 0.05f;
}

}  // namespace

void EffectSystem::flame(const ShotVisual& v) {
    const vec3 to = v.to - v.from;
    const float len = length(to);
    if (len < 0.1f) return;
    // One flame per firing frame, up to 3 degrees beside the line.
    const float a = (static_cast<float>(rand_.next() % 60) * 0.1f - 3.0f) * 0.01745329f;
    const vec3 d = to / len;
    const vec3 dir{d.x * std::cos(a) - d.y * std::sin(a), d.x * std::sin(a) + d.y * std::cos(a), d.z};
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
    if (p.travel >= p.reach) {
        // At the end of its way one flame in five sets the ground on fire.
        if (rand_.next() % 5 != 0) return false;
        burning_ground(p);
        return p.motion == Motion::Fire;
    }
    p.position += p.velocity * (kFlameSpeed * dt);
    p.half = flame_half(p.rule != 0, p.travel);
    p.half_h = p.half;
    p.frame = std::fmod(p.frame, static_cast<float>(kSpriteDefs[p.def].frames));
    // The colour is divided by the whole metres flown.
    p.colour = grey(1.0f / std::max(1.0f, std::floor(p.travel)));
    return true;
}

// Turns the flame that arrived into a patch of fire where it is. Display only: the original's patch also hurts
// (0x453d90), which the engine does not do.
void EffectSystem::burning_ground(Particle& p) {
    const auto burning = std::count_if(particles_.begin(), particles_.end(), [&](const Particle& q) {
        return q.motion == Motion::Fire && q.owner == p.owner;
    });
    if (burning >= kMaxFiresPerShooter || !ground_) return;
    const auto z = ground_(p.position.x, p.position.y);
    if (!z) return;
    p.motion = Motion::Fire;
    p.def = kFireDef;
    p.half = random(1.0f, 3.0f);
    p.half_h = p.half;
    p.position.z = *z + p.half;
    p.previous = p.position;
    p.age = 0.0f;
    p.rate = kFireRate;
    p.frame = random(0.0f, static_cast<float>(kSpriteDefs[kFireDef].frames - 1));
    p.angle = 0.0f;
    p.spin = 0.0f;
    p.colour = 0xffffffff;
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
