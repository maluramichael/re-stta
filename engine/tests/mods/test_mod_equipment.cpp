// tables/equipment.ini of the mods (mods/mod_equipment.h) and what it changes: places, devices, limits, the save, the
// launch check, AutoSelect and the unit of a mission.
#include "test.h"

#include "mod_test_util.h"

#include "core/files.h"
#include "game/platoon_setup.h"
#include "game/units/platoon_presets.h"
#include "game/units/soldier.h"
#include "game/units/squad_devices.h"
#include "game/units/type_catalog.h"
#include "game_data/mod_save.h"
#include "game_data/platoon_file.h"
#include "game_data/platoon_layout.h"
#include "mission/units.h"
#include "mods/mod_set.h"

#include <algorithm>
#include <string>

using namespace restta;
namespace u = restta::game::units;
using mod_test::has;

namespace {

constexpr u::TypeId kMan = 122, kBinoculars = 206;

// Four device places and one new device, two of which the strike team may take.
constexpr std::string_view kTable =
    "[slots]\n"
    "devices = 4\n"
    "weapons = 3\n"
    "[device.comm]\n"
    "name = Command link\n"
    "icon = textures/comm.ppm\n"
    "ranks = 0-4\n"
    "acc = 50\n"
    "hp = 10\n"
    "limit = 2\n"
    "[limits]\n"
    "206 = 1\n";

mods::ModSet load(std::string_view table) {
    const std::string dir = test::temp_dir("mods_equipment");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text("fed/tables/equipment.ini", std::string(table)));
    return mods::build_mods(dir, mods::parse_load_order("fed\n"), "eng");
}

struct Tables {
    u::AttrTable attr;
    u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    u::TypeCatalog types{u::type_table()};

    Tables() {
        u::AttrRecord& man = attr.rows[kMan];
        man.id = kMan;
        man.stats.hp = 100;
        attr.present[kMan] = true;
    }
};

u::Soldier soldier(int slot) {
    u::Soldier s;
    s.name = "S" + std::to_string(slot);
    s.slot = slot;
    s.stats = {10, 40, 30, 100, 5, 0, 0};
    return s;
}

}  // namespace

TEST("mods: tables/equipment.ini places, devices, limits and bad keys") {
    const mods::ModSet set = load(
        "[slots]\n"
        "devices = 4\n"
        "weapons = 9\n"
        "[device.comm]\n"
        "name = Command link\n"
        "icon = textures/comm.ppm\n"
        "ranks = 4-8\n"
        "acc = 10\n"
        "range = 900\n"
        "slot = weapon\n"
        "[device.No]\n"
        "icon = a.ppm\n"
        "[device.blind]\n"
        "acc = 1\n"
        "[limits]\n"
        "999 = 1\n"
        "206 = 2\n");
    const u::EquipmentRules& rules = set.equipment;
    CHECK_EQ(rules.device_places, 4);
    CHECK_EQ(rules.weapon_places, 2);
    REQUIRE(rules.devices.size() == 1);
    const u::ModDevice& d = rules.devices[0];
    CHECK_EQ(u::mod_item_key(d.id), "fed:comm");
    CHECK_EQ(d.name, "Command link");
    CHECK_EQ(d.rank_min, 4);
    CHECK_EQ(d.percent[1], 10.0f);
    CHECK_EQ(d.percent[2], 0.0f);
    CHECK_EQ(rules.limit_of(kBinoculars), 2);
    CHECK_EQ(rules.limit_of(d.id), -1);
    CHECK(rules.open(5));
    CHECK(!rules.open(6));
    for (const char* why : {"weapons: not a number", "range: not a percentage", "only tech devices", "device id is",
                            "blind: a device needs an icon", "999: not a unit type"})
        CHECK(has(set.skipped, why));
}

