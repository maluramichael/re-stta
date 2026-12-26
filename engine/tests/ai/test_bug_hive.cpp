// The brain bug's chariots and its mind control (ai/bug_hive.cpp, docs/engine/bug-flight.md): one test per behaviour.
#include "test.h"

#include "ai/bug_ai.h"
#include "bug_ai_bench.h"
#include "core/random.h"
#include "game/units/unit.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

using namespace bug_ai_bench;
using restta::ai::BugWorld;
using restta::ai::kChariotBugType;
using restta::game::units::Behaviour;
using restta::game::units::UnitAnim;

constexpr int16_t kBrain = 13;
constexpr int16_t kWarrior = 0x1a;
constexpr int16_t kTrooper = 0x7a;

struct Lair {
    MsvcRand rand{3};
    BugAi ai{rand};
    UnitList units;
    Runner r;
    std::vector<vec3> holes;
    std::vector<int> sounds;

    Lair() {
        BugWorld w;
        w.clip_seconds = [](const Unit&, const char*) { return 1.0f; };
        w.spawn_chariot = [this](UnitList&, EventQueue&, vec3 at) { return add(kChariotBugType, at); };
        w.open_holes = [this] { return holes; };
        w.nearest_hole = [](vec3) { return UnitId{999}; };
        w.sound = [this](int effect, vec3) { sounds.push_back(effect); };
        w.remove = [this](UnitId id) { (void)units.remove(id); };
        ai.set_world(std::move(w));
    }
    UnitId add(int16_t type, vec3 at) {
        Unit u;
        u.kind = type == kTrooper ? UnitKind::Soldier : UnitKind::Bug;
        u.type = type;
        u.side = type == kTrooper ? Side::Human : Side::Computer;
        u.radius = 0.6f;
        u.health = u.max_health = 40.0f;
        u.psi = type == kBrain ? 60.0f : 20.0f;
        u.place(at, 0.0f);
        return units.add(u);
    }
    Unit& at(UnitId id) { return *units.find(id); }
    // Stands in for the movement: Move orders are walked at 6 m/s.
    void run(double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 30.0); ++i) {
            units.for_each([](Unit& u) {
                if (!u.alive() || u.held() || u.order.kind != OrderKind::Move) return;
                const vec3 d = u.order.point - u.position;
                const float len = std::sqrt(d.x * d.x + d.y * d.y);
                if (len <= 0.2f) {
                    u.order.kind = OrderKind::None;
                    return;
                }
                u.position.x += d.x / len * 0.2f;
                u.position.y += d.y / len * 0.2f;
            });
            r.run(ai, units, 1);
        }
    }
    std::vector<UnitId> chariots() {
        std::vector<UnitId> out;
        units.for_each([&](Unit& u) {
            if (u.alive() && u.type == kChariotBugType) out.push_back(u.id);
        });
        return out;
    }
    const restta::ai::Hive& hive(UnitId brain) const { return *ai.brain(brain)->hive; }
};

}  // namespace

TEST("ai: a brain bug starts with ten chariots and gets new ones from an open hole") {
    Lair w;
    const UnitId brain = w.add(kBrain, {0, 0, 0});
    w.run(0.1);
    CHECK_EQ(w.chariots().size(), size_t{10});
    CHECK(w.ai.brain(w.chariots().front())->master == brain);
    w.at(w.chariots().front()).flags |= restta::game::units::UnitDead;
    w.run(1.0);
    CHECK_EQ(w.chariots().size(), size_t{9});  // no open hole, no refill
    w.holes = {{50, 0, 0}};
    w.run(1.0);
    CHECK_EQ(w.chariots().size(), size_t{10});
}

TEST("ai: a chariot runs to its brain on a sighting, communicates and never attacks") {
    Lair w;
    const UnitId brain = w.add(kBrain, {0, 0, 0});
    w.run(0.1);
    const UnitId scout = w.chariots().front();
    w.at(scout).position = {32, 0, 0};
    const UnitId s = w.add(kTrooper, {45, 0, 0});  // beyond the brain's 30 m, 13 m from the scout
    w.at(s).type = 0x5a;                           // nobody the brain could take over
    bool communicated = false, attacked = false;
    for (int k = 0; k < 120; ++k) {
        w.run(0.1);
        communicated = communicated || (w.at(scout).anim == UnitAnim::Special &&
                                        restta::game::units::distance_xy(w.at(scout).position, {0, 0, 0}) < 4.5f);
        for (const UnitId id : w.chariots()) attacked = attacked || w.at(id).order.kind == OrderKind::Attack;
    }
    CHECK(communicated);
    CHECK(!attacked);
    CHECK(w.hive(brain).alerted);
    CHECK(!w.hive(brain).known.empty() && w.hive(brain).known.front().first == s);
}

