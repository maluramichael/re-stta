// Tests der einen Zeitquelle (core/time_source.h, Karte 3472, Handbuch 28, Entscheidung 13.76).
#include "test.h"

#include "core/time_source.h"

#include <vector>

using restta::JumpReason;
using restta::TimeSource;

TEST("core: TimeSource zählt Ticks und Sekunden aus dem Takt") {
    TimeSource t(30.0);
    for (int i = 0; i < 45; ++i) t.step();
    CHECK_EQ(t.tick(), 45u);
    CHECK_NEAR(t.seconds(), 1.5, 1e-9);
    CHECK_NEAR(t.seconds_since(15), 1.0, 1e-9);
    CHECK_NEAR(t.seconds_since(90), 0.0, 1e-9);  // Zukunft: 0, nie negativ
}

TEST("core: TimeSource meldet jeden Sprung mit Grund an alle Zuhörer") {
    TimeSource t(30.0);
    std::vector<JumpReason> seen;
    uint64_t seen_tick = 0;
    const TimeSource::ListenerId a = t.on_jump([&](const TimeSource& s, JumpReason why) {
        seen.push_back(why);
        seen_tick = s.tick();
    });
    for (int i = 0; i < 10; ++i) t.step();
    t.jump(3000, JumpReason::Skip);
    REQUIRE(seen.size() == 1u);
    CHECK(seen[0] == JumpReason::Skip);
    CHECK_EQ(seen_tick, 3000u);  // der Zuhörer sieht schon den neuen Stand
    CHECK_EQ(t.tick(), 3000u);
    t.remove_listener(a);
    t.jump(0, JumpReason::Load);
    CHECK_EQ(seen.size(), 1u);
    CHECK_EQ(t.jumps(), 2u);
    CHECK_EQ(t.listener_count(), 0u);
}

TEST("core: TimeSource erlaubt Abmelden im eigenen Rückruf") {
    TimeSource t;
    int calls = 0;
    TimeSource::ListenerId id = 0;
    id = t.on_jump([&](const TimeSource&, JumpReason) {
        ++calls;
        t.remove_listener(id);
    });
    t.jump(5, JumpReason::SceneChange);
    t.jump(6, JumpReason::SceneChange);
    CHECK_EQ(calls, 1);
}
