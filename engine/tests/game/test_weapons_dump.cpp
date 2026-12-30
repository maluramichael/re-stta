// Integration Welle 9: Nachschub am Munitionsdepot (Klasse 0xbe, entry_be_message_46d730, unit_refill_in_range_46d0d0)
// und Drehen zum Ziel eines unterwegs angehaltenen Soldaten.
#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game/weapons.h"
#include "weapon_test_support.h"

#include <cmath>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kRifle = 190;
constexpr TypeId kBullets = 7;
constexpr TypeId kDump = 29;  // ST_UNIT_TYPE_PE_AMMO_DUMP, Klasse 0xbe

// Werte wie st_db_attr.txt: Depot ContextSensitiveValue 10000, SIZE 5; Munition 7: 150 je Magazin, Preis 50.
AttrTable make_attr() {
    AttrTable t;
    AttrRecord& mi = attr_row(t, kSoldier);
    mi.stats.acc = 20;
    mi.stats.size = 1.1f;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran;
    AttrRecord& sr = attr_row(t, kRifle);
    sr.flags = kFlagPlayerItem | kFlagWeapon;
    sr.stats.range = 30;
    sr.stats.spd = 10;
    sr.stats.ammo = -1;
    sr.num_clips = 5;
    sr.links = {kBullets};
    AttrRecord& b = attr_row(t, kBullets);
    b.flags = kFlagAmmo;
    b.stats.ammo = 150;
    b.context_value = 50;
    AttrRecord& d = attr_row(t, kDump);
    d.context_value = 10000;
    d.stats.size = 5;
    d.stats.hp = 200;
    return t;
}

struct Depot {
    AttrTable attr = make_attr();
    WeaponMods mods;
    TypeCatalog catalog{type_table()};
    MsvcRand rng{1};
    ProjectileSystem proj{attr, mods};
    WeaponSystem weapons{{catalog, attr, mods, rng, proj}};
    UnitList units;
    EventQueue events;
    FrameClock clock;
    uint64_t tick = 0;

    UnitId soldier(vec3 pos) {
        Unit u;
        u.type = kSoldier;
        u.kind = UnitKind::Soldier;
        u.side = Side::Human;
        u.health = 50;
        u.max_health = 50;
        u.radius = 1.1f;
        u.place(pos, 0.0f);
        const UnitId id = units.add(std::move(u));
        const TypeId list[] = {kRifle};
        weapons.equip(*units.find(id), list);
        return id;
    }
    UnitId dump(vec3 pos) {
        Unit u;
        u.type = kDump;
        u.kind = UnitKind::Structure;
        u.side = Side::Human;
        u.health = 200;
        u.max_health = 200;
        u.radius = 5.0f;
        u.place(pos, 0.0f);
        return units.add(std::move(u));
    }
    // Sets the rounds in the rifle, as if it had fired the rest.
    void load(UnitId id, float ammo) { const_cast<WeaponRuntime*>(weapons.runtime(id, 0))->ammo = ammo; }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            weapons.tick(units, events, clock.time(), tick);
        }
    }
};

}  // namespace

TEST("weapons: Munitionsdepot füllt fehlende Magazine in SIZE + 4,5 m nach und zieht den Preis ab") {
    Depot d;
    const UnitId depot = d.dump({0.0f, 0.0f, 0.0f});
    const UnitId near_id = d.soldier({9.0f, 0.0f, 0.0f});  // 9 m < 5 + 4,5
    const UnitId far_id = d.soldier({12.0f, 0.0f, 0.0f});
    d.step();
    CHECK_EQ(d.units.find(near_id)->weapons[0].ammo, 750);
    CHECK_NEAR(*d.weapons.dump_stock(depot), 10000.0f, 1e-3f);  // voll: nichts gekauft
    // Gewehre leer schießen (Laufzeit direkt, wie nach 750 Schüssen).
    for (const UnitId id : {near_id, far_id}) {
        REQUIRE(d.weapons.runtime(id, 0) != nullptr);
        d.load(id, 0.0f);
    }
    d.step();
    CHECK_EQ(d.units.find(near_id)->weapons[0].ammo, 750);
    CHECK_EQ(d.units.find(far_id)->weapons[0].ammo, 0);
    CHECK_NEAR(*d.weapons.dump_stock(depot), 10000.0f - 5 * 50.0f, 1e-3f);
    CHECK(!d.weapons.dump_stock(near_id).has_value());
}

TEST("weapons: Munitionsdepot gibt nur ganze Magazine und nur, solange der Vorrat reicht") {
    Depot d;
    d.attr.rows[static_cast<size_t>(kDump)].context_value = 120;  // reicht für zwei Magazine
    const UnitId depot = d.dump({0.0f, 0.0f, 0.0f});
    const UnitId s = d.soldier({3.0f, 0.0f, 0.0f});
    d.step();
    d.load(s, 100.0f);  // 650 fehlen: 4 ganze Magazine
    d.step();
    CHECK_EQ(d.units.find(s)->weapons[0].ammo, 400);  // 100 + 2 * 150
    CHECK_NEAR(*d.weapons.dump_stock(depot), 20.0f, 1e-3f);
    d.step(10);
    CHECK_EQ(d.units.find(s)->weapons[0].ammo, 400);
}

TEST("weapons: an ammo dump also asks for what a unit in reach carries outside its weapon slots") {
    Depot d;
    const UnitId depot = d.dump({0.0f, 0.0f, 0.0f});
    const UnitId near_id = d.soldier({9.0f, 0.0f, 0.0f});
    d.soldier({12.0f, 0.0f, 0.0f});
    std::vector<UnitId> asked;
    d.weapons.set_extra_supply([&](UnitId id, float& stock) {
        asked.push_back(id);
        stock -= 200.0f;
        return 1;
    });
    d.step();
    REQUIRE(asked.size() == 1);
    CHECK_EQ(asked[0], near_id);
    CHECK_NEAR(*d.weapons.dump_stock(depot), 9800.0f, 1e-3f);
}

TEST("weapons: a mod sets how far an ammo dump reaches") {
    Depot d;
    restta::game::CombatRules rules;
    rules.refill_reach = 8.0f;
    d.weapons.set_rules(rules);
    d.dump({0.0f, 0.0f, 0.0f});
    const UnitId far_id = d.soldier({12.0f, 0.0f, 0.0f});  // 12 m < 5 + 8, beyond 5 + 4,5
    d.step();
    d.load(far_id, 0.0f);
    d.step();
    CHECK_EQ(d.units.find(far_id)->weapons[0].ammo, 750);
}

TEST("weapons: a delivery of an ammo dump is remembered for 3 s, for the blinking bar over the unit") {
    Depot d;
    d.dump({0.0f, 0.0f, 0.0f});
    const UnitId s = d.soldier({3.0f, 0.0f, 0.0f});
    d.step();
    CHECK_EQ(d.weapons.delivery_left(s), 0.0f);  // full: nothing delivered
    d.load(s, 0.0f);
    d.step();
    CHECK_NEAR(d.weapons.delivery_left(s), 3.0f, 1e-5f);
    d.step(30);
    CHECK_NEAR(d.weapons.delivery_left(s), 2.0f, 1e-3f);
    d.step(61);
    CHECK_EQ(d.weapons.delivery_left(s), 0.0f);
}
