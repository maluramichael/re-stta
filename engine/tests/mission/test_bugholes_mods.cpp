// Nest rules of a mod (game/swarm_rules.h) in the bug holes: they win over level and file, a nest holds more than the
// original's 40 insects and the mission reaches the new limit; above 1000 living units the nests wait.
#include "test.h"

#include "test_bugholes_support.h"

namespace {

restta::mission::BugholeParams swarm_of_800() {
    restta::mission::BugholeParams params;
    params.camera_point = [] { return std::optional<vec3>(vec3{0, 0, 0}); };
    params.swarm.bugs_total = 800;
    params.swarm.nest_passive = 96;
    params.swarm.nest_alert = 96;
    params.swarm.passive_seconds = 0.05f;
    params.swarm.nest_total = -1;
    params.swarm.wake_radius = 90.0f;
    return params;
}

void add_nests(Bugholes& holes, UnitList& units, const LevelEntry& lvl) {
    for (int i = 0; i < 10; ++i) {
        const vec3 at{static_cast<float>(i), 0, 0};
        const UnitId u = add_hole_unit(units, at);
        const auto file = file_of("passive = 3 2500\r\ntotalbugs = 4\r\n");
        holes.add(*units.find(u), site(at, kFeature), &file, {lvl});
    }
}

}  // namespace

TEST("mission: mod nest rules win over level and file, the mission reaches 800 bugs") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {}, swarm_of_800());
    const LevelEntry lvl = test_level();
    add_nests(holes, units, lvl);
    const Bughole& h = holes.holes().front();
    CHECK_EQ(h.mode_count[0], 96);
    CHECK_EQ(h.mode_time_ms[0], 50);
    CHECK_EQ(h.total_left, -1);
    CHECK_EQ(h.max_children, 100);     // 96 + 2 in the centre + 2 workers
    CHECK_NEAR(h.radius, 150.0, 0.0);  // wake_radius is for closed nests only
    CHECK_EQ(holes.bug_limit(), 800);
    Runner r;
    r.run(holes, units, 400);
    CHECK_EQ(holes.alive_bugs(), 800);

    const UnitId d = add_hole_unit(units, {50, 0, 0});
    CHECK_NEAR(holes.add(*units.find(d), site({50, 0, 0}, kDynamic), nullptr, {lvl}).radius, 90.0, 0.0);
}

TEST("mission: with mod nest rules the nests wait at 1000 living units") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {}, swarm_of_800());
    for (int i = 0; i < restta::mission::kModLivingUnitCap; ++i) add_soldier(units, {500, 0, 0});
    add_nests(holes, units, test_level());
    Runner r;
    r.run(holes, units, 100);
    CHECK_EQ(holes.alive_bugs(), 0);
}
