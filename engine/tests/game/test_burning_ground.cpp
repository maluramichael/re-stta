// The burning ground of the flame weapons (game/burning_ground.h, 0x4537c0, 0x453d90): invented attribute rows, since
// the row of the installation takes no health.
#include "test.h"

#include "game/burning_ground.h"
#include "game/units/attr_table.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "weapon_test_support.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kWarrior = 26;
constexpr TypeId kFlamer = 158;
constexpr double kStep = 1.0 / 30.0;
constexpr float kPerTick = 1.0f;  // HP -4 through SPD 4

AttrTable make_attr() {
    AttrTable t;
    AttrRecord& soldier = attr_row(t, kSoldier);
    soldier.stats.acc = 100;
    soldier.stats.range = 80;
    soldier.flags = kFlagTerran;
    attr_row(t, kWarrior).flags = kFlagArachnid;
    AttrRecord& flamer = attr_row(t, kFlamer);
    flamer.flags = kFlagPlayerItem | kFlagWeapon;
    flamer.stats.hp = -15;
    flamer.stats.range = 20;
    flamer.stats.ammo = -1;
    flamer.num_clips = 5;
    AttrRecord& fire = attr_row(t, kBurningGroundType);
    fire.flags = kFlagProjectile | kFlagFx800;
    fire.stats.hp = -4;
    fire.stats.spd = 4;
    return t;
}

// The world is a floor at height 0.
std::optional<float> floor_ray(vec3 a, vec3 b) {
    if (!(a.z > 0.0f) || b.z > 0.0f) return std::nullopt;
    return length(b - a) * a.z / (a.z - b.z);
}

struct Fixture : WeaponFixture {
    explicit Fixture(AttrTable a = make_attr(), WeaponMods m = {}) : WeaponFixture(std::move(a), std::move(m)) {
        weapons.set_ray_test(floor_ray);
    }

    BurningGround ground;

    // A flame straight down at (0, 0): it burns there with the middle one radius above the floor.
    void shoot_down(UnitId owner = 7) {
        ground.shoot({owner, kFlamer, {0, 0, 1}, {0, 0, -1}, 20.0f, FlameSource::Tanker}, rng, floor_ray);
    }
    void burn(int ticks = 1) {
        for (int i = 0; i < ticks; ++i) {
            events.begin_tick(++tick);
            ground.tick({units, events, proj, kStep, tick});
            events.read(cursor, [this](const GameEvent& e) { log.push_back(e); });
        }
    }
    FirePatch light(UnitId owner = 7) {
        for (int i = 0; i < 200 && ground.coming().empty(); ++i) shoot_down(owner);
        for (int i = 0; i < 30 && ground.patches().empty(); ++i) burn();
        REQUIRE(ground.patches().size() == 1u);
        return ground.patches()[0];
    }
};

}  // namespace

TEST("game: burning ground hurts every soldier and bug inside once a tick, own ones too") {
    Fixture f;
    const FirePatch p = f.light();
    CHECK(p.radius >= 1.0f && p.radius <= 3.0f);
    CHECK_NEAR(p.centre.z, p.radius, 1e-5f);
    const UnitId own = f.add({kSoldier, UnitKind::Soldier, Side::Human, p.centre});
    const UnitId bug = f.add({kWarrior, UnitKind::Bug, Side::Computer, p.centre + vec3{p.radius - 0.01f, 0, 0}});
    const UnitId outside = f.add({kWarrior, UnitKind::Bug, Side::Computer, p.centre + vec3{p.radius + 0.01f, 0, 0}});
    const UnitId building = f.add({kWarrior, UnitKind::Structure, Side::Computer, p.centre});
    f.burn();
    CHECK_NEAR(f.at(own).health, 100.0f - kPerTick, 1e-4f);
    f.burn(9);
    CHECK_NEAR(f.at(own).health, 100.0f - 10.0f * kPerTick, 1e-3f);
    CHECK_NEAR(f.at(bug).health, 100.0f - 10.0f * kPerTick, 1e-3f);
    CHECK_NEAR(f.at(outside).health, 100.0f, 0.0f);
    CHECK_NEAR(f.at(building).health, 100.0f, 0.0f);
}

TEST("game: burning ground hurts on level ground only at its very middle") {
    // ORIGINAL: the middle of a patch lies its radius above the spot the flame hit (0x48fc80), and 0x453d90 measures to
    // the feet of the unit. Whoever stands level with the spot is out of reach a step beside it.
    Fixture f;
    const FirePatch p = f.light();
    const UnitId beside = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0.5f, 0, 0}});
    const UnitId higher = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0.5f, 0, p.radius}});
    f.burn();
    CHECK_NEAR(f.at(beside).health, 100.0f, 0.0f);
    CHECK_NEAR(f.at(higher).health, 100.0f - kPerTick, 1e-4f);
}

