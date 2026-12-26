// Tests for the powers of the psychic (game/psychic.h): ranges, excluded types, cost, side change, shadow in and out
// of 10 m, energy shared with the shield.
#include "test.h"

#include "game/cloak.h"
#include "game/psychic.h"
#include "game/weapon_table.h"
#include "game/weapons.h"

#include <vector>

using namespace restta;
using namespace restta::game;
using units::Unit;
using units::UnitId;

namespace {

constexpr units::TypeId kPsychic = 126, kSoldier = 122, kWarrior = 17, kTankerBug = 25, kZombie = 135;
constexpr float kPsi = 50.0f;

units::AttrTable attr_table() {
    units::AttrTable t;
    const auto put = [&t](units::TypeId type, float psi, uint32_t flags) {
        units::AttrRecord r;
        r.stats.psi = psi;
        r.flags = flags;
        t.rows[static_cast<size_t>(type)] = r;
        t.present[static_cast<size_t>(type)] = true;
    };
    put(kWarrior, 15.0f, units::kFlagArachnid);
    put(kChameleonBugType, 15.0f, units::kFlagArachnid);
    put(kTankerBug, 1.0f, units::kFlagArachnid);
    put(kZombie, 1.0f, units::kFlagArachnid);
    put(21, 90.0f, units::kFlagArachnid);  // more than the psychic has
    put(kSoldier, 20.0f, 0);
    put(units::kBugholeType, 0.0f, 0);
    return t;
}

struct World {
    units::AttrTable attr = attr_table();
    units::UnitList units;
    EventQueue events;
    ShieldSystem shields;
    PsychicSystem sys{attr, shields};
    std::vector<int> sounds;
    uint64_t tick = 0;

    World() {
        sys.set_sound([this](int effect, vec3) { sounds.push_back(effect); });
    }
    UnitId add(units::TypeId type, vec3 at = {}, units::Side side = units::Side::Human) {
        Unit u;
        u.type = type;
        u.kind = side == units::Side::Human ? units::UnitKind::Soldier : units::UnitKind::Bug;
        u.side = side;
        u.psi = type == kPsychic ? kPsi : 0.0f;
        u.health = u.max_health = 100.0f;
        u.place(at, 0.0f);
        return units.add(u);
    }
    UnitId bug(units::TypeId type, vec3 at) { return add(type, at, units::Side::Computer); }
    Unit& at(UnitId id) { return *units.find(id); }
    void run(double seconds) {
        events.begin_tick(++tick);
        sys.tick(units, events, seconds);
        shields.tick(units, events, seconds, tick);
    }
    void press(UnitId id, int32_t command, UnitId target = units::kNoUnit) {
        events.begin_tick(++tick);
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = id;
        e.other = target;
        e.a = command;
        e.b = 1;
        events.push(e);
        sys.tick(units, events, 0.0);
    }
};

}  // namespace

TEST("psychic: control mind turns a bug for the energy left and costs the PSI value of its type") {
    World w;
    const UnitId psy = w.add(kPsychic), own = w.add(kSoldier, {0, 5, 0});
    const UnitId bug = w.bug(kWarrior, {150, 0, 0});
    w.at(bug).order.kind = units::OrderKind::Attack;
    w.at(bug).target = psy;
    CHECK(units::hostile(w.at(own), w.at(bug)));
    w.press(psy, kSpecialControlMind, bug);
    CHECK(w.at(bug).controlled);
    CHECK(w.at(bug).side == units::Side::Computer);  // scripts still count it as a bug
    CHECK(units::allegiance(w.at(bug)) == units::Side::Human);
    CHECK(!units::hostile(w.at(own), w.at(bug)));
    CHECK(units::hostile(w.at(bug), w.at(w.bug(kWarrior, {140, 0, 0}))));
    CHECK(w.at(bug).target == units::kNoUnit);
    CHECK(w.at(bug).order.kind == units::OrderKind::None);
    CHECK_NEAR(w.sys.control_left(bug), 35.0, 1e-6);  // 50 - 15
    CHECK_NEAR(w.sys.energy(w.at(psy)), 35.0, 1e-4);
    CHECK_EQ(w.at(psy).credit.experience, 25);
    CHECK(w.sounds == std::vector<int>{kControlSound});
    CHECK_EQ(w.sys.flares().size(), size_t{2});
    // A further control adds its seconds: 35 - 15.
    w.press(psy, kSpecialControlMind, bug);
    CHECK_NEAR(w.sys.control_left(bug), 55.0, 1e-6);
    CHECK_NEAR(w.sys.energy(w.at(psy)), 20.0, 1e-4);
    w.run(54.0);
    CHECK(w.at(bug).controlled);
    w.at(bug).target = psy;
    w.run(2.0);
    CHECK(!w.at(bug).controlled);
    CHECK(w.at(bug).target == units::kNoUnit);
    CHECK(units::hostile(w.at(own), w.at(bug)));
}

