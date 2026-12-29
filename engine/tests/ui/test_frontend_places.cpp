// A mod platoon on the screens between missions (ui/frontend/place_view.h): the places scroll, the rest of the screen
// works on what is in view.
#include "test.h"

#include "frontend_flow_rig.h"
#include "game_data/platoon_layout.h"
#include "ui/frontend/place_view.h"

using namespace restta;
using namespace frontend_flow;
namespace fe = restta::ui::frontend;
namespace gd = restta::game_data;

namespace {

// tables/limits.ini: platoon 70, strike_team 28, specialists 4, squads 4.
constexpr gd::PlatoonLayout kBig{.reserve = 42, .troopers = 24, .specialists = 4, .squads = 4};

}  // namespace

TEST("ui: platoon places of the original stay put, those of a mod scroll by rows") {
    fe::PlaceView view;
    CHECK_EQ(view.strike_steps(), 0);
    CHECK_EQ(view.reserve_steps(), 0);
    for (int i = 0; i < gd::kStrikeTeamSlots; ++i)
        CHECK_EQ(view.strike_slot(i), gd::kStrikeSlots[static_cast<size_t>(i)]);
    for (int i = 0; i < gd::kReserveSlotCount; ++i) CHECK_EQ(view.roster_slot(i), i);

    view.set_layout(kBig);
    CHECK_EQ(view.strike_steps(), 1);
    CHECK_EQ(view.reserve_steps(), 1);
    view.scroll_strike(5);  // clamped
    CHECK_EQ(view.strike_step(), 1);
    CHECK_EQ(view.strike_slot(0), 42);                           // the second squad moves up
    CHECK_EQ(view.strike_slot(12), gd::kFirstAddedTrooperSlot);  // the fourth
    CHECK_EQ(view.strike_slot(18), 55);
    CHECK_EQ(view.strike_slot(20), gd::kFourthSpecialistSlot);

    view.set_layout(
        {.reserve = 44, .troopers = 44, .specialists = 4, .squads = 4});  // the most: 8 rows, the last of two
    view.scroll_strike(99);
    CHECK_EQ(view.first_squad(), 5);
    CHECK_EQ(view.first_specialist(), 1);
    CHECK_EQ(view.strike_slot(13), view.layout().trooper_slots()[43]);
    CHECK_EQ(view.strike_slot(14), -1);
    view.scroll_reserve(99);
    CHECK_EQ(view.roster_slot(31), view.layout().reserve_slots()[43]);
    CHECK_EQ(view.roster_slot(32), -1);
}

TEST("ui: frontend a mod platoon scrolls on Platoon Setup: places, specialists, drag and counters") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    const std::string root = fake_root("frontend_places");
    const int reserve_added = gd::kFirstAddedReserveSlot;  // 37th place of the reserve
    game_data::PlatoonFile p = campaign_platoon("C1M2");
    for (const int slot : {gd::kFirstAddedTrooperSlot, gd::kFourthSpecialistSlot, reserve_added})
        p.units[static_cast<size_t>(slot)] = p.units[36];
    REQUIRE(put_platoon(root, game_data::kSlotInPlay, p));
    game::PlatoonRules rules;
    rules.layout = kBig;
    rules.levels["C1M2"] = {24, 4};
    Rig r(root, false, test::temp_dir("frontend_places_saves"));
    r.host.platoon = &rules;
    fe::CampaignScreen* camp = continue_to_briefing(r);
    REQUIRE(camp != nullptr);
    CHECK_EQ(camp->strike_count(), 6);
    CHECK_EQ(camp->strike_limit(), 24);
    REQUIRE(r.click(fe::kUnitDescription));
    CHECK_EQ(camp->roster_count(), 2);
    CHECK(debug_has(reg, "frontend", "reserve: 2/42"));
    CHECK(!r.enabled(fe::kSquadsUp));
    CHECK(!r.enabled(fe::kReserveUp));

    REQUIRE(r.click(fe::kReserveDown));
    REQUIRE(r.click(fe::kRosterSlot1 + 30));  // p31 shows the 37th place
    CHECK_EQ(camp->selected_slot(), reserve_added);
    REQUIRE(r.click(fe::kReserveUp));

    REQUIRE(r.click(fe::kSquadsDown));
    REQUIRE(r.click(fe::kStrikeSlot1 + 12));
    CHECK_EQ(camp->selected_slot(), gd::kFirstAddedTrooperSlot);
    REQUIRE(r.click(fe::kStrikeSlot21));
    CHECK_EQ(camp->selected_slot(), gd::kFourthSpecialistSlot);
    r.draw();  // squad numbers of the scrolled rows

    // Drag from the reserve onto the second place of the fourth squad.
    REQUIRE(drag(r, fe::kRosterSlot1, fe::kStrikeSlot1 + 13));
    CHECK_EQ(camp->strike_count(), 7);
    CHECK_EQ(camp->roster_count(), 1);

    // The wheel over the strike team scrolls back.
    const ui::RectF over = camp->strike_team().root->screen_rect();
    r.move(static_cast<int>((over.x0 + over.x1) / 2), static_cast<int>((over.y0 + over.y1) / 2));
    r.tick();
    platform::Event wheel;
    wheel.type = platform::EventType::MouseWheel;
    wheel.wheel = 1;
    r.sampler.on_event(wheel);
    r.tick();
    CHECK(debug_has(reg, "frontend", "ansicht: gruppe 1, spezialist 1, reserve_reihe 1"));
}

TEST("ui: frontend without a mod the campaign screen has no scroll arrows") {
    const std::string root = fake_root("frontend_places_original");
    REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    Rig r(root, false, test::temp_dir("frontend_places_original_saves"));
    REQUIRE(continue_to_briefing(r) != nullptr);
    REQUIRE(r.click(fe::kUnitDescription));
    CHECK(r.widget(fe::kSquadsDown) == nullptr);
    CHECK(r.widget(fe::kReserveDown) == nullptr);
}
