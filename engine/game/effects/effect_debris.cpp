// Explosions that throw things: the bombs of the air strike (airstrike_message_459ea0), the rocks of a closing bug
// hole (spawn_random_debris_4722c0) and the pieces of a dying tanker (0x44ef90). The flight is the one of class 188
// (0x472440), as in mission/sequence_collapse.cpp for the rocks of a wall.
#include "game/effects/effects.h"

#include <algorithm>
#include <cmath>

namespace restta::game::effects {

namespace {

constexpr float kGravity = 9.8f;    // 0x55c464
constexpr float kRestSpeed = 2.0f;  // 0x55c358
constexpr float kBounce = 0.25f;    // 0x55c418
constexpr float kSpinBase = 1.5f;   // 0x55c354
constexpr float kLift = 1.8f;       // 0x55c494
constexpr float kLost = -100.0f;    // a piece without ground below it is dropped here
constexpr units::TypeId kRockType = 51;
constexpr units::TypeId kTankerChunkType = 53;
// Explosion types 1, 3, 4 and 6 of the bombs (mask 0x2d).
constexpr std::array<uint8_t, 4> kBombSprites = {0x22, 0x24, 0x25, 0x27};
constexpr float kShockSize = 25.0f;    // 20 of the message times 1.25
constexpr float kShockGrowth = 50.0f;  // 0.5 of the message times 100

vec3 rotate(vec3 v, vec3 axis, float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1.0f - c));
}

}  // namespace

void EffectSystem::air_bomb(vec3 at, float size) {
    // The message lasts 1 s and repeats after half a second.
    burst(at, size);
    bursts_.push_back({at, size});
}

void EffectSystem::burst(vec3 at, float size) {
    const auto sprite = [&] { return kBombSprites[static_cast<size_t>(rand_.next()) % kBombSprites.size()]; };
    spawn({sprite(), size}, at);
    rings_.push_back({at, 0.0f, kShockSize, kShockGrowth, Mesh::ShockWave});
    // One smaller explosion beside it, offset by the same amount along all three axes.
    const float share = static_cast<float>(rand_.next() % 60) * 0.01f + 0.1f;
    const float off = (static_cast<float>(rand_.next() % 90) * 0.01f + 0.1f - 0.5f) * 6.0f;
    const vec3 beside = at + vec3{off, off, off};
    spawn({sprite(), size * share}, beside);
    rings_.push_back({beside, 0.0f, kShockSize * share, kShockGrowth, Mesh::ShockWave});
}

void EffectSystem::throw_chunks(vec3 at, int count, const Debris& debris) {
    const units::AttrRecord& r = attr_[debris.first == Mesh::TankerChunk ? kTankerChunkType : kRockType];
    const float mass = r.stats.mass > 0.0f ? r.stats.mass : 400.0f;
    for (int i = 0; i < count; ++i) {
        if (chunks_.size() >= kMaxChunks) chunks_.erase(chunks_.begin());
        Chunk c;
        c.mesh = static_cast<Mesh>(static_cast<int>(debris.first) + rand_.next() % debris.variants);
        c.scale = debris.scale;
        c.position = at + vec3{0.0f, 0.0f, kLift};
        c.previous = c.position;
        const vec3 dir = normalize(vec3{random(-1.0f, 1.0f), random(-1.0f, 1.0f), random(0.0f, 2.0f)});
        c.velocity = dir * (debris.force * random(2.0f / 3.0f, 1.0f) / mass);
        c.axis = normalize(vec3{random(-1.0f, 1.0f), random(-1.0f, 1.0f), random(-1.0f, 1.0f)});
        c.spin = random(0.0f, 1.0f) + kSpinBase;
        chunks_.push_back(c);
    }
}

void EffectSystem::tanker_destroyed(vec3 at) {
    // Five chunks with a size of 20 to 79 percent of twice the model, and ten bursts of blood. The exploding model of
    // the original (tankerexplode.pow) is not shown.
    for (int i = 0; i < 5; ++i)
        throw_chunks(
            at, 1,
            {Mesh::TankerChunk, 1, random(4666.0f, 6999.0f), static_cast<float>(rand_.next() % 60 + 20) * 0.02f});
    for (int i = 0; i < 30; ++i) {
        Particle* p = spawn({2, random(0.3f, 0.8f), 0.0f, 9.0f, Blend::Alpha}, at + vec3{0.0f, 0.0f, 2.0f});
        if (!p) return;
        p->motion = Motion::Drop;
        p->velocity = vec3{random(-6.0f, 6.0f), random(-6.0f, 6.0f), random(0.0f, 6.0f)};
        p->splat = i % 3 == 0;
    }
}

bool EffectSystem::tumble(Chunk& c, float dt) {
    c.previous = c.position;
    if (c.rest) return true;
    c.velocity.z -= kGravity * dt;
    vec3 next = c.position + c.velocity * dt;
    const std::optional<float> floor = ground_ ? ground_(next.x, next.y) : std::nullopt;
    if (floor && next.z <= *floor && c.velocity.z < 0.0f) {
        next.z = *floor;
        const float speed = length(c.velocity);
        if (speed <= kRestSpeed) {
            c.velocity = {};
            c.rest = true;
        } else {
            // Assumption: the ground is level where it hits.
            c.velocity = (c.velocity / speed + vec3{0.0f, 0.0f, 2.0f}) * (speed * kBounce);
            c.axis = normalize(cross(vec3{0.0f, 0.0f, 1.0f}, c.velocity));
        }
    }
    c.position = next;
    if (!c.rest) c.angle += c.spin * dt;
    return next.z > kLost;
}

void EffectSystem::draw_chunk(render::SceneSink& sink, const mat4& view, const Chunk& c, float alpha) const {
    const MeshData& mesh = meshes_[static_cast<size_t>(c.mesh)];
    const vec3 at = c.previous + (c.position - c.previous) * alpha;
    constexpr render::Argb kLit = 0xffc0c0c0;
    for (size_t i = 0; i + 3 <= mesh.corners.size(); i += 3) {
        std::array<render::PolyVertex, 3> v;
        for (size_t k = 0; k < 3; ++k) {
            const RingCorner& m = mesh.corners[i + k];
            v[k] = {transform_point(view, at + rotate(m.pos, c.axis, c.angle) * c.scale), kLit, m.u, m.v};
        }
        sink.submit_polygon(render::PolyKind::World, v, mesh.texture);
    }
}

}  // namespace restta::game::effects
