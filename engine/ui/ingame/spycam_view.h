// Picture of the flying spy cam (game/spycam.h): snooper_hud_draw_41eed0 (Nvidia build). A battery bar at the bottom,
// red to green, two rings at the lower left that tilt with heading and pitch, brackets in the corners, a cross in the
// middle and four lines of text at the lower right.
//
// ASSUMPTION: the arms of the cross are 0.05 of the height long (the call arguments were not read).
#pragma once

#include "game/spycam.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <string>
#include <vector>

namespace restta::ui::ingame {

struct SpyCamPicture {
    const game::SpyCamSystem::Camera& camera;
    float capacity = 0.0f;
    float width = 0.0f, height = 0.0f;
};

// The four lines of text, top down.
std::vector<std::string> spycam_lines(const game::SpyCamSystem::Camera& camera);

void draw_spycam(Canvas& canvas, const TextRenderer& text, TextureId ring, const SpyCamPicture& picture);

}  // namespace restta::ui::ingame
