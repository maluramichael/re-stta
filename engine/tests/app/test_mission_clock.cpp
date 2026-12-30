// The time of a mission (app/mission_clock.h): a route entered in the middle repeats the full run only if a mission
// sees the same time whatever tick of the program it starts at.
#include "test.h"

#include "app/mission_clock.h"

#include <cstdint>

using restta::DrawTime;
using restta::FrameClock;
using restta::FrameTime;
using restta::MissionClock;

TEST("app: MissionClock, a mission sees the same time after a long and a short program run") {
    constexpr double kStep = 1.0 / 30.0;
    FrameClock early;
    FrameClock late;
    for (int i = 0; i < 100003; ++i) late.begin_step(kStep);
    MissionClock early_mission;
    MissionClock late_mission;
    for (uint32_t tick = 1; tick <= 2000; ++tick) {
        early.begin_step(kStep);
        late.begin_step(kStep);
        const FrameTime a = early_mission.from_program(early.time());
        const FrameTime b = late_mission.from_program(late.time());
        CHECK_EQ(a.tick, tick);
        CHECK_EQ(b.tick, tick);
        CHECK_EQ(a.total_ms, b.total_ms);
    }
    CHECK_EQ(late_mission.from_program(late.time()).total_ms, uint64_t{66667});
}

TEST("app: MissionClock, the drawn tick is 0 before the first tick and then counts like the mission") {
    MissionClock mission;
    DrawTime draw;
    draw.tick = 500;
    CHECK_EQ(mission.from_program(draw).tick, uint64_t{0});
    FrameTime program;
    program.tick = 500;
    CHECK_EQ(mission.from_program(program).tick, uint32_t{1});
    CHECK_EQ(mission.from_program(draw).tick, uint64_t{1});
}
