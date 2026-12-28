// tables/research.ini of the mods (mods/mod_research.h) and the research tree it builds (game/research.h).
#include "../test.h"

#include "game/debriefing.h"
#include "game/platoon_setup.h"
#include "game/research.h"
#include "game/units/loadout_table.h"
#include "game/units/type_catalog.h"
#include "mods/mod_set.h"

#include <algorithm>

using namespace restta;
namespace u = restta::game::units;

namespace {

void put(const std::string& root, const std::string& path, const std::string& content) {
    files::FileSystem fs(root);
    REQUIRE(fs.write_text(path, content));
}

bool has(const std::vector<std::string>& lines, const std::string& part) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return l.find(part) != std::string::npos; });
}

// A mod "tree" whose second entry needs the first, and the first an upgrade of the original.
mods::ModSet tree_mod(const std::string& dir) {
    const std::string mods_dir = test::temp_dir(dir.c_str());
    put(mods_dir, "tree/tables/research.ini",
        "[research.rounds_2]\n"
        "name = Rounds II\n"
        "cost = 30\n"
        "requires = rounds\n"
        "190.HP = -60\n"
        "[research.rounds]\n"
        "name = Rounds\n"
        "cost = 20\n"
        "requires = base_11\n"
        "unlocks = type:178, type:179\n"
        "190.HP = -40\n"
        "190.ARM = -10\n");
    put(mods_dir, "load_order.txt", "tree\n");
    return mods::load_mods(mods_dir, "eng");
}

game_data::PlatoonFile platoon_with(int points) {
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = "C1M3";
    p.upgrade_points = points;
    return p;
}

const u::TypeCatalog& types() {
    static const u::TypeCatalog catalog{u::type_table()};
    return catalog;
}

game::UpgradeRow state(const game::Research& r, const game_data::PlatoonFile& before,
                       const game_data::PlatoonFile& after, const char* id) {
    return game::upgrade_row({before, after, true}, r.row_of(id), types(), {r});
}

bool toggle(const game::Research& r, game_data::PlatoonFile& p, const char* id) {
    return game::toggle_upgrade(p, r.row_of(id), types(), {r});
}

}  // namespace

TEST("mods: research keeps the 14 upgrades and their costs without a mod") {
    const game::Research r = mods::build_mods(test::temp_dir("mods_research_none"), {}, "eng").research;
    REQUIRE(r.entries.size() == static_cast<size_t>(u::kUpgradeCount));
    for (int row = 0; row < u::kUpgradeCount; ++row) {
        const game::ResearchEntry& e = r.entries[static_cast<size_t>(row)];
        CHECK_EQ(e.id, "base_" + std::to_string(row + 1));
        CHECK_EQ(e.cost, u::upgrade_table()[static_cast<size_t>(row)].cost);
        CHECK(e.needs.empty() && e.unlocks.empty() && e.cells.empty());
    }
}

TEST("mods: an added research is locked until what it needs is bought, paid for and kept in the save") {
    const mods::ModSet set = tree_mod("mods_research_buy");
    const game::Research& r = set.research;
    CHECK(set.skipped.empty());
    REQUIRE(r.entries.size() == static_cast<size_t>(u::kUpgradeCount + 2));
    // Listed behind what it needs, whatever the order in the file.
    CHECK_EQ(r.entries[u::kUpgradeCount].id, std::string("tree:rounds"));
    CHECK_EQ(r.entries[u::kUpgradeCount + 1].id, std::string("tree:rounds_2"));

    const game_data::PlatoonFile before = platoon_with(100);
    game_data::PlatoonFile p = before;
    CHECK(state(r, before, p, "tree:rounds") == game::UpgradeRow::Locked);
    CHECK(!toggle(r, p, "tree:rounds"));
    CHECK(p == before);
    REQUIRE(toggle(r, p, "base_11"));  // costs 38
    CHECK(state(r, before, p, "tree:rounds") == game::UpgradeRow::Affordable);
    CHECK(state(r, before, p, "tree:rounds_2") == game::UpgradeRow::Locked);
    CHECK(game::locked_types(r, p, types()).contains(178));
    REQUIRE(toggle(r, p, "tree:rounds"));
    CHECK_EQ(p.upgrade_points, 100 - 38 - 20);
    CHECK(state(r, before, p, "tree:rounds") == game::UpgradeRow::Bought);
    CHECK(!game::locked_types(r, p, types()).contains(178));
    // Rounds II needs Rounds and costs 30 of the 42 left; then Rounds cannot be given back before it.
    REQUIRE(toggle(r, p, "tree:rounds_2"));
    CHECK(!toggle(r, p, "tree:rounds"));
    CHECK(!toggle(r, p, "base_11"));
    const auto cells = game::research_cells(r, p, types());
    CHECK_EQ(cells.at({190, mods::attr_column("HP")}), std::string("-60"));  // the later entry wins
    CHECK_EQ(cells.at({190, mods::attr_column("ARM")}), std::string("-10"));

    const auto bytes = game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001\n");
    const auto back = game_data::parse_platoon(bytes);
    REQUIRE(back.ok());
    CHECK_EQ(back->upgrade_points, 12);
    CHECK(game::researched(r, r.row_of("tree:rounds_2"), *back, types()));
    // Saved earlier: gray in the next debriefing. Without the mod the data stays and the game's screen is as before.
    CHECK(state(r, *back, *back, "tree:rounds") == game::UpgradeRow::Locked);
    CHECK(!game::researched(game::base_research(), u::kUpgradeCount, *back, types()));
    CHECK(back->mod_data == p.mod_data);

    REQUIRE(toggle(r, p, "tree:rounds_2"));
    REQUIRE(toggle(r, p, "tree:rounds"));
    CHECK_EQ(p.upgrade_points, 100 - 38);
    CHECK(p.mod_data.platoon.empty());
}

