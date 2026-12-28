#include "app/soldier_preview.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/unit_draw.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "world/camera.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <string_view>

namespace restta::app {

namespace units = game::units;

namespace {

constexpr float kDistance = 8.0f;      // eye to soldier, m
constexpr float kTargetHeight = 1.1f;  // middle of a soldier (model centre z 1.08)
constexpr float kHalfHeight = 1.5f;    // m shown above and below the target

// Looks at a soldier standing at the origin and facing +x, fitted into the rectangle of the draw and clipped to it
// (planes as in tools/render/modelshot.cpp). The empty frustum culls nothing.
world::CameraView preview_camera(const mods::ModDraw& d, const render::Display& display) {
    world::CameraView cv;
    cv.width = display.logical_width();
    cv.height = display.logical_height();
    const vec3 target{0.0f, 0.0f, kTargetHeight};
    cv.eye = target + normalize(vec3{1.0f, -0.35f, 0.2f}) * kDistance;
    cv.forward = normalize(target - cv.eye);
    cv.world_to_view = mat4::look_at(cv.eye, target, vec3{0.0f, 0.0f, 1.0f});
    const render::DepthLayer& layer = render::depth_layer(world::kMissionDepthLayer);
    const float half_w = static_cast<float>(d.w) * 0.5f, half_h = static_cast<float>(d.h) * 0.5f;
    const float focal = half_h * kDistance / kHalfHeight;
    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = layer.far_z;
    p.depth_min = layer.depth_min;
    p.depth_max = layer.depth_max;
    p.scale_x = focal;
    p.scale_y = -focal;
    p.center_x = static_cast<float>(d.x) + half_w;
    p.center_y = static_cast<float>(d.y) + half_h;
    p.view = cv.world_to_view;
    const vec3 normals[] = {
        {0, 0, -1}, {focal, 0, -half_w}, {-focal, 0, -half_w}, {0, focal, -half_h}, {0, -focal, -half_h}};
    p.clip_plane_count = static_cast<uint32_t>(std::size(normals));
    for (uint32_t i = 0; i < p.clip_plane_count; ++i)
        p.clip_planes[i] = {normalize(normals[i]), i == 0 ? vec3{0, 0, -layer.near_z} : vec3{0, 0, 0}};
    return cv;
}

units::Unit preview_unit(const units::Soldier& s) {
    units::Unit u;
    u.kind = units::UnitKind::Soldier;
    u.side = units::Side::Human;
    u.type = s.effective_type();
    u.weapons[0].type = s.equipment[units::kWeapon0];
    u.weapons[1].type = s.equipment[units::kWeapon1];
    u.health = u.max_health = 1.0f;
    u.place({0.0f, 0.0f, 0.0f}, 0.0f);
    return u;
}

}  // namespace

// One preview: a unit list of one soldier with its drawer, rebuilt when suit or weapons change.
struct SoldierPreview::View {
    std::array<units::TypeId, 3> look{};
    units::UnitList list;
    units::UnitDrawer drawer;
    uint32_t ticked = 0;

    explicit View(gfx::ModelLibrary& models) : drawer(models, units::type_table(), false) {}
};

SoldierPreview::SoldierPreview(const files::FileSystem& fs, gfx::TextureRegistry& textures)
    : fs_(fs), textures_(textures) {}

SoldierPreview::~SoldierPreview() = default;

SoldierPreview::View* SoldierPreview::view(size_t i, const units::Soldier& s) {
    if (!loaded_) {
        loaded_ = true;
        Diagnostics diag;
        models_ = std::make_unique<gfx::ModelLibrary>(
            fs_, [this](std::string_view path) { return textures_.get_id(path); },
            [this](bool on) { return textures_.set_low_res_all(on); });
        if (const Status st = models_->load_shared(&diag); !st)
            log::warn("Vorschau: gemeinsame Modelldaten fehlen (%s)", st.error().c_str());
        if (auto a = units::load_db_attr(fs_, &diag))
            attributes_.emplace(a.take());
        else
            log::warn("Vorschau: st_db_attr: %s", a.error().c_str());
    }
    if (i >= views_.size()) views_.resize(i + 1);
    const std::array<units::TypeId, 3> look{s.effective_type(), s.equipment[units::kWeapon0],
                                            s.equipment[units::kWeapon1]};
    std::unique_ptr<View>& v = views_[i];
    if (!v || v->look != look) {
        v = std::make_unique<View>(*models_);
        v->look = look;
        if (attributes_) v->drawer.set_attributes(&*attributes_);
        v->drawer.set_texture_alpha([this](render::TextureId id) { return textures_.is_alpha(id); });
        v->drawer.set_selection_markers(false);
        render::MeshLighting flat;
        flat.ambient = {255.0f, 255.0f, 255.0f, 255.0f};
        v->drawer.set_lighting(flat);
        v->list.add(preview_unit(s));
        Diagnostics diag;
        v->drawer.prepare(v->list, &diag);
        for (const Diagnostic& d : diag) log::warn("Vorschau [%s] %s", d.code.c_str(), d.text.c_str());
    }
    return v.get();
}

void SoldierPreview::draw(render::Renderer& renderer, std::span<const mods::ModDraw> draws, const Soldiers& soldiers,
                          const DrawTime& time) {
    size_t n = 0;
    bool cleared = false;
    for (const mods::ModDraw& d : draws) {
        if (d.kind != mods::ModDrawKind::Preview || d.w <= 0 || d.h <= 0 || n >= kMaxSoldierPreviews) continue;
        const std::optional<units::Soldier> s = soldiers ? soldiers(d.slot) : std::nullopt;
        if (!s) continue;
        View* v = view(n++, *s);
        if (v->ticked != time.tick || time.tick == 0) {
            v->ticked = static_cast<uint32_t>(time.tick);
            FrameTime step;
            step.tick = static_cast<uint32_t>(time.tick);
            v->drawer.tick(v->list, step, time.tick);
        }
        constexpr bool kColour = false, kDepth = true;  // the canvas lies at its own depth
        if (!cleared) renderer.clear(kColour, kDepth, 0);
        cleared = true;
        const world::CameraView camera = preview_camera(d, renderer.display());
        render::RendererSceneSink sink(renderer);
        sink.set_view(camera.view);
        v->drawer.draw(v->list, sink, camera, time);
        sink.flush(false);
        sink.flush_alpha();
    }
}

}  // namespace restta::app
