// Air strike (game/airstrike.h): who may call it, limit, flight, bombs and damage.
#include "test.h"

#include "game/airstrike.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace restta;
using game::AirstrikeHit;
using game::AirstrikeSystem;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;
namespace units = game::units;

namespace {

constexpr float kDt = 1.0f / 30.0f;

struct Field {
    UnitList list;
    game::EventQueue events;
    MsvcRand rng{7};
    AirstrikeSystem sys;
    uint64_t tick = 0;
    std::vector<AirstrikeHit> hits;
    std::vector<int> sounds;
    std::vector<vec3> blasts;
    int loops = 0;  // running engine sounds
    UnitId leader = units::kNoUnit;

    explicit Field(int limit = 2) : sys(rng, limit, 20.0f) {
        AirstrikeSystem::Hooks h;
        h.ground = [](float, float) { return std::optional<float>(5.0f); };
        h.targetable = [](const Unit& u) { return u.type != 1; };
        h.damage = [this](UnitList&, game::EventQueue&, const AirstrikeHit& x, uint64_t) { hits.push_back(x); };
        h.sound = [this](int effect, std::optional<vec3>) { sounds.push_back(effect); };
        h.engine_sound = [this](int32_t channel, int, std::optional<vec3> p) -> int32_t {
            if (p && channel < 0) return loops++;
            if (!p && channel >= 0) --loops;
            return p ? channel : -1;
        };
        h.explosion = [this](vec3 at, float, uint64_t) { blasts.push_back(at); };
        sys.set_hooks(std::move(h));
        leader = add({0, 0, 5}, units::Side::Human);
        list.find(leader)->flags |= units::UnitLeader;
    }
    UnitId add(vec3 at, units::Side side = units::Side::Computer, units::TypeId type = 13) {
        Unit u;
        u.type = type;
        u.side = side;
        u.health = u.max_health = 100.0f;
        u.place(at, 0.0f);
        return list.add(u);
    }
    void run(float seconds) {
        for (int i = static_cast<int>(std::lround(seconds / kDt)); i > 0; --i) {
            events.begin_tick(++tick);
            sys.tick(list, events, kDt, tick);
        }
    }
    void command(vec3 at, UnitId unit, UnitId target = units::kNoUnit) {
        game::GameEvent e;
        e.kind = game::EventKind::SpecialCommand;
        e.unit = unit;
        e.other = target;
        e.a = game::kSpecialAirstrike;
        e.b = 1;
        e.pos = at;
        events.push(std::move(e));
    }
    long hits_on(UnitId id) const {
        return std::count_if(hits.begin(), hits.end(), [id](const AirstrikeHit& h) { return h.target == id; });
    }
};

}  // namespace

TEST("airstrike: five fighters drop 25 bombs that hit units around the target, own troopers too") {
    Field f;
    const UnitId bug = f.add({300, 400, 5});
    const UnitId hole = f.add({306, 408, 5}, units::Side::Computer, 34);
    const UnitId own = f.add({303, 404, 5}, units::Side::Human, 122);
    const UnitId far_away = f.add({200, 400, 5});
    const UnitId untouchable = f.add({300, 400, 5}, units::Side::Computer, 1);
    f.command({300, 400, 5}, f.leader);
    f.run(0.1f);
    REQUIRE(f.sys.strikes().size() == 1);
    // Direction from the map origin to the target, start 13.75 s * 160 m/s before it, 40 m above it.
    const AirstrikeSystem::Strike& s = f.sys.strikes()[0];
    REQUIRE(s.fighters.size() == 5);
    CHECK_NEAR(s.direction.x, 0.6f, 1e-5);
    CHECK_NEAR(s.direction.y, 0.8f, 1e-5);
    CHECK_NEAR(length(s.fighters[0].position - vec3{300, 400, 45}), 2200.0f - 16.0f, 0.1);
    CHECK_EQ(f.sounds.front(), game::kAirstrikeCallSound);
    CHECK_EQ(f.loops, 5);
    // Nothing falls before the fighters are there.
    f.run(13.6f);
    CHECK(f.sys.strikes()[0].bombs.empty());
    CHECK(f.hits.empty());
    f.run(10.0f);
    CHECK_EQ(f.sys.impacts(), 25);
    CHECK_EQ(f.blasts.size(), size_t{25});
    CHECK_EQ(f.sounds.size(), size_t{26});
    CHECK(f.sys.strikes().empty());
    CHECK_EQ(f.loops, 0);
    CHECK(f.hits_on(bug) > 3);
    CHECK(f.hits_on(hole) > 3);
    CHECK(f.hits_on(own) > 3);
    CHECK_EQ(f.hits_on(far_away), 0);
    CHECK_EQ(f.hits_on(untouchable), 0);
    for (const AirstrikeHit& h : f.hits) {
        CHECK(h.distance <= 20.0f);
        CHECK_EQ(h.caller, f.leader);
        CHECK_NEAR(h.center.z, 5.0f, 1e-4);
    }
}

