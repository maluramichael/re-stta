// Picture of the psychic powers (game/psychic.h): the flare at psychic and target (sprites/effects/Flare01.ppm, 2 m
// above the feet, 0x55c358), the glow of a controlled bug and the icon over a sensed bug hole (world icon 7,
// sprites/effects/world_bugs.ppm, table 0x56b198).
#pragma once

#include "game/psychic.h"
#include "render/types.h"

#include <string_view>

namespace restta::render {
class SceneSink;
}
namespace restta::world {
struct CameraView;
}

namespace restta::game {

inline constexpr std::string_view kPsychicFlareTexture = "sprites/effects/Flare01.ppm";
inline constexpr std::string_view kSensedHoleTexture = "sprites/effects/world_bugs.ppm";

struct PsychicTextures {
    render::TextureId flare = render::kNoTexture;
    render::TextureId hole = render::kNoTexture;
};

// What the picture is made of.
struct PsychicPicture {
    const PsychicSystem& system;
    const units::UnitList& units;
    PsychicTextures textures;
};

void draw_psychic(const PsychicPicture& picture, render::SceneSink& sink, const world::CameraView& view);

}  // namespace restta::game
