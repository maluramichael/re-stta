// What happens in the fight turned into particles, with the values of the original at each place (see effects.h).
// Numbers in braces are sprite definitions of kSpriteDefs.
#include "game/effects/effects.h"
#include "game/weapon_table.h"

#include <cmath>

namespace restta::game::effects {

namespace {

// Classes of the instant weapons (weapon_table.cpp).
constexpr int32_t kLightRifleClass = 0x9c;   // 0x462c80
constexpr int32_t kChainCannonClass = 0x9e;  // 0x45dcf0
constexpr int32_t kFlamerClass = 0xa2;       // 0x45f7a0
constexpr int32_t kSmartRifleClass = 0xa0;   // 0x468f70
constexpr int32_t kShotgunClass = 0xed;      // 0x468020

// Type flags (attribute column 29) shared by source and target of a hit (inflict_damage_4a5280).
constexpr uint32_t kFlagPuff = 0x1000;   // message 0x1c14
constexpr uint32_t kFlagBlood = 0x2000;  // message 0x1c13
constexpr uint32_t kFlagBurn = 0x800;    // message 0x1c15

// Hit flash of an instant weapon; one per shooter until it has played out.
struct Flash {
    int32_t weapon_class;
    uint8_t def;
    float rate;
    render::Argb colour;
};
constexpr std::array<Flash, 5> kFlashes = {{
    {kLightRifleClass, 0x17, 30.0f, 0xff60a0ff},
    {kSmartRifleClass, 0x18, 30.0f, 0xffffffff},
    {kChainCannonClass, 0x16, 150.0f, 0xffffffff},
    {kRevolverClass, 0x16, 150.0f, 0xffffffff},
    {kShotgunClass, 0x16, 30.0f, 0xffffffff},
}};

// Gun smoke {8} at the muzzle: every `every` seconds, `lift` above it, size from n = 0..19 as
// (n · 0.05 · width + width0) by (n · 0.05 · height + height0).
struct Smoke {
    int32_t weapon_class;
    float every, lift;
    float width, width0, height, height0;
};
constexpr std::array<Smoke, 3> kSmokes = {{
    {kSmartRifleClass, 0.25f, 0.3f, 0.3f, 0.1f, 0.4f, 0.2f},
    {kShotgunClass, 0.25f, 0.3f, 0.3f, 0.1f, 0.4f, 0.2f},
    {kChainCannonClass, 0.3f, 1.0f, 0.7f, 0.2f, 0.9f, 0.3f},
}};

constexpr uint8_t kSmokeDef = 8;

// The row of a class, nullptr if the class has none.
template <class Row, size_t N>
const Row* row_of(const std::array<Row, N>& rows, int32_t weapon_class) {
    for (const Row& r : rows)
        if (r.weapon_class == weapon_class) return &r;
    return nullptr;
}

// Colour of the blood (definitions 0 to 2) by the type of the bug (gib_manager_on_message_42e540).
uint8_t blood_def(units::TypeId type) {
    if (type == 0x11 || type == 0x15 || type == 0x97) return 0;
    return type == 0x19 ? 2 : 1;
}

}  // namespace

void EffectSystem::on_shot(const ShotVisual& v) {
    switch (v.kind) {
        case ShotVisualKind::Beam:
            if (v.weapon_class == kFlamerClass || v.weapon_class == kTankerFlameClass) flame(v);
            [[fallthrough]];
        case ShotVisualKind::Tracer:
            on_hit_flash(v);
            on_gun_smoke(v);
            break;
        case ShotVisualKind::Impact:  // other hits of a projectile, psychic. Assumption: the small flash {0x16}
            spawn({0x16, 1.0f}, v.from);
            break;
        case ShotVisualKind::SniperHit:  // trace_hit_effect_46a3d0
            spawn({0x1b, 1.0f}, v.from);
            break;
        case ShotVisualKind::GrenadeLaunch:  // 0x453ec0 message 0x23b
            spawn({0x0c, 1.0f}, v.from);
            break;
        case ShotVisualKind::GrenadeBlast:  // 0x453ec0 message 0x213
            spawn({0x22, 2.0f}, v.from);
            break;
        case ShotVisualKind::RocketBlast:  // 0x456ad0: explosion AirExplode2, size 9, speed 0.8, with a smoke wave
            spawn({0x23, 9.0f, 0.0f, 24.0f}, v.from);
            rings_.push_back({v.from});
            break;
        case ShotVisualKind::AirBomb:  // airstrike_message_459ea0 0x459ea0
            air_bomb(v.from, v.to.x);
            break;
        case ShotVisualKind::Blast:  // bomb, cherrybomber, script; assumption: the sprite AirExplode
            spawn({0x22, v.to.x, 0.0f, 20.0f}, v.from);
            break;
        case ShotVisualKind::MuzzleFlash:  // drawn by ProjectileSystem
            break;
    }
}

void EffectSystem::on_hit_flash(const ShotVisual& v) {
    const Flash* f = row_of(kFlashes, v.weapon_class);
    if (!f || busy(v.owner, f->def, 1e9f)) return;
    spawn({f->def, 1.0f, 0.0f, f->rate, Blend::Additive, f->colour, v.owner}, v.to);
}

void EffectSystem::on_gun_smoke(const ShotVisual& v) {
    const Smoke* s = row_of(kSmokes, v.weapon_class);
    if (!s || busy(v.owner, kSmokeDef, s->every)) return;
    const float n = static_cast<float>(rand_.next() % 20) * 0.05f;
    spawn(
        {kSmokeDef, n * s->width + s->width0, n * s->height + s->height0, 36.0f, Blend::Additive, 0xffffffff, v.owner},
        v.from + vec3{0.0f, 0.0f, s->lift});
}

void EffectSystem::on_damage(const GameEvent& e, const units::UnitList& units) {
    const units::Unit* victim = units.find(e.unit);
    if (!victim) return;
    const uint32_t shared = attr_[static_cast<units::TypeId>(e.a)].flags & attr_[victim->type].flags;
    if (shared & kFlagPuff) hit_puff(victim->position + vec3{0.0f, 0.0f, victim->height * 0.5f});
    if (shared & kFlagBlood) blood(e, *victim, units);
    if (shared & kFlagBurn) ignite(*victim);
}

void EffectSystem::hit_puff(vec3 at) {
    // effect_entry_spawn_42eae0: {6}, size 0.3, speed 1.
    if (Particle* p = spawn({6, 0.3f}, at)) p->motion = Motion::Puff;
}

void EffectSystem::blood(const GameEvent& e, const units::Unit& victim, const units::UnitList& units) {
    const vec3 at = victim.position + vec3{0.0f, 0.0f, victim.height * 0.5f};
    vec3 dir{0.0f, 0.0f, 1.0f};
    if (const units::Unit* shooter = units.find(e.other)) {
        const vec3 d = victim.position - shooter->position;
        if (const float len = length(d); len > 1e-4f) dir = d / len;
    }
    // gib_blood_spawn_42e760: 0 to 3 drops with speeds 6, 6, 5, 3 along the shot, the first one with a splat at one
    // time in three.
    const int count = rand_.next() % 4;
    float speed = 6.0f;
    for (int i = 0; i < count; ++i) {
        const vec3 jitter{random(-0.1f, 0.1f), random(-0.1f, 0.1f), random(-0.1f, 0.1f)};
        const float half = random(0.9f, 1.1f) * 0.22f;
        Particle* p = spawn({blood_def(victim.type), half, 0.0f, 9.0f, Blend::Alpha}, at);
        if (!p) return;
        p->motion = Motion::Drop;
        p->velocity = (dir + jitter) * speed;
        p->splat = i == 0 && rand_.next() % 3 == 0;
        speed -= static_cast<float>(i);
    }
}

void EffectSystem::on_killed(const GameEvent& e, const units::UnitList& units) {
    const units::Unit* victim = units.find(e.unit);
    const vec3 at = victim ? victim->position : e.pos;
    if (e.a == kTankerBugType) tanker_destroyed(at, victim ? victim->yaw : 0.0f);
    // b = 1: closed by nerve gas, without explosion.
    if (e.a == units::kBugholeType && e.b == 0) bughole_destroyed(at);
}

void EffectSystem::nova_blast(vec3 at) {
    // novabomb_message_4642e0: two particle effects and the camera shake {1.0 for 3 s, radius 200}. The sprites are
    // assumption (the pow effects are not rebuilt).
    spawn({0x22, 30.0f, 0.0f, 20.0f}, at + vec3{0.0f, 0.0f, 2.0f});
    spawn({0x21, 16.0f}, at + vec3{0.0f, 0.0f, 8.0f});
    rings_.push_back({at});
    add_shake(at, 1.0f, 3.0, 200.0f);
}

void EffectSystem::gas_puff(vec3 at) {
    // The cloud of nerve gas has a radius of 3 m in the original's particle effect; sprite and colour are assumption.
    Particle* p = spawn({6, 1.2f, 0.0f, 0.0f}, at + vec3{random(-3.0f, 3.0f), random(-3.0f, 3.0f), random(0.0f, 1.0f)});
    if (!p) return;
    p->motion = Motion::Gas;
    p->blend = Blend::Alpha;
    p->colour = 0x8c60d040u;
    p->velocity = {random(-0.3f, 0.3f), random(-0.3f, 0.3f), random(0.3f, 0.9f)};
}

void EffectSystem::bughole_destroyed(vec3 at) {
    // cleanup_spawn_effects_43b540: smoke {10} and two mushroom clouds {0x21}, then the camera shake.
    const vec3 up = at + vec3{0.0f, 0.0f, 5.0f};
    spawn({10, 10.0f}, up);
    spawn({0x21, 10.0f}, up);
    spawn({0x21, 14.0f}, up + vec3{0.0f, 0.0f, 3.0f});
    add_shake(at, 0.7f, 1.2f, 70.0f);
    add_emitter(EmitterKind::BugholeSmoke, at);
    // spawn_random_debris_4722c0: seven rocks with force 7000.
    throw_chunks(at, 7, {Mesh::Rock1, 3, 7000.0f, 1.4f});
}

}  // namespace restta::game::effects
