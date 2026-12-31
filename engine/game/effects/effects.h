// Sprite effects of the fight: hit flashes, gun smoke, explosions, bug blood with its splats on the ground, flames,
// smoke trails, rocks and tanker pieces, the end of a bug hole and the camera shake. Display only: the system reads
// events and shot pictures, owns its random numbers and writes nothing back, so the simulation (sim_hash) is the same
// with and without it.
//
// Original: particles of 0x60 bytes in the list +0xd0 of the world (list_d0_add_entry_538f00 0x538f00), drawn as
// camera facing quads by view_nodes_draw_539b50 and animated by sprite_anim_step 0x536900. The spawn values stand at
// the places of effect_spawns.cpp. Details: docs/engine/effects.md.
#pragma once

#include "core/interp.h"
#include "core/math.h"
#include "core/random.h"
#include "game/anim/animation.h"
#include "game/burning_ground.h"
#include "game/effects/effect_types.h"
#include "game/effects/sprite_defs.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "render/mesh_draw.h"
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

// What one tick of the system reads.
struct EffectInput {
    const EventQueue* events = nullptr;
    const units::UnitList* units = nullptr;
    std::span<const ShotVisual> visuals;
    std::span<const Projectile> projectiles;
    std::span<const vec3> gas_clouds;   // nerve gas of the tech items (game/tech.h)
    std::span<const TrailSource> jets;  // engines of the air strike fighters
    std::span<const FirePatch> fires;   // burning ground
};

// The pieces that fly off a bursting tanker (tankergibs.pow), a model with the clip "explode". Model, textures and
// keys belong to the model library of the mission.
struct GibsModel {
    const assets::PdoModel* model = nullptr;
    std::span<const render::TextureId> textures;
    const assets::KeyPools* pools = nullptr;
    render::MeshLighting lighting;
    std::function<bool(render::TextureId)> texture_alpha;
};

// White at 1, black and see-through at 0.
inline render::Argb grey(float level) {
    const auto k = static_cast<uint32_t>((level < 0.0f ? 0.0f : level > 1.0f ? 1.0f : level) * 255.0f);
    return (k << 24) | (k << 16) | (k << 8) | k;
}

class EffectSystem {
public:
    using GroundHeight = std::function<std::optional<float>(float x, float y)>;

    explicit EffectSystem(const units::AttrTable& attr, GroundHeight ground = {});

    // Loads the textures of all sprite definitions, like the original at mission start.
    void set_texture_lookup(const std::function<render::TextureId(std::string_view path)>& lookup);

    void set_mesh(Mesh mesh, std::vector<RingCorner> corners, render::TextureId texture) {
        meshes_[static_cast<size_t>(mesh)] = {std::move(corners), texture};
    }
    void set_tanker_gibs(GibsModel gibs) { gibs_model_ = std::move(gibs); }
    void set_trail_texture(render::TextureId texture) { trail_texture_ = texture; }

    void tick(const EffectInput& in, float dt, uint64_t tick);
    void draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const;
    // Offset of the view angles for a camera at eye; changes every call of tick.
    ShakeAngles shake_at(vec3 eye) const;
    void add_shake(vec3 position, float strength, double seconds, float radius);
    // An emitter of a mission script; seconds below zero: to the end of the mission.
    void add_emitter(EmitterKind kind, vec3 position, double seconds = -1.0) {
        emitters_.push_back({position, kind, 0.0f, seconds});
    }
    // Particle quality of the options (0 to 2): scales the rate of the emitters (emitter_mgr_on_message_4fc750).
    void set_detail(int level) { emitter_rate_ = level <= 0 ? 0.3f : level == 1 ? 0.6f : 1.0f; }
    void clear();

    std::span<const Particle> particles() const { return particles_; }
    std::span<const Splat> splats() const { return splats_; }
    std::span<const Shake> shakes() const { return shakes_; }
    std::span<const Ring> rings() const { return rings_; }
    std::span<const Emitter> emitters() const { return emitters_; }
    std::span<const Chunk> chunks() const { return chunks_; }
    std::span<const Trail> trails() const { return trails_; }
    std::span<const Gibs> gibs() const { return gibs_; }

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
    bool emit(Emitter& e, float dt, const units::UnitList* units);  // false: it is over

    // effect_soft.cpp
    struct DrawCamera {
        mat4 view, world;  // world to view and back
    };
    void draw_particle(render::SceneSink& sink, const DrawCamera& camera, const Particle& p, float alpha) const;
    // effect_flames.cpp
    void flame(const ShotVisual& v);
    static bool stream(Particle& p, float dt);
    void burning_ground(std::span<const FirePatch> fires);
    void ignite(const units::Unit& victim);
    // effect_trails.cpp
    void trails(const EffectInput& in, float dt);
    void feed(const TrailSource& source);
    void draw_trail(render::SceneSink& sink, const mat4& view, const Trail& t) const;
    // effect_debris.cpp
    void air_bomb(vec3 at, float size);
    void burst(vec3 at, float size);
    void throw_chunks(vec3 at, int count, const Debris& debris);
    bool tumble(Chunk& c, float dt);
    void draw_chunk(render::SceneSink& sink, const mat4& view, const Chunk& c, float alpha) const;
    // effect_tanker.cpp
    void tanker_destroyed(vec3 at, float yaw);
    void tanker_blood(vec3 at);
    void draw_gibs(render::SceneSink& sink, const world::CameraView& view, const Gibs& g, const DrawTime& time) const;

    bool advance(Particle& p, float dt);
    bool drift(Particle& p, float dt);          // hit puff
    bool fall(Particle& p, float dt);           // blood drop
    static bool billow(Particle& p, float dt);  // emitter particle
    void land(const Particle& drop, float ground);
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
    std::vector<Chunk> chunks_;
    std::vector<Trail> trails_;
    std::vector<Burst> bursts_;
    std::vector<Gibs> gibs_;
    GibsModel gibs_model_;
    struct MeshData {
        std::vector<RingCorner> corners;
        render::TextureId texture = render::kNoTexture;
    };
    std::array<MeshData, static_cast<size_t>(Mesh::Count)> meshes_;
    render::TextureId trail_texture_ = render::kNoTexture;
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
