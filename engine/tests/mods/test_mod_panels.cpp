// Panels of Lua mods (docs/modding.md): the mouse on them, the menu machine with a made up campaign, and the example
// mod in both machines.
#include "test.h"

#include "core/files.h"
#include "mission/commands.h"
#include "mod_test_util.h"
#include "mods/menu_scripts.h"
#include "mods/mod_scripts.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace restta;
using mod_test::has;
using mod_test::one_mod;

namespace {

mods::ModPointer press(int x, int y) {
    return {.x = x, .y = y, .pressed = true, .held = true};
}

mods::ModPointer release(int x, int y) {
    return {.x = x, .y = y, .released = true};
}

size_t count(const std::vector<mods::ModDraw>& draws, mods::ModDrawKind kind) {
    return static_cast<size_t>(
        std::count_if(draws.begin(), draws.end(), [kind](const mods::ModDraw& d) { return d.kind == kind; }));
}

mods::MenuCampaign campaign_of_one(std::vector<std::string>& calls) {
    mods::MenuCampaign c;
    c.level = [] { return std::string("C1M2"); };
    c.selected = [] { return 36; };
    c.soldier = [](int slot) -> std::optional<game::units::Soldier> {
        if (slot != 36) return std::nullopt;
        game::units::Soldier s;
        s.name = "Rico";
        s.kills = 7;
        return s;
    };
    c.move = [&calls](int from, int to) {
        calls.push_back("move " + std::to_string(from) + " " + std::to_string(to));
        return true;
    };
    return c;
}

}  // namespace

TEST("mods: ein Klick auf Panel oder Knopf bleibt beim Mod") {
    mods::ModUi ui;
    mods::ModDraw panel;
    panel.kind = mods::ModDrawKind::Panel;
    panel.w = panel.h = 100;
    mods::ModDraw button = panel;
    button.kind = mods::ModDrawKind::Button;
    button.w = button.h = 20;
    button.button = "m:b";
    mods::ModDraw tip = button;
    tip.kind = mods::ModDrawKind::Tooltip;
    tip.text = "tip";
    ui.add(panel);
    ui.add(button);
    ui.add(tip);

    CHECK(ui.pointer(press(10, 10)));
    CHECK(!ui.take_click("m:b"));
    CHECK(ui.pointer(release(10, 10)));
    CHECK(ui.take_click("m:b"));
    CHECK(!ui.take_click("m:b"));  // once
    REQUIRE(ui.tooltip_update() != nullptr);
    CHECK_EQ(*ui.tooltip_update(), std::string("tip"));
    // Pressed beside, released on the button: the click belongs to the game.
    CHECK(!ui.pointer(press(500, 10)));
    CHECK(!ui.pointer(release(10, 10)));
    CHECK(!ui.take_click("m:b"));
    // Away again: the tooltip is cleared once, then the game's own stays.
    CHECK(!ui.pointer({.x = 500, .y = 10}));
    REQUIRE(ui.tooltip_update() != nullptr);
    CHECK(ui.tooltip_update() == nullptr);
}

