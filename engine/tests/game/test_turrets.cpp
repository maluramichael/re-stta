// Twin50 and Twin80 (game/turrets.h): who mans them, turning, firing, the lock of the Twin80, leaving. Invented
// attribute rows with the values of 198 and 199.
#include "test.h"

#include "game/events.h"
#include "game/projectiles.h"
#include "game/turrets.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"
#include "mission/commands.h"

#include <cmath>
#include <memory>

using namespace restta;
using game::TurretSystem;
using game::units::OrderKind;
using game::units::Side;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitId;
using game::units::UnitKind;

namespace {

constexpr game::units::TypeId kMi = 122, kZombie = 135, kMedic = 120, kBug = 13;

struct World {
    std::unique_ptr<game::units::AttrTable> attr = std::make_unique<game::units::AttrTable>();
    game::units::WeaponMods mods;
    std::unique_ptr<game::ProjectileSystem> shots;
    std::unique_ptr<TurretSystem> turrets;
    game::units::UnitList units;
    game::EventQueue events;
    uint64_t tick = 0;

    World() {
        row(198).flags = game::units::kFlagWeapon | game::units::kFlagTerran;
        row(198).stats.hp = -30;
        row(198).stats.arm = -30;
        row(198).stats.spd = 10;
        row(199).flags = row(198).flags;
        row(199).stats.hp = -40;
        row(199).stats.arm = -40;
        row(199).stats.spd = 10;
        row(kMi).stats.range = 80;
        row(kZombie).stats.range = 80;
        row(kBug).flags = game::units::kFlagArachnid;
        row(kBug).experience_value = 100;
        shots = std::make_unique<game::ProjectileSystem>(*attr, mods);
        turrets = std::make_unique<TurretSystem>(*shots, game::TurretSpecs{}, TurretSystem::Hooks{});
    }
    game::units::AttrRecord& row(game::units::TypeId id) const {
        attr->present[static_cast<size_t>(id)] = true;
        return attr->rows[static_cast<size_t>(id)];
    }
    UnitId add(game::units::TypeId type, vec3 at, Side side = Side::Human, float health = 100.0f) {
        Unit u;
        u.type = type;
        u.kind = game::is_turret(type) ? UnitKind::Vehicle : type == kBug ? UnitKind::Bug : UnitKind::Soldier;
        u.side = side;
        u.health = u.max_health = health;
        u.height = 1.8f;
        u.place(at, 0.0f);  // heading 0: +x
        return units.add(u);
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void man(UnitId soldier, UnitId turret) {
        at(soldier).order = {};
        at(soldier).order.kind = OrderKind::Man;
        at(soldier).order.target = turret;
    }
    void step(int n) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            turrets->tick({units, events, 1.0 / 30.0, tick});
        }
    }
};

}  // namespace

TEST("turrets: a soldier walks to the Twin50, turns it and kills the bug in front") {
    World w;
    const UnitId turret = w.add(198, {0, 0, 0});
    const UnitId soldier = w.add(kMi, {-20, 0, 0});
    const UnitId bug = w.add(kBug, {15, 5, 0}, Side::Computer, 30.0f);  // ten shots of 3  // 18 degrees off
    w.step(1);
    CHECK(w.at(turret).has(game::units::UnitUsable));
    CHECK(w.at(turret).has(game::units::UnitInvulnerable));
    w.man(soldier, turret);
    w.step(1);
    CHECK(!w.at(turret).has(game::units::UnitUsable));  // taken at once, before he arrives
    CHECK(!w.turrets->find(turret)->seated);
    CHECK_NEAR(w.at(soldier).order.point.x, -game::kTwin50Seat, 1e-3);
    CHECK_EQ(w.turrets->find(turret)->shots, 0u);

    w.at(soldier).position = {-3, 0, 0};  // within 3 m of the seat
    w.step(1);
    CHECK(w.turrets->find(turret)->seated);
    CHECK_NEAR(w.at(soldier).position.x, -game::kTwin50Seat, 0.1);
    CHECK_EQ(w.turrets->find(turret)->shots, 0u);  // 18 degrees at 1 rad/s need a third of a second
    CHECK(w.turrets->find(turret)->yaw > 0.0f);
    CHECK(w.turrets->find(turret)->yaw < 0.04f);
    CHECK(w.at(soldier).anim == UnitAnim::ShuffleRight);  // the gun turns left, he steps round to the right
    w.step(60);
    CHECK(w.turrets->find(turret)->shots > 0);
    CHECK(!w.at(bug).alive());
    CHECK_EQ(w.at(soldier).credit.experience, 10);  // a tenth (0x55c33c)
    CHECK_NEAR(w.at(soldier).yaw, w.at(turret).yaw, 1e-4);
    CHECK(!w.at(soldier).has(game::units::UnitHidden));
    CHECK(w.at(soldier).anim == UnitAnim::TurretHold);  // the bug is dead, the gun rests
    w.at(soldier).order = {};
    w.step(1);
    CHECK(w.at(soldier).anim == UnitAnim::Idle);
}

