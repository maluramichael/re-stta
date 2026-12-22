// Draws the mines (game/mines.h) as projectile_mine_message_455b60 does: model Export/Pows/grenade.pow, a red blink
// every 2 s and the explosion, both from sheets of 4 x 4 pictures.
#pragma once

#include "game/mines.h"
#include "gfx/model_library.h"
#include "render/mesh_draw.h"
#include "render/types.h"

#include <functional>
#include <string_view>
#include <vector>

namespace restta::render {
class SceneSink;
}
namespace restta::world {
struct CameraView;
}

namespace restta::game {

inline constexpr std::string_view kMineBlastTexture = "sprites/effects/airexplode.ppm";
inline constexpr std::string_view kMineBlinkTexture = "sprites/effects/AirExplosionRed.ppm";

class MineDrawer {
public:
    struct Look {
        render::MeshLighting lighting;
        float scale = 1.0f;  // SIZE of type 82
        std::function<bool(render::TextureId)> texture_alpha;
        render::TextureId blast = render::kNoTexture;
        render::TextureId blink = render::kNoTexture;
    };
    MineDrawer(gfx::ModelLibrary& models, Look look);
    void draw(const MineSystem& system, render::SceneSink& sink, const world::CameraView& view,
              const DrawTime& time) const;

private:
    void draw_model(vec3 at, render::SceneSink& sink, const world::CameraView& view) const;

    Look look_;
    const gfx::LoadedModel* model_ = nullptr;
    std::vector<mat4> pose_;
};

}  // namespace restta::game
