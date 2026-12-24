// Drawing of the mines, see mines_draw.h.
#include "game/mines_draw.h"

#include "core/log.h"
#include "game/units/unit_draw.h"
#include "render/scene_sink.h"
#include "world/camera.h"

#include <array>

namespace restta::game {

namespace {

constexpr int kSheetColumns = 4;
constexpr float kPicture = 0.25f;    // of the sheet
constexpr float kBlastSize = 4.0f;   // width and height
constexpr float kBlinkSize = 0.25f;  // width and height
constexpr float kBlinkLift = 0.25f;  // 0x55c418
constexpr float kModelLift = 0.45f;  // 0x55c3b4

struct Sprite {
    render::TextureId texture = render::kNoTexture;
    float size = 1.0f;
    int picture = 0;
};

// Square facing the camera with one picture of the sheet.
void draw_sprite(render::SceneSink& sink, vec3 p, const Sprite& s) {
    constexpr render::Argb kWhite = 0xffffffffu;
    const float r = s.size * 0.5f;
    const int column = s.picture % kSheetColumns;
    const int row = s.picture / kSheetColumns;
    const float u = static_cast<float>(column) * kPicture;
    const float v = static_cast<float>(row) * kPicture;
    const std::array<render::PolyVertex, 4> quad = {{
        {{p.x - r, p.y + r, p.z}, kWhite, u, v},
        {{p.x + r, p.y + r, p.z}, kWhite, u + kPicture, v},
        {{p.x + r, p.y - r, p.z}, kWhite, u + kPicture, v + kPicture},
        {{p.x - r, p.y - r, p.z}, kWhite, u, v + kPicture},
    }};
    sink.submit_polygon(render::PolyKind::Additive, quad, s.texture);
}

}  // namespace

MineDrawer::MineDrawer(gfx::ModelLibrary& models, Look look) : look_(std::move(look)) {
    constexpr const char* kPath = "Export/Pows/grenade.pow";
    const auto id = models.load(kPath, look_.scale);
    if (!id) {
        log::warn("mines: model %s: %s", kPath, id.error().c_str());
        return;
    }
    model_ = models.get(*id);
    if (model_ && model_->model.levels.empty()) model_ = nullptr;
    if (model_) pose_ = render::rest_pose(model_->model);
}

void MineDrawer::draw_model(vec3 at, render::SceneSink& sink, const world::CameraView& view) const {
    if (!model_) return;
    render::MeshDrawParams params;
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = look_.lighting;
    params.texture_alpha = look_.texture_alpha;
    params.model_to_world = units::unit_model_to_world(at, 0.0f);
    uint32_t mask = view.frustum.full_mask();
    const assets::PdoModel& model = model_->model;
    if (!view.frustum.test_sphere({transform_point(params.model_to_world, model.extent), model.radius}, mask)) return;
    params.clip_mask = mask;
    (void)render::draw_mesh(sink, model.levels[0], {pose_, model_->material_textures}, params);
}

void MineDrawer::draw(const MineSystem& system, render::SceneSink& sink, const world::CameraView& view,
                      const DrawTime& time) const {
    for (const MineSystem::Mine& m : system.mines()) {
        const vec3 at = m.draw_position.at(time);
        draw_model(at + vec3{0.0f, 0.0f, kModelLift}, sink, view);
        if (m.blink_tick && time.tick < *m.blink_tick + kMineBlinkTicks)
            draw_sprite(sink, transform_point(view.world_to_view, at + vec3{0.0f, 0.0f, kBlinkLift}),
                        {look_.blink, kBlinkSize, 0});
    }
    for (const MineSystem::Blast& b : system.blasts()) {
        if (time.tick < b.tick || time.tick >= b.tick + kMineBlastTicks) continue;
        draw_sprite(sink, transform_point(view.world_to_view, b.position),
                    {look_.blast, kBlastSize, static_cast<int>(time.tick - b.tick)});
    }
}

}  // namespace restta::game