TEST("turrets: the Twin50 does not turn past 40 degrees, only the Mobile Infantry mans it, one at a time") {
    World w;
    const UnitId turret = w.add(198, {0, 0, 0});
    const UnitId medic = w.add(kMedic, {-2, 0, 0});
    const UnitId first = w.add(kMi, {-2, 0, 0});
    const UnitId second = w.add(kMi, {-2, 1, 0});
    (void)w.add(kBug, {0, 10, 0}, Side::Computer);  // 90 degrees
    w.step(1);
    w.man(medic, turret);
    w.man(first, turret);
    w.man(second, turret);
    w.step(30);
    CHECK(w.at(medic).order.kind == OrderKind::None);
    CHECK(w.at(second).order.kind == OrderKind::None);
    CHECK_EQ(w.turrets->find(turret)->operator_id, first);
    CHECK_EQ(w.turrets->find(turret)->shots, 0u);
    CHECK_EQ(w.turrets->find(turret)->yaw, 0.0f);

    w.at(first).order = {};  // any other order releases it (0x416590)
    w.at(first).order.kind = OrderKind::Move;
    w.step(1);
    CHECK_EQ(w.turrets->find(turret)->operator_id, game::units::kNoUnit);
    CHECK(w.at(turret).has(game::units::UnitUsable));
}

TEST("turrets: a click on a free turret gives the first soldier who may man it the order") {
    World w;
    const UnitId turret = w.add(198, {0, 0, 0});
    const UnitId medic = w.add(kMedic, {-2, 0, 0});
    const UnitId soldier = w.add(kMi, {-2, 0, 0});
    w.step(1);
    mission::Command cmd;
    cmd.kind = mission::CommandKind::Use;
    cmd.target = turret;
    cmd.units = {medic, soldier};
    uint32_t serial = 0;
    CHECK_EQ(mission::apply_command(w.units, cmd, serial, &w.events), 1);
    CHECK(w.at(medic).order.kind == OrderKind::None);
    CHECK(w.at(soldier).order.kind == OrderKind::Man);
    CHECK_EQ(w.at(soldier).order.target, turret);
}

TEST("turrets: a Twin80 is locked until C2M1 frees it, hides its operator and fires on its own") {
    World w;
    const UnitId turret = w.add(199, {0, 0, 0});
    const UnitId soldier = w.add(kMi, {-4, 0, 0});
    const UnitId bug = w.add(kBug, {0, 50, 0}, Side::Computer, 20.0f);  // 90 degrees, far beyond the soldier's aim
    w.step(1);
    CHECK(!w.at(turret).has(game::units::UnitUsable));
    w.man(soldier, turret);
    w.step(1);
    CHECK(w.at(soldier).order.kind == OrderKind::None);

    w.events.begin_tick(++w.tick);
    game::GameEvent e;
    e.kind = game::EventKind::ScriptSignal;
    e.text = std::string(game::kSignalC2m1Turret);
    e.unit = turret;
    w.events.push(std::move(e));
    w.turrets->tick({w.units, w.events, 1.0 / 30.0, w.tick});
    CHECK(w.at(turret).has(game::units::UnitUsable));
    w.man(soldier, turret);
    w.step(2);
    CHECK(w.at(soldier).has(game::units::UnitHidden));
    w.step(30);
    CHECK_EQ(w.turrets->find(turret)->shots, 0u);  // 90 degrees at 0.5 rad/s take three seconds
    w.step(90);
    CHECK(!w.at(bug).alive());
    CHECK(std::abs(w.turrets->find(turret)->yaw - 1.5708f) < 0.05f);
    CHECK_EQ(w.at(soldier).credit.experience, 10);

    w.at(soldier).order = {};
    w.at(soldier).order.kind = OrderKind::Move;
    w.step(1);
    CHECK(!w.at(soldier).has(game::units::UnitHidden));
    CHECK_NEAR(w.at(soldier).position.x, -game::kTwin80Seat, 0.1);
    w.step(150);
    CHECK_NEAR(w.turrets->find(turret)->yaw, 0.0f, 1e-3);  // back to rest
}

TEST("turrets: the zombies of C2M7 man the nearest free turrets and shoot the soldiers") {
    World w;
    const UnitId near_id = w.add(198, {0, 0, 0});
    const UnitId far_id = w.add(198, {100, 0, 0});
    const UnitId zombie = w.add(kZombie, {-5, 0, 0}, Side::Computer);
    const UnitId soldier = w.add(kMi, {20, 0, 0}, Side::Human, 500.0f);
    w.events.begin_tick(++w.tick);
    game::GameEvent e;
    e.kind = game::EventKind::ScriptSignal;
    e.text = std::string(game::kSignalC2m7Zombies);
    w.events.push(std::move(e));
    w.turrets->tick({w.units, w.events, 1.0 / 30.0, w.tick});
    CHECK_EQ(w.at(zombie).order.target, near_id);
    CHECK_EQ(w.turrets->find(near_id)->operator_id, zombie);
    CHECK_EQ(w.turrets->find(far_id)->operator_id, game::units::kNoUnit);
    w.at(zombie).position = {-2, 0, 0};
    w.step(30);
    CHECK(w.turrets->find(near_id)->shots > 0);
    CHECK(w.at(soldier).health < 500.0f);
}
