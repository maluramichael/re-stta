// Marks over the living units of the platoon: object_overlay_draw_495ea0 and status_code_by_key_496be0 (Nvidia build),
// class 0xd6. The rules with their addresses: docs/engine/oberflaeche/verhalten.md 3.9.
//
// The point of a mark is the place of the unit 4 m up (kFallenMarkHeight), on whole pixels. All sizes are fixed,
// neither distance nor zoom changes them.
#pragma once

#include "assets/b2d.h"
#include "core/math.h"
#include "game/units/unit.h"
#include "ui/canvas.h"
#include "ui/frame_widget.h"

#include <optional>
#include <span>
#include <vector>

namespace restta::ui::ingame {

struct MarkIcons {
    std::vector<FrameBox> codes;  // frame "unit_icons", box id = state code
    FrameBox lt_frame, bar, black, fuel;
};
MarkIcons load_mark_icons(const assets::B2dDocument& doc, const TextureLookup& textures);

// What the player looks through: no marks in the sniper scope and while the view is locked (sequence, script camera,
// result screen). Assumed like the original: the spy camera shows them.
enum class MarkView : uint8_t { World, SpyCam, Scope, Locked };

// What the mission knows about a unit and the unit does not hold itself.
struct UnitFacts {
    int place = -1;          // place in the strike team (0 = lieutenant), -1 without one
    int rank = -1;           // 0 to 8, higher with a mod, -1 without a soldier
    bool hud_shown = false;  // the soldier the HUD shows (message 0xd13)
    float armour = 0.0f;
    float armour_max = 0.0f;
    float store = 0.0f;          // shield or psi energy, 0 to 1
    float delivery_left = 0.0f;  // s of blinking left after an ammunition dump filled it up
};

struct MarkBar {
    float share = 0.0f;  // of the full width
    Argb colour = 0;
    bool lit = true;  // false: only the black ground
};

struct UnitMark {
    int code = -1;  // box of "unit_icons", -1 without
    bool lt_frame = false;
    std::optional<MarkBar> upper, lower;  // armour or health, ammunition
    std::optional<Argb> fuel_right, fuel_left;
    bool empty() const { return code < 0 && !lt_frame && !upper && !lower && !fuel_right && !fuel_left; }
};

UnitMark unit_mark(const game::units::Unit& u, MarkView view, const UnitFacts& facts);

struct PlacedMark {
    vec2 at;  // HUD points (ui_scale.h)
    UnitMark mark;
};
void draw_unit_marks(Canvas& canvas, const MarkIcons& icons, std::span<const PlacedMark> marks);

}  // namespace restta::ui::ingame
