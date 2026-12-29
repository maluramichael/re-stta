// tables/limits.ini of the mods (mods/mod_limits.h) and what a bigger platoon changes: the save, the rules between the
// missions and the limits of a level.
#include "test.h"

#include "mod_test_util.h"

#include "core/files.h"
#include "game/debriefing.h"
#include "game/platoon_setup.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "game_data/platoon_layout.h"
#include "mods/mod_limits.h"
#include "mods/mod_set.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace restta;
namespace u = restta::game::units;
using game_data::PlatoonLayout;
using mod_test::has;

namespace {

// Federation War: 36 reserve, 24 troopers, 4 specialists in four squads.
constexpr PlatoonLayout kFederation{36, 24, 4, 4};

void put(const std::string& root, const std::string& path, const std::string& content) {
    files::FileSystem fs(root);
    REQUIRE(fs.write_text(path, content));
}

mods::ModSet load(const std::string& table) {
    const std::string dir = test::temp_dir("mods_limits");
    put(dir, "fed/tables/limits.ini", table);
    return mods::build_mods(dir, mods::parse_load_order("fed\n"), "eng");
}

u::Soldier soldier(int slot) {
    u::Soldier s;
    s.name = "S" + std::to_string(slot);
    s.slot = slot;
    s.stats = {10, 40, 30, 100, 5, 0, 0};
    return s;
}

// A soldier with data of a mod on every slot of the layout.
u::PlatoonSoldiers full_platoon(const PlatoonLayout& layout) {
    u::PlatoonSoldiers out;
    out.layout = layout;
    for (int slot = 0; slot < game_data::kPlatoonSlotCapacity; ++slot) {
        if (!layout.has(slot)) continue;
        out[static_cast<size_t>(slot)] = soldier(slot);
        out[static_cast<size_t>(slot)]->mod_data["fed"]["n"] = std::to_string(slot);
    }
    return out;
}

game_data::PlatoonFile header() {
    game_data::PlatoonFile p;
    p.save_name = p.lieutenant = p.platoon_name = "Test";
    p.profile = p.insignia = p.upgrade_points = 1;
    p.current_level = "C1M1A";
    p.created = "x\n";
    return p;
}

int count_units(const game_data::PlatoonFile& p) {
    return static_cast<int>(std::count_if(p.units.begin(), p.units.end(), [](const auto& s) { return s.has_value(); }));
}

std::string text_of(const std::vector<uint8_t>& bytes) {
    return {bytes.begin(), bytes.end()};
}

}  // namespace

TEST("mods: tables/limits.ini, unset values follow from the rest") {
    CHECK(load("").platoon.layout == PlatoonLayout{});
    CHECK(load("[limits]\nplatoon = 64\n").platoon.layout == (PlatoonLayout{43, 18, 3, 3}));
    CHECK(load("[limits]\nspecialists = 4\n").platoon.layout == (PlatoonLayout{36, 18, 4, 3}));
    CHECK(load("[limits]\nstrike_team = 48\n").platoon.layout == (PlatoonLayout{36, 45, 3, 3}));
    const mods::ModSet fed = load(
        "[limits]\nplatoon = 64\nstrike_team = 28\nspecialists = 4\nsquads = 4\n"
        "[mission.c3m7]\ntroopers = 24\nspecialists = 4\n");
    CHECK(fed.platoon.layout == kFederation);
    CHECK(fed.skipped.empty());
    CHECK(fed.platoon.raised("C3M7", {18, 3}) == (game::SquadSize{24, 4}));
    CHECK(fed.platoon.raised("c3m7", {30, 1}) == (game::SquadSize{30, 4}));  // only ever raised
    CHECK(fed.platoon.raised("C1M2", {6, 1}) == (game::SquadSize{6, 1}));
}