TEST("ai: a chariot without a brain wanders past the enemy") {
    Lair w;
    const UnitId lone = w.add(kChariotBugType, {0, 0, 0});
    const UnitId s = w.add(kTrooper, {12, 0, 0});
    bool chased = false;
    for (int k = 0; k < 100; ++k) {
        w.run(0.1);
        const auto& o = w.at(lone).order;
        chased = chased || o.kind == OrderKind::Attack || (o.kind == OrderKind::Move && o.point == w.at(s).position);
    }
    CHECK(!chased);
    CHECK(w.at(lone).target == kNoUnit);
}

TEST("ai: every ten seconds a chariot of the brain walks to a bug hole") {
    Lair w;
    w.add(kBrain, {0, 0, 0});
    w.holes = {{100, 0, 0}};
    w.run(10.5);
    int visiting = 0;
    for (const UnitId id : w.chariots()) visiting += w.at(id).order.point == vec3{100, 0, 0};
    CHECK_EQ(visiting, 1);
}

TEST("ai: an alerted brain drafts six bugs of its nearest hole and sends them at the enemy") {
    Lair w;
    const UnitId brain = w.add(kBrain, {0, 0, 0});
    std::vector<UnitId> drafted;
    for (int i = 0; i < 6; ++i) {
        drafted.push_back(w.add(kWarrior, {-10.0f, static_cast<float>(i) * 2.0f, 0}));
        w.at(drafted.back()).owner = 999;  // from the nearest bug hole
    }
    const UnitId other_hole = w.add(kWarrior, {-6, 0, 0});
    w.at(other_hole).owner = 998;
    const UnitId placed = w.add(kWarrior, {-10, 14, 0});
    const UnitId far_one = w.add(kTrooper, {80, 0, 0});
    w.at(far_one).type = 0x5a;
    w.run(2.0);
    CHECK(w.hive(brain).swarm.empty());  // nothing has alerted it
    const UnitId near_one = w.add(kTrooper, {18, 0, 0});
    w.at(near_one).type = 0x5a;
    w.run(0.3);
    w.at(near_one).flags |= restta::game::units::UnitDead;
    w.run(15.0);
    CHECK_EQ(w.hive(brain).swarm.size(), drafted.size());
    CHECK(w.hive(brain).attacking);
    for (const UnitId id : drafted) CHECK(w.ai.brain(id)->home == w.at(far_one).position);
    CHECK(w.ai.brain(placed)->master == kNoUnit);
    CHECK(w.ai.brain(other_hole)->master == kNoUnit);
}

TEST("ai: a brain bug hears of a far trooper from a chariot but cannot take him over") {
    Lair w;
    w.holes = {{60, 0, 0}};
    const UnitId brain = w.add(kBrain, {0, 0, 0});
    const UnitId s = w.add(0x7a, {66, 0, 0});
    bool heard = false;
    bool taken = false;
    for (int i = 0; i < 60; ++i) {
        w.run(0.5f);
        heard = heard || !w.hive(brain).known.empty();
        taken = taken || w.at(s).possessed;
    }
    CHECK(heard);
    CHECK(!taken);
}

TEST("ai: a brain bug takes over a trooper for half a second per PSI point and lets him go") {
    Lair w;
    const UnitId brain = w.add(kBrain, {0, 0, 0});
    const UnitId plain = w.add(kTrooper, {10, 0, 0});
    const UnitId eager = w.add(kTrooper, {16, 0, 0});
    w.at(eager).behaviour = Behaviour::Aggressive;
    w.run(0.3);
    CHECK(w.at(brain).anim == UnitAnim::Psi);
    CHECK(!w.at(eager).held());
    w.run(1.0);  // the clip is over
    CHECK(w.at(eager).held());
    CHECK(!w.at(plain).held());  // one victim at a time, the aggressive one first
    CHECK(w.at(eager).anim == UnitAnim::GotoPossessed);
    CHECK_NEAR(w.at(eager).possessed_left, 19.0f, 1e-3f);  // (60 - sqrt(16) * 0.04 - 20) / 2
    CHECK(w.sounds == std::vector<int>{0x298});
    w.run(2.0);
    CHECK(w.at(eager).anim == UnitAnim::Possessed);
    w.run(18.2);
    CHECK(w.at(eager).anim == UnitAnim::OutOfPossessed);
    bool freed = false;
    for (int k = 0; k < 20 && !freed; ++k) {
        w.run(0.05);
        freed = !w.at(eager).held();
    }
    CHECK(freed);
}

TEST("ai: a dead brain bug frees its victim and its chariots go into a hole") {
    Lair w;
    w.holes = {{20, 0, 0}};
    const UnitId brain = w.add(kBrain, {0, 0, 0});
    const UnitId s = w.add(kTrooper, {10, 0, 0});
    w.run(3.0);
    CHECK(w.at(s).held());
    w.at(brain).flags |= restta::game::units::UnitDead;
    w.run(1.5);  // coming out takes a clip
    CHECK(!w.at(s).held());
    w.run(5.0);
    CHECK(w.chariots().empty());
}