namespace {

bool offers_device(const mods::ModSet& set, const game_data::PlatoonFile& p, u::TypeId device) {
    u::PlatoonSoldiers team;
    team[36].emplace();
    const u::PlatoonUpgrades up = game::platoon_upgrades(p, types(), &set.research);
    const game_data::InterfaceTable it{};
    const u::AttrTable attr;
    const auto choices = game::tech_choices(*team[36], 36, {team, up, it, attr, &set.equipment});
    return std::any_of(choices.begin(), choices.end(), [&](const game::EquipChoice& c) { return c.type == device; });
}

}  // namespace

TEST("mods: a research holds a device back until it is bought, also after save and load") {
    const std::string mods_dir = test::temp_dir("mods_research_device");
    // The device of the upper mod is its own; "gear:scope" is defined by the mod below, which is merged later.
    put(mods_dir, "labs/tables/research.ini",
        "[research.radio]\n"
        "cost = 5\n"
        "unlocks = device:comm, device:gear:scope\n");
    put(mods_dir, "labs/tables/equipment.ini",
        "[device.comm]\n"
        "icon = textures/comm.ppm\n");
    put(mods_dir, "gear/tables/equipment.ini",
        "[device.scope]\n"
        "icon = textures/scope.ppm\n");
    put(mods_dir, "gear/tables/research.ini",
        "[research.bad]\n"
        "cost = 1\n"
        "unlocks = device:nothing\n");
    put(mods_dir, "load_order.txt", "labs\ngear\n");
    const mods::ModSet set = mods::load_mods(mods_dir, "eng");
    CHECK(has(set.skipped, "gear: tables/research.ini line 3 [research.bad] unlocks: unknown device: device:nothing"));
    const u::TypeId comm = u::mod_item_id("labs:comm"), scope = u::mod_item_id("gear:scope");

    game_data::PlatoonFile p = platoon_with(10);
    CHECK(!offers_device(set, p, comm));
    CHECK(!offers_device(set, p, scope));
    REQUIRE(toggle(set.research, p, "labs:radio"));
    const auto back = game_data::parse_platoon(game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001\n"));
    REQUIRE(back.ok());
    CHECK(offers_device(set, *back, comm));
    CHECK(offers_device(set, *back, scope));
}

TEST("mods: tables/research.ini keys, references, circles and conflicts") {
    const std::string mods_dir = test::temp_dir("mods_research_keys");
    put(mods_dir, "top/tables/research.ini",
        "\xEF\xBB\xBF; a mod\r\n"
        "[research.base_2]\r\n"
        "cost = 5 ; cheaper\r\n"
        "[research.a]\r\n"
        "cost = 1\r\n"
        "requires = b\r\n"
        "[research.b]\r\n"
        "cost = 1\r\n"
        "requires = a\r\n"
        "[research.c]\r\n"
        "cost = 1\r\n"
        "requires = gone:thing, base_1\r\n"
        "999.HP = 1\r\n"
        "13.HP = much\r\n"
        "unlocks = 13\r\n"
        "[research.free]\r\n"
        "name = No cost\r\n"
        "[research.base_15]\r\n"
        "cost = 1\r\n"
        "[research.Big]\r\n"
        "cost = 1\r\n");
    put(mods_dir, "low/tables/research.ini",
        "[research.base_2]\ncost = 9\nrequires = base_1\n[research.a]\ncost = 2\n");
    put(mods_dir, "load_order.txt", "top\r\nlow\r\n");

    const mods::ModSet set = mods::load_mods(mods_dir, "eng");
    const game::Research& r = set.research;
    const auto entry = [&](const char* id) -> const game::ResearchEntry& {
        REQUIRE(r.row_of(id) >= 0);
        return r.entries[static_cast<size_t>(r.row_of(id))];
    };
    CHECK_EQ(r.row_of("base_2"), 1);
    CHECK_EQ(entry("base_2").cost, 5);  // the top mod wins, key by key
    CHECK(entry("base_2").needs == std::vector<std::string>{"base_1"});
    REQUIRE(set.conflicts.size() == 1);
    CHECK_EQ(set.conflicts[0].what, std::string("tables/research.ini [research.base_2] cost"));
    CHECK_EQ(entry("low:a").cost, 2);  // the entry of another mod is another entry
    CHECK(entry("top:a").needs.empty() && entry("top:b").needs.empty());
    CHECK(entry("top:c").needs == std::vector<std::string>{"base_1"});
    CHECK_EQ(r.row_of("top:free"), -1);
    CHECK(has(set.skipped, "requires unknown entry gone:thing"));
    CHECK(has(set.skipped, "top:a: requires itself over other entries"));
    CHECK(has(set.skipped, "999.HP: unknown key"));
    CHECK(has(set.skipped, "top: tables/research.ini line 14 [research.c] 13.HP: not a number: much"));
    CHECK(has(set.skipped, "unlocks: not type:<unit type number> or device:<id>: 13"));
    CHECK(has(set.skipped, "top:free: no cost, left out"));
    CHECK(has(set.skipped, "the game has base_1 to base_14"));
    CHECK(has(set.skipped, "an id is 1 to 32 characters"));
}

TEST("mods: the example research-tree loads without a remark") {
    const mods::ModSet set = mods::build_mods(test::repo_dir() + "/docs/examples", {{"research-tree", true}}, "eng");
    CHECK(set.skipped.empty());
    const game::Research& r = set.research;
    REQUIRE(r.entries.size() == static_cast<size_t>(u::kUpgradeCount + 3));
    CHECK(r.row_of("research-tree:long_barrel") > r.row_of("research-tree:hollow_point"));
}
