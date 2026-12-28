// The 3D soldiers a Lua mod places with ui.preview (mods/mod_ui.h): suit, weapons and idle animation of a platoon
// soldier, drawn with the unit drawer of the missions into the rectangle of the draw, over the canvas.
#pragma once

#include "core/interp.h"
#include "game/units/attr_table.h"
#include "game/units/soldier.h"
#include "gfx/model_library.h"
#include "gfx/texture_registry.h"
#include "mods/mod_ui.h"
#include "render/renderer.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::app {

inline constexpr size_t kMaxSoldierPreviews = 4;

class SoldierPreview {
public:
    // The soldier on a platoon slot, empty without.
    using Soldiers = std::function<std::optional<game::units::Soldier>(int slot)>;

    // fs and textures must live longer.
    SoldierPreview(const files::FileSystem& fs, gfx::TextureRegistry& textures);
    ~SoldierPreview();
    SoldierPreview(const SoldierPreview&) = delete;
    SoldierPreview& operator=(const SoldierPreview&) = delete;
    SoldierPreview(SoldierPreview&&) = delete;
    SoldierPreview& operator=(SoldierPreview&&) = delete;

    // Draws the Preview entries of draws (at most kMaxSoldierPreviews). Clears the depth buffer: call after the
    // canvas has been flushed.
    void draw(render::Renderer& renderer, std::span<const mods::ModDraw> draws, const Soldiers& soldiers,
              const DrawTime& time);

private:
    struct View;
    View* view(size_t i, const game::units::Soldier& s);

    const files::FileSystem& fs_;
    gfx::TextureRegistry& textures_;
    std::unique_ptr<gfx::ModelLibrary> models_;
    std::optional<game::units::AttrTable> attributes_;
    bool loaded_ = false;
    std::vector<std::unique_ptr<View>> views_;
};

}  // namespace restta::app
