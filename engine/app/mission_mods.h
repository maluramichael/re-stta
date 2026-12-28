// The picture and mouse of the Lua mods in a mission (mods/mod_ui.h, app/mission_systems_mods.cpp).
#pragma once

#include "app/mission_services.h"
#include "game/units/soldier.h"
#include "input/input_frame.h"
#include "mods/mod_scripts.h"

namespace restta::app {

// The tick's input for the HUD and the gestures: without the left button while the click belongs to a mod. Also shows
// or clears the tooltip of a mod. scripts may be null.
input::InputFrame mod_input(mods::ModScripts* scripts, const input::InputFrame& in, const MissionSystemsServices& s);

// Queues the soldier previews the mods placed (soldiers null: none, the pause menu covers them).
void queue_mod_previews(const mods::ModScripts* scripts, const MissionSystemsServices& s,
                        const game::units::PlatoonSoldiers* soldiers);

}  // namespace restta::app
