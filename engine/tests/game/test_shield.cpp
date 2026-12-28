// Tests for the shield domes (game/shield.h): who has them, the key, protection by distance, damage, orders, energy,
// death, the net object, the picture's timeline.
#include "test.h"

#include "core/debug_commands.h"
#include "game/projectiles.h"
#include "game/shield.h"
#include "game/shield_draw.h"
#include "mission/commands.h"
#include "mission/move_detail.h"
#include "nav/nav_mesh.h"

#include <vector>

using namespace restta;
using namespace restta::game;
using units::Unit;
using units::UnitId;

namespace {

constexpr units::TypeId kSuit = 92, kPsychic = 126, kSoldier = 122, kRifle = 190;
constexpr double kTick = 0.1;

struct World {
    units::UnitList units;
    EventQueue events;
    nav::NavMesh mesh;
    ShieldSystem sys;
    std::vector<int> sounds;
    int looping = 0;
    uint64_t tick = 0;

    World() {
        ShieldSystem::Hooks h;
        h.sound = [this](int effect, vec3) { sounds.push_back(effect); };
        h.loop = [this](int, int, const vec3* at) {
            looping = at ? 1 : 0;
            return looping;
        };
        h.block = [this](vec3 at, float radius) { return mesh.add_dynamic_object(at, radius, ""); };
        h.unblock = [this](uint32_t net) { (void)mesh.remove_dynamic_object(net); };
        sys.set_hooks(std::move(h));
    }
    UnitId add(units::TypeId type, vec3 at = {}, units::Side side = units::Side::Human) {
        Unit u;
        u.type = type;
        u.kind = units::UnitKind::Soldier;
        u.side = side;
        u.health = u.max_health = 100.0f;
        u.place(at, 0.0f);
        return units.add(u);
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            sys.tick(units, events, kTick, tick);
        }
    }
    // Key Q for this unit: the HUD sends the command of the current soldier's button.
    void press(UnitId id, int32_t command = kSpecialPowerShield) {
        events.begin_tick(++tick);
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = id;
        e.a = command;
        e.b = 1;
        events.push(e);
        sys.tick(units, events, kTick, tick);
    }
};

}  // namespace

TEST("shield: suits and psychics raise and drop their dome with its sounds and net object") {
    CHECK(raises_power_shield(92));
    CHECK(raises_power_shield(95));
    CHECK(!raises_power_shield(96));
    CHECK(raises_force_shield(126));
    CHECK(raises_force_shield(132));
    CHECK(!raises_force_shield(kSoldier));
    World w;
    const UnitId suit = w.add(kSuit), soldier = w.add(kSoldier, {20, 0, 0});
    w.press(soldier);
    CHECK(!w.sys.raised(soldier));
    w.press(suit);
    CHECK(w.sys.raised(suit));
    CHECK_EQ(w.mesh.dynamic_nodes().size(), size_t{1});
    CHECK_NEAR(w.mesh.node(w.mesh.dynamic_nodes()[0]).radius, 6.5, 1e-6);
    CHECK_EQ(w.looping, 1);
    w.press(suit);
    CHECK(!w.sys.raised(suit));
    CHECK(w.mesh.dynamic_nodes().empty());
    CHECK_EQ(w.looping, 0);
    CHECK(w.sounds == (std::vector<int>{kPowerShieldOnSound, kShieldOffSound}));
    w.step(static_cast<int>(kDomeSteps));
    CHECK(w.sys.domes().empty());
}

TEST("shield: one press of Q turns every selected bearer over once, whichever of the two commands arrive") {
    World w;
    const UnitId suit = w.add(kSuit), psychic = w.add(kPsychic, {20, 0, 0});
    w.at(suit).flags |= units::UnitSelected;
    w.at(psychic).flags |= units::UnitSelected;
    w.events.begin_tick(++w.tick);
    for (const int32_t command : {kSpecialPowerShield, kSpecialForceShield}) {
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = suit;
        e.a = command;
        e.b = 1;
        w.events.push(e);
    }
    w.sys.tick(w.units, w.events, kTick, w.tick);
    CHECK(w.sys.raised(suit));
    CHECK(w.sys.raised(psychic));
    CHECK(w.sounds == (std::vector<int>{kPowerShieldOnSound, kForceShieldOnSound}));
}