TEST("airstrike: only the living lieutenant calls it, up to the limit of the level") {
    Field f(1);
    const UnitId trooper = f.add({1, 0, 5}, units::Side::Human, 122);
    CHECK(f.sys.ready(*f.list.find(f.leader)));
    CHECK(!f.sys.offered(*f.list.find(trooper)));
    CHECK(!f.sys.order(f.list, trooper, {100, 0, 5}));
    CHECK_EQ(f.sys.used(), 0);
    // Order without a unit: the selected lieutenant; the target unit gives the point.
    const UnitId bug = f.add({100, 50, 5});
    f.command({}, units::kNoUnit, bug);
    f.run(0.1f);
    CHECK_EQ(f.sys.used(), 0);  // nobody selected
    f.list.select(f.leader);
    f.command({}, units::kNoUnit, bug);
    f.run(0.1f);
    REQUIRE(f.sys.strikes().size() == 1);
    CHECK_NEAR(f.sys.strikes()[0].target.x, 100.0f, 1e-4);
    // Used up: still shown, but not ready.
    CHECK_EQ(f.sys.left(), 0);
    CHECK(f.sys.offered(*f.list.find(f.leader)));
    CHECK(!f.sys.ready(*f.list.find(f.leader)));
    CHECK(!f.sys.order(f.list, f.leader, {100, 0, 5}));
}

TEST("airstrike: the script takes the air support away and gives it back") {
    Field f;
    f.sys.set_enabled(false);
    CHECK(!f.sys.offered(*f.list.find(f.leader)));
    CHECK(!f.sys.order(f.list, f.leader, {100, 0, 5}));
    f.sys.set_enabled(true);
    CHECK(f.sys.order(f.list, f.leader, {100, 0, 5}));
}

TEST("airstrike: the fighters climb over rising ground") {
    Field f;
    AirstrikeSystem::Hooks h;
    h.ground = [](float x, float) { return std::optional<float>(x > -1000.0f ? 30.0f : 0.0f); };
    f.sys.set_hooks(std::move(h));
    REQUIRE(f.sys.order(f.list, f.leader, {1000, 0, 0}));
    f.run(1.0f);
    CHECK_NEAR(f.sys.strikes()[0].fighters[0].position.z, 40.0f, 1e-3);
    f.run(2.0f);
    CHECK_NEAR(f.sys.strikes()[0].floor, 70.0f, 1e-3);
    CHECK(f.sys.strikes()[0].fighters[0].climb > 0.0f);
    CHECK(f.sys.strikes()[0].fighters[0].position.z > 40.0f);
    // At the height it levels off.
    f.run(5.0f);
    CHECK(f.sys.strikes()[0].fighters[0].position.z >= 70.0f);
    CHECK_NEAR(f.sys.strikes()[0].fighters[0].climb, 0.0f, 1e-6);
}
