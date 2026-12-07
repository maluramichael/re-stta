// Bug-KI im Gefecht (w9-gefecht): Vergeltung nach der Schadensmeldung (msg_335_handle_43db70, Gruppe +0xb8) und
// Anhalten, sobald die Klaue reicht (approach_target_435c10).
#include "test.h"

#include "ai/bug_ai.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"

namespace {

using restta::FrameClock;
using restta::MsvcRand;
using restta::vec3;
using restta::ai::BugAi;
using restta::ai::BugAiParams;
using restta::game::EventQueue;
using restta::game::units::kNoUnit;
using restta::game::units::OrderKind;
using restta::game::units::Side;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
using restta::game::units::UnitList;

UnitId add(UnitList& units, UnitKind kind, vec3 pos) {
    Unit u;
    u.kind = kind;
    u.type = kind == UnitKind::Bug ? 0x1a : 0x7a;
    u.side = kind == UnitKind::Bug ? Side::Computer : Side::Human;
    u.radius = kind == UnitKind::Bug ? 1.4f : 1.1f;
    if (kind == UnitKind::Bug) {
        u.weapons[0].type = 148;     // Klaue des Kriegers
        u.weapons[0].range = 3.2f;   // SIZE + RANGE der Klaue, wie game::WeaponSystem sie setzt
    }
    u.place(pos, 0.0f);
    return units.add(u);
}

struct Runner {
    FrameClock clock;
    EventQueue events;
    uint64_t tick = 0;
    void run(BugAi& ai, UnitList& units, int n) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            ai.tick(units, events, clock.time(), tick);
        }
    }
};

void hit(UnitList& units, UnitId victim, UnitId by, uint64_t tick) {
    units.find(victim)->last_attacker = by;
    units.find(victim)->last_hit_tick = tick;
}

BugAiParams still() {
    BugAiParams p;
    p.wander = false;
    return p;
}

}  // namespace

TEST("ai: Gefecht Bug geht dem Angreifer außerhalb der Sicht nach, seine Gruppe auch") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand, nullptr, {}, still());
    const UnitId bug = add(units, UnitKind::Bug, {0, 0, 0});
    const UnitId mate = add(units, UnitKind::Bug, {0, 8, 0});
    const UnitId other = add(units, UnitKind::Bug, {0, -8, 0});
    const UnitId shooter = add(units, UnitKind::Soldier, {25, 0, 0});  // außerhalb der Sicht (15 m)
    restta::ai::BugSettings group;
    group.groups = {3};
    ai.configure(*units.find(bug), group);
    ai.configure(*units.find(mate), group);
    Runner r;
    r.run(ai, units, 10);
    CHECK(units.find(bug)->order.kind == OrderKind::None);
    hit(units, bug, shooter, r.tick);
    r.run(ai, units, 1);
    CHECK_EQ(units.find(bug)->target, shooter);
    CHECK(units.find(bug)->order.kind == OrderKind::Move);
    r.run(ai, units, 30);
    CHECK_EQ(units.find(bug)->target, shooter);  // bleibt über viele Zielwahlen
    CHECK_EQ(units.find(mate)->target, shooter);
    CHECK_EQ(units.find(other)->target, kNoUnit);  // andere Gruppe
    // Über 50 m lässt er los.
    units.find(shooter)->position = {80, 0, 0};
    r.run(ai, units, 30);
    CHECK_EQ(units.find(bug)->target, kNoUnit);
}

TEST("ai: Gefecht Beschuss durch die eigene Partei löst keine Vergeltung aus") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand, nullptr, {}, still());
    const UnitId bug = add(units, UnitKind::Bug, {0, 0, 0});
    const UnitId mate = add(units, UnitKind::Bug, {5, 0, 0});
    Runner r;
    r.run(ai, units, 3);
    hit(units, bug, mate, r.tick);
    r.run(ai, units, 3);
    CHECK_EQ(units.find(bug)->target, kNoUnit);
}

TEST("ai: Gefecht Krieger hält an, sobald die Klaue reicht, und steht nicht auf dem Opfer") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand, nullptr, {}, still());
    const UnitId bug = add(units, UnitKind::Bug, {0, 0, 0});
    const UnitId s = add(units, UnitKind::Soldier, {5, 0, 0});
    Runner r;
    r.run(ai, units, 1);
    CHECK(units.find(bug)->order.kind == OrderKind::Move);
    units.find(bug)->position = {0.9f, 0, 0};  // 4,1 m: Klaue 3,2 + Radius des Ziels 1,1
    r.run(ai, units, 1);
    CHECK(units.find(bug)->order.kind == OrderKind::Attack);
    CHECK_EQ(units.find(bug)->order.target, s);
}