TEST("game: burning ground hurts for ten seconds") {
    Fixture f;
    const FirePatch p = f.light();
    const UnitId unit = f.add({kSoldier, UnitKind::Soldier, Side::Human, p.centre, 1000.0f});
    f.burn(290);
    CHECK_EQ(f.ground.patches().size(), 1u);
    f.burn(15);
    CHECK(f.ground.patches().empty());
    const float lost = 1000.0f - f.at(unit).health;
    CHECK(lost > 295.0f && lost < 302.0f);
    f.burn(30);
    CHECK_NEAR(1000.0f - f.at(unit).health, lost, 0.0f);
}

TEST("game: burning ground hurts from at most ten patches per weapon") {
    Fixture f;
    for (int i = 0; i < 500; ++i) f.shoot_down(7);
    f.burn(5);
    CHECK_EQ(f.ground.patches().size(), 10u);
    for (int i = 0; i < 500; ++i) f.shoot_down(8);
    f.burn(5);
    CHECK_EQ(f.ground.patches().size(), 20u);
    // Patches on one spot add up.
    const UnitId unit = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 1}});
    f.burn();
    CHECK_NEAR(f.at(unit).health, 100.0f - 20.0f * kPerTick, 1e-3f);
}

TEST("game: burning ground hurts without credit, a bug goes for the shooter") {
    Fixture f;
    const UnitId shooter = f.add({kSoldier, UnitKind::Soldier, Side::Human, {50, 0, 0}});
    const FirePatch p = f.light(shooter);
    const UnitId bug = f.add({kWarrior, UnitKind::Bug, Side::Computer, p.centre, 2.5f});
    const UnitId own = f.add({kSoldier, UnitKind::Soldier, Side::Human, p.centre});
    f.burn();
    CHECK_EQ(f.at(bug).last_attacker, shooter);
    CHECK_EQ(f.at(own).last_attacker, kNoUnit);
    f.burn(2);
    CHECK(!f.at(bug).alive());
    CHECK_EQ(f.at(bug).killer, kNoUnit);
}

TEST("game: burning ground needs a flame that meets the world, one in five") {
    Fixture f;
    for (int i = 0; i < 200; ++i)
        f.ground.shoot({7, kFlamer, {0, 0, 5}, {1, 0, 0}, 20.0f, FlameSource::Tanker}, f.rng, floor_ray);
    CHECK(f.ground.coming().empty());
    // Of 1000 flames each from its own weapon, so the limit does not count.
    for (UnitId owner = 1; owner <= 1000; ++owner) f.shoot_down(owner);
    CHECK(f.ground.coming().size() > 150u && f.ground.coming().size() < 250u);
}

TEST("game: burning ground starts when the flame arrives, 12 m/s") {
    Fixture f;
    const vec3 dir = vec3{3, 0, -1} / length(vec3{3, 0, -1});
    for (int i = 0; i < 200 && f.ground.coming().empty(); ++i)
        f.ground.shoot({7, kFlamer, {0, 0, 5}, dir, 20.0f, FlameSource::Tanker}, f.rng, floor_ray);
    REQUIRE(f.ground.coming().size() == 1u);
    const float way = 5.0f * std::sqrt(10.0f);  // less the 0 to 2 m the flame of a tanker starts ahead
    const double delay = f.ground.coming()[0].delay;
    CHECK(delay <= way / 12.0f + 1e-4f && delay >= (way - 2.0f) / 12.0f - 1e-4f);
    CHECK_NEAR(f.ground.coming()[0].centre.x, 15.0f, 1e-3f);
    // The flame of a flamer starts at the muzzle.
    Fixture g;
    for (int i = 0; i < 200 && g.ground.coming().empty(); ++i)
        g.ground.shoot({7, kFlamer, {0, 0, 5}, dir, 20.0f, FlameSource::Flamer}, g.rng, floor_ray);
    REQUIRE(g.ground.coming().size() == 1u);
    CHECK_NEAR(static_cast<float>(g.ground.coming()[0].delay), way / 12.0f, 1e-4f);
}

