// The Lua table store.* (mods/mod_store.h): from one mission to the next through the save file.
#include "test.h"

#include "game/events.h"
#include "game_data/mod_save.h"
#include "mission/commands.h"
#include "mod_test_util.h"
#include "mods/menu_scripts.h"
#include "mods/mod_scripts.h"

#include <string>
#include <vector>

using namespace restta;

namespace {

// One mission of the mod "folder" with a soldier on slot 36 of the file, deployed to slot 40.
std::vector<std::string> run(const std::string& folder, game_data::ModSave& save, const std::string& source) {
    game::units::UnitList units;
    game::EventQueue events;
    mission::DirectCommandSink commands{units, &events};
    game::units::PlatoonSoldiers soldiers;
    soldiers[40] = game::units::Soldier{};
    soldiers[40]->slot = 36;
    game::units::Unit u;
    u.platoon_slot = 40;
    units.add(u);  // unit 1
    u.platoon_slot = -1;
    units.add(u);  // unit 2: a bug

    mods::ModSet set;
    mods::ModInfo info;
    info.folder = folder;
    info.name = "test";
    info.script = "main.lua";
    info.script_ok = true;
    info.source = source;
    set.mods.push_back(info);
    mods::ModMission m{units, commands, "C1M1A", {}, {}, &soldiers};
    m.save = &save;
    mods::ModScripts scripts(set, m, 1);
    scripts.mission_end("won");
    for (const std::string& text : scripts.messages()) test::fail(__FILE__, __LINE__, text);
    return scripts.output();
}

}  // namespace

TEST("mods: store keeps values for the next mission") {
    game_data::ModSave save;
    const auto first = run("one", save, R"lua(
        engine.register_handler("on_mission_end", function()
            local me, yes = unit.id(1), true
            engine.log(store.version(), store.campaign("n"), store.soldier(me, "xp"))
            engine.log(store.set_version(2), store.set_campaign("n", 1.5), store.set_platoon("name", "Alpha 1"),
                       store.set_soldier(me, "xp", 40), store.set_soldier(me, "medal", yes))
            engine.log(store.set_soldier(2, "xp", 1), store.set_soldier(999, "xp", 1), store.soldier(2, "xp"),
                       store.set_platoon("gone", 1), store.set_platoon("gone", nil), store.set_campaign("inf", 1/0))
        end)
    )lua");
    REQUIRE(first.size() == 3);
    CHECK_EQ(first[0], std::string("test: 0\tnil\tnil"));
    CHECK_EQ(first[1], std::string("test: true\ttrue\ttrue\ttrue\ttrue"));
    CHECK_EQ(first[2], std::string("test: false\tfalse\tnil\ttrue\ttrue\tfalse"));
    CHECK_EQ(save.soldiers[36].at("one").at("xp"), std::string("i40"));
    CHECK(save.soldiers[40].empty());

    const std::string read = R"lua(
        engine.register_handler("on_mission_end", function()
            local me = unit.id(1)
            engine.log(store.version(), store.campaign("n"), store.platoon("name"), store.platoon("gone"),
                       store.soldier(me, "xp"), store.soldier(me, "medal"))
        end)
    )lua";
    const auto again = run("one", save, read);
    REQUIRE(again.size() == 1);
    CHECK_EQ(again[0], std::string("test: 2\t1.5\tAlpha 1\tnil\t40\ttrue"));
    const game_data::ModSave before = save;
    const auto other = run("two", save, read);  // another mod sees nothing and takes nothing away
    REQUIRE(other.size() == 1);
    CHECK_EQ(other[0], std::string("test: 0\tnil\tnil\tnil\tnil\tnil"));
    CHECK(save == before);
}

TEST("mods: store has a size limit per mod and for all mods") {
    game_data::ModSave save;
    const std::string fill = R"lua(
        engine.register_handler("on_mission_end", function()
            local value, n = string.rep("x", 1024), 0
            engine.log("long", store.set_campaign("k", value .. "x"), store.set_campaign(string.rep("k", 65), 1))
            while n < 200 and store.set_campaign("k" .. n, value) do n = n + 1 end
            engine.log("fit", n, store.set_campaign("k0", value), store.set_campaign("k0", nil),
                       store.set_campaign("again", value))
        end)
    )lua";
    const auto first = run("a", save, fill);
    REQUIRE(first.size() == 2);
    CHECK_EQ(first[0], std::string("test: long\tfalse\tfalse"));
    CHECK_EQ(first[1], std::string("test: fit\t63\ttrue\ttrue\ttrue"));  // replacing does not count twice
    for (const char* mod : {"b", "c", "d", "e"}) (void)run(mod, save, fill);
    CHECK(game_data::mod_bytes(save, "a") <= game_data::kMaxModBytes);
    CHECK(game_data::mod_bytes(save, {}) <= game_data::kMaxAllModBytes);
    CHECK(game_data::mod_bytes(save, "e") < 2000);  // the four before have used the total
}

TEST("mods: store in the menus works on the loaded platoon") {
    game_data::ModSave save;
    mods::MenuScripts menu(mod_test::one_mod(R"lua(
        engine.log("at load", store.campaign("n"), store.set_campaign("n", 1))
        engine.register_handler("on_screen_open", function()
            engine.log(store.set_campaign("n", 2), store.set_soldier(3, "xp", 9), store.set_soldier(58, "xp", 1))
            engine.log(store.campaign("n"), store.soldier(3, "xp"))
        end)
    )lua"));
    mods::MenuCampaign campaign;
    campaign.mod_save = [&save]() -> std::optional<game_data::ModSave> { return save; };
    campaign.set_mod_save = [&save](const game_data::ModSave& s) { save = s; };
    menu.attach(campaign);
    menu.tick("platoon");
    CHECK(menu.messages().empty());
    CHECK(mod_test::has(menu.output(), "at load\tnil\tfalse"));
    CHECK(mod_test::has(menu.output(), "true\ttrue\tfalse"));
    CHECK(mod_test::has(menu.output(), "2\t9"));
    CHECK_EQ(save.soldiers[2].at("test").at("xp"), std::string("i9"));
}
