// What the effect system keeps per tick: particles, splats, shakes, emitters, rings, chunks and trails.
#pragma once

#include "core/math.h"
#include "game/anim/animation.h"
#include "game/units/unit.h"
#include "render/scene_sink.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace restta::game::effects {

// How a sprite is mixed: flag 0x100000 of a particle draws additive (+0xf0), without it the quad is drawn with alpha.
enum class Blend : uint8_t { Additive, Alpha };

enum class Motion : uint8_t {
    Still,
    Drop,     // blood drop: flies and falls (gib_blood_update_42eda0)
    Puff,     // hit puff: rises, jitters and shrinks (effect_entry_update_42f150)
    Emitted,  // particle of an emitter, moved by its EmitterKind (particle_update_cb_4fd080)
    Gas,      // nerve gas cloud: drifts up and fades
    Flame,    // flame of a flamer or a tanker on its way to the target (0x48fc80)
    Fire,     // patch of burning ground (game/burning_ground.h): loops as long as the patch burns
};

// The emitter templates of message 0x1c13 to class 0x81 that the engine uses (effects.cpp, kEmitters).
enum class EmitterKind : uint8_t {
    BugholeSmoke,  // 0x43b540
    Dust,          // c2m2, c2m4 (0x4c5010, 0x4cf930)
    EndgameDust,   // 0x4ed5b0
    Flare,         // c1m7 (0x4d29d0)
    CampSmoke,     // c1m3 (0x4b4910)
    Burning,       // a unit on fire (gib_fire_part_create_42eb90)
    Count,
};

struct Particle {
    uint8_t def = 0;  // index into kSpriteDefs
    Blend blend = Blend::Additive;
    Motion motion = Motion::Still;
    bool splat = false;   // drop that leaves a splat where it meets the ground (flag 1 of 0x42e760)
    float half = 1.0f;    // half width of the quad, m
    float half_h = 1.0f;  // half height
    float rate = 30.0f;   // frames of the sheet per second
    float frame = 0.0f;
    float age = 0.0f;    // s
    float angle = 0.0f;  // rotation of the quad, rad
    float spin = 0.0f;   // rad/s
    // Emitted: the EmitterKind. Flame: 1 from a tanker. velocity is the direction of a flame.
    uint8_t rule = 0;
    float travel = 0.0f;  // flame: metres flown
    float reach = 0.0f;   // flame: metres it flies
    render::Argb colour = 0xffffffff;
    vec3 position;
    vec3 previous;  // position of the tick before, for the picture between two ticks
    vec3 velocity;
    units::UnitId owner = units::kNoUnit;  // shooter of a hit flash or gun smoke
    uint32_t patch = 0;                    // fire: FirePatch::id
};

// Blood splat lying on the ground (gib_sprite_spawn_42ef10: a quad laid onto the terrain).
struct Splat {
    uint8_t def = 3;
    float half = 0.5f;
    float angle = 0.0f;
    float age = 0.0f;
    vec3 position;
};

// Entry of the camera manager's list (message 0x637 to 0x47aba0): full strength for `seconds`, then it loses one unit
// of strength per second.
struct Shake {
    vec3 position;
    float strength = 0.0f;
    double seconds = 0.0f;
    float radius = 0.0f;
    double age = 0.0;
};

// Camera angles added by the shake, radians.
struct ShakeAngles {
    float pitch = 0.0f;
    float yaw = 0.0f;
};

// A running emitter. Without an end it runs to the end of the mission, like the smoke of a destroyed bug hole.
struct Emitter {
    vec3 position;
    EmitterKind kind = EmitterKind::BugholeSmoke;
    float due = 0.0f;                       // s not yet turned into particles
    double seconds = -1.0;                  // time left; below zero: no end
    units::UnitId follow = units::kNoUnit;  // burning unit
    float fuel = 0.0f;                      // burning: part time of 0x42f2b0
};

// The models the effects draw.
enum class Mesh : uint8_t { SmokeWave, ShockWave, Rock1, Rock2, Rock3, TankerChunk, Count };

// Smoke wave or shock wave of an explosion (shockwave_spawn_490fd0): the model, grown from nothing to its last size
// while it turns from white to black.
struct Ring {
    vec3 position;
    float age = 0.0f;  // s
    float size = 18.75f;
    float growth = 25.0f;  // size per second
    Mesh mesh = Mesh::SmokeWave;
};

// The second burst of an air strike bomb, half a second after the first.
struct Burst {
    vec3 position;
    float size = 7.0f;
    float wait = 0.5f;  // s
};

// What throw_chunks throws: one of `variants` models from `first` on.
struct Debris {
    Mesh first = Mesh::Rock1;
    int variants = 1;
    float force = 0.0f;  // impulse, divided by the mass of the piece
    float scale = 1.0f;
};

// A rock or a piece of the tanker in the air (class 188, 0x472440): flies, bounces and stays where it comes to rest.
struct Chunk {
    Mesh mesh = Mesh::Rock1;
    float scale = 1.0f;
    vec3 position;
    vec3 previous;
    vec3 velocity;
    vec3 axis{0.0f, 0.0f, 1.0f};
    float angle = 0.0f;
    float spin = 0.0f;  // rad/s
    bool rest = false;
};

// The pieces of one tanker, gone at the end of their clip (0x44dcd0).
struct Gibs {
    vec3 position;
    float yaw = 0.0f;
    anim::AnimationPlayer player;
};

// Something that draws a smoke trail this tick: a rocket or one engine of a fighter (message 0x1313, class 0xf2).
struct TrailSource {
    uint64_t key = 0;  // the same from tick to tick
    vec3 position;
    bool jet = false;
};

struct TrailNode {
    vec3 position;
    float age = 0.0f;  // s
};

struct Trail {
    uint64_t key = 0;
    bool jet = false;
    bool fed = false;  // a source added a node this tick
    std::vector<TrailNode> nodes;
};

// One corner of that model at size 1; three of them in a row make a triangle.
struct RingCorner {
    vec3 pos;
    float u = 0.0f, v = 0.0f;
};

inline constexpr float kFrameRate = 30.0f;   // assumption: the original counts its speeds per frame at 30 Hz
inline constexpr float kRingGrowth = 25.0f;  // size per second: 0.25 of message 0x1c13 times 100 (0x55c318)
inline constexpr float kRingSize = 18.75f;   // last size: 15 of the message times 1.25 (0x55c384)
inline constexpr size_t kMaxChunks = 100;    // the oldest goes first
inline constexpr size_t kMaxParticles = 1500;
inline constexpr size_t kMaxSplats = 300;

}  // namespace restta::game::effects