TEST("game: burning ground, the flames of a flamer scatter by 3 degrees, those of a tanker do not") {
    Fixture f;
    float widest = 0.0f;
    for (int i = 0; i < 200; ++i) {
        const vec3 a = f.ground.shoot({7, kFlamer, {0, 0, 5}, {1, 0, 0}, 20.0f, FlameSource::Flamer}, f.rng, floor_ray);
        widest = std::max(widest, std::abs(std::atan2(a.y, a.x)));
        const vec3 b = f.ground.shoot({7, kFlamer, {0, 0, 5}, {1, 0, 0}, 20.0f, FlameSource::Tanker}, f.rng, floor_ray);
        CHECK_NEAR(b.y, 0.0f, 0.0f);
        CHECK_NEAR(b.x, 20.0f, 1e-4f);
    }
    CHECK(widest > 0.04f && widest < 0.0525f);
}

TEST("game: burning ground stays behind a flamer in the fight and when he is gone") {
    const auto fight = [](Fixture& f) {
        const UnitId s = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0}});
        const TypeId list[] = {kFlamer};
        f.weapons.equip(f.at(s), list);
        f.add({kWarrior, UnitKind::Bug, Side::Computer, {5, 0, -0.9f}, 5000.0f, 0.05f});  // thin: most flames miss
        f.step(150);
        return s;
    };
    Fixture f, same;
    const UnitId s = fight(f);
    fight(same);
    const auto patches = f.weapons.burning_ground().patches();
    REQUIRE(!patches.empty());
    CHECK(patches.size() <= 10u);
    CHECK_EQ(patches[0].owner, s);
    REQUIRE(same.weapons.burning_ground().patches().size() == patches.size());
    CHECK_NEAR(same.weapons.burning_ground().patches()[0].centre.x, patches[0].centre.x, 0.0f);
    f.weapons.forget(s);
    f.units.remove(s);
    f.step(30);
    CHECK(!f.weapons.burning_ground().patches().empty());
}

TEST("game: burning ground, a flame flies through its target and ends at any other unit") {
    // ORIGINAL: flame_stop in weapons_fire.cpp (0x4a5c00).
    enum class Behind : uint8_t { Nobody, Bug };
    const auto fires = [](float target_radius, Behind behind) {
        Fixture f;
        const UnitId s = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0}});
        const TypeId list[] = {kFlamer};
        f.weapons.equip(f.at(s), list);
        // The line falls from 1.2 m to 0.1 m at the target and meets the floor 0.45 m behind it.
        f.add({kWarrior, UnitKind::Bug, Side::Computer, {5, 0, -0.9f}, 5000.0f, target_radius});
        if (behind == Behind::Bug) f.add({kWarrior, UnitKind::Bug, Side::Human, {7.8f, 0, -0.9f}, 5000.0f, 3.33f});
        f.step(150);
        CHECK(f.at(s).weapons[0].shots > 0u);
        const auto patches = f.weapons.burning_ground().patches();
        return std::vector<FirePatch>(patches.begin(), patches.end());
    };
    CHECK(fires(1.0f, Behind::Nobody).empty());  // every flame meets the target
    const auto behind = fires(0.05f, Behind::Nobody);
    CHECK(!behind.empty());
    for (const FirePatch& p : behind) CHECK(p.centre.x > 5.42f);
    const auto at_other = fires(0.05f, Behind::Bug);
    CHECK(!at_other.empty());
    for (const FirePatch& p : at_other) CHECK(p.centre.x < 5.42f);
}

TEST("game: burning ground hurts nobody with the values of the installation, but sets on fire") {
    // ORIGINAL: 0x453d90 passes only the distance on, the amount is the HP of row 79, and that is 0. The half damage of
    // the weapon that 0x48fc80 sends along is never read.
    auto [attr, mods] = load_installed_weapon_data();
    const AttrRecord& row = attr.value()[kBurningGroundType];
    CHECK_NEAR(row.stats.hp, 0.0f, 0.0f);
    CHECK_NEAR(row.stats.arm, 0.0f, 0.0f);
    CHECK((row.flags & kFlagFx800) != 0);
    for (const TypeId flame : {TypeId{158}, TypeId{159}, TypeId{193}})
        CHECK_NEAR(attr.value()[flame].stats.force, kFlameSpeed, 0.0f);
    Fixture f(attr.value(), mods.value());
    const FirePatch p = f.light();
    const UnitId bug = f.add({kWarrior, UnitKind::Bug, Side::Computer, p.centre});
    f.burn(30);
    CHECK_NEAR(f.at(bug).health, 100.0f, 0.0f);
    CHECK_EQ(f.count(EventKind::UnitDamaged), 30);
}
