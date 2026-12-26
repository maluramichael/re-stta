// Life and picture of the particles and the emitters (see effects.h). Sheet steps of sprite_anim_step 0x536900, quads
// of quad_draw_539920 0x539920, emitter particles of particle_update_cb_4fd080 0x4fd080, the list of the shake of
// 0x47a670 and 0x47be70.
#include "game/effects/effects.h"

#include <algorithm>
#include <cmath>

namespace restta::game::effects {

namespace {

constexpr float kGravity = 9.8f;               // 0x55c464
constexpr float kDropSeconds = 2.0f;           // 0x55c358
constexpr float kPuffRise = 1.5f;              // 0x55c354
constexpr float kPuffShrink = 0.9f;            // 0x55c4a8, once per frame of 1/30 s
constexpr float kSplatSeconds = 3.0f;          // 0x55c340
constexpr float kSplatFadeFrom = 1.0f;         // gib_fire_part_update_42f0b0
constexpr float kSplatFadePerSecond = 127.5f;  // 0x55c4b8
constexpr float kSplatLift = 0.05f;            // above the ground, so it does not fight with the terrain
constexpr float kRingDrop = 0.4f;              // 0x55c34c, the wave lies this far under the point of the explosion
constexpr float kFireSeconds = 10.0f;          // burning ground, 0x4537c0

// Template of message 0x1c13 to class 0x81 (emitter_mgr_on_message_4fc750). The wind of a level is always zero (nothing
// writes 0x5b82a4), so the wind rate of a template is a plain drag.
struct EmitterDef {
    uint8_t def{};  // sprite
    Blend blend{};
    float rate{};                   // particles per second
    float half{}, half_spread{};    // m
    float cone{};                   // rad to each side of the direction, which is straight up in every template used
    float speed{}, speed_spread{};  // m/s
    float life{};                   // s
    float spin{};                   // rad/s to each side
    float growth{};                 // size gained per second, as a share of the size
    float drag{};                   // share of the way to `toward` per second
    vec3 toward{};                  // m/s
};
constexpr float kCone = 0.31415927f;  // 0.1 pi
constexpr std::array<EmitterDef, static_cast<size_t>(EmitterKind::Count)> kEmitters = {{
    // Bug hole, flags 0x2f2.
    {6, Blend::Alpha, 25.0f, 1.5f, 0.3f, kCone, 9.0f, 0.4f, 1.5f, 4.0f, -0.2f, 1.0f, {}},
    // Dust, 0x2e2.
    {6, Blend::Alpha, 12.0f, 7.0f, 0.3f, kCone, 14.4f, 0.4f, 4.5f, 4.0f, 0.4f, 0.0f, {}},
    // Endgame, 0x2e2: half size 3 or 4, by chance.
    {6, Blend::Alpha, 12.0f, 3.5f, 0.8f, kCone, 5.4f, 0.4f, 6.0f, 4.0f, 0.4f, 0.0f, {}},
    // Flare, 0xf2 (additive), sprite smoke.ppm.
    {9, Blend::Additive, 12.5f, 0.525f, 0.15f, kCone, 3.5f, 0.08f, 1.25f, 4.0f, -0.2f, 1.0f, {}},
    // Camp fire, 0x2e2.
    {6, Blend::Alpha, 25.0f, 1.5f, 0.3f, kCone, 5.4f, 0.4f, 1.5f, 4.0f, -0.2f, 0.0f, {}},
    // Burning unit, 0x20e2: rises towards (0, 0, 2); the rate comes from the fuel.
    {0x0f, Blend::Additive, 36.0f, 0.7f, 0.1f, 4.0f * kCone, 2.0f, 0.4f, 2.5f, 3.0f, -0.2f, 0.7f, {0.0f, 0.0f, 2.0f}},
}};
constexpr float kShakeRadians = 0.01f;  // 0x55c31c
constexpr float kShakeAtRim = 0.5f;     // count 50 of the message times 0.01 (0x55c370)

std::array<render::PolyVertex, 4> quad(const std::array<vec3, 4>& at, const UvRect& uv, render::Argb colour) {
    return {{
        {at[0], colour, uv.u, uv.v},
        {at[1], colour, uv.u + uv.du, uv.v},
        {at[2], colour, uv.u + uv.du, uv.v + uv.dv},
        {at[3], colour, uv.u, uv.v + uv.dv},
    }};
}

// How many steps of `step` fit between start and limit with a frame of `size` still inside.
int cells(float start, float step, float size, float lim) {
    if (!(step > 0.0f)) return 1;
    return std::max(1, 1 + static_cast<int>(std::floor((lim - start - size) / step + 1e-3f)));
}

constexpr float kGasSeconds = 1.5f;

}  // namespace

UvRect frame_uv(uint8_t def, int frame) {
    const SpriteDef& d = kSpriteDefs[def];
    const int cols = cells(d.u, d.step_u, d.size_u, d.lim_u);
    const int rows = cells(d.v, d.step_v, d.size_v, d.lim_v);
    const int i = std::clamp(frame, 0, d.frames - 1);
    return {d.u + static_cast<float>(i % cols) * d.step_u, d.v + static_cast<float>((i / cols) % rows) * d.step_v,
            d.size_u, d.size_v};
}

EffectSystem::EffectSystem(const units::AttrTable& attr, GroundHeight ground)
    : attr_(attr), ground_(std::move(ground)) {}

void EffectSystem::set_texture_lookup(const std::function<render::TextureId(std::string_view path)>& lookup) {
    for (size_t i = 0; i < kSpriteDefs.size(); ++i)
        textures_[i] = lookup ? lookup(kSpriteDefs[i].texture) : render::kNoTexture;
}

float EffectSystem::random(float from, float to) {
    return from + (to - from) * static_cast<float>(rand_.next()) / static_cast<float>(MsvcRand::kMax);
}

Particle* EffectSystem::spawn(const Sprite& s, vec3 at) {
    if (particles_.size() >= kMaxParticles) return nullptr;
    Particle p;
    p.def = s.def;
    p.blend = s.blend;
    p.half = s.half;
    p.half_h = s.half_h > 0.0f ? s.half_h : s.half;
    p.rate = s.rate;
    p.colour = s.colour;
    p.owner = s.owner;
    p.position = at;
    p.previous = at;
    particles_.push_back(p);
    return &particles_.back();
}

bool EffectSystem::busy(units::UnitId owner, uint8_t def, float min_age) const {
    return std::any_of(particles_.begin(), particles_.end(),
                       [&](const Particle& p) { return p.owner == owner && p.def == def && p.age < min_age; });
}

void EffectSystem::add_shake(vec3 position, float strength, double seconds, float radius) {
    shakes_.push_back({position, strength, seconds, radius, 0.0});
}

void EffectSystem::land(const Particle& drop, float ground) {
    if (splats_.size() >= kMaxSplats) splats_.erase(splats_.begin());
    Splat s;
    // gib_sprite_spawn_42ef10: splat sprites 3 to 5 in the colour of the drop (0 to 2), half size (6 to 14) · drop ·
    // 0.3.
    s.def = static_cast<uint8_t>(drop.def + 3);
    s.half = random(6.0f, 14.0f) * drop.half * 0.3f;
    s.angle = random(0.0f, 6.2831853f);
    s.position = {drop.position.x, drop.position.y, ground};
    splats_.push_back(s);
}

bool EffectSystem::drift(Particle& p, float dt) {
    p.position += vec3{random(-0.5f, 0.5f), random(-0.5f, 0.5f), kPuffRise + random(-0.5f, 0.5f)} * dt;
    const float shrink = std::pow(kPuffShrink, dt * kFrameRate);
    p.half *= shrink;
    p.half_h *= shrink;
    const auto frames = static_cast<float>(kSpriteDefs[p.def].frames);
    p.colour = grey(1.0f - p.frame / frames);
    return p.frame < frames - 1.0f;
}

bool EffectSystem::fall(Particle& p, float dt) {
    p.frame = std::min(p.frame, static_cast<float>(kSpriteDefs[p.def].frames - 1));
    p.velocity.z -= kGravity * dt;
    p.position += p.velocity * dt;
    if (p.splat && ground_) {
        const auto ground = ground_(p.position.x, p.position.y);
        if (ground && p.position.z <= *ground) {
            land(p, *ground);
            return false;
        }
    }
    return p.age <= kDropSeconds;
}

bool EffectSystem::billow(Particle& p, float dt) {
    const EmitterDef& d = kEmitters[p.rule];
    p.velocity += (d.toward - p.velocity) * (d.drag * dt);
    p.position += p.velocity * dt;
    p.half *= 1.0f + d.growth * dt;
    p.half_h *= 1.0f + d.growth * dt;
    p.frame = std::fmod(p.frame, static_cast<float>(kSpriteDefs[p.def].frames));
    p.colour = grey(1.0f - p.age / d.life);
    return p.age < d.life;
}

bool EffectSystem::emit(Emitter& e, float dt, const units::UnitList* units) {
    const EmitterDef& d = kEmitters[static_cast<size_t>(e.kind)];
    float rate = d.rate;
    if (e.follow != units::kNoUnit) {
        // entry_fade_42f2b0: the fuel burns at half a second per second, the flames thin out in the last six.
        const units::Unit* u = units ? units->find(e.follow) : nullptr;
        e.fuel -= 0.5f * dt;
        if (!u || e.fuel <= 0.0f) return false;
        e.position = u->position;
        rate = std::min(d.rate, e.fuel * 6.0f);
    }
    if (e.seconds >= 0.0f) {
        e.seconds -= dt;
        if (e.seconds < 0.0f) return false;
    }
    const float every = 1.0f / (rate * emitter_rate_);
    e.due += dt;
    const int count = static_cast<int>(e.due / every);
    e.due -= static_cast<float>(count) * every;
    for (int i = 0; i < count; ++i) {
        const float half = random(d.half - d.half_spread, d.half + d.half_spread);
        Particle* p = spawn({d.def, half, 0.0f, kFrameRate, d.blend}, e.position);
        if (!p) continue;
        p->motion = Motion::Emitted;
        p->rule = static_cast<uint8_t>(e.kind);
        p->angle = random(0.0f, 6.2831853f);
        p->spin = random(-d.spin, d.spin);
        const float a = random(-d.cone, d.cone), b = random(-d.cone, d.cone);
        p->velocity = vec3{std::sin(b), std::sin(a), std::cos(a) * std::cos(b)} *
                      random(d.speed - d.speed_spread, d.speed + d.speed_spread);
    }
    return true;
}

// One tick of a particle; false: it is gone.
bool EffectSystem::advance(Particle& p, float dt) {
    p.previous = p.position;
    p.age += dt;
    p.frame += p.rate * dt;
    p.angle += p.spin * dt;
    if (p.motion == Motion::Puff) return drift(p, dt);
    if (p.motion == Motion::Drop) return fall(p, dt);
    if (p.motion == Motion::Emitted) return billow(p, dt);
    if (p.motion == Motion::Flame) return stream(p, dt);
    if (p.motion == Motion::Fire) {
        p.frame = std::fmod(p.frame, static_cast<float>(kSpriteDefs[p.def].frames));
        return p.age < kFireSeconds;
    }
    if (p.motion == Motion::Gas) {
        p.position += p.velocity * dt;
        const auto a = static_cast<uint32_t>(std::max(0.0f, 1.0f - p.age / kGasSeconds) * 140.0f);
        p.colour = (p.colour & 0x00ffffffu) | (a << 24);
        return p.age < kGasSeconds;
    }
    return p.frame < static_cast<float>(kSpriteDefs[p.def].frames);
}

void EffectSystem::tick(const EffectInput& in, float dt, uint64_t tick) {
    tick_ = tick;
    dt_ = dt;
    std::erase_if(particles_, [&](Particle& p) { return !advance(p, dt); });
    std::erase_if(splats_, [&](Splat& s) { return (s.age += dt) > kSplatSeconds; });
    std::erase_if(rings_, [&](Ring& r) { return (r.age += dt) * r.growth > r.size; });
    std::erase_if(bursts_, [&](Burst& b) {
        b.wait -= dt;
        if (b.wait > 0.0f) return false;
        burst(b.position, b.size);
        return true;
    });
    std::erase_if(chunks_, [&](Chunk& c) { return !tumble(c, dt); });
    std::erase_if(shakes_, [&](Shake& s) {
        s.age += dt;
        if (s.age > s.seconds) s.strength -= dt;
        return !(s.strength > 0.0f);
    });
    noise_ = {random(-1.0f, 1.0f), random(-1.0f, 1.0f)};
    if (in.events && in.units) {
        in.events->read(cursor_, [&](const GameEvent& e) {
            if (e.kind == EventKind::UnitDamaged) on_damage(e, *in.units);
            if (e.kind == EventKind::UnitKilled) on_killed(e, *in.units);
            if (e.kind == EventKind::NovaBomb && e.b != 0) nova_blast(e.pos);  // b = 1: detonated
        });
    }
    for (const ShotVisual& v : in.visuals)
        if (v.created_tick == tick) on_shot(v);
    trails(in, dt);
    std::erase_if(emitters_, [&](Emitter& e) { return !emit(e, dt, in.units); });
    if (tick % 3 == 0)
        for (const vec3 g : in.gas_clouds) gas_puff(g);
}

ShakeAngles EffectSystem::shake_at(vec3 eye) const {
    float sum = 0.0f;
    for (const Shake& s : shakes_) {
        const float d = distance(s.position, eye);
        if (d < s.radius) sum += (s.strength * (kShakeAtRim - 1.0f) / s.radius * d + s.strength) * kShakeRadians;
    }
    return {noise_.pitch * sum, noise_.yaw * sum};
}

void EffectSystem::draw_particle(render::SceneSink& sink, const mat4& view, const Particle& p, float alpha) const {
    const vec3 c = transform_point(view, p.previous + (p.position - p.previous) * alpha);
    const float cs = std::cos(p.angle), sn = std::sin(p.angle), w = p.half, h = p.half_h;
    const auto at = [&](float x, float y) { return vec3{c.x + x * cs - y * sn, c.y + x * sn + y * cs, c.z}; };
    const auto v =
        quad({at(-w, h), at(w, h), at(w, -h), at(-w, -h)}, frame_uv(p.def, static_cast<int>(p.frame)), p.colour);
    sink.submit_polygon(p.blend == Blend::Additive ? render::PolyKind::Additive : render::PolyKind::Alpha, v,
                        textures_[p.def]);
}

void EffectSystem::draw_splat(render::SceneSink& sink, const mat4& view, const Splat& s) const {
    const float cs = std::cos(s.angle) * s.half, sn = std::sin(s.angle) * s.half;
    const std::array<vec3, 4> corners = {
        {{-cs - sn, cs - sn, 0.0f}, {cs - sn, cs + sn, 0.0f}, {cs + sn, -cs + sn, 0.0f}, {-cs + sn, -cs - sn, 0.0f}}};
    std::array<vec3, 4> at;
    for (size_t i = 0; i < 4; ++i) {
        vec3 w = s.position + corners[i];
        if (ground_)
            if (const auto z = ground_(w.x, w.y)) w.z = *z;
        w.z += kSplatLift;
        at[i] = transform_point(view, w);
    }
    const float fade = std::max(0.0f, s.age - kSplatFadeFrom) * kSplatFadePerSecond / 255.0f;
    const auto a = static_cast<uint32_t>(std::clamp(1.0f - fade, 0.0f, 1.0f) * 255.0f);
    const auto v = quad(at, frame_uv(s.def, static_cast<int>(s.age * kFrameRate)), (a << 24) | 0x00ffffff);
    sink.submit_polygon(render::PolyKind::Alpha, v, textures_[s.def]);
}

void EffectSystem::draw_ring(render::SceneSink& sink, const mat4& view, const Ring& r, float age) const {
    const float size = age * r.growth;
    const render::Argb colour = grey(1.0f - size / r.size);
    const MeshData& mesh = meshes_[static_cast<size_t>(r.mesh)];
    for (size_t i = 0; i + 3 <= mesh.corners.size(); i += 3) {
        std::array<render::PolyVertex, 3> v;
        for (size_t k = 0; k < 3; ++k) {
            const RingCorner& c = mesh.corners[i + k];
            const vec3 world = r.position + c.pos * size - vec3{0.0f, 0.0f, kRingDrop};
            v[k] = {transform_point(view, world), colour, c.u, c.v};
        }
        sink.submit_polygon(render::PolyKind::Additive, v, mesh.texture);
    }
}

void EffectSystem::draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const {
    for (const Chunk& c : chunks_) draw_chunk(sink, view.world_to_view, c, time.alpha);
    for (const Splat& s : splats_) draw_splat(sink, view.world_to_view, s);
    for (const Trail& t : trails_) draw_trail(sink, view.world_to_view, t);
    for (const Ring& r : rings_)
        draw_ring(sink, view.world_to_view, r, std::max(0.0f, r.age - dt_ * (1.0f - time.alpha)));
    for (const Particle& p : particles_) draw_particle(sink, view.world_to_view, p, time.alpha);
}

void EffectSystem::clear() {
    particles_.clear();
    splats_.clear();
    shakes_.clear();
    rings_.clear();
    emitters_.clear();
    chunks_.clear();
    trails_.clear();
    bursts_.clear();
}

}  // namespace restta::game::effects