TEST("psychic: control mind respects range, excluded types, energy and who is a bug") {
    World w;
    const UnitId psy = w.add(kPsychic);
    const UnitId far_bug = w.bug(kWarrior, {150.5f, 0, 0}), tanker = w.bug(kTankerBug, {10, 0, 0}),
                 zombie = w.bug(kZombie, {10, 0, 0}), strong = w.bug(21, {10, 0, 0}),
                 soldier = w.add(kSoldier, {10, 0, 0});
    for (const UnitId t : {far_bug, tanker, zombie, strong, soldier}) {
        w.press(psy, kSpecialControlMind, t);
        CHECK(!w.at(t).controlled);
    }
    CHECK(resists_control(13) && resists_control(14) && resists_control(138));
    CHECK(!resists_control(kWarrior));
    CHECK(w.sounds.empty());
    CHECK_NEAR(w.sys.energy(w.at(psy)), kPsi, 1e-4);
    // Somebody who is no psychic has no such power.
    w.press(soldier, kSpecialControlMind, w.bug(kWarrior, {10, 0, 0}));
    CHECK(w.sounds.empty());
}

TEST("psychic: control mind frees a soldier a brain bug holds, for nothing") {
    World w;
    const UnitId psy = w.add(kPsychic), soldier = w.add(kSoldier, {10, 0, 0});
    w.at(soldier).possessed = true;
    w.at(soldier).possessed_left = 19.0f;
    w.press(psy, kSpecialControlMind, soldier);
    CHECK_EQ(w.at(soldier).possessed_left, 0.0f);  // the brain's next tick lets him come out
    CHECK_NEAR(w.sys.energy(w.at(psy)), kPsi, 1e-4);
    CHECK_EQ(w.at(psy).credit.experience, 0);
    CHECK(w.sounds == std::vector<int>{kControlSound});
}

TEST("psychic: a controlled bug that dies is an enemy body again") {
    World w;
    const UnitId psy = w.add(kPsychic), bug = w.bug(kWarrior, {10, 0, 0});
    w.press(psy, kSpecialControlMind, bug);
    w.at(bug).flags |= units::UnitDead;
    w.run(0.1);
    CHECK(!w.at(bug).controlled);
    CHECK_EQ(w.sys.control_left(bug), 0.0);
}

TEST("psychic: sense bug finds chameleons and bug holes within 200 m for nothing") {
    World w;
    const UnitId psy = w.add(kPsychic);
    const UnitId hole = w.bug(units::kBugholeType, {200, 0, 0}), far_hole = w.bug(units::kBugholeType, {0, 201, 0}),
                 chameleon = w.bug(kChameleonBugType, {0, 0, 50}), warrior = w.bug(kWarrior, {20, 0, 0});
    w.press(psy, kSpecialSenseBug);
    CHECK_NEAR(w.sys.revealed_left(hole), 50.0, 1e-6);       // 50 - 0
    CHECK_NEAR(w.sys.revealed_left(chameleon), 35.0, 1e-6);  // 50 - 15
    CHECK_EQ(w.sys.revealed_left(far_hole), 0.0);
    CHECK_EQ(w.sys.revealed_left(warrior), 0.0);
    CHECK(w.sounds == std::vector<int>{kSenseSound});
    CHECK_EQ(w.sys.flares().size(), size_t{1});
    CHECK_NEAR(w.sys.energy(w.at(psy)), kPsi, 1e-4);
    w.run(36.0);
    CHECK_EQ(w.sys.revealed_left(chameleon), 0.0);
    CHECK(w.sys.revealed_left(hole) > 13.0);
}

TEST("psychic: the shadow hides the own side within 10 m and drains the store of the shield") {
    World w;
    const UnitId psy = w.add(kPsychic), near_by = w.add(kSoldier, {10, 0, 0}), outside = w.add(kSoldier, {10.5f, 0, 0}),
                 bug = w.bug(kWarrior, {3, 0, 0});
    w.press(psy, kSpecialPsychicShadow);
    CHECK(w.sys.shadowing(psy));
    CHECK(w.at(psy).shadowed);
    CHECK(w.at(near_by).shadowed);
    CHECK(!w.at(outside).shadowed);
    CHECK(!w.at(bug).shadowed);
    CHECK(w.sounds == std::vector<int>{kShadowSound});
    CHECK_NEAR(WeaponSystem::sight_factor(w.at(near_by)), kShadowSightFactor, 1e-6);
    CHECK_NEAR(WeaponSystem::sight_factor(w.at(outside)), 1.0f, 1e-6);
    CloakSystem cloak;
    for (int i = 0; i < 10; ++i) cloak.tick(w.units, w.events, 0.1);
    CHECK_NEAR(w.at(near_by).opacity, kShadowOpacity, 1e-5);
    // 30 s of shadow with a full store, shared with the dome.
    w.run(12.0);
    CHECK_NEAR(w.shields.energy(w.at(psy)), 18.0, 1e-4);
    CHECK_NEAR(w.sys.energy(w.at(psy)), 30.0, 1e-4);
    w.at(near_by).place({40, 0, 0}, 0.0f);
    w.run(0.1);
    CHECK(!w.at(near_by).shadowed);
    w.run(19.0);
    CHECK(!w.sys.shadowing(psy));
    CHECK(!w.at(psy).shadowed);
    w.run(2.5);  // 6 s of store per second come back
    CHECK_NEAR(w.shields.energy(w.at(psy)), 15.0, 1e-4);
    w.press(psy, kSpecialPsychicShadow);
    w.press(psy, kSpecialPsychicShadow);
    CHECK(!w.sys.shadowing(psy));
    CHECK_EQ(w.sounds.size(), size_t{2});
}
