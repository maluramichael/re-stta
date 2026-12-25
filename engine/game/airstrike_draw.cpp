// Drawing of the air strike, see airstrike_draw.h.
#include "game/airstrike_draw.h"

#include "core/log.h"
#include "game/units/unit_draw.h"
#include "render/mesh_draw.h"
#include "render/scene_sink.h"
#include "world/camera.h"

#include <array>
#include <cmath>

namespace restta::game {

namespace {

// DEVIATION: the original sets two particle effects 0x1313 per fighter at the wing tips; here two fading strips.
constexpr float kTrailLength = 60.0f;
constexpr float kTrailWidth = 0.35f;
constexpr float kTrailLift = 0.48f;  // slot_spawn_effects_45aa20, height of the effects over the fighter
constexpr float kWingShare = 0.6f;   // of the model radius, judged by eye
constexpr render::Argb kTrailNear = 0xff606468u;
constexpr render::Argb kTrailFar = 0xff000000u;

}  // namespace
void draw_trail(render::SceneSink& sink, const world::CameraView& view, const TrailStrip& strip) {
    const auto& [from, to, width, colour] = strip;
    const vec3 a = transform_point(view.world_to_view, from);
    const vec3 b = transform_point(view.world_to_view, to);
    const vec3 d = b - a;
    const float len = std::hypot(d.x, d.y);
    if (len < 1e-4f) return;
    const vec3 side{-d.y / len * width, d.x / len * width, 0.0f};
    const std::array<render::PolyVertex, 4> v = {{
        {a + side, colour, 0.0f, 0.0f},
        {b + side, kTrailFar, 1.0f, 0.0f},
        {b - side, kTrailFar, 1.0f, 1.0f},
        {a - side, colour, 0.0f, 1.0f},
    }};
    sink.submit_polygon(render::PolyKind::Additive, v, render::kNoTexture);
}

AirstrikeDrawer::Model AirstrikeDrawer::load(gfx::ModelLibrary& models, const char* path, float scale) {
    Model m;
    const auto id = models.load(path, scale);
    if (!id) {
        log::warn("airstrike: model %s: %s", path, id.error().c_str());
        return m;
    }
    m.loaded = models.get(*id);
    if (m.loaded && m.loaded->model.levels.empty()) m.loaded = nullptr;
    if (m.loaded) m.pose = render::rest_pose(m.loaded->model);
    return m;
}

AirstrikeDrawer::AirstrikeDrawer(gfx::ModelLibrary& models, render::MeshLighting lighting,
                                 std::function<bool(render::TextureId)> texture_alpha)
    : fighter_(load(models, "Export/Pows/tacfighter.pow", 1.0f)),
      bomb_(load(models, "Export/Pows/grenade.pow", 3.0f)),
      lighting_(lighting),
      texture_alpha_(std::move(texture_alpha)) {}

void AirstrikeDrawer::draw_model(const Model& m, vec3 at, float yaw, const Scene& scene) const {
    if (!m.loaded) return;
    const world::CameraView& view = scene.view;
    render::MeshDrawParams params;
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = lighting_;
    params.texture_alpha = texture_alpha_;
    params.model_to_world = units::unit_model_to_world(at, yaw);
    uint32_t mask = view.frustum.full_mask();
    const assets::PdoModel& model = m.loaded->model;
    if (!view.frustum.test_sphere({transform_point(params.model_to_world, model.extent), model.radius}, mask)) return;
    params.clip_mask = mask;
    (void)render::draw_mesh(scene.sink, model.levels[0], {m.pose, m.loaded->material_textures}, params);
}

void AirstrikeDrawer::draw(const std::vector<AirstrikeSystem::Strike>& strikes, render::SceneSink& sink,
                           const world::CameraView& view, const DrawTime& time) const {
    const Scene scene{sink, view};
    const float wing = fighter_.loaded ? fighter_.loaded->model.radius * kWingShare : 0.0f;
    for (const AirstrikeSystem::Strike& s : strikes) {
        const float yaw = std::atan2(s.direction.y, s.direction.x);
        const vec3 right{s.direction.y, -s.direction.x, 0.0f};
        for (const AirstrikeSystem::Fighter& f : s.fighters) {
            if (!s.flying) break;
            const vec3 at = f.draw_position.at(time);
            draw_model(fighter_, at, yaw, scene);
            for (const float side : {-wing, wing}) {
                const vec3 tip = at + right * side + vec3{0.0f, 0.0f, kTrailLift};
                draw_trail(sink, view, {tip, tip - s.direction * kTrailLength, kTrailWidth, kTrailNear});
            }
        }
        for (const AirstrikeSystem::Bomb& b : s.bombs) draw_model(bomb_, b.draw_position.at(time), yaw, scene);
    }
}

}  // namespace restta::game
