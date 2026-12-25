// The royal warrior's leap (ai/bug_pounce.cpp, game/pounce.h): pursue_4369f0 starts it at a target farther than 20 m
// that no other bug is after, the flight of ballistic_launch_434680 comes down next to it.
#include "test.h"

#include "ai/bug_ai.h"
#include "bug_ai_bench.h"
#include "core/random.h"
#include "game/pounce.h"
#include "game/units/unit.h"

#include <cmath>
#include <optional>

namespace {

using namespace bug_ai_bench;
using restta::ai::BugAiParams;
using restta::game::units::UnitAnim;

constexpr restta::game::units::TypeId kWarriorType = 0x14;

UnitId add(UnitList& units, restta::game::units::TypeId type, vec3 pos) {
    Unit u;
    u.type = type;
    u.kind = type == 0x76 ? UnitKind::Soldier : UnitKind::Bug;
    u.side = type == 0x76 ? Side::Human : Side::Computer;
    u.radius = type == 0x76 ? 0.6f : 1.76f;
    u.place(pos, 0.0f);
    return units.add(u);
}

void hit(UnitList& units, UnitId victim, UnitId by, uint64_t tick) {
    units.find(victim)->last_attacker = by;
    units.find(victim)->last_hit_tick = tick;
}

struct Bench {
    UnitList units;
    MsvcRand rand{1};
    BugAi ai;
    Runner r;
    Bench()
        : ai(rand, nullptr, {}, [] {
              BugAiParams p;
              p.wander = false;
              return p;
          }()) {
        restta::ai::BugWorld w;
        w.ground = [](float, float) { return std::optional<float>(0.0f); };
        ai.set_world(std::move(w));
    }
    // A soldier at distance shoots the bug at the origin once.
    std::pair<UnitId, UnitId> shot(restta::game::units::TypeId bug_type, float distance) {
        const UnitId bug = add(units, bug_type, {0, 0, 0});
        const UnitId shooter = add(units, 0x76, {distance, 0, 0});
        r.run(ai, units, 1);
        hit(units, bug, shooter, r.tick);
        r.run(ai, units, 1);
        return {bug, shooter};
    }
};

}  // namespace

TEST("ai: the royal warrior leaps at an attacker farther than 20 m and comes down next to it") {
    Bench b;
    const auto [bug, shooter] = b.shot(restta::game::kRoyalWarriorType, 30.0f);
    const Unit& u = *b.units.find(bug);
    CHECK(u.airborne);
    CHECK(u.anim == UnitAnim::Leap);
    b.r.run(b.ai, b.units, 50);  // 1.7 s: still winding up on the spot
    CHECK_NEAR(u.position.x, 0.0, 1e-6);
    CHECK_NEAR(u.position.z, 0.0, 1e-6);
    float top = 0.0f;
    int landings = 0;
    for (int i = 0; i < 90; ++i) {
        b.r.run(b.ai, b.units, 1);
        top = std::max(top, u.position.z);
        if (u.landing) ++landings;
    }
    CHECK_EQ(landings, 1);
    CHECK(top > 0.8f);
    CHECK_NEAR(u.position.x, 29.2, 0.6);  // 30 m * cos 0.15, one tick step short
    CHECK_NEAR(u.position.z, 0.0, 1e-6);
    CHECK(!u.airborne);  // the landing clip (0.8 s without models) is over
    CHECK_EQ(u.target, shooter);
}

TEST("ai: no leap at 19 m, none for a warrior, none when another bug has the target") {
    for (const auto& [type, distance] :
         {std::pair{restta::game::kRoyalWarriorType, 19.0f}, std::pair{kWarriorType, 30.0f}}) {
        Bench b;
        const auto [bug, shooter] = b.shot(type, distance);
        CHECK(!b.units.find(bug)->airborne);
        CHECK_EQ(b.units.find(bug)->target, shooter);
    }
    Bench b;
    const UnitId other = add(b.units, kWarriorType, {18, 0, 0});  // sees the soldier at 30 m
    const auto [bug, shooter] = b.shot(restta::game::kRoyalWarriorType, 30.0f);
    CHECK_EQ(b.units.find(other)->target, shooter);
    CHECK(!b.units.find(bug)->airborne);
    CHECK(b.units.find(bug)->order.kind == OrderKind::Move);
}

TEST("ai: a royal warrior that dies in mid-leap falls to the ground") {
    Bench b;
    const auto [bug, shooter] = b.shot(restta::game::kRoyalWarriorType, 40.0f);
    Unit& u = *b.units.find(bug);
    b.r.run(b.ai, b.units, 70);
    CHECK(u.position.z > 0.5f);
    u.flags |= restta::game::units::UnitDead;
    b.r.run(b.ai, b.units, 60);
    CHECK_NEAR(u.position.z, 0.0, 1e-6);
    CHECK(!u.airborne);
    CHECK(!u.landing);
}

TEST("game: pounce velocity is 0.15 rad up and reaches a target 20 m away") {
    const vec3 v = restta::game::pounce_velocity({0, 0, 0}, {20, 0, 0}, 0.0f);
    CHECK_NEAR(std::atan2(v.z, v.x), 0.15, 1e-4);
    const float flight = 2.0f * v.z / restta::game::kPounceGravity;
    CHECK_NEAR(v.x * flight, 19.775, 0.01);  // d * cos 0.15
    // Too high for the angle: it stays where it is.
    const vec3 none = restta::game::pounce_velocity({0, 0, 0}, {20, 0, 8}, 0.0f);
    CHECK_NEAR(none.x, 0.0, 1e-6);
}
