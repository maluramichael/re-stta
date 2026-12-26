// Draws what the tech items put into the world: the nova bombs lying on the ground (Export/Pows/novabomb.pow,
// novabomb_message_4642e0) and the nerve gas grenade in flight (Export/Pows/grenade.pow, nervegas_message_463ba0).
#pragma once

#include "game/nova_bomb.h"
#include "game/tech.h"
#include "gfx/model_library.h"
#include "render/mesh_draw.h"
#include "render/types.h"

#include <array>
#include <functional>
#include <span>
#include <vector>

namespace restta::render {
class SceneSink;
}
namespace restta::world {
struct CameraView;
}

namespace restta::game {

class TechDrawer {
public:
    struct Look {
        render::MeshLighting lighting;
        std::function<bool(render::TextureId)> texture_alpha;
    };
    TechDrawer(gfx::ModelLibrary& models, Look look);
    void draw(const NovaBombSystem& bombs, const TechSystem& tech, render::SceneSink& sink,
              const world::CameraView& view) const;
    // The markers of the points being placed (COM7), the formation marker of the original (world +0x248).
    void draw_waypoints(std::span<const vec3> points, render::SceneSink& sink, const world::CameraView& view) const;

private:
    struct Model {
        const gfx::LoadedModel* model = nullptr;
        std::vector<mat4> pose;
    };
    static Model load(gfx::ModelLibrary& models, const char* path);
    void draw_model(const Model& m, vec3 at, render::SceneSink& sink, const world::CameraView& view) const;

    Look look_;
    Model bomb_;
    Model grenade_;
    Model waypoint_;
};

}  // namespace restta::game
