// Lua mods in the menus and the campaign (docs/modding.md, "Menus and campaign"): a second machine per mod, one for the
// whole session, beside the one of each mission (mods/mod_scripts.h). Same sandbox and limits. It reads the platoon and
// changes it only through named functions that follow the rules of the screens, and draws with ui.*.
#pragma once

#include "game/debriefing.h"
#include "game/units/soldier.h"
#include "game_data/mod_save.h"
#include "mods/mod_set.h"
#include "mods/mod_ui.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mods {

// The place of campaign.equip that is no place of the soldier (the others are those of equipment_rules.h).
inline constexpr int kSuitPlace = -1;

// The campaign as a mod sees it, implemented by the front end (ui/frontend/mod_campaign.h). Every function may be
// empty (tests, no campaign): a mod then reads nil and writes nothing. Slots are platoon slots 0..56.
struct MenuCampaign {
    std::function<std::string()> level;
    std::function<bool()> training;
    std::function<std::optional<game::units::Soldier>(int slot)> soldier;
    std::function<int()> selected;                           // -1: none
    std::function<int()> points;                             // unspent research points
    std::function<bool(int row)> researched;                 // research row, 0..13 the upgrades of the original
    std::function<int(const std::string& id)> research_row;  // -1: no such research
    // false: the rules or the open screen do not allow it.
    std::function<bool(int from, int to)> move;
    std::function<bool(int slot, int place, int type)> equip;
    std::function<bool(int row)> research;  // buys, or gives back a bought one
    // Behind store.*: the mod data of the platoon as it is now, and writing it back.
    std::function<std::optional<game_data::ModSave>()> mod_save;
    std::function<void(const game_data::ModSave&)> set_mod_save;
};

// Result of the last mission, for on_debriefing and on_promotion.
struct MenuDebriefing {
    std::string outcome;  // "won", "lost", "restart", "aborted"
    std::string level;
    int soldiers_lost = 0;
    int enemies_killed = 0;
    std::vector<game::Promotion> promotions;
};

inline constexpr const char* kMenuEvents[] = {"on_campaign_loaded", "on_screen_open", "on_screen_close", "on_menu_tick",
                                              "on_soldier_shown",   "on_debriefing",  "on_promotion"};

class MenuScripts {
public:
    explicit MenuScripts(const ModSet& set);
    ~MenuScripts();
    MenuScripts(const MenuScripts&) = delete;
    MenuScripts& operator=(const MenuScripts&) = delete;
    MenuScripts(MenuScripts&&) = delete;
    MenuScripts& operator=(MenuScripts&&) = delete;

    // The front end that lives now; an empty struct when it ends.
    void attach(MenuCampaign campaign);
    // The front end closed: the open screen closes, its draws go.
    void detach();
    // One tick on the screen `screen` ("main_menu", "platoon" ..., "" while none is shown): closes and opens screens,
    // reports the loaded platoon and the shown soldier, then on_menu_tick.
    void tick(std::string_view screen);
    void debriefing(const MenuDebriefing& result);

    // The soldier of a preview, through the attached campaign.
    std::optional<game::units::Soldier> soldier(int slot) const;

    ModUi& ui();  // the mouse of the tick goes in here, before tick
    const ModUi& ui() const;

    size_t running() const;
    size_t stopped() const;
    const std::vector<std::string>& messages() const;
    const std::vector<std::string>& output() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// The campaign.* functions for the interface test against docs/modding.md.
std::vector<std::string> menu_api_names();

}  // namespace restta::mods
