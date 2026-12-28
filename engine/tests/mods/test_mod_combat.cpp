// tables/combat.ini of the mods (mods/mod_combat.h) and what its values change in the game.
#include "../game/weapon_test_support.h"

#include "game/mines.h"
#include "game/specialists.h"
#include "mods/mod_set.h"

#include <algorithm>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

void put(const std::string& root, const std::string& path, const std::string& content) {
    files::FileSystem fs(root);
    REQUIRE(fs.write_text(path, content));
}

bool has(const std::vector<std::string>& lines, const std::string& part) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return l.find(part) != std::string::npos; });
}

constexpr TypeId kRifleman = 122, kMedic = 120, kEngineer = 116, kBug = 13;

AttrTable rifle_table() {
    AttrTable t;
    AttrRecord& man = attr_row(t, kRifleman);
    man.stats.acc = 20;
    man.stats.size = 1;
    add_smart_rifle(t);
    AttrRecord& bullets = attr_row(t, kSmartRifleBullets);
    bullets.flags = kFlagAmmo;
    bullets.stats.ammo = 100;
    return t;
}

}  // namespace

TEST("mods: tables/combat.ini keys, bounds and conflicts") {
    const std::string mods_dir = test::temp_dir("mods_combat");
    put(mods_dir, "top/tables/combat.ini",
        "\xEF\xBB\xBF; a mod\r\n"
        "[targeting]\r\n"
        "retain_seconds = 2 ; inline comment\r\n"
        "hit_chance_base = 101\r\n"
        "[weapon.190]\r\n"
        "min_range = 6\r\n"
        "colour = 3\r\n"
        "[damage.82]\r\n"
        "13 = 2.5\r\n"
        "bug = 1\r\n"
        "[mines]\r\n"
        "trigger = nan\r\n"
        "broken\r\n"
        "[weapon.999]\r\n"
        "accuracy = 1\r\n");
    put(mods_dir, "low/tables/combat.ini",
        "[targeting]\nretain_seconds = 9\nstealth_engage = 20\n[weapon.190]\naccuracy = 90\n");
    put(mods_dir, "load_order.txt", "top\r\nlow\r\n");

    const mods::ModSet set = mods::load_mods(mods_dir, "eng");
    CHECK_NEAR(set.combat.retain_seconds, 2.0f, 0.0f);  // the top mod wins
    CHECK_NEAR(set.combat.stealth_engage, 20.0f, 0.0f);
    CHECK_EQ(set.combat.hit_chance_base, kHitChanceBase);  // out of bounds: as before
    CHECK_NEAR(set.combat.weapons.at(190).min_range.value_or(-1), 6.0f, 0.0f);
    CHECK_NEAR(set.combat.weapons.at(190).accuracy.value_or(-1), 90.0f, 0.0f);  // key by key, not file by file
    CHECK_NEAR(set.combat.damage.at({kMineType, kBug}), 2.5f, 0.0f);
    CHECK_NEAR(set.combat.mine_trigger, kMineContactShare, 0.0f);
    REQUIRE(set.conflicts.size() == 1);
    CHECK_EQ(set.conflicts[0].what, std::string("tables/combat.ini [targeting] retain_seconds"));
    CHECK(has(set.skipped, "line 4 [targeting] hit_chance_base: not a number from 0 to 100: 101"));
    CHECK(has(set.skipped, "line 7 [weapon.190] colour: unknown key"));
    CHECK(has(set.skipped, "line 10 [damage.82] bug: not a unit type number"));
    CHECK(has(set.skipped, "line 12 [mines] trigger: not a number"));
    CHECK(has(set.skipped, "line 13 [mines] broken: line without key = value"));
    CHECK(has(set.skipped, "line 15 [weapon.999] accuracy: unknown key"));
    CHECK_EQ(set.skipped.size(), static_cast<size_t>(6));
}

TEST("mods: combat values change weapons and single damage factors") {
    WeaponFixture f(rifle_table());
    CombatRules rules;
    rules.weapons[kSmartRifle] = {6.0f, 90.0f};
    rules.in_range_margin = 5.0f;
    CHECK_NEAR(f.weapons.make_weapon(kSmartRifle).min_range, 1.5f, 0.0f);
    f.weapons.set_rules(rules);
    CHECK_NEAR(f.weapons.make_weapon(kSmartRifle).min_range, 6.0f, 0.0f);
    const UnitId man = f.add({kRifleman, UnitKind::Soldier, Side::Human, {0, 0, 0}});
    const TypeId list[] = {kSmartRifle};
    f.weapons.equip(f.at(man), list);
    CHECK_NEAR(f.weapons.attack_range(f.at(man)), 25.0f, 1e-6f);  // RANGE 30 minus the margin

    f.mods.source_row[82] = f.mods.target_col[kBug] = 0;
    f.mods.factor[0][0] = 0.5f;
    CHECK_NEAR(f.mods.lookup(82, kBug), 0.5f, 0.0f);
    f.mods.pairs = {{{kMineType, kBug}, 2.5f}, {{kMineType, kRifleman}, 0.0f}};
    CHECK_NEAR(f.mods.lookup(82, kBug), 2.5f, 0.0f);
    CHECK_NEAR(f.mods.lookup(82, kRifleman), 0.0f, 0.0f);  // also without a row or column
    CHECK_NEAR(f.mods.lookup(83, kBug), 1.0f, 0.0f);
}

