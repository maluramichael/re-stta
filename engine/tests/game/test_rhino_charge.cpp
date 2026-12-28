// The rhino's charge (game/rhino_charge.h): corridor of point_visible_45b250, one hit per unit in 3 s, values of the
// installation (row 150 linked to the rhino).
#include "test.h"
#include "weapon_test_support.h"

#include "game/events.h"
#include "game/pounce.h"
#include "game/projectiles.h"
#include "game/rhino_charge.h"
#include "game/units/type_catalog.h"

namespace {

using namespace restta::game;
using restta::vec3;

}  // namespace

TEST("game: rhino charge corridor, not behind, not beside, not beyond the range") {
    const vec3 at{10, 10, 0};
    const ChargeCorridor east{at, 0.0f, 4.0f, 8.0f};
    CHECK(in_charge_corridor(east, {15, 10, 0}));
    CHECK(in_charge_corridor(east, {15, 13.9f, 0}));
    CHECK(!in_charge_corridor(east, {15, 14.1f, 0}));
    CHECK(!in_charge_corridor(east, {15, 5.9f, 0}));
    CHECK(!in_charge_corridor(east, {9.9f, 10, 0}));
    CHECK(!in_charge_corridor(east, {18.1f, 10, 0}));
    CHECK(in_charge_corridor({at, 1.5707964f, 4.0f, 8.0f}, {10, 17, 0}));
}

TEST("game: Original a charging rhino hits each unit in its way once per 3 s") {
    const units::InstalledWeaponData data = units::load_installed_weapon_data();
    const units::AttrTable& attr = *data.attr;
    units::UnitList list;
    units::Unit rhino = units::make_unit({kRhinoType, units::UnitKind::Bug, units::Side::Computer, {0, 0, 0}});
    rhino.charging = true;
    const units::UnitId rid = list.add(rhino);
    const units::UnitId ahead =
        list.add(units::make_unit({0x76, units::UnitKind::Soldier, units::Side::Human, {6, 1, 0}}));
    const units::UnitId beside =
        list.add(units::make_unit({0x76, units::UnitKind::Soldier, units::Side::Human, {6, 7, 0}}));
    ProjectileSystem projectiles(attr, *data.mods);
    const units::TypeCatalog catalog(units::type_table());
    EventQueue events;
    RhinoCharge charge;
    const RhinoCharge::Context c{list, events, attr, catalog, projectiles, 1.0f / 30.0f, 1};
    charge.tick(c);
    const float after = list.find(ahead)->health;
    CHECK(after < 100.0f);
    CHECK_NEAR(list.find(beside)->health, 100.0, 1e-6);
    for (int i = 0; i < 80; ++i)  // 2.7 s: still remembered
        charge.tick(c);
    CHECK_NEAR(list.find(ahead)->health, after, 1e-6);
    for (int i = 0; i < 20; ++i) charge.tick(c);
    CHECK(list.find(ahead)->health < after);
    // Without the flag nothing happens.
    list.find(rid)->charging = false;
    const float rest = list.find(ahead)->health;
    for (int i = 0; i < 120; ++i) charge.tick(c);
    CHECK_NEAR(list.find(ahead)->health, rest, 1e-6);
}

TEST("game: Original a landing royal warrior hits and knocks down what stands within twice its size") {
    const units::InstalledWeaponData data = units::load_installed_weapon_data();
    const units::AttrTable& attr = *data.attr;
    units::UnitList list;
    units::Unit bug = units::make_unit({kRoyalWarriorType, units::UnitKind::Bug, units::Side::Computer, {0, 0, 0}});
    bug.landing = true;
    list.add(bug);
    const units::UnitId near_id =
        list.add(units::make_unit({0x76, units::UnitKind::Soldier, units::Side::Human, {3, 0, 0}}));
    const units::UnitId far_id =
        list.add(units::make_unit({0x76, units::UnitKind::Soldier, units::Side::Human, {4, 0, 0}}));
    ProjectileSystem projectiles(attr, *data.mods);
    const units::TypeCatalog catalog(units::type_table());
    EventQueue events;
    pounce_strikes({list, events, attr, catalog, projectiles, 1.0f / 30.0f, 1});
    CHECK(list.find(near_id)->health < 100.0f);
    CHECK_NEAR(list.find(far_id)->health, 100.0, 1e-6);
}
