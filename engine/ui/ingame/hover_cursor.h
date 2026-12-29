// Cursor of the normal mode, no command chosen in the HUD: it shows what a left click under the mouse does
// (MissionGestures::left_click).
//
// Original (Nvidia build): hover_target_update_47dce0 finds the target, state_select_47e0f0 sets the hand over things
// to use, else mode_select_47e220 (with a selection) or mode_set_47e8a0 (without one) chooses. The rows and the
// differences: docs/engine/eingabe/dateien-und-verhalten.md 2.2.
#pragma once

#include "game/units/unit.h"

#include <cstdint>

namespace restta::ui::ingame {

class WorldPicker;

struct HoverTarget {
    enum class Unit : uint8_t {
        None,
        Usable,      // a free turret, a gate, a transport stone
        Selectable,  // of the player
        Own,         // of the player's side, not selectable
        Enemy,
    };
    Unit unit = Unit::None;
    bool selection = false;  // the player has units selected
    bool ground = false;     // there is ground to walk to; only looked up where the shape depends on it
};

HoverTarget hover_target(const game::units::UnitList& list, const WorldPicker& picker, int x, int y);
int hover_cursor_shape(const HoverTarget& t);

}  // namespace restta::ui::ingame
