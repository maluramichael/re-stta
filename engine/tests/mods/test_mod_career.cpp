// tables/ranks.ini and tables/medals.ini of the mods (mods/mod_career.h): parsing, promotion and awards of the
// debriefing, the bonuses and what the save game keeps.
#include "../test.h"

#include "game/campaign.h"
#include "game/debriefing.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/rank_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "mod_test_util.h"
#include "mods/mod_set.h"
#include "ui/career_view.h"

using namespace restta;
namespace u = restta::game::units;
using mod_test::has;
using mod_test::put;

namespace {

// A ladder of 15 ranks, 100 XP apart, and one medal.
mods::ModSet career_mod() {
    const std::string dir = test::temp_dir("mods_career");
    std::string ranks;
    for (int n = 0; n < 15; ++n) {
        ranks += "[rank." + std::to_string(n) + "]\nname = Grade " + std::to_string(n) +
                 "\nxp = " + std::to_string(n * 100) + "\n";
        ranks += "per_platoon = 3\nhp = " + std::to_string(n) + "\narmour_points = 2\n";
    }
    put(dir, "career/tables/ranks.ini", ranks);
    put(dir, "career/tables/medals.ini",
        "[medal.reaper]\nname = Reaper\nneeds = kills 20, wins 2, theatre_wins 1\ntheatre = c1m2, c2m1\nacc = 10\n"
        "[medal.award4]\nstr = 5\n");
    put(dir, "load_order.txt", "career\n");
    return mods::load_mods(dir, "eng");
}

struct Tables {
    u::AttrTable attr;
    u::PromoteTable promote;
    u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    u::TypeCatalog types{u::type_table()};
    game::CampaignTables view(const u::CareerRules* career) const {
        return game::CampaignTables{attr, promote, catalog, types, {}, nullptr, career};
    }
};

u::Soldier veteran(const char* name, int rank, int experience) {
    u::Soldier s;
    s.name = name;
    s.rank = rank;
    s.experience = experience;
    s.level = u::level_for_experience(experience).level;
    s.kills = 30;
    s.missions = 1;
    s.stats = {10, 20, 30, 100, 5, 6, 7};
    return s;
}

constexpr size_t kSlot = 36;

game_data::PlatoonFile platoon_of(const Tables& t, const u::Soldier& s) {
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = "c1m2";
    p.units[kSlot] = u::to_saved(s, t.types);
    return p;
}

// One won mission of the platoon, written to a save game and read back.
game_data::PlatoonFile after_mission(const Tables& t, const game_data::PlatoonFile& p, const u::CareerRules* career) {
    game::CampaignResult r;
    r.level = "c1m2";
    r.won = true;
    MsvcRand rng(1);
    const game_data::PlatoonFile next = game::advance_campaign(p, r, "c1m3", {t.view(career), rng, nullptr});
    const std::vector<uint8_t> file = game_data::write_platoon(next, "Mon Jan 01 00:00:00 2001\n");
    auto read = game_data::parse_platoon(file);
    REQUIRE(read.ok());
    return read.take();
}

}  // namespace

TEST("mods: career tables with 15 ranks and one medal, through save and load") {
    const mods::ModSet set = career_mod();
    const u::CareerRules& career = set.career;
    CHECK(set.skipped.empty());
    CHECK_EQ(u::rank_count(&career), 15);
    CHECK_EQ(u::medal_count(&career), 9);

    const Tables t;
    // 1100 XP plus the 100 of the mission: rank 12 of the mod, 8 as far as the save game is concerned.
    const game_data::PlatoonFile saved = after_mission(t, platoon_of(t, veteran("A", 0, 1100)), &career);
    REQUIRE(saved.units[kSlot].has_value());  // swap_best leaves the first row of the strike team
    const game_data::SavedUnit& unit = *saved.units[kSlot];
    CHECK_EQ(unit.ints_a[0], 8);
    CHECK_EQ(game::career_rank(unit, &career), 12);
    CHECK_EQ(game::career_rank(unit, nullptr), 8);  // without the mod: nine ranks

    const u::Soldier s = u::soldier_from_saved(unit, static_cast<int>(kSlot), t.types);
    const u::CareerRecord record{s.rank, s.awards, s.mod_data};
    CHECK(u::has_medal(record, 8, &career));  // 30 kills, 2 missions, 1 win on c1m2
    CHECK(!u::has_medal(record, 8, nullptr));

    const u::SoldierStats plain = u::effective_stats(s, t.attr);
    const u::SoldierStats boosted = u::effective_stats(s, t.attr, &career);
    const auto at_stat = [](const u::SoldierStats& v, u::SoldierStat k) { return v[static_cast<size_t>(k)]; };
    // Rank 12: HP 12 %, 2 armour; medal: ACC 10 %; 21 kills give award 4 of the game: STR 5 % on top.
    CHECK_NEAR(at_stat(boosted, u::SoldierStat::Hp), at_stat(plain, u::SoldierStat::Hp) * 1.12f, 0.001f);
    CHECK_NEAR(at_stat(boosted, u::SoldierStat::Arm), at_stat(plain, u::SoldierStat::Arm) + 2.0f, 0.001f);
    CHECK_NEAR(at_stat(boosted, u::SoldierStat::Acc), at_stat(plain, u::SoldierStat::Acc) * 1.1f, 0.001f);
    CHECK_NEAR(at_stat(boosted, u::SoldierStat::Str), at_stat(plain, u::SoldierStat::Str) * 1.05f, 0.001f);

    // A run without the mod keeps the rank and the medal in the save.
    const game_data::PlatoonFile without = after_mission(t, saved, nullptr);
    REQUIRE(without.units[kSlot].has_value());
    CHECK_EQ(game::career_rank(*without.units[kSlot], &career), 12);
    CHECK(without.units[kSlot]->mod_data == unit.mod_data);
}

