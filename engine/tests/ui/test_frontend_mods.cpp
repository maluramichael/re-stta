// Lua mods in the front end (mods/menu_scripts.h): screen events, a button that keeps its click, a move through the
// campaign screen, and a mod that errors while the menu stays usable.
#include "test.h"

#include "frontend_flow_rig.h"
#include "mod_test_util.h"
#include "mods/menu_scripts.h"
#include "ui/frontend/main_menu.h"

using namespace restta;
using namespace frontend_flow;
using mod_test::has;
using mod_test::one_mod;
namespace fe = restta::ui::frontend;

namespace {

constexpr const char* kMenuMod = R"lua(
        engine.register_handler("on_screen_open", function(name) engine.log("open " .. name) end)
        engine.register_handler("on_campaign_loaded", function() engine.log("loaded") end)
        engine.register_handler("on_menu_tick", function(screen)
            ui.panel(0, 0, 100, 40)
            if ui.button("go", 0, 0, 100, 40, "Go") then
                engine.log("clicked on " .. screen)
                if screen == "briefing" then
                    local from
                    for slot = 37, 57 do from = from or (campaign.soldier(slot, "name") and slot) end
                    local to
                    for slot = 36, 1, -1 do to = to or (not campaign.soldier(slot, "name") and slot) end
                    engine.log("moved", campaign.move(from, to))
                end
            end
        end)
        engine.register_handler("on_screen_close", function(name)
            if name == "main_menu" then engine.log("left main menu") end
            if name == "briefing" then error("broken on purpose") end
        end)
)lua";

}  // namespace

TEST("ui: frontend Mod hört die Beförderung der Nachbesprechung, ohne eine nichts") {
    // 100 XP per mission leave a recruit in rank 0, rank 1 starts at 800.
    for (const int extra_xp : {700, 0}) {
        const std::string root = fake_root("frontend_mods_promotion");
        const game_data::PlatoonFile platoon = campaign_platoon("C1M2");
        REQUIRE(put_platoon(root, game_data::kSlotInPlay, platoon));
        mods::MenuScripts menus(one_mod(R"lua(
            engine.register_handler("on_debriefing", function(outcome) engine.log("debriefing " .. outcome) end)
            engine.register_handler("on_promotion", function(slot, old, new)
                engine.log("promotion", slot, old, new, campaign.soldier(slot, "name"), campaign.soldier(slot, "rank"))
            end)
        )lua"));
        Rig r(root, false, test::temp_dir("frontend_mods_promotion_saves"));
        r.host.mods = &menus;
        r.host.level_span = mission::level_table();
        r.host.result = won_result(platoon, "C1M2", -1);
        r.host.result->soldiers.at(1).experience = extra_xp;  // platoon slot 37, Lua slot 38
        r.start(game::kFrontEndCampaign);
        for (int i = 0; i < 5; ++i) r.tick();
        for (const std::string& m : menus.messages()) test::fail(__FILE__, __LINE__, m);
        CHECK(has(menus.output(), "debriefing won"));
        CHECK_EQ(menus.output().size(), static_cast<size_t>(extra_xp > 0 ? 2 : 1));
        if (extra_xp > 0) CHECK(has(menus.output(), "promotion\t38\t0\t1\tS37\t0"));
    }
}

TEST("ui: frontend Mod im Menü: Ereignisse, Knopf, Zug ändern, Fehler") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_mods", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    mods::MenuScripts menus(one_mod(kMenuMod));
    Rig r(root, data, test::temp_dir("frontend_mods_saves"));
    r.host.mods = &menus;
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    r.tick();
    CHECK(has(menus.output(), "open main_menu"));
    r.click_at(10, 10);
    CHECK(has(menus.output(), "clicked on main_menu"));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    CHECK(!r.draw().calls().empty());

    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    r.tick();
    CHECK(has(menus.output(), "left main menu"));
    CHECK(has(menus.output(), "loaded"));
    CHECK(has(menus.output(), "open briefing"));
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    const int strike = camp->strike_count();
    r.click_at(10, 10);
    CHECK(has(menus.output(), "clicked on briefing"));
    if (data) {  // the move needs the interface.txt of the level
        CHECK(has(menus.output(), "moved\ttrue"));
        CHECK_EQ(camp->strike_count(), strike - 1);
    }

    // Leaving the briefing runs into the error: the mod stops, the menu goes on.
    REQUIRE(r.click(fe::kUnitDescription));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPagePlatoon));
    r.tick();
    CHECK_EQ(menus.running(), static_cast<size_t>(0));
    CHECK(has(menus.messages(), "broken on purpose"));
    CHECK(menus.ui().draws().empty());
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
}
