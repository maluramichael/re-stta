// MissionSystems and the effect system: its models, what the mission scripts show and the trails of the fighters.
#include "app/mission_systems.h"
#include "core/log.h"
#include "game/units/unit_anim_table.h"
#include "game/weapon_table.h"

#include <array>
#include <utility>
#include <vector>

namespace restta::app {

namespace {

// The triangles of the first level of a model in its rest pose; texture: the last material that has one.
std::vector<game::effects::RingCorner> corners_of(const gfx::LoadedModel& loaded, render::TextureId& texture) {
    const std::vector<mat4> pose = render::rest_pose(loaded.model);
    std::vector<game::effects::RingCorner> corners;
    const auto& nodes = loaded.model.levels[0].nodes;
    for (size_t j = 0; j < nodes.size(); ++j) {
        for (const assets::PdoTriangle& tri : nodes[j].triangles) {
            if (tri.material < loaded.material_textures.size()) texture = loaded.material_textures[tri.material];
            for (const uint32_t i : tri.v) {
                const assets::PdoVertex& v = nodes[j].vertices[i];
                corners.push_back({transform_point(pose[j], v.pos), v.u, v.v});
            }
        }
    }
    return corners;
}

// tankergibs.pow as large as the tanker itself (UnitDrawer::attr_scale), size is its SIZE; no model: no pieces.
game::effects::GibsModel tanker_gibs(gfx::ModelLibrary& models, float size) {
    constexpr int32_t kTankerClass = 151;
    constexpr const char* kPath = "Export/Pows/tankergibs.pow";
    if (const auto* tanker = game::units::bug_anim_table(kTankerClass)) size *= tanker->model_scale;
    const auto id = models.load(kPath, size > 0.0f ? size : 1.0f);
    if (!id) log::warn("effects: model %s: %s", kPath, id.error().c_str());
    const gfx::LoadedModel* m = id ? models.get(*id) : nullptr;
    if (!m || m->model.levels.empty()) return {};
    return {&m->model, m->material_textures, &models.key_pools(), {}, {}};
}

}  // namespace

void MissionSystems::load_effect_models(const render::MeshLighting& lighting) {
    using game::effects::Mesh;
    constexpr std::array<std::pair<Mesh, const char*>, 6> kModels = {{
        {Mesh::SmokeWave, "Export/Pows/smokewave.pow"},
        {Mesh::ShockWave, "Export/Pows/shockwave.pow"},
        {Mesh::Rock1, "Export/Pows/rock01.pow"},
        {Mesh::Rock2, "Export/Pows/rock02.pow"},
        {Mesh::Rock3, "Export/Pows/rock03.pow"},
        {Mesh::TankerChunk, "Export/Pows/tankerchunk.pow"},
    }};
    effects_->set_trail_texture(services_.textures->get_id("sprites/effects/smoketrail01.ppm"));
    for (const auto& [mesh, path] : kModels) {
        const auto id = models_->load(path, 1.0f);
        if (!id) {
            log::warn("effects: model %s: %s", path, id.error().c_str());
            continue;
        }
        const gfx::LoadedModel* loaded = models_->get(*id);
        if (!loaded || loaded->model.levels.empty()) continue;
        render::TextureId texture = render::kNoTexture;
        std::vector<game::effects::RingCorner> corners = corners_of(*loaded, texture);
        effects_->set_mesh(mesh, std::move(corners), texture);
    }
    game::effects::GibsModel gibs = tanker_gibs(*models_, (*attr_)[game::kTankerBugType].stats.size);
    gibs.lighting = lighting;
    gibs.texture_alpha = [t = services_.textures](render::TextureId id) { return t->is_alpha(id); };
    effects_->set_tanker_gibs(std::move(gibs));
}

void MissionSystems::show(const mission::ScriptVisual& v) {
    if (!effects_) return;
    using Kind = mission::ScriptVisual::Kind;
    using game::effects::EmitterKind;
    switch (v.kind) {
        case Kind::Shake:
            effects_->add_shake(scene_.camera_control().pose().eye, v.strength, v.seconds, v.radius);
            break;
        case Kind::Dust:
            effects_->add_emitter(EmitterKind::Dust, v.at, v.seconds);
            break;
        case Kind::EndgameDust:
            effects_->add_emitter(EmitterKind::EndgameDust, v.at, v.seconds);
            break;
        case Kind::Flare:
            effects_->add_emitter(EmitterKind::Flare, v.at, v.seconds);
            break;
        case Kind::CampSmoke:
            effects_->add_emitter(EmitterKind::CampSmoke, v.at, v.seconds);
            break;
    }
}

// The two smoke trails of each fighter, 0.33 m to one side and 0.65 m to the other, 0.48 m up
// (plane_slot_spawn_470c10).
const std::vector<game::effects::TrailSource>& MissionSystems::jet_sources() {
    jets_.clear();
    if (!airstrikes_) return jets_;
    const auto& strikes = airstrikes_->strikes();
    for (size_t s = 0; s < strikes.size(); ++s) {
        if (!strikes[s].flying) continue;
        const vec3 side{strikes[s].direction.y, -strikes[s].direction.x, 0.0f};
        for (size_t f = 0; f < strikes[s].fighters.size(); ++f) {
            const vec3 at = strikes[s].fighters[f].position + vec3{0.0f, 0.0f, 0.48f};
            const uint64_t key = (s * 16 + f) * 2;
            jets_.push_back({key, at - side * 0.325f, true});
            jets_.push_back({key + 1, at + side * 0.65f, true});
        }
    }
    return jets_;
}

}  // namespace restta::app