TEST("mods: tables/limits.ini rejects bad values with file, line and reason") {
    const mods::ModSet set = load(
        "[limits]\n"
        "platoon = 97\n"
        "strike_team = 20\n"
        "specialists = 4.5\n"
        "squads = 2\n"
        "reserve = 40\n"
        "[mission.c1m2]\n"
        "troopers = 30\n"
        "[other]\n"
        "platoon = 64\n");
    CHECK(set.platoon.layout == PlatoonLayout{});
    CHECK(set.platoon.levels.empty());
    CHECK_EQ(set.skipped.size(), static_cast<size_t>(7));
    CHECK(has(set.skipped, "fed: tables/limits.ini line 2 [limits] platoon: not a number from 57 to 96: 97"));
    CHECK(has(set.skipped, "line 3 [limits] strike_team"));
    CHECK(has(set.skipped, "line 4 [limits] specialists: not a whole number: 4.5"));
    CHECK(has(set.skipped, "line 5 [limits] squads"));
    CHECK(has(set.skipped, "line 6 [limits] reserve: unknown key"));
    CHECK(has(set.skipped, "line 8 [mission.c1m2] troopers: more than the platoon has places for (18): 30"));
    CHECK(has(set.skipped, "line 10 [other] platoon: unknown key"));
}

TEST("mods: tables/limits.ini, bug nests of a mission, the level wins over *") {
    const mods::ModSet set = load(
        "[mission.*]\nnest_alert = 60\nwake_radius = 90\ntroopers = 18\n"
        "[mission.c1m2]\nbugs_total = 800\nnest_alert = 96\nnest_total = -1\nalert_seconds = 0.5\n"
        "nest_passive = 121\nbugs_total = 1.5\n");
    const game::SwarmRules own = mods::swarm_for(set, "c1m2");
    CHECK(own.bugs_total == 800);
    CHECK(own.nest_alert == 96);
    CHECK(own.nest_total == -1);
    CHECK(own.alert_seconds == 0.5);
    CHECK(own.wake_radius == 90.0);
    CHECK(!own.nest_passive && !own.passive_seconds);
    CHECK(mods::swarm_for(set, "C1M3").nest_alert == 60);
    CHECK_EQ(set.skipped.size(), static_cast<size_t>(3));
    CHECK(has(set.skipped, "[mission.*] troopers: unknown key"));
    CHECK(has(set.skipped, "nest_passive: not a number from 0 to 120: 121"));
    CHECK(has(set.skipped, "bugs_total: not a whole number: 1.5"));
}

TEST("mods: the example swarm raises the nests of C3M4 and nothing else") {
    const mods::ModSet set = mods::build_mods(test::repo_dir() + "/docs/examples", {{"swarm", true}}, "eng");
    CHECK(set.skipped.empty());
    CHECK(mods::swarm_for(set, "C3M4").bugs_total == 800);
    CHECK(mods::swarm_for(set, "C1M3") == game::SwarmRules{});
}

TEST("mods: tables/limits.ini values that do not fit together") {
    const mods::ModSet reserve = load("[limits]\nplatoon = 60\nstrike_team = 40\n");
    CHECK(reserve.platoon.layout == (PlatoonLayout{36, 21, 3, 3}));
    CHECK(has(reserve.skipped, "line 3 [limits] strike_team: leaves fewer than 36 in reserve: 40"));

    const mods::ModSet troopers = load("[limits]\nstrike_team = 21\nspecialists = 4\n");
    CHECK(troopers.platoon.layout == (PlatoonLayout{36, 18, 4, 3}));
    CHECK(has(troopers.skipped, "line 2 [limits] strike_team: leaves fewer than 18 troopers"));

    const mods::ModSet platoon = load("[limits]\nplatoon = 57\nspecialists = 4\n");
    CHECK(platoon.platoon.layout == (PlatoonLayout{36, 18, 4, 3}));
    CHECK(has(platoon.skipped, "line 2 [limits] platoon: leaves fewer than 36 in reserve: 57"));
}

TEST("mods: tables/limits.ini key by key, the upper mod wins") {
    const std::string dir = test::temp_dir("mods_limits_two");
    put(dir, "top/tables/limits.ini", "[limits]\nstrike_team = 28\n[mission.C3M7]\ntroopers = 24\n");
    put(dir, "low/tables/limits.ini",
        "[limits]\nstrike_team = 40\nspecialists = 4\n[mission.c3m7]\ntroopers = 20\nspecialists = 4\n");
    const mods::ModSet set = mods::build_mods(dir, mods::parse_load_order("top\nlow\n"), "eng");
    CHECK(set.platoon.layout == (PlatoonLayout{36, 24, 4, 3}));
    CHECK(set.platoon.raised("c3m7", {}) == (game::SquadSize{24, 4}));
    CHECK_EQ(set.conflicts.size(), static_cast<size_t>(2));
}

