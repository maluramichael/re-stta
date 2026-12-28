// The campaign as Lua mods see it (mods::MenuCampaign, docs/modding.md "Menus and campaign") and the screen names of
// on_screen_open. Writes go through the open campaign screen, with its rules.
#pragma once

#include "mission/mission_result.h"
#include "mods/menu_scripts.h"
#include "ui/screen.h"

#include <string_view>

namespace restta::ui::frontend {

class FrontEndContext;

// ctx and screens must live until MenuScripts::detach.
mods::MenuCampaign menu_campaign(FrontEndContext& ctx, const ScreenHost& screens);

// The result of the last mission, with the promotions of the debriefing screen on top.
mods::MenuDebriefing menu_debriefing(const mission::MissionResult& result, const ScreenHost& screens);

// "main_menu", "platoon", "equipment" ... of the top screen, "" without.
std::string_view screen_name(const Screen* top);

}  // namespace restta::ui::frontend
