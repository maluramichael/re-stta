// The cursor of the modes in the mission (mode_select_47e220), the rule is in ui/ingame/hover_cursor.h.
#include "app/mission_systems.h"

#include "ui/ingame/hover_cursor.h"

namespace restta::app {

void MissionSystems::present_cursor(const input::InputFrame& in, const ui::ingame::WorldPicker& picker) {
    const input::MouseFrame& m = in.mouse();
    const ui::ingame::HoverMode mode =
        ui::ingame::hover_mode(hud_->pending(), hud_->pending_special(), hud_->tech_wants_unit(rt_.units()));
    set_cursor(hud_->over_hud(m.x, m.y)
                   ? ui::ingame::hud_cursor_shape(mode)
                   : ui::ingame::hover_cursor_shape(ui::ingame::hover_target(rt_.units(), picker, {m.x, m.y}, mode)));
}

void MissionSystems::set_cursor(int shape) {
    if (shape == cursor_shape_) return;
    cursor_shape_ = shape;
    if (services_.cursor_shape) services_.cursor_shape(shape);
}

}  // namespace restta::app
