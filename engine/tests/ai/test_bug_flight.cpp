// Hopper, tanker and brain bug move as in the original (docs/engine/bug-flight.md): one test per bug type.
#include "test.h"

#include "ai/bug_ai.h"
#include "bug_ai_bench.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <algorithm>

namespace {

using namespace bug_ai_bench;
using restta::ai::BugSettings;
using restta::ai::BugWorld;
using restta::game::EventKind;

constexpr int16_t kBrain = 13;
constexpr int16_t kHopper = 19;
constexpr int16_t kTanker = 25;
constexpr int16_t kWarrior = 0x1a;
constexpr int16_t kSoldier = 0x5a;

UnitId add(UnitList& units, int16_t type, vec3 pos, float weapon_range) {
    const UnitKind kind = type == kSoldier ? UnitKind::Soldier : UnitKind::Bug;
    Unit u;
    u.kind = kind;
    u.type = type;
    u.side = kind == UnitKind::Bug ? Side::Computer : Side::Human;
    u.radius = 0.6f;
    u.max_speed = 6.0f;
    u.health = u.max_health = 40.0f;
    if (weapon_range > 0.0f) {
        u.weapons[0].type = 0x70;
        u.weapons[0].range = weapon_range;
    }
    u.place(pos, 0.0f);
    return units.add(u);
}

UnitId soldier(UnitList& units, vec3 pos) {
    return add(units, kSoldier, pos, 0.0f);
}

BugWorld flat_world() {
    BugWorld w;
    w.ground = [](float, float) { return std::optional<float>(0.0f); };
    w.attr_range = [](const Unit& u) { return u.type == kTanker ? 151.0f : u.type == kHopper ? 80.0f : 15.0f; };
    w.clip_seconds = [](const Unit&, const char*) { return 1.0f; };
    return w;
}

}  // namespace

TEST("ai: a hopper takes off, strikes once per pass and falls when wounded") {
    UnitList units;
    MsvcRand rand(3);
    BugAi ai(rand);
    ai.set_world(flat_world());
    const UnitId bug = add(units, kHopper, {0, 0, 0}, 2.0f);
    const UnitId s = soldier(units, {10, 0, 0});
    Runner r;
    int strikes = 0;
    int last_strike = -1000;
    int closest_pair = 1000000;
    float highest = 0.0f;
    for (int k = 0; k < 1800; ++k) {
        r.run(ai, units, 1);
        const Unit& u = *units.find(bug);
        highest = std::max(highest, u.position.z);
        if (u.strike != s) continue;
        ++strikes;
        closest_pair = std::min(closest_pair, k - last_strike);
        last_strike = k;
    }
    CHECK(highest > 3.0f);     // it flew
    CHECK(strikes >= 1);       // and hit
    CHECK(closest_pair > 30);  // never twice in one pass
    // Below 40 % health it drops and stays on the ground.
    units.find(s)->position = units.find(bug)->position + vec3{10.0f, 0.0f, 0.0f};
    units.find(s)->position.z = 0.0f;
    for (int k = 0; k < 1800 && !units.find(bug)->airborne; ++k) {
        r.run(ai, units, 1);
        if (k % 300 == 299)
            units.find(s)->position = {units.find(bug)->position.x + 10.0f, units.find(bug)->position.y, 0};
    }
    REQUIRE(units.find(bug)->airborne);
    // Netted (the capture holds it as scripted): it hangs where it is.
    units.find(bug)->flags |= restta::game::units::UnitScripted;
    const vec3 caught = units.find(bug)->position;
    r.run(ai, units, 90);
    CHECK(units.find(bug)->airborne);
    CHECK_EQ(units.find(bug)->position.z, caught.z);
    units.find(bug)->flags &= ~static_cast<uint32_t>(restta::game::units::UnitScripted);
    units.find(bug)->health = 10.0f;
    for (int k = 0; k < 900 && units.find(bug)->airborne; ++k) r.run(ai, units, 1);
    CHECK(!units.find(bug)->airborne);
    CHECK_EQ(units.find(bug)->position.z, 0.0f);
    r.run(ai, units, 300);
    CHECK(!units.find(bug)->airborne);
}

TEST("ai: a tanker comes out of its hole and sees as far as its RANGE") {
    UnitList units;
    MsvcRand rand(3);
    BugAi ai(rand);
    ai.set_world(flat_world());
    const UnitId tanker = add(units, kTanker, {0, 0, 0}, 25.0f);
    const UnitId warrior = add(units, kWarrior, {0, 5, 0}, 2.0f);
    units.find(tanker)->emerge_left = -1.0f;
    soldier(units, {100, 0, 0});
    Runner r;
    r.run(ai, units, 20);  // erupting (1 s)
    CHECK(units.find(tanker)->order.kind == OrderKind::None);
    CHECK(units.find(tanker)->emerge_left > 0.0f);
    r.run(ai, units, 40);
    CHECK_EQ(units.find(tanker)->emerge_left, 0.0f);
    CHECK(units.find(tanker)->order.kind == OrderKind::Move);  // 100 m away, within 151: it closes in
    CHECK(units.find(warrior)->target == kNoUnit);             // other bugs see 15 m
}

TEST("ai: a brain bug stands, strikes in reach and opens its holes once") {
    UnitList units;
    MsvcRand rand(3);
    BugAi ai(rand);
    ai.set_world(flat_world());
    const UnitId brain = add(units, kBrain, {0, 0, 0}, 15.0f);
    BugSettings settings;
    settings.brain_group = 12;
    ai.configure(*units.find(brain), settings);
    const UnitId s = soldier(units, {25, 0, 0});  // seen (30 m), out of reach
    Runner r;
    int woken = 0;
    bool moved = false;
    for (int k = 0; k < 90; ++k) {
        r.run(ai, units, 1);
        moved = moved || units.find(brain)->order.kind == OrderKind::Move;
        for (const auto& e : r.events.events())
            woken += e.tick == r.tick && e.kind == EventKind::BugholeControl && e.a == 12 && e.b == 0x344;
    }
    CHECK(!moved);  // neither chasing nor wandering
    CHECK_EQ(woken, 1);
    units.find(s)->position = {8, 0, 0};
    r.run(ai, units, 30);
    CHECK(units.find(brain)->order.kind == OrderKind::Attack);
}
