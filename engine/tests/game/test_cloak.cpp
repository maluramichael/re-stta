// Tests for the cloak of the MISt (game/cloak.h): who has it, on and off, energy, the look, death, behaviour, sounds.
#include "test.h"

#include "core/debug_commands.h"
#include "game/cloak.h"

#include <vector>

using namespace restta;
using namespace restta::game;
using units::Unit;
using units::UnitId;

namespace {

constexpr units::TypeId kMist = 124, kMistFemale = 125, kSoldier = 122;
constexpr double kTick = 0.1;

struct World {
    units::UnitList units;
    EventQueue events;
    CloakSystem sys;
    std::vector<int> sounds;
    uint64_t tick = 0;

    World() {
        sys.set_sound([this](int effect, vec3) { sounds.push_back(effect); });
    }
    UnitId add(units::TypeId type) {
        Unit u;
        u.type = type;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        return units.add(u);
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            sys.tick(units, events, kTick);
        }
    }
    // Key J for this unit.
    void press(UnitId id) {
        events.begin_tick(++tick);
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = id;
        e.a = kSpecialCloak;
        e.b = 1;
        events.push(e);
        sys.tick(units, events, kTick);
    }
};

}  // namespace

TEST("cloak: only the types 124 and 125 have it, the key turns it on and off with its sound") {
    CHECK(cloaks(kMist));
    CHECK(cloaks(kMistFemale));
    CHECK(!cloaks(kSoldier));
    World w;
    const UnitId mist = w.add(kMist), other = w.add(kSoldier);
    w.press(other);
    CHECK(!w.at(other).cloaked);
    w.press(mist);
    CHECK(w.at(mist).cloaked);
    CHECK(w.at(mist).unseen);
    w.press(mist);
    CHECK(!w.at(mist).cloaked);
    CHECK(!w.at(mist).unseen);
    CHECK(w.sounds == (std::vector<int>{kCloakOnSound, kCloakOffSound}));
}

TEST("cloak: the key reaches every selected MISt, each turns over his own") {
    World w;
    const UnitId a = w.add(kMist), b = w.add(kMistFemale), c = w.add(kSoldier);
    w.press(a);
    for (const UnitId id : {a, b, c}) CHECK(w.units.select(id));
    w.press(a);
    CHECK(!w.at(a).cloaked);
    CHECK(w.at(b).cloaked);
    CHECK(!w.at(c).cloaked);
}

TEST("cloak: lasts 30 s, ends by itself and recharges three times as fast") {
    World w;
    const UnitId mist = w.add(kMist);
    w.press(mist);
    w.step(298);
    CHECK(w.at(mist).cloaked);
    w.step(3);
    CHECK(!w.at(mist).cloaked);
    CHECK(!w.at(mist).unseen);
    const double empty = w.sys.energy(mist);
    w.step(10);
    CHECK_NEAR(w.sys.energy(mist) - empty, 3.0, 1e-6);
    w.step(200);
    CHECK_NEAR(w.sys.energy(mist), kCloakSeconds, 0.0);
}

TEST("cloak: the opacity runs to 0.17 and back by 1 per second") {
    World w;
    const UnitId mist = w.add(kMist);
    w.press(mist);
    CHECK_NEAR(w.at(mist).opacity, 0.9f, 1e-4f);
    w.step(10);
    CHECK_NEAR(w.at(mist).opacity, kCloakOpacity, 0.0f);
    w.press(mist);
    CHECK_NEAR(w.at(mist).opacity, kCloakOpacity + 0.1f, 1e-4f);
    w.step(10);
    CHECK_NEAR(w.at(mist).opacity, 1.0f, 0.0f);
}

TEST("cloak: another behaviour makes him a target again though he still looks cloaked") {
    World w;
    const UnitId mist = w.add(kMist);
    w.press(mist);
    w.step();
    CHECK(w.at(mist).unseen);
    w.at(mist).behaviour = units::Behaviour::Stealth;
    w.step();
    CHECK(w.at(mist).cloaked);
    CHECK(!w.at(mist).unseen);
}

TEST("cloak: a dead soldier is visible, scripted ones do not take the command") {
    World w;
    const UnitId mist = w.add(kMist);
    w.press(mist);
    w.step(10);
    w.at(mist).flags |= units::UnitDead;
    w.step(10);
    CHECK(!w.at(mist).cloaked);
    CHECK_NEAR(w.at(mist).opacity, 1.0f, 0.0f);
    const UnitId led = w.add(kMist);
    w.at(led).flags |= units::UnitScripted;
    w.press(led);
    CHECK(!w.at(led).cloaked);
}

TEST("cloak: the debug command lists who used it") {
    debug::Registry registry;  // outlives the system, which signs off from it
    World w;
    w.sys.register_debug(registry);
    CHECK_EQ(w.sys.debug_lines().front(), "no cloak used");
    const UnitId mist = w.add(kMist);
    w.press(mist);
    CHECK_EQ(w.sys.debug_lines().front(), "unit " + std::to_string(mist) + ": cloaked, 29.9 s left");
}
