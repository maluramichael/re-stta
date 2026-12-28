// The Lua table "store": what a mod keeps in the save game (game_data/mod_data.h, docs/modding.md). One registration
// for every Lua machine that has a platoon to work on.
#pragma once

#include "game_data/mod_save.h"

#include <functional>
#include <string>
#include <vector>

namespace re {
class LuaHost;
}

namespace restta::mods {

struct StoreAccess {
    // The values to work on; nullptr without a platoon: reads answer nil, writes false.
    std::function<game_data::ModSave*()> save;
    std::function<void()> changed;  // after a write to them; may be empty
    // The slot in the file of the soldier a script names: by unit id in a mission, by platoon slot in the menus;
    // -1: no such soldier.
    std::function<int(int id)> soldier_slot;
};

// "store.campaign", "store.set_campaign" ...
std::vector<std::string> store_function_names();
// mod: the mod folder, the name the values are kept under. What access points at must outlive host.
void add_store_functions(re::LuaHost& host, const std::string& mod, const StoreAccess& access);

}  // namespace restta::mods