TEST("mods: a device and the extra places go through the save, and stay while the mod is off") {
    const mods::ModSet set = load(kTable);
    const Tables t;
    REQUIRE(set.equipment.devices.size() == 1);
    const u::TypeId comm = set.equipment.devices[0].id;

    u::PlatoonSoldiers team;
    team[36] = soldier(36);
    team[36]->equipment = {190, u::kNoType, comm, u::kNoType};
    team[36]->item(4) = kBinoculars;
    team[36]->item(6) = 190;
    game_data::PlatoonFile file;
    file.save_name = "Test";  // what parse_platoon asks of a header
    file.lieutenant = "Anna Probe";
    file.platoon_name = "Testzug";
    file.profile = 1;
    file.insignia = 1;
    file.current_level = "T1M1";
    u::soldiers_to_platoon(team, file, {t.types, {}, nullptr});
    REQUIRE(file.units[36].has_value());
    // The line of the original says NULL for the device, the engine's own section holds it.
    CHECK_EQ(file.units[36]->type_names[5], "NULL");
    const std::vector<uint8_t> bytes = game_data::write_platoon(file, "Mon Jan 01 00:00:00 2001\n");
    const auto read = game_data::parse_platoon(bytes);
    REQUIRE(read.ok());
    u::PlatoonSoldiers again = u::soldiers_from_platoon(*read, t.types);
    REQUIRE(again[36].has_value());
    CHECK_EQ(again[36]->item(2), comm);
    CHECK_EQ(again[36]->item(4), kBinoculars);
    CHECK_EQ(again[36]->item(6), 190);
    CHECK(again[36]->mod_data.empty());
    game_data::PlatoonFile second = *read;
    u::soldiers_to_platoon(again, second, {t.types, {}, nullptr});
    CHECK(second == *read);

    // Without the mod the number has no rules: no effect, but the key is written again.
    const u::EquipmentRules none;
    CHECK_EQ(u::effective_stats(*again[36], t.attr, nullptr, {&none})[1], 40.0f);
    CHECK_EQ(u::effective_stats(*again[36], t.attr, nullptr, {&set.equipment})[1], 60.0f);
    CHECK_EQ(second.units[36]->mod_data.at(".equipment").at("2"), "fed:comm");

    // A soldier without anything of a mod writes no section.
    u::PlatoonSoldiers plain;
    plain[36] = soldier(36);
    game_data::PlatoonFile bare;
    u::soldiers_to_platoon(plain, bare, {t.types, {}, nullptr});
    CHECK(bare.units[36]->mod_data.empty());
}

TEST("mods: devices are offered by rank and limit, launch check and AutoSelect keep the limit") {
    const mods::ModSet set = load(kTable);
    const Tables t;
    const u::TypeId comm = set.equipment.devices.at(0).id;
    u::PlatoonSoldiers team;
    for (const int slot : {36, 37, 38}) team[static_cast<size_t>(slot)] = soldier(slot);
    const game_data::InterfaceTable it{};
    const u::PlatoonUpgrades up;
    const game::TechContext tech{team, up, it, t.attr, &set.equipment};

    CHECK(game::equip_tech(*team[36], 36, {comm, 2}, tech));
    CHECK(game::equip_tech(*team[37], 37, {comm, 4}, tech));
    CHECK(!game::equip_tech(*team[38], 38, {comm, 2}, tech));  // the third piece
    team[38]->rank = 5;
    CHECK(!game::equip_tech(*team[38], 0, {comm, 2}, tech));  // ranks 0 to 4 only
    const auto offered = game::tech_choices(*team[36], 36, tech);
    CHECK(std::any_of(offered.begin(), offered.end(),
                      [&](const game::EquipChoice& c) { return c.type == comm && c.blocked; }));

    CHECK(game::check_launch(team, it, t.attr, {18, 3, &set.equipment}).ok);
    team[38]->item(2) = comm;
    const game::LaunchCheck over = game::check_launch(team, it, t.attr, {18, 3, &set.equipment});
    CHECK(!over.ok);
    REQUIRE(over.too_many.size() == 1);
    CHECK_EQ(over.too_many[0], comm);

    const u::LoadoutContext loadout{t.attr, t.catalog, {}};
    const game::TeamContext ctx{loadout, it, up, 18, 3, &set.equipment};
    game::auto_select(team, ctx);
    CHECK_EQ(game::count_equipped(team, comm), 2);
    CHECK(game::check_launch(team, it, t.attr, {18, 3, &set.equipment}).ok);
}

TEST("mods: the unit of a soldier carries the devices of the open places") {
    const mods::ModSet set = load(kTable);
    const Tables t;
    const u::TypeId comm = set.equipment.devices.at(0).id;
    std::array<std::optional<u::Soldier>, game_data::kPlatoonUnitSlots> platoon;
    platoon[36] = soldier(36);
    platoon[36]->equipment = {190, u::kNoType, comm, u::kNoType};
    platoon[36]->item(4) = kBinoculars;

    for (const bool with_mod : {true, false}) {
        mission::SpawnContext ctx{t.types, t.attr};
        ctx.platoon = platoon;
        ctx.equipment = with_mod ? &set.equipment : nullptr;
        u::UnitList units;
        REQUIRE(mission::spawn_strike_team(units, ctx, nullptr) == 1);
        units.for_each([&](const u::Unit& unit) {
            CHECK_EQ(unit.tech[0].type, comm);
            CHECK_EQ(unit.tech[2].type, with_mod ? kBinoculars : u::kNoType);
            CHECK_EQ(unit.max_health, with_mod ? 110.0f : 100.0f);
        });
    }
}

TEST("mods: the weapons of a soldier fill the unit's slots without a gap") {
    u::EquipmentRules rules;
    rules.weapon_places = 4;
    u::Soldier s;
    s.equipment = {190, u::kNoType, u::kNoType, u::kNoType};
    s.item(6) = 191;
    const auto carried = u::carried_weapons(s, &rules);
    CHECK_EQ(carried[0], 190);
    CHECK_EQ(carried[1], 191);
    CHECK_EQ(carried[2], u::kNoType);
    CHECK_EQ(u::carried_weapons(s, nullptr)[1], u::kNoType);
}

