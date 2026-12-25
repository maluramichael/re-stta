// Drawing of the shield domes, see shield_draw.h.
#include "game/shield_draw.h"

#include "core/log.h"
#include "game/units/unit_draw.h"
#include "render/scene_sink.h"
#include "world/camera.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

namespace {

constexpr double kSecondsPerTick = 1.0 / 30.0;

// Alpha steps of the pulse: 120 per second, 4 per tick.
constexpr int kPulseStep = 4;
constexpr int kPulseFull = 255, kPulseLow = 48, kPulseBack = 96;  // 0x46e050: below 0x30 it jumps to 0x60

}  // namespace

size_t dome_hidden_falling(size_t total, uint64_t age) {
    return std::min<size_t>(static_cast<size_t>(age) * 2, total - total / 3);  // 80 of 120
}

size_t dome_hidden_rising(size_t total, uint64_t age) {
    return total - total / 3 - dome_hidden_falling(total, age);
}

float dome_pulse(uint64_t age) {
    constexpr uint64_t kDown = (kPulseFull - kPulseLow) / kPulseStep;
    constexpr uint64_t kUp = (kPulseFull - kPulseBack) / kPulseStep;
    int alpha = kPulseFull;
    if (age < kDown) {
        alpha -= static_cast<int>(age) * kPulseStep;
    } else {
        const uint64_t t = (age - kDown) % (kUp * 2);
        alpha = t < kUp ? kPulseBack + static_cast<int>(t) * kPulseStep
                        : kPulseFull - static_cast<int>(t - kUp) * kPulseStep;
    }
    return static_cast<float>(alpha) / static_cast<float>(kPulseFull);
}

ShieldDrawer::ShieldDrawer(gfx::ModelLibrary& models, std::function<bool(render::TextureId)> texture_alpha)
    : texture_alpha_(std::move(texture_alpha)) {
    const auto load = [&models](const char* path) {
        Model m;
        const auto id = models.load(path, kDomeScale);
        if (!id) {
            log::warn("shield: model %s: %s", path, id.error().c_str());
            return m;
        }
        m.model = models.get(*id);
        if (m.model && m.model->model.levels.empty()) m.model = nullptr;
        if (m.model) m.pose = render::rest_pose(m.model->model);
        return m;
    };
    power_ = load("Export/Pows/commandsheild.pow");
    force_ = load("Export/Pows/psykersheild.pow");
}

void ShieldDrawer::draw(const ShieldSystem& system, render::SceneSink& sink, const world::CameraView& view,
                        uint64_t tick) const {
    for (const ShieldSystem::Dome& d : system.domes()) {
        const Model& m = d.kind == ShieldKind::Force ? force_ : power_;
        if (!m.model) continue;
        const uint64_t age = tick > d.since ? tick - d.since : 0;
        render::MeshDrawParams params;
        params.world_to_view = view.world_to_view;
        params.terms = render::derive_terms(view.view);
        params.lighting.ambient = {255.0f, 255.0f, 255.0f, 255.0f};
        params.texture_alpha = texture_alpha_;
        params.model_to_world = units::unit_model_to_world(d.position, 0.0f);
        uint32_t mask = view.frustum.full_mask();
        const assets::PdoModel& model = m.model->model;
        if (!view.frustum.test_sphere({transform_point(params.model_to_world, model.extent), model.radius}, mask))
            continue;
        params.clip_mask = mask;
        // ponytail: a copy of the 76 vertices per dome and frame; a UV offset in MeshDrawParams if more domes show up.
        assets::PdoLevel level = model.levels[0];
        float du = 0.0f, dv = 0.0f;
        if (d.kind == ShieldKind::Force) {
            params.opacity = dome_pulse(age);
        } else {
            const double seconds = static_cast<double>(age) * kSecondsPerTick;
            du = static_cast<float>(std::fmod(seconds, 1.0));
            dv = static_cast<float>(-std::fmod(seconds * 0.1, 1.0));
        }
        for (assets::PdoNode& node : level.nodes) {
            const size_t total = node.triangles.size();
            const size_t hidden = d.falling ? dome_hidden_falling(total, age) : dome_hidden_rising(total, age);
            node.triangles.erase(node.triangles.begin(), node.triangles.begin() + static_cast<ptrdiff_t>(hidden));
            for (assets::PdoVertex& v : node.vertices) {
                v.u += du;
                v.v += dv;
            }
        }
        (void)render::draw_mesh(sink, level, {m.pose, m.model->material_textures}, params);
    }
}

}  // namespace restta::game
