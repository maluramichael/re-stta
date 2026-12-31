// The order Artillery onto the ground (game/weapons_artillery.cpp, docs/engine/attack-ground.md): who takes it, the one
// shot at the point, range and sight, the click beside an enemy. Invented attribute rows like st_db_attr.txt.
#include "test.h"
#include "weapon_test_support.h"

#include <cmath>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kWarrior = 26;
constexpr TypeId kRock = 0x33;
constexpr TypeId kLauncher = 160;
constexpr TypeId kGrenadeAmmo = 2;
constexpr TypeId kGrenade = 80;
constexpr TypeId kFlamer = 158;
constexpr TypeId kFuel = 4;
constexpr float kLauncherRange = 80.0f;
constexpr float kFlamerRange = 20.0f;

AttrTable artillery_attr() {
    AttrTable t;
    AttrRecord& mi = attr_row(t, kSoldier);
    mi.stats.acc = 100;
    mi.stats.range = 80;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran;
    add_smart_rifle(t);
    AttrRecord& bullets = attr_row(t, kSmartRifleBullets);
    bullets.flags = kFlagAmmo;
    bullets.stats.ammo = 150;
    AttrRecord& launcher = attr_row(t, kLauncher);
    launcher.flags = kFlagPlayerItem | kFlagWeapon;
    launcher.stats.range = kLauncherRange;
    launcher.stats.spd = 0.5f;
    launcher.stats.ammo = -1;
    launcher.num_clips = 4;
    launcher.links = {kGrenadeAmmo};
    AttrRecord& grenades = attr_row(t, kGrenadeAmmo);
    grenades.flags = kFlagAmmo;
    grenades.stats.ammo = 2;
    grenades.links = {kGrenade};
    AttrRecord& grenade = attr_row(t, kGrenade);
    grenade.flags = kFlagProjectile | kFlagInstantDamage;
    grenade.stats.hp = -50;
    grenade.stats.arm = -30;
    grenade.stats.range = 15;
    grenade.stats.spd = 40;
    AttrRecord& flamer = attr_row(t, kFlamer);
    flamer.flags = kFlagPlayerItem | kFlagWeapon;
    flamer.stats.hp = -30;
    flamer.stats.range = kFlamerRange;
    flamer.stats.ammo = -10;
    flamer.num_clips = 1;
    flamer.links = {kFuel};
    AttrRecord& fuel = attr_row(t, kFuel);
    fuel.flags = kFlagAmmo;
    fuel.stats.ammo = 100;
    attr_row(t, kWarrior).stats.hp = 100;
    attr_row(t, kWarrior).flags = kFlagArachnid;
    attr_row(t, kRock).stats.hp = 100;
    return t;
}

struct Battery : WeaponFixture {
    Battery() : WeaponFixture(artillery_attr()) {}

    UnitId soldier(vec3 pos, const std::vector<TypeId>& carried) {
        const UnitId id = add({kSoldier, UnitKind::Soldier, Side::Human, pos, 50.0f});
        weapons.equip(at(id), carried);
        units.select(id);
        return id;
    }
    UnitId warrior(vec3 pos) { return add({kWarrior, UnitKind::Bug, Side::Computer, pos}); }
    // Key F and the click: the event of the HUD for the selection.
    void click(vec3 point, UnitId on = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = units.selected().front();
        e.other = on;
        e.a = kSpecialArtillery;
        e.b = 1;
        e.pos = point;
        events.push(std::move(e));
    }
    int32_t ammo(UnitId id, int slot = 0) { return at(id).weapons[static_cast<size_t>(slot)].ammo; }
    int shots() const { return count(EventKind::WeaponFired); }
};

}  // namespace

TEST("game: Artillery fires one grenade at the ground, ammunition goes down and the bugs there are hurt") {
    Battery f;
    const UnitId s = f.soldier({0, 0, 0}, {kLauncher});
    const UnitId bug = f.warrior({50, 8, 0});  // too far from the click to become the target, inside the blast
    f.step();
    CHECK_EQ(f.ammo(s), 8);
    f.click({50, 0, 0});
    f.step();
    CHECK_EQ(f.shots(), 1);
    CHECK_EQ(f.ammo(s), 7);
    REQUIRE(f.proj.projectiles().size() == 1u);
    const Projectile& p = f.proj.projectiles()[0];
    CHECK_EQ(p.target, kNoUnit);
    CHECK_NEAR(distance(p.aim, vec3{50, 0, 1.0f}), 0.0f, 1e-4f);  // 1 m above the ground (0x55c30c)
    f.step(300);
    CHECK(f.at(bug).health < 100.0f);
    // ORIGINAL: one shot per order (0x424940), although the launcher is ready again after 2 s.
    CHECK_EQ(f.shots(), 1);
    CHECK_EQ(f.ammo(s), 7);
    CHECK(f.at(s).order.kind == OrderKind::None);
}

TEST("game: Artillery turns the soldier to the point") {
    Battery f;
    const UnitId s = f.soldier({0, 0, 0}, {kLauncher});
    f.click({0, 40, 0});
    f.step();
    CHECK_NEAR(f.at(s).yaw, std::atan2(1.0f, 0.0f), 1e-4f);
}

