// Picture of the psychic powers, see psychic_draw.h.
#include "game/psychic_draw.h"

#include "render/scene_sink.h"
#include "world/camera.h"

#include <array>
#include <cmath>
#include <optional>

namespace restta::game {

namespace {

constexpr float kFlareLift = 2.0f;           // 0x55c358
constexpr float kFlareHalf = 0.8f;           // start size of the sprite, grows 1 m per second
constexpr float kGlowHalf = 0.9f;            // controlled bug
constexpr float kTowardsEye = 3.0f;          // flare and glow in front of the body they sit in
constexpr float kIconDepth = 0.1f;           // of the hole's: the icon stays in front of the terrain
constexpr float kIconHalfPerDepth = 0.035f;  // about 32 pixels on a 480 line picture

struct Quad {
    vec3 centre{};  // view space
    float half = 0.0f;
    render::Argb colour = 0xffffffffu;
};

void submit(render::SceneSink& sink, render::PolyKind kind, render::TextureId texture, const Quad& q) {
    const vec3 c = q.centre;
    const float h = q.half;
    const std::array<render::PolyVertex, 4> v = {{{{c.x - h, c.y + h, c.z}, q.colour, 0.0f, 0.0f},
                                                  {{c.x + h, c.y + h, c.z}, q.colour, 1.0f, 0.0f},
                                                  {{c.x + h, c.y - h, c.z}, q.colour, 1.0f, 1.0f},
                                                  {{c.x - h, c.y - h, c.z}, q.colour, 0.0f, 1.0f}}};
    sink.submit_polygon(kind, v, texture);
}

struct Scene {
    const units::UnitList& units;
    render::SceneSink& sink;
    const world::CameraView& view;
};

// View space position of the unit, pulled towards the eye so its own body does not hide the sprite.
std::optional<vec3> place(const Scene& scene, units::UnitId id, float lift) {
    const units::Unit* u = scene.units.find(id);
    if (!u || u->has(units::UnitHidden)) return std::nullopt;
    const vec3 c = transform_point(scene.view.world_to_view, u->position + vec3{0.0f, 0.0f, lift});
    // Along the line of sight, so the spot on the screen stays.
    const float d = std::sqrt(c.x * c.x + c.y * c.y + c.z * c.z);
    return d > 2.0f * kTowardsEye ? c * ((d - kTowardsEye) / d) : c;
}

void draw_flares(const PsychicSystem& system, const Scene& scene, render::TextureId texture) {
    for (const PsychicSystem::Flare& f : system.flares()) {
        const auto c = place(scene, f.unit, kFlareLift);
        if (!c) continue;
        const float age = static_cast<float>(f.age);
        const float fade = 1.0f - age / static_cast<float>(kFlareSeconds);
        const auto grey = static_cast<render::Argb>(fade * 255.0f);
        submit(scene.sink, render::PolyKind::Additive, texture,
               {*c, kFlareHalf + age, 0xff000000u | (grey << 16) | (grey << 8) | grey});
    }
    for (const auto& [id, left] : system.controlled())
        if (const auto c = place(scene, id, kFlareLift))
            submit(scene.sink, render::PolyKind::Additive, texture, {*c, kGlowHalf});
}

void draw_sensed_holes(const PsychicSystem& system, const Scene& scene, render::TextureId texture) {
    for (const auto& [id, left] : system.revealed()) {
        const units::Unit* u = scene.units.find(id);
        if (!u || u->type != units::kBugholeType) continue;
        if (const auto at = place(scene, id, 0.0f)) {
            const vec3 c = *at * kIconDepth;
            submit(scene.sink, render::PolyKind::Alpha, texture, {c, std::abs(c.z) * kIconHalfPerDepth});
        }
    }
}

}  // namespace

void draw_psychic(const PsychicPicture& picture, render::SceneSink& sink, const world::CameraView& view) {
    const Scene scene{picture.units, sink, view};
    draw_flares(picture.system, scene, picture.textures.flare);
    draw_sensed_holes(picture.system, scene, picture.textures.hole);
}

}  // namespace restta::game