TEST("shield: the own side within 5.5 m at switching on is protected until the dome goes") {
    World w;
    const UnitId suit = w.add(kSuit), near_id = w.add(kSoldier, {5.4f, 0, 0}), far_id = w.add(kSoldier, {5.6f, 0, 0}),
                 high = w.add(kSoldier, {4, 0, 4}), foe = w.add(kSoldier, {1, 0, 0}, units::Side::Computer);
    w.press(suit);
    CHECK(w.at(suit).shielded());
    CHECK(w.at(near_id).shielded());
    CHECK(!w.at(far_id).shielded());
    CHECK(!w.at(high).shielded());  // the distance is measured in 3D
    CHECK(!w.at(foe).shielded());
    w.at(far_id).position = {1, 0, 0};  // walking in later does not help
    w.step();
    CHECK(!w.at(far_id).shielded());
    w.press(suit);
    CHECK(!w.at(suit).shielded());
    CHECK(!w.at(near_id).shielded());
}

TEST("shield: two domes over a soldier, he is free when both are gone") {
    World w;
    const UnitId a = w.add(kSuit), b = w.add(kPsychic, {2, 0, 0}), s = w.add(kSoldier, {1, 0, 0});
    w.press(a);
    w.press(b, kSpecialForceShield);
    CHECK_EQ(int{w.at(s).shields}, 2);
    w.press(a);
    CHECK(w.at(s).shielded());
    w.press(b, kSpecialForceShield);
    CHECK(!w.at(s).shielded());
}

TEST("shield: no damage under the dome") {
    units::AttrTable attr;
    const auto row = [&](units::TypeId type) -> units::AttrRecord& {
        attr.present[static_cast<size_t>(type)] = true;
        attr.rows[static_cast<size_t>(type)].id = type;
        return attr.rows[static_cast<size_t>(type)];
    };
    units::AttrRecord& rifle = row(kRifle);
    rifle.flags = units::kFlagPlayerItem | units::kFlagWeapon;
    rifle.stats.hp = -6;
    rifle.stats.spd = 10;
    row(kSoldier).flags = units::kFlagTerran;
    row(kSuit).flags = units::kFlagTerran;
    const units::WeaponMods mods;
    ProjectileSystem projectiles(attr, mods);
    World w;
    const UnitId suit = w.add(kSuit), s = w.add(kSoldier, {3, 0, 0});
    const auto hit = [&] {
        return projectiles.apply_damage(w.units, w.events, kRifle, units::kNoUnit, {20, 0, 0}, w.at(s), 0.0f, {},
                                        {-1, 0, 0}, 1.0f / 30.0f, w.tick);
    };
    w.events.begin_tick(++w.tick);
    w.press(suit);
    CHECK(!hit().applied);
    CHECK_NEAR(w.at(s).health, 100.0, 1e-6);
    w.press(suit);
    CHECK(hit().applied);
    CHECK(w.at(s).health < 100.0f);
}

