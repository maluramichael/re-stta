// The cursor of the modes in the mission (mode_select_47e220): the normal mode and waypoint placing, the arrow
// otherwise.
#include "app/mission_systems.h"

#include "ui/cursor.h"
#include "ui/ingame/hover_cursor.h"

namespace restta::app {

void MissionSystems::present_cursor(const input::InputFrame& in, const ui::ingame::WorldPicker& picker) {
    int shape = ui::kCursorDefault;
    const input::MouseFrame& m = in.mouse();
    if (!hud_->over_hud(m.x, m.y)) {
        const ui::ingame::PendingCommand mode = hud_->pending();
        if (mode == ui::ingame::PendingCommand::None)
            shape = ui::ingame::hover_cursor_shape(ui::ingame::hover_target(rt_.units(), picker, m.x, m.y));
        else if (mode == ui::ingame::PendingCommand::Waypoints)
            shape = picker.ground_at(m.x, m.y) ? ui::kCursorWaypoint : ui::kCursorWaypointBlocked;
    }
    set_cursor(shape);
}

void MissionSystems::set_cursor(int shape) {
    if (shape == cursor_shape_) return;
    cursor_shape_ = shape;
    if (services_.cursor_shape) services_.cursor_shape(shape);
}

}  // namespace restta::app
