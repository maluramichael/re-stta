// Sprite effects of the fight: hit flashes, gun smoke, explosions, bug blood with its splats on the ground, the end of
// a bug hole and the camera shake. Display only: the system reads events and shot pictures, owns its random numbers
// and writes nothing back, so the simulation (sim_hash) is the same with and without it.
//
// Original: particles of 0x60 bytes in the list +0xd0 of the world (list_d0_add_entry_538f00 0x538f00), drawn as
// camera facing quads by view_nodes_draw_539b50 and animated by sprite_anim_step 0x536900. The spawn values stand at
// the places of effect_spawns.cpp. docs/engine/spielmechanik.md, section Effects.
#pragma once

#include "core/interp.h"
#include "core/math.h"
#include "core/random.h"
#include "game/effects/sprite_defs.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "render/scene_sink.h"
#include "world/camera.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace restta::game::effects {

// How a sprite is mixed: flag 0x100000 of a particle draws additive (+0xf0), without it the quad is drawn with alpha.
enum class Blend : uint8_t { Additive, Alpha };

enum class Motion : uint8_t {
    Still,
    Drop,   // blood drop: flies and falls (gib_blood_update_42eda0)
    Puff,   // hit puff: rises, jitters and shrinks (effect_entry_update_42f150)
    Smoke,  // emitter particle: slows down, shrinks and fades (particle_update_cb_4fd080)
    Gas,    // nerve gas cloud: drifts up and fades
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
    float age = 0.0f;  // s
    render::Argb colour = 0xffffffff;
    vec3 position;
    vec3 previous;  // position of the tick before, for the picture between two ticks
    vec3 velocity;
    units::UnitId owner = units::kNoUnit;  // shooter of a hit flash or gun smoke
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

// Black smoke over a destroyed bug hole: emitter of message 0x1c13 to class 0x81 (flags 0x2f2), runs to the end of
// the mission.
struct Emitter {
    vec3 position;
    float due = 0.0f;  // s not yet turned into particles
};

// Smoke wave of an explosion (shockwave_spawn_490fd0): the model Export/Pows/smokewave.pow, grown from nothing to its
// last size while it turns from white to black.
struct Ring {
    vec3 position;
    float age = 0.0f;  // s
};

// One corner of that model at size 1; three of them in a row make a triangle.
struct RingCorner {
    vec3 pos;
    float u = 0.0f, v = 0.0f;
};

inline constexpr float kRingGrowth = 25.0f;  // size per second: 0.25 of message 0x1c13 times 100 (0x55c318)
inline constexpr float kRingSize = 18.75f;   // last size: 15 of the message times 1.25 (0x55c384)
inline constexpr size_t kMaxParticles = 1500;
inline constexpr size_t kMaxSplats = 300;

// What one tick of the system reads.
struct EffectInput {
    const EventQueue* events = nullptr;
    const units::UnitList* units = nullptr;
    std::span<const ShotVisual> visuals;
    std::span<const Projectile> projectiles;
    std::span<const vec3> gas_clouds;  // nerve gas of the tech items (game/tech.h)
};

class EffectSystem {
public:
    using GroundHeight = std::function<std::optional<float>(float x, float y)>;

    explicit EffectSystem(const units::AttrTable& attr, GroundHeight ground = {});

    // Loads the textures of all sprite definitions, like the original at mission start.
    void set_texture_lookup(const std::function<render::TextureId(std::string_view path)>& lookup);

    void set_ring_mesh(std::vector<RingCorner> corners, render::TextureId texture) {
        ring_mesh_ = std::move(corners);
        ring_texture_ = texture;
    }

    void tick(const EffectInput& in, float dt, uint64_t tick);
    void draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const;
    // Offset of the view angles for a camera at eye; changes every call of tick.
    ShakeAngles shake_at(vec3 eye) const;
    void add_shake(vec3 position, float strength, double seconds, float radius);
    // Particle quality of the options (0 to 2): scales the rate of the emitters (emitter_mgr_on_message_4fc750).
    void set_detail(int level) { emitter_rate_ = level <= 0 ? 0.3f : level == 1 ? 0.6f : 1.0f; }
    void clear();

    std::span<const Particle> particles() const { return particles_; }
    std::span<const Splat> splats() const { return splats_; }
    std::span<const Shake> shakes() const { return shakes_; }
    std::span<const Ring> rings() const { return rings_; }
    std::span<const Emitter> emitters() const { return emitters_; }

private:
    // Values of one new particle; spawn() fills in the rest.
    struct Sprite {
        uint8_t def = 0;
        float half = 1.0f;
        float half_h = 0.0f;  // 0: as half
        float rate = 30.0f;
        Blend blend = Blend::Additive;
        render::Argb colour = 0xffffffff;
        units::UnitId owner = units::kNoUnit;
    };

    Particle* spawn(const Sprite& s, vec3 at);
    // True while the shooter still has a particle of this sprite younger than min_age.
    bool busy(units::UnitId owner, uint8_t def, float min_age) const;
    float random(float from, float to);

    void on_shot(const ShotVisual& v);
    void on_hit_flash(const ShotVisual& v);
    void on_gun_smoke(const ShotVisual& v);
    void on_damage(const GameEvent& e, const units::UnitList& units);
    void on_killed(const GameEvent& e, const units::UnitList& units);
    void blood(const GameEvent& e, const units::Unit& victim, const units::UnitList& units);
    void hit_puff(vec3 at);
    void bughole_destroyed(vec3 at);
    void nova_blast(vec3 at);
    void gas_puff(vec3 at);
    void rocket_smoke(std::span<const Projectile> projectiles);
    void emit(Emitter& e, float dt);

    bool advance(Particle& p, float dt);
    bool drift(Particle& p, float dt);          // hit puff
    bool fall(Particle& p, float dt);           // blood drop
    static bool billow(Particle& p, float dt);  // emitter smoke
    void land(const Particle& drop, float ground);
    void draw_particle(render::SceneSink& sink, const mat4& view, const Particle& p, float alpha) const;
    void draw_splat(render::SceneSink& sink, const mat4& view, const Splat& s) const;
    void draw_ring(render::SceneSink& sink, const mat4& view, const Ring& r, float age) const;

    const units::AttrTable& attr_;
    GroundHeight ground_;
    std::array<render::TextureId, kSpriteDefs.size()> textures_{};
    std::vector<Particle> particles_;
    std::vector<Splat> splats_;
    std::vector<Shake> shakes_;
    std::vector<Ring> rings_;
    std::vector<Emitter> emitters_;
    std::vector<RingCorner> ring_mesh_;
    render::TextureId ring_texture_ = render::kNoTexture;
    MsvcRand rand_;
    ShakeAngles noise_;  // factors of -1 to 1, drawn once per tick
    uint64_t cursor_ = 0;
    uint64_t tick_ = 0;
    float dt_ = 0.0f;
    float emitter_rate_ = 1.0f;
};

// Top left corner and size in UV of frame `frame` of a sprite sheet.
struct UvRect {
    float u, v, du, dv;
};
UvRect frame_uv(uint8_t def, int frame);

}  // namespace restta::game::effects