TEST("game: Artillery beside an enemy is an attack on it, beside a rock it stays the ground") {
    Battery f;
    f.soldier({0, 0, 0}, {kLauncher});
    const UnitId bug = f.warrior({50, 0, 0});
    f.click({50, 4, 0});
    f.step();
    REQUIRE(f.proj.projectiles().size() == 1u);
    CHECK_EQ(f.proj.projectiles()[0].target, bug);
    f.step(120);
    CHECK_EQ(f.shots(), 1);

    Battery r;
    r.soldier({0, 0, 0}, {kLauncher});
    r.add({kRock, UnitKind::Structure, Side::Computer, {50, 0, 0}});
    r.click({50, 4, 0});
    r.step();
    REQUIRE(r.proj.projectiles().size() == 1u);
    CHECK_EQ(r.proj.projectiles()[0].target, kNoUnit);
    CHECK_NEAR(r.proj.projectiles()[0].aim.y, 4.0f, 1e-4f);
}

TEST("game: Artillery is refused with a rifle in hand, an empty launcher or a comrade under the pointer") {
    Battery f;
    const UnitId rifle = f.soldier({0, 0, 0}, {kSmartRifle, kLauncher});
    const UnitId other = f.soldier({5, 0, 0}, {kLauncher});
    f.at(rifle).order.kind = OrderKind::Move;
    f.at(rifle).order.point = {30, 0, 0};
    f.click({50, 0, 0});
    f.step();
    CHECK(f.at(rifle).order.kind == OrderKind::Move);  // goes on with what he was doing
    CHECK_EQ(f.at(rifle).active_weapon, 0);            // the launcher on his back is not drawn
    CHECK_EQ(f.shots(), 1);
    f.click(f.at(rifle).position, rifle);
    f.step(90);
    CHECK_EQ(f.shots(), 1);
    CHECK(f.at(other).order.kind == OrderKind::None);
    for (int i = 0; i < 9; ++i) {
        f.click({50, 0, 0});
        f.step(90);
    }
    CHECK_EQ(f.shots(), 8);
    CHECK_EQ(f.ammo(other), 0);
    CHECK(f.at(other).order.kind == OrderKind::None);
}

TEST("game: Artillery waits out of range and closer than 10 m, the order stays") {
    Battery f;
    const UnitId s = f.soldier({0, 0, 0}, {kLauncher});
    f.click({90, 0, 0});
    f.step(30);
    CHECK_EQ(f.shots(), 0);
    CHECK(f.at(s).order.kind == OrderKind::Artillery);
    // The way that is left: up to RANGE, measured in three dimensions (0x4235f0).
    CHECK_NEAR(f.weapons.ground_reach(f.at(s)), std::sqrt(kLauncherRange * kLauncherRange - 2.0f), 0.1f);
    f.at(s).place({15, 0, 0}, 0.0f);
    f.step();
    CHECK_EQ(f.shots(), 1);
    f.step(90);
    f.click({20, 0, 0});
    f.step(90);
    CHECK_EQ(f.shots(), 1);
    CHECK(f.at(s).order.kind == OrderKind::Artillery);
    f.at(s).place({5, 0, 0}, 0.0f);
    f.step();
    CHECK_EQ(f.shots(), 2);
}

TEST("game: Artillery without a line of sight walks on instead of firing") {
    Battery f;
    bool wall = true;
    f.weapons.set_ray_test([&wall](vec3, vec3) { return wall ? std::optional<float>(5.0f) : std::nullopt; });
    const UnitId s = f.soldier({0, 0, 0}, {kLauncher});
    f.click({50, 0, 0});
    f.step(10);
    CHECK_EQ(f.shots(), 0);
    CHECK(f.weapons.ground_reach(f.at(s)) < 1.0f);  // not close enough anywhere: the movement goes on
    wall = false;
    f.step();
    CHECK_EQ(f.shots(), 1);
}

TEST("game: a hit does not take the launcher out of the hand while Artillery is ordered") {
    Battery f;
    const UnitId s = f.soldier({0, 0, 0}, {kLauncher, kSmartRifle});
    f.click({90, 0, 0});
    f.step(2);
    f.at(s).last_hit_tick = f.tick;
    f.step(2);
    CHECK_EQ(f.at(s).active_weapon, 0);
    f.at(s).place({20, 0, 0}, 0.0f);
    f.step();
    CHECK_EQ(f.shots(), 1);
}

TEST("game: a flamer takes Artillery too and burns for one tick") {
    Battery f;
    const UnitId s = f.soldier({0, 0, 0}, {kFlamer});
    f.click({15, 0, 0});
    f.step(30);
    // ORIGINAL: also the flamer gets one shot per order (0x424940), which is one picture of its flame.
    CHECK_EQ(f.shots(), 1);
    CHECK(f.at(s).order.kind == OrderKind::None);
}

TEST("game: the button Artillery needs a launcher in a hand of the selection, and ammunition") {
    Battery f;
    const UnitId rifle = f.soldier({0, 0, 0}, {kSmartRifle});
    f.step();
    CHECK(f.weapons.artillery_offer(f.units) == ArtilleryOffer::None);
    const UnitId s = f.soldier({5, 0, 0}, {kLauncher});
    f.step();
    CHECK(f.weapons.artillery_offer(f.units) == ArtilleryOffer::Ready);
    f.units.select(s, false);
    CHECK(f.weapons.artillery_offer(f.units) == ArtilleryOffer::None);
    f.units.select(s);
    f.units.select(rifle, false);
    for (int i = 0; i < 8; ++i) {
        f.click({50, 0, 0});
        f.step(90);
    }
    CHECK(f.weapons.artillery_offer(f.units) == ArtilleryOffer::Empty);
}