TEST("mods: Menü-Ereignisse, Zug lesen, Funktionen und Zeichnen") {
    std::vector<std::string> calls;
    mods::MenuScripts menus(one_mod(R"lua(
        engine.register_handler("on_screen_open", function(n) engine.log("open " .. n) end)
        engine.register_handler("on_screen_close", function(n) engine.log("close " .. n) end)
        engine.register_handler("on_campaign_loaded", function() engine.log("loaded " .. campaign.level()) end)
        engine.register_handler("on_soldier_shown", function(slot)
            engine.log("shown", slot, campaign.soldier(slot, "name"), campaign.soldier(slot, "kills"),
                       campaign.soldier(slot, "weapon2"), campaign.soldier(1, "name"), campaign.selected())
            engine.log("move", campaign.move(slot, 41), "equip", campaign.equip(slot, "suit", 3))
        end)
        engine.register_handler("on_debriefing", function(outcome, level, lost, kills)
            engine.log("debriefing", outcome, level, lost, kills)
        end)
        engine.register_handler("on_menu_tick", function() ui.panel(0, 0, 10, 10) end)
        engine.register_handler("on_unit_killed", function() end)
    )lua"));
    menus.attach(campaign_of_one(calls));
    menus.tick("platoon");
    menus.tick("platoon");
    menus.debriefing({"won", "C1M2", 1, 30});
    menus.tick("equipment");
    for (const std::string& m : menus.messages()) test::fail(__FILE__, __LINE__, m);
    CHECK(has(menus.output(), "open platoon"));
    CHECK(has(menus.output(), "loaded C1M2"));
    CHECK(has(menus.output(), "shown\t37\tRico\t7\tnil\tnil\t37"));
    CHECK(has(menus.output(), "move\ttrue\tequip\tfalse"));  // no equip function: not allowed
    CHECK(has(menus.output(), "debriefing\twon\tC1M2\t1\t30"));
    CHECK(has(menus.output(), "close platoon"));
    CHECK_EQ(menus.output().size(), static_cast<size_t>(7));  // loaded and shown once
    REQUIRE(calls.size() == 1);
    CHECK_EQ(calls[0], std::string("move 36 40"));
    CHECK_EQ(menus.ui().draws().size(), static_cast<size_t>(1));
    menus.detach();
    CHECK(menus.ui().draws().empty());
}

TEST("mods: campaign.soldier and campaign.equip know the extra places") {
    std::vector<std::string> calls;
    mods::MenuScripts menus(one_mod(R"lua(
        engine.register_handler("on_soldier_shown", function(slot)
            engine.log("items", campaign.soldier(slot, "tech3"), campaign.soldier(slot, "weapon3"),
                       campaign.soldier(slot, "tech4"))
            for _, place in ipairs({"weapon3", "weapon4", "tech3", "tech4"}) do campaign.equip(slot, place, 206) end
            campaign.equip(slot, "tech1", "m:gun")
            campaign.equip(slot, "tech1", "m:unknown")
        end)
    )lua"));
    const game::units::TypeId gun = game::units::mod_item_id("m:gun");
    mods::MenuCampaign campaign = campaign_of_one(calls);
    campaign.soldier = [gun](int) -> std::optional<game::units::Soldier> {
        game::units::Soldier s;
        s.item(4) = 206;
        s.item(6) = gun;
        return s;
    };
    campaign.equip = [&calls](int, int place, int type) {
        calls.push_back(std::to_string(place) + " " + std::to_string(type));
        return true;
    };
    menus.attach(campaign);
    menus.tick("equipment");
    for (const std::string& m : menus.messages()) test::fail(__FILE__, __LINE__, m);
    CHECK(has(menus.output(), "items\t206\tm:gun\tnil"));
    const std::vector<std::string> expected{"6 206", "7 206", "4 206", "5 206", "2 " + std::to_string(gun), "2 -1"};
    CHECK(calls == expected);
}

TEST("mods: ein Fehler im Menü stoppt den Mod") {
    mods::MenuScripts menus(one_mod(R"lua(
        engine.register_handler("on_menu_tick", function() ui.panel(0, 0, 9, 9); unit.count() end)
    )lua"));
    menus.tick("main_menu");
    CHECK_EQ(menus.running(), static_cast<size_t>(0));
    CHECK(has(menus.messages(), "stopped"));
    menus.tick("main_menu");
    CHECK(menus.ui().draws().empty());
}

TEST("mods: ein langsamer Menü-Aufruf wird einmal gemeldet") {
    // Much work in few instructions: an empty loop below the instruction limit takes less than 2 ms on a fast computer.
    mods::MenuScripts menus(one_mod(R"lua(
        local text = string.rep("x", 100000)
        engine.register_handler("on_menu_tick", function() for i = 1, 500 do text:upper() end end)
    )lua"));
    for (int i = 0; i < 4; ++i) menus.tick("main_menu");
    CHECK_EQ(menus.running(), static_cast<size_t>(1));
    CHECK_EQ(menus.messages().size(), static_cast<size_t>(1));
    CHECK(has(menus.messages(), "is slow"));
}

TEST("mods: Beispiel-Mod platoon-panel in Menü und HUD") {
    const files::FileSystem repo(test::repo_dir());
    const auto source = repo.read_text("docs/examples/platoon-panel/main.lua");
    REQUIRE(source.has_value());
    std::vector<std::string> calls;
    mods::MenuScripts menus(one_mod(*source));
    menus.attach(campaign_of_one(calls));
    menus.tick("platoon");
    for (const std::string& m : menus.messages()) test::fail(__FILE__, __LINE__, m);
    for (const auto kind : {mods::ModDrawKind::Panel, mods::ModDrawKind::Image, mods::ModDrawKind::Button,
                            mods::ModDrawKind::Tooltip, mods::ModDrawKind::Preview})
        CHECK_EQ(count(menus.ui().draws(), kind), static_cast<size_t>(1));

    game::units::UnitList units;
    mission::DirectCommandSink commands(units, nullptr);
    mods::ModScripts mission(one_mod(*source), {units, commands, "C1M1A", {}, {}, nullptr}, 1);
    const game::EventQueue events;
    mission.after_tick(events, 1);
    for (const std::string& m : mission.messages()) test::fail(__FILE__, __LINE__, m);
    for (const auto kind :
         {mods::ModDrawKind::Panel, mods::ModDrawKind::Image, mods::ModDrawKind::Button, mods::ModDrawKind::Tooltip})
        CHECK_EQ(count(mission.draws(), kind), static_cast<size_t>(1));
}
