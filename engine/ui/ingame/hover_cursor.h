// Cursor in the mission. Without a command chosen in the HUD it shows what a left click under the mouse does
// (MissionGestures::left_click), with one whether the target fits the command.
//
// Original (Nvidia build): hover_target_update_47dce0 finds the target, state_select_47e0f0 sets the hand over things
// to use in every mode, else mode_select_47e220 (with a selection) or mode_set_47e8a0 (without one) chooses. The rows
// and the differences: docs/engine/eingabe/dateien-und-verhalten.md 2.2.
#pragma once

#include "game/units/unit.h"
#include "ui/ingame/hud_commands.h"

#include <cstdint>

namespace restta::ui::ingame {

class WorldPicker;

// The command the next click gives.
enum class HoverMode : uint8_t {
    Normal,
    Move,
    Attack,
    Guard,
    Heal,
    Repair,
    ControlMind,
    LayMines,
    Medevac,
    Airstrike,
    PickUpBug,  // the engine's button acts at once: nothing enters this mode yet
    MicroRocket,
    Artillery,
    TechOnUnit,
    TechOnGround,
    Waypoints,
};

HoverMode hover_mode(PendingCommand pending, SpecialCommand special, bool tech_on_unit);

struct HoverTarget {
    enum class Unit : uint8_t {
        None,
        Usable,      // a free turret, a gate, a transport stone
        Selectable,  // of the player
        Own,         // of the player's side, not selectable
        Enemy,
        Fallen,  // of the platoon, only looked up for Medevac
    };
    Unit unit = Unit::None;
    bool selection = false;  // the player has units selected
    bool ground = false;     // there is ground to walk to; only looked up where the shape depends on it
    HoverMode mode = HoverMode::Normal;
};

struct ScreenPoint {
    int x = 0;
    int y = 0;
};

HoverTarget hover_target(const game::units::UnitList& list, const WorldPicker& picker, ScreenPoint at,
                         HoverMode mode = HoverMode::Normal);
int hover_cursor_shape(const HoverTarget& t);
// Over the HUD or the map view. The original allows Guard, Heal, Repair and Medevac there over a portrait of the
// platoon (bits 0 and 4 of +0x28, set at 0x4a99b3); a click on a portrait of the engine only selects.
int hud_cursor_shape(HoverMode mode);

}  // namespace restta::ui::ingame
