// Draws what Lua mods put on the picture (mods/mod_ui.h) on the canvas of the menus and the HUD.
#pragma once

#include "input/input_frame.h"
#include "mods/mod_ui.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <functional>
#include <string_view>

namespace restta::ui {

// Texture of a game path (mods lay their pictures into the game's file layer), kNoTexture without the file.
using ModImages = std::function<TextureId(std::string_view path)>;

// The mouse of a tick for mods::ModUi::pointer, and the same tick without the left button, for what lies below a click
// that belongs to a mod.
mods::ModPointer mod_pointer(const input::InputFrame& in);
input::InputFrame without_left_button(const input::InputFrame& in);

// Previews only get their background here, the model is drawn over it (app/soldier_preview.h).
void draw_mod_ui(Canvas& canvas, const TextRenderer& text, const mods::ModUi& mods, const ModImages& images);

}  // namespace restta::ui