TEST("shield: move and attack orders are ignored under the dome, the unit does not move") {
    World w;
    const UnitId suit = w.add(kSuit), foe = w.add(kSoldier, {20, 0, 0}, units::Side::Computer);
    w.at(suit).order.kind = units::OrderKind::Move;
    w.press(suit);
    CHECK(w.at(suit).order.kind == units::OrderKind::None);  // switching on ends the running order
    CHECK(!mission::move_detail::movable(w.at(suit)));
    uint32_t serial = 0;
    mission::Command cmd;
    cmd.units = {suit};
    cmd.target = foe;
    for (const mission::CommandKind kind :
         {mission::CommandKind::Move, mission::CommandKind::Attack, mission::CommandKind::Follow}) {
        cmd.kind = kind;
        CHECK_EQ(mission::apply_command(w.units, cmd, serial), 0);
    }
    cmd.kind = mission::CommandKind::Behaviour;
    cmd.behaviour = units::Behaviour::Berserk;
    CHECK_EQ(mission::apply_command(w.units, cmd, serial), 0);
    CHECK(w.at(suit).behaviour == units::Behaviour::Normal);
    w.press(suit);
    CHECK(mission::move_detail::movable(w.at(suit)));
    cmd.kind = mission::CommandKind::Move;
    CHECK_EQ(mission::apply_command(w.units, cmd, serial), 1);
}

TEST("shield: it lasts as long as the store of its bearer, ends at 0 and fills again") {
    struct Case {
        units::TypeId type;
        int32_t command;
        int ticks, refill_ticks;  // of 0.1 s
    };
    for (const Case c : {Case{kPsychic, kSpecialForceShield, 300, 50}, Case{92, kSpecialPowerShield, 400, 200},
                         Case{94, kSpecialPowerShield, 200, 100}}) {
        World w;
        const UnitId bearer = w.add(c.type);
        const double full = shield_store(c.type).seconds;
        CHECK_NEAR(w.sys.energy(w.at(bearer)), full, 1e-9);
        w.press(bearer, c.command);
        w.step(c.ticks - 2);
        CHECK(w.sys.raised(bearer));
        for (int i = 0; i < 3 && w.sys.raised(bearer); ++i) w.step();
        CHECK(!w.sys.raised(bearer));
        w.step(c.refill_ticks / 2);
        CHECK_NEAR(w.sys.energy(w.at(bearer)), full / 2.0, 0.7);
        w.step(c.refill_ticks);
        CHECK_NEAR(w.sys.energy(w.at(bearer)), full, 1e-9);
    }
}

TEST("shield: the dome goes with its bearer; a member that boards or goes to a script is released") {
    World w;
    const UnitId suit = w.add(kSuit), a = w.add(kSoldier, {1, 0, 0}), b = w.add(kSoldier, {2, 0, 0});
    w.press(suit);
    w.at(a).flags |= units::UnitHidden;
    w.at(b).flags |= units::UnitScripted;
    w.step();
    CHECK(!w.at(a).shielded());
    CHECK(!w.at(b).shielded());
    CHECK(w.sys.raised(suit));
    const UnitId c = w.add(kSoldier, {1, 0, 0});
    w.press(suit);
    w.press(suit);
    CHECK(w.at(c).shielded());
    w.at(suit).flags |= units::UnitDead;
    w.step();
    CHECK(!w.sys.raised(suit));
    CHECK(!w.at(c).shielded());
    CHECK(w.mesh.dynamic_nodes().empty());
}

TEST("shield: the dome builds from the top in 40 ticks and the psychic's pulses") {
    CHECK_EQ(dome_hidden_rising(120, 0), size_t{80});
    CHECK_EQ(dome_hidden_rising(120, 1), size_t{78});
    CHECK_EQ(dome_hidden_rising(120, kDomeSteps), size_t{0});
    CHECK_EQ(dome_hidden_rising(120, 1000), size_t{0});
    CHECK_EQ(dome_hidden_falling(120, 0), size_t{0});
    CHECK_EQ(dome_hidden_falling(120, kDomeSteps), size_t{80});
    CHECK_NEAR(dome_pulse(0), 1.0, 1e-6);
    float low = 1.0f, high_after = 0.0f;
    for (uint64_t t = 0; t < 400; ++t) {
        const float p = dome_pulse(t);
        low = std::min(low, p);
        if (t > 60) high_after = std::max(high_after, p);
        CHECK(p >= 48.0f / 255.0f - 1e-4f);
    }
    CHECK(low < 0.25f);
    CHECK(high_after > 0.95f);
}
