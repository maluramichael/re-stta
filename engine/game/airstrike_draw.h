// Draws the air strike (game/airstrike.h): five fighters (Export/Pows/tacfighter.pow, scale 1) with two contrails each
// and the falling bombs (Export/Pows/grenade.pow, scale 3), models as in slot_spawn_effects_45aa20 and
// slot_effect_spawn_45a880.
#pragma once

#include "game/airstrike.h"
#include "gfx/model_library.h"
#include "render/mesh_draw.h"
#include "render/types.h"

#include <functional>
#include <vector>

namespace restta::render {
class SceneSink;
}
namespace restta::world {
struct CameraView;
}

namespace restta::game {

// Additive strip that fades from colour at `from` to black at `to`, turned towards the camera. Also the trail of the
// micro rockets.
struct TrailStrip {
    vec3 from, to;
    float width = 0.0f;
    render::Argb colour = 0;
};
void draw_trail(render::SceneSink& sink, const world::CameraView& view, const TrailStrip& strip);

class AirstrikeDrawer {
public:
    AirstrikeDrawer(gfx::ModelLibrary& models, render::MeshLighting lighting,
                    std::function<bool(render::TextureId)> texture_alpha);
    void draw(const std::vector<AirstrikeSystem::Strike>& strikes, render::SceneSink& sink,
              const world::CameraView& view, const DrawTime& time) const;

private:
    struct Model {
        const gfx::LoadedModel* loaded = nullptr;
        std::vector<mat4> pose;
    };
    static Model load(gfx::ModelLibrary& models, const char* path, float scale);
    struct Scene {
        render::SceneSink& sink;
        const world::CameraView& view;
    };
    void draw_model(const Model& m, vec3 at, float yaw, const Scene& scene) const;

    Model fighter_;
    Model bomb_;
    render::MeshLighting lighting_;
    std::function<bool(render::TextureId)> texture_alpha_;
};

}  // namespace restta::game