TEST("mods: a leader_only device is offered to and acts on a squad leader only") {
    const mods::ModSet set = load(
        "[device.flag]\n"
        "icon = textures/flag.ppm\n"
        "name = @line900\n"
        "leader_only = 1\n"
        "acc = 50\n"
        "[device.bad]\n"
        "icon = a.ppm\n"
        "leader_only = yes\n"
        "squad_radius = 500\n");
    CHECK(has(set.skipped, "not 0 or 1"));
    CHECK(has(set.skipped, "not a distance"));
    const Tables t;
    const u::TypeId flag = set.equipment.devices.at(0).id;
    CHECK_EQ(set.equipment.devices[0].name, "@line900");

    const u::PlatoonSoldiers team;
    const game_data::InterfaceTable it{};
    const u::PlatoonUpgrades up;
    const game::TechContext tech{team, up, it, t.attr, &set.equipment};
    // Strike team places 36, 42 and 48 lead a squad, 54 is a specialist's place.
    for (const int slot : {0, 36, 37, 42, 48, 54}) {
        const bool leader = slot == 36 || slot == 42 || slot == 48;
        u::Soldier s = soldier(slot);
        const auto offered = game::tech_choices(s, slot, tech);
        CHECK_EQ(
            std::any_of(offered.begin(), offered.end(), [&](const game::EquipChoice& c) { return c.type == flag; }),
            leader);
        CHECK_EQ(game::equip_tech(s, slot, {flag, 2}, tech), leader);
        s.item(2) = flag;  // moved off the leader's place with it
        CHECK_EQ(u::effective_stats(s, t.attr, nullptr, {&set.equipment})[1], leader ? 60.0f : 40.0f);
    }
}

TEST("mods: squad_radius shares acc and range with the living squad mates within reach") {
    const mods::ModSet set = load(
        "[device.link]\n"
        "icon = textures/link.ppm\n"
        "squad_radius = 10\n"
        "acc = 50\n"
        "range = 100\n"
        "hp = 50\n");
    const Tables t;
    const u::TypeId link = set.equipment.devices.at(0).id;

    u::PlatoonSoldiers team;
    u::UnitList units;
    const auto add = [&](int slot, float x) {
        team[static_cast<size_t>(slot)] = soldier(slot);
        u::Unit unit;
        unit.platoon_slot = slot;
        unit.position = {x, 0.0f, 0.0f};
        return units.add(unit);
    };
    const u::UnitId carrier = add(37, 0.0f), close_by = add(38, 10.0f), too_far = add(39, 10.5f), other = add(42, 1.0f);
    team[37]->item(2) = link;

    const auto shared = [&](u::UnitId id) {
        return u::devices_from_squad(units, *units.find(id), team, &set.equipment);
    };
    CHECK(shared(carrier).empty());
    CHECK(shared(too_far).empty());
    CHECK(shared(other).empty());  // another squad
    REQUIRE(shared(close_by).size() == 1);

    const auto stats = [&](int slot, const std::vector<u::TypeId>& from_squad) {
        return u::effective_stats(*team[static_cast<size_t>(slot)], t.attr, nullptr, {&set.equipment, from_squad});
    };
    const u::SoldierStats mate = stats(38, shared(close_by));
    CHECK_EQ(mate[1], 60.0f);   // acc
    CHECK_EQ(mate[2], 60.0f);   // range
    CHECK_EQ(mate[3], 100.0f);  // hp stays with the carrier
    team[38]->item(3) = link;   // carried and shared counts once
    CHECK_EQ(stats(38, shared(close_by))[1], 60.0f);

    units.find(carrier)->flags |= u::UnitDead;
    CHECK(shared(close_by).empty());
}

TEST("mods: the fourth squad of a 28 soldier platoon leads from place 22 and shares only with itself") {
    mods::ModSet set = load(
        "[device.link]\n"
        "icon = textures/link.ppm\n"
        "squad_radius = 100\n"
        "acc = 50\n");
    set.equipment.squads = 4;  // tables/limits.ini
    const u::TypeId link = set.equipment.devices.at(0).id;

    CHECK(u::is_squad_leader(game_data::strike_slot(22), 4));
    u::ModDevice flag;
    flag.leader_only = true;
    CHECK(flag.fits(0, game_data::strike_slot(22), 4));
    CHECK(!flag.fits(0, game_data::strike_slot(22), 3));
    u::PlatoonSoldiers team;
    u::UnitList units;
    std::vector<u::UnitId> ids;  // by strike team place
    for (int place = 0; place < 28; ++place) {
        const int slot = game_data::strike_slot(place);
        team[static_cast<size_t>(slot)] = soldier(slot);
        u::Unit unit;
        unit.platoon_slot = slot;
        ids.push_back(units.add(unit));
    }
    team[static_cast<size_t>(game_data::strike_slot(22))]->item(2) = link;
    for (int place = 0; place < 28; ++place)
        CHECK_EQ(
            u::devices_from_squad(units, *units.find(ids[static_cast<size_t>(place)]), team, &set.equipment).size(),
            place > 22 ? 1u : 0u);
}