TEST("mods: a save of 64 soldiers survives loading and saving without the mod") {
    const u::TypeCatalog types{u::type_table()};
    u::PlatoonSoldiers team = full_platoon(kFederation);
    game_data::PlatoonFile saved = header();
    u::soldiers_to_platoon(team, saved, {types, {}, nullptr});
    CHECK_EQ(count_units(saved), 64);
    const auto with_mod = game_data::write_platoon(saved, "x\n");

    // Without the mod: the original's 57 slots are used, the lines behind them go back into the file.
    auto loaded = game_data::parse_platoon(with_mod);
    REQUIRE(loaded.ok());
    game_data::PlatoonFile file = loaded.take();
    u::PlatoonSoldiers original = u::soldiers_from_platoon(file, types);
    CHECK_EQ(std::count_if(original.begin(), original.end(), [](const auto& s) { return s.has_value(); }), 57);
    u::soldiers_to_platoon(original, file, {types, {}, nullptr});
    const auto without_mod = game_data::write_platoon(file, "x\n");

    auto again = game_data::parse_platoon(without_mod);
    REQUIRE(again.ok());
    CHECK_EQ(count_units(*again), 64);
    CHECK(*again == saved);
    const u::PlatoonSoldiers back = u::soldiers_from_platoon(*again, types, nullptr, {nullptr, kFederation});
    CHECK_EQ(std::count_if(back.begin(), back.end(), [](const auto& s) { return s.has_value(); }), 64);
    const int last_reserve = kFederation.reserve_slots().back();
    CHECK_EQ(back[static_cast<size_t>(last_reserve)]->mod_data.at("fed").at("n"), std::to_string(last_reserve));
}

TEST("mods: a save without added soldiers has only the 57 unit lines of the original") {
    const u::TypeCatalog types{u::type_table()};
    u::PlatoonSoldiers team = full_platoon(PlatoonLayout{});
    game_data::PlatoonFile saved = header();
    u::soldiers_to_platoon(team, saved, {types, {}, nullptr});
    const std::string text = text_of(game_data::write_platoon(saved, "x\n"));
    CHECK(text.find("\r\nUnit56=") != std::string::npos);
    CHECK(text.find("\r\nUnit57=") == std::string::npos);
}

TEST("mods: a team too big for the mission launches when the reserve has no place for the rest") {
    u::PlatoonSoldiers team = full_platoon(kFederation);
    const game_data::InterfaceTable it{};
    const u::AttrTable attr{};
    CHECK(game::check_launch(team, it, attr, {12, 0}).ok);
    team[0].reset();  // one can leave: AutoSelect has to move somebody first
    CHECK(!game::check_launch(team, it, attr, {12, 0}).ok);
}

TEST("mods: the rules between the missions use every slot of a bigger platoon") {
    u::PlatoonSoldiers team = full_platoon(kFederation);
    CHECK_EQ(game::count_strike_rank_slots(team), 24);
    CHECK_EQ(game::first_free_reserve(team), -1);
    const std::vector<int> strike = team.layout.strike_slots();
    REQUIRE(strike.size() == 28);
    CHECK_EQ(strike[20], 56);
    CHECK_EQ(strike[21], 57);
    CHECK_EQ(strike[27], 63);

    // The best of each squad of six moves to its front, also in the added squad (slots 58..63).
    team[61]->rank = 5;
    game::swap_best(team);
    CHECK_EQ(team[58]->rank, 5);

    // A fallen soldier of an added place is marked like any other.
    game::CampaignResult result;
    result.dead[static_cast<size_t>(game_data::strike_place(58))] = true;
    game::mark_dead(team, result);
    CHECK((team[58]->flags & u::kSoldierDead) != 0);
}
