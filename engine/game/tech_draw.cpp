// Drawing of nova bombs and grenades, see tech_draw.h.
#include "game/tech_draw.h"

#include "core/log.h"
#include "game/units/unit_draw.h"
#include "render/scene_sink.h"
#include "world/camera.h"

#include <utility>

namespace restta::game {

TechDrawer::Model TechDrawer::load(gfx::ModelLibrary& models, const char* path) {
    Model m;
    const auto id = models.load(path, 1.0f);
    if (!id) {
        log::warn("tech items: model %s: %s", path, id.error().c_str());
        return m;
    }
    m.model = models.get(*id);
    if (m.model && m.model->model.levels.empty()) m.model = nullptr;
    if (m.model) m.pose = render::rest_pose(m.model->model);
    return m;
}

TechDrawer::TechDrawer(gfx::ModelLibrary& models, Look look)
    : look_(std::move(look)),
      bomb_(load(models, "Export/Pows/novabomb.pow")),
      grenade_(load(models, "Export/Pows/grenade.pow")),
      waypoint_(load(models, "Export/Pows/DNYFormationGO.pow")) {}

void TechDrawer::draw_model(const Model& m, vec3 at, render::SceneSink& sink, const world::CameraView& view) const {
    if (!m.model) return;
    render::MeshDrawParams params;
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = look_.lighting;
    params.texture_alpha = look_.texture_alpha;
    params.model_to_world = units::unit_model_to_world(at, 0.0f);
    uint32_t mask = view.frustum.full_mask();
    const assets::PdoModel& model = m.model->model;
    if (!view.frustum.test_sphere({transform_point(params.model_to_world, model.extent), model.radius}, mask)) return;
    params.clip_mask = mask;
    (void)render::draw_mesh(sink, model.levels[0], {m.pose, m.model->material_textures}, params);
}

void TechDrawer::draw(const NovaBombSystem& bombs, const TechSystem& tech, render::SceneSink& sink,
                      const world::CameraView& view) const {
    constexpr vec3 kOnGround{0.0f, 0.0f, 0.45f};  // 0x55c3b4, like the mines
    for (const NovaBombSystem::Pending& p : bombs.pending()) draw_model(bomb_, p.position + kOnGround, sink, view);
    for (const vec3 p : bombs.lying()) draw_model(bomb_, p + kOnGround, sink, view);
    for (const TechSystem::Gas& g : tech.gas())
        if (!g.landed) draw_model(grenade_, g.position, sink, view);
}

void TechDrawer::draw_waypoints(std::span<const vec3> points, render::SceneSink& sink,
                                const world::CameraView& view) const {
    for (const vec3& p : points) draw_model(waypoint_, p, sink, view);
}

}  // namespace restta::game