TEST("mods: career limit per platoon and unchanged promotion without tables") {
    const mods::ModSet set = career_mod();
    const Tables t;
    u::PlatoonSoldiers soldiers;
    for (size_t i = 0; i < 4; ++i) soldiers[kSlot + i] = veteran("B", 0, 1100);
    game::StrikeStats stats{};
    const u::PlatoonUpgrades upgrades{};
    game::apply_mission(soldiers, stats, {"c1m2", upgrades, t.view(&set.career)});
    // Three may have rank 12, the fourth gets the next rank below with a free place.
    const auto rank_of = [&](size_t i) {
        return u::career_rank(soldiers[kSlot + i]->rank, soldiers[kSlot + i]->mod_data, &set.career);
    };
    CHECK_EQ(rank_of(0), 12);
    CHECK_EQ(rank_of(2), 12);
    CHECK_EQ(rank_of(3), 11);

    for (size_t i = 0; i < 4; ++i) soldiers[kSlot + i] = veteran("C", 0, 1100);
    game::apply_mission(soldiers, stats, {"c1m2", upgrades, t.view(nullptr)});
    CHECK_EQ(soldiers[kSlot]->rank, u::level_for_experience(soldiers[kSlot]->experience).rank);
    CHECK(soldiers[kSlot]->mod_data.empty());
}

TEST("mods: career tables reject what breaks the ladder") {
    const std::string dir = test::temp_dir("mods_career_bad");
    put(dir, "bad/tables/ranks.ini",
        "[rank.9]\nxp = 24000\n[rank.11]\nxp = 90000\n[rank.2]\nxp = 10\ncolour = 1\nhp = 900\n");
    put(dir, "bad/tables/medals.ini", "[medal.award1]\nname = X\n[medal.Bad]\nhp = 1\n[medal.a]\nneeds = luck 3\n");
    put(dir, "load_order.txt", "bad\n");
    const mods::ModSet set = mods::load_mods(dir, "eng");
    CHECK_EQ(u::rank_count(&set.career), 9);  // 9 starts below the 47,000 XP of rank 8, 11 has no rank 10
    CHECK_EQ(u::rank_xp(2, &set.career), u::rank_xp(2, nullptr));
    CHECK(has(set.skipped, "[rank.2] colour: unknown key"));
    CHECK(has(set.skipped, "[rank.2] hp: not a number from -90 to 500"));
    CHECK(has(set.skipped, "[rank.2] xp: must grow"));
    CHECK(has(set.skipped, "[medal.award1] name: an award of the game only takes bonus keys"));
    CHECK(has(set.skipped, "[medal.Bad] hp: not a section"));
    CHECK(has(set.skipped, "[medal.a] needs:"));
}

TEST("mods: career level thresholds move the Grade and the ranks that hang on it") {
    const std::string dir = test::temp_dir("mods_career_levels");
    // Level 7 is the first of rank 1 (800 XP in the game); level 3 below level 2 is rejected.
    put(dir, "lv/tables/ranks.ini",
        "[level.2]\nxp = 50\n[level.3]\nxp = 40\n[level.7]\nxp = 600\n[level.51]\nxp = 1\n");
    put(dir, "load_order.txt", "lv\n");
    const mods::ModSet set = mods::load_mods(dir, "eng");
    CHECK(has(set.skipped, "[level.3] xp: must grow"));
    CHECK(has(set.skipped, "[level.51] xp: not a section"));
    CHECK_EQ(u::level_of(60, &set.career), 2);
    CHECK_EQ(u::level_of(60, nullptr), 1);
    CHECK_EQ(u::rank_xp(1, &set.career), 600);

    const Tables t;
    const u::PlatoonUpgrades upgrades{};
    const auto after = [&](const u::CareerRules* career) {
        u::PlatoonSoldiers soldiers;
        soldiers[kSlot] = veteran("D", 0, 500);  // 600 XP after the mission
        game::StrikeStats stats{};
        game::apply_mission(soldiers, stats, {"c1m2", upgrades, t.view(career)});
        return *soldiers[kSlot];
    };
    const u::Soldier with = after(&set.career);
    const u::Soldier without = after(nullptr);
    CHECK_EQ(with.level, 7);
    CHECK_EQ(with.rank, 1);
    CHECK_EQ(without.rank, 0);
    const auto hp = static_cast<size_t>(u::SoldierStat::Hp);
    CHECK_NEAR(with.stats[hp], without.stats[hp] + 2.0f, 0.001f);  // one level more
}

TEST("mods: table texts come out in the code page of the fonts") {
    const game_data::LocaleTable locale;
    CHECK_EQ(ui::table_text(locale, "G\xC3\xB6tz"), std::string("G\xF6tz"));
    CHECK_EQ(ui::table_text(locale, "A\xE2\x82\xAC"), std::string("A?"));
}