TEST("mods: the trigger share decides how near a unit sets a mine off") {
    const auto mines_left = [](float trigger) {
        UnitList units;
        EventQueue events;
        MsvcRand rng{7};
        MineSystem sys{rng, MineSpecs{}};  // RANGE 5: contact at 2.5 m
        sys.set_shape(0.0f, 0.0f, trigger);
        const UnitId engineer = units.add(make_unit({kEngineer, UnitKind::Soldier, Side::Human, {0, 0, 0}}));
        sys.order_lay(units, {engineer}, {20, 0, 0});
        units.add(make_unit({kBug, UnitKind::Bug, Side::Computer, {24, 0, 0.25f}, 100.0f, 0.5f}));  // 4 m off
        for (uint64_t tick = 1; tick <= 60; ++tick) {
            events.begin_tick(tick);
            sys.tick({units, events, 1.0 / 30.0, tick});
        }
        return sys.mines().size();
    };
    CHECK_EQ(mines_left(kMineContactShare), static_cast<size_t>(5));
    CHECK_EQ(mines_left(1.0f), static_cast<size_t>(0));
}

TEST("mods: the medic heals at the rate of the mod") {
    const auto healed = [](float rate) {
        UnitList units;
        EventQueue events;
        SpecialistSystem sys({[](const Unit&) { return Vitals{}; }, [](const Unit&, float) {}});
        sys.set_rates(rate, 5.0f, 5.0f);
        const UnitId medic = units.add(make_unit({kMedic, UnitKind::Soldier, Side::Human, {0, 0, 0}}));
        const UnitId patient = units.add(make_unit({kRifleman, UnitKind::Soldier, Side::Human, {2, 0, 0}}));
        units.find(patient)->health = 10.0f;
        sys.command(units, OrderKind::Heal, {medic}, patient);
        events.begin_tick(1);
        sys.tick(units, events, 1.0, 1);
        return units.find(patient)->health;
    };
    CHECK_NEAR(healed(static_cast<float>(kHealPerSecond)), 20.0f, 1e-4f);
    CHECK_NEAR(healed(40.0f), 50.0f, 1e-4f);
}

// The whole way of a mod on the tables of the installation: weapon RANGE, NumClips and the damage of the mine.
TEST("mods: a test mod changes range, ammunition and mine damage") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const std::string mods_dir = test::temp_dir("mods_combat_data");
    put(mods_dir, "m/tables/st_db_attr.csv", "type,RANGE,NumClips,HP\r\n190,77,9,\r\n82,,,-400\r\n");
    put(mods_dir, "m/tables/combat.ini", "[damage.82]\r\n13 = 2\r\n");
    put(mods_dir, "load_order.txt", "m\r\n");

    struct Values {
        float range, ammo, mine_damage;
    };
    const auto measure = [&](bool modded) {
        files::FileSystem fs(dir);
        mods::ModSet set = modded ? mods::load_mods(mods_dir, "eng") : mods::ModSet{};
        mods::apply_mods(set, fs);
        CHECK(set.skipped.empty());
        InstalledWeaponData data{load_db_attr(fs), load_weapon_mods(fs)};
        REQUIRE(data.attr.ok());
        REQUIRE(data.mods.ok());
        data.mods.value().pairs = set.combat.damage;
        WeaponFixture f(data.attr.value(), data.mods.value());
        f.weapons.set_rules(set.combat);
        const UnitId man = f.add({kRifleman, UnitKind::Soldier, Side::Human, {0, 0, 0}});
        const TypeId list[] = {kSmartRifle};
        f.weapons.equip(f.at(man), list);
        const UnitId bug = f.add({kBug, UnitKind::Bug, Side::Computer, {50, 0, 0}, 10000.0f});
        f.events.begin_tick(1);
        (void)f.proj.apply_damage(f.units, f.events, kMineType, man, {50, 0, 0}, f.at(bug), 0.0f, {50, 0, 0}, {0, 0, 1},
                                  0.0f, 1);
        const WeaponState& w = f.at(man).weapons[0];
        return Values{w.range, static_cast<float>(w.ammo), 10000.0f - f.at(bug).health};
    };
    const Values original = measure(false), modded = measure(true);
    const InstalledWeaponData plain = load_installed_weapon_data();
    const AttrTable& attr = plain.attr.value();
    CHECK_NEAR(original.range, attr[kSmartRifle].stats.range, 0.0f);
    CHECK_NEAR(modded.range, 77.0f, 0.0f);
    CHECK_NEAR(modded.ammo, original.ammo / static_cast<float>(attr[kSmartRifle].num_clips) * 9.0f, 0.5f);
    CHECK(original.mine_damage > 0.0f);
    CHECK_NEAR(modded.mine_damage, 2.0f * 400.0f, 0.5f);  // HP of the mine times the factor of combat.ini
}
