// Tests der Uhr (core/frame_clock.h), Testideen aus docs/engine/start-schleife.md 5 (FrameClock, SubStepper).
#include "test.h"

#include "core/frame_clock.h"

#include <vector>

using restta::FrameClock;
using restta::SubStepper;

TEST("core: FrameClock Klemme (ORIGINAL: auch über 1 s gilt 0.001)") {
    FrameClock c(10.0);
    c.begin_tick(10.5);
    CHECK_NEAR(c.time().seconds, 0.5, 1e-12);
    CHECK_NEAR(c.time().ms, 500.0, 1e-9);
    c.begin_tick(11.5);  // genau 1.0 bleibt
    CHECK_EQ(c.time().seconds, 1.0);
    c.begin_tick(11.5005);  // unter 0.001
    CHECK_NEAR(c.time().seconds, 0.001, 1e-15);
    c.begin_tick(13.0);  // über 1.0: 0.001 wie 0x533d10
    CHECK_NEAR(c.time().seconds, 0.001, 1e-15);
    c.begin_tick(12.0);  // rückwärts: zählt als 0, also 0.001
    CHECK_NEAR(c.time().seconds, 0.001, 1e-15);
    CHECK_NEAR(c.time().ms, 1.0, 1e-12);
    c.begin_tick(12.0625);  // die rückwärts gelesene Zeit ist der neue Bezug
    CHECK_EQ(c.time().seconds, 0.0625);
}

TEST("core: FrameClock Mittel über drei") {
    FrameClock c(0.0);
    CHECK_NEAR(c.time().seconds_avg, 1.0 / 30.0, 1e-15);
    c.begin_tick(0.01);
    c.begin_tick(0.03);
    c.begin_tick(0.06);
    CHECK_NEAR(c.time().seconds_avg, 0.02, 1e-12);
    c.begin_tick(0.12);
    CHECK_NEAR(c.time().seconds_avg, (0.02 + 0.03 + 0.06) / 3.0, 1e-12);
}

TEST("core: FrameClock FPS-Periode erst nach mehr als 1 s, ticks_in_period wie time_now") {
    FrameClock c(0.0);
    for (int i = 1; i <= 4; ++i) {
        c.begin_tick(0.25 * i);
        CHECK_EQ(c.time().ticks_in_period, static_cast<uint32_t>(i));
    }
    CHECK_EQ(c.fps().fps, 0.0);  // genau 1.0 s schließt nicht ab
    c.begin_tick(1.25);
    CHECK_NEAR(c.fps().fps, 4.0, 1e-12);  // 5 Ticks in 1.25 s
    // ORIGINAL: im abschließenden Tick noch der Stand der Periode, danach von vorn (time_now 0x533ef0).
    CHECK_EQ(c.time().ticks_in_period, 5u);
    c.begin_tick(1.5);
    CHECK_EQ(c.time().ticks_in_period, 1u);
    CHECK_EQ(c.time().tick, 6u);
    CHECK_NEAR(c.fps().fps_max, 4.0, 1e-12);
    CHECK_EQ(c.fps().fps_min, 0.0);
}

TEST("core: FrameClock fps_min erst ab der vierten Periode") {
    FrameClock c(0.0);
    double t = 0.0;
    // Drei Perioden mit 0.5-s-Ticks: je drei Ticks in 1.5 s, also 2 FPS.
    for (int i = 0; i < 9; ++i) c.begin_tick(t += 0.5);
    CHECK_NEAR(c.fps().fps, 2.0, 1e-12);
    CHECK_EQ(c.fps().fps_min, 0.0);
    CHECK_NEAR(c.fps().fps_max, 2.0, 1e-12);
    // Vierte Periode mit 0.25-s-Ticks: 5 Ticks in 1.25 s = 4 FPS, erster Wert für fps_min (auch wenn höher).
    for (int i = 0; i < 5; ++i) c.begin_tick(t += 0.25);
    CHECK_NEAR(c.fps().fps, 4.0, 1e-12);
    CHECK_NEAR(c.fps().fps_min, 4.0, 1e-12);
    CHECK_NEAR(c.fps().fps_max, 4.0, 1e-12);
    // Fünfte wieder 2 FPS.
    for (int i = 0; i < 3; ++i) c.begin_tick(t += 0.5);
    CHECK_NEAR(c.fps().fps_min, 2.0, 1e-12);
    CHECK_NEAR(c.fps().fps_max, 4.0, 1e-12);
}

TEST("core: FrameClock settle füllt die Historie") {
    FrameClock c(0.0);
    double t = 0.0;
    for (int i = 0; i < 5; ++i) c.begin_tick(t += 0.1);
    CHECK_NEAR(c.time().seconds_avg, 0.1, 1e-12);
    const uint32_t ticks = c.time().tick;
    c.settle(t + 3.0);  // nach langem Laden
    CHECK_NEAR(c.time().seconds_avg, 0.001, 1e-15);
    CHECK_NEAR(c.time().seconds, 0.001, 1e-15);
    CHECK_EQ(c.time().tick, ticks);
    CHECK_EQ(c.time().ticks_in_period, 0u);
    // Kein Sprung: der nächste Tick misst ab settle.
    c.begin_tick(t + 3.0 + 1.0 / 30.0);
    CHECK_NEAR(c.time().seconds, 1.0 / 30.0, 1e-9);
    CHECK_NEAR(c.time().seconds_avg, (0.002 + 1.0 / 30.0) / 3.0, 1e-9);
    CHECK_EQ(c.time().ticks_in_period, 1u);
}

TEST("core: FrameClock scale = ms / 30, höchstens 10, bei 0 unverändert") {
    CHECK_NEAR(restta::time_scale_for_ms(30.0, 5.0), 1.0, 1e-15);
    CHECK_NEAR(restta::time_scale_for_ms(1000.0 / 30.0, 5.0), 1000.0 / 900.0, 1e-12);
    CHECK_NEAR(restta::time_scale_for_ms(300.0, 5.0), 10.0, 1e-12);
    CHECK_NEAR(restta::time_scale_for_ms(600.0, 5.0), 10.0, 1e-15);
    CHECK_NEAR(restta::time_scale_for_ms(0.0, 5.0), 5.0, 1e-15);
    CHECK_NEAR(restta::time_scale_for_ms(-3.0, 5.0), 5.0, 1e-15);

    FrameClock c(0.0);
    CHECK_NEAR(c.time().scale, 1000.0 / 900.0, 1e-12);
    c.begin_tick(0.06);
    c.commit_scale();
    CHECK_NEAR(c.time().scale, 2.0, 1e-9);
    c.begin_tick(0.56);  // 500 ms
    c.commit_scale();
    CHECK_NEAR(c.time().scale, 10.0, 1e-12);
    // Kürzester Tick: 0.001 s, 1 ms, also nie 0.
    c.begin_tick(0.56);
    c.commit_scale();
    CHECK_NEAR(c.time().scale, 1.0 / 30.0, 1e-9);
}

TEST("core: FrameClock commit_scale wirkt erst im nächsten Tick") {
    FrameClock c(0.0);
    const double before = c.time().scale;
    c.begin_tick(0.06);  // Objektphasen dieses Ticks sehen noch den alten Faktor
    CHECK_NEAR(c.time().scale, before, 1e-15);
    c.commit_scale();
    c.begin_tick(0.06 + 1.0 / 30.0);  // nächster Tick sieht 2.0
    CHECK_NEAR(c.time().scale, 2.0, 1e-9);
    c.commit_scale();
    CHECK_NEAR(c.time().scale, 1000.0 / 900.0, 1e-9);
    // Ohne commit (Welt angehalten) bleibt er stehen.
    c.begin_tick(0.5);
    CHECK_NEAR(c.time().scale, 1000.0 / 900.0, 1e-9);
}

TEST("core: FrameClock Gesamtzeit und Tick-Zähler") {
    FrameClock c(2.0);
    for (int i = 1; i <= 30; ++i) {
        c.begin_tick(2.0 + i / 30.0);
        if (i == 3) CHECK_EQ(c.time().total_ms, uint64_t{100});
    }
    CHECK_EQ(c.time().total_ms, uint64_t{1000});
    CHECK_EQ(c.time().tick, 30u);
    // Sprung nach vorn zählt ungeklemmt (time_update 0x537790), rückwärts nicht.
    c.begin_tick(8.0);
    CHECK_EQ(c.time().total_ms, uint64_t{6000});
    CHECK_NEAR(c.time().seconds, 0.001, 1e-15);
    c.begin_tick(7.0);
    CHECK_EQ(c.time().total_ms, uint64_t{6000});
    // 3000 Ticks mit 1/30 s ohne Drift.
    FrameClock d(0.0);
    for (int i = 1; i <= 3000; ++i) d.begin_tick(i / 30.0);
    CHECK_EQ(d.time().total_ms, uint64_t{100000});
}

TEST("report_long_uptime: frame time stays stable after 28 days and millisecond wrap") {
    FrameClock after_uptime;
    for (uint64_t i = 0; i < 28 * 24 * 60 * 60 * 30ull; ++i) after_uptime.begin_step(1.0 / 30.0);
    const uint64_t before_sample = after_uptime.time().total_ms;
    for (int i = 1; i <= 30; ++i) after_uptime.begin_step(1.0 / 30.0);
    CHECK_EQ(after_uptime.time().total_ms - before_sample, uint64_t{1000});
    CHECK_NEAR(after_uptime.time().seconds, 1.0 / 30.0, 1e-12);
    CHECK_NEAR(after_uptime.time().seconds_avg, 1.0 / 30.0, 1e-12);

    constexpr uint64_t kWrapMs = 1ull << 32;
    FrameClock before_wrap(static_cast<double>(kWrapMs - 500) / 1000.0);
    before_wrap.begin_tick(static_cast<double>(kWrapMs - 100) / 1000.0);
    before_wrap.begin_tick(static_cast<double>(kWrapMs + 100) / 1000.0);
    CHECK_EQ(before_wrap.time().total_ms, uint64_t{600});
    CHECK_NEAR(before_wrap.time().seconds, 0.2, 1e-9);
}

TEST("core: FrameClock begin_step: after settle_steps every value repeats, however long the program has run") {
    FrameClock fresh;
    FrameClock old;
    for (int i = 0; i < 62024; ++i) old.begin_step(1.0 / 30.0);
    fresh.settle_steps();
    old.settle_steps();
    const uint64_t fresh_ms = fresh.time().total_ms;
    const uint64_t old_ms = old.time().total_ms;
    CHECK_EQ(old_ms, uint64_t{2067467});
    int different = 0;
    for (int i = 0; i < 3000; ++i) {
        fresh.begin_step(1.0 / 30.0);
        old.begin_step(1.0 / 30.0);
        const restta::FrameTime& a = fresh.time();
        const restta::FrameTime& b = old.time();
        const bool same = a.seconds == b.seconds && a.seconds_avg == b.seconds_avg && a.ms == b.ms &&
                          a.ticks_in_period == b.ticks_in_period && a.total_ms - fresh_ms == b.total_ms - old_ms;
        if (!same) ++different;
    }
    CHECK_EQ(different, 0);
    CHECK_EQ(fresh.time().total_ms, uint64_t{100000});  // no drift
}

namespace {

std::vector<double> steps(SubStepper& s, double t) {
    std::vector<double> out;
    s.start(t);
    double dt = 0.0, inv = 0.0;
    while (s.next(dt, inv)) {
        if (std::fabs(dt * inv - 1.0) > 1e-12) test::fail(__FILE__, __LINE__, "Kehrwert passt nicht");
        out.push_back(dt);
        if (out.size() > 100) break;
    }
    return out;
}

}  // namespace

TEST("core: SubStepper mit 1/30 (time_step 0x49bdf0)") {
    CHECK_NEAR(SubStepper::kUpper30, 0.04333333298563957, 1e-8);  // float 0x3d317e4b
    SubStepper s(SubStepper::kLower30, SubStepper::kUpper30, SubStepper::kStep30);
    // unter der unteren Grenze: ein Schritt mit dem Rest
    auto a = steps(s, 0.02);
    REQUIRE(a.size() == 1);
    CHECK_NEAR(a[0], 0.02, 1e-15);
    // zwischen den Grenzen: halbieren, dann Rest
    auto b = steps(s, 0.04);
    REQUIRE(b.size() == 2);
    CHECK_NEAR(b[0], 0.02, 1e-15);
    CHECK_NEAR(b[1], 0.02, 1e-15);
    // über der oberen Grenze: feste Schritte, zuletzt der Rest
    auto c = steps(s, 0.12);
    REQUIRE(c.size() == 4);
    CHECK_NEAR(c[0], 1.0 / 30.0, 1e-15);
    CHECK_NEAR(c[1], 1.0 / 30.0, 1e-15);
    CHECK_NEAR(c[2], 1.0 / 30.0, 1e-15);
    CHECK_NEAR(c[3], 0.02, 1e-12);
    // genau die untere Grenze: fester Schritt (Vergleich wie im Original)
    auto d = steps(s, 1.0 / 30.0);
    REQUIRE(d.size() == 1);
    CHECK_NEAR(d[0], 1.0 / 30.0, 1e-15);
    // unter 0.0001: gleich Ende, alles 0
    s.start(0.00005);
    double dt = 1.0, inv = 1.0;
    CHECK(!s.next(dt, inv));
    CHECK_EQ(dt, 0.0);
    CHECK_EQ(inv, 0.0);
    CHECK(!s.next(dt, inv));
}

TEST("core: SubStepper mit 1/15 (time_step 0x49ea90)") {
    CHECK_NEAR(SubStepper::kUpper15, 0.07666666805744171, 1e-8);  // float 0x3d9d036a
    SubStepper s(SubStepper::kLower15, SubStepper::kUpper15, SubStepper::kStep15);
    auto a = steps(s, 0.07);
    REQUIRE(a.size() == 2);
    CHECK_NEAR(a[0], 0.035, 1e-15);
    CHECK_NEAR(a[1], 0.035, 1e-15);
    auto b = steps(s, 0.25);
    REQUIRE(b.size() == 4);
    CHECK_NEAR(b[0], 1.0 / 15.0, 1e-15);
    CHECK_NEAR(b[2], 1.0 / 15.0, 1e-15);
    CHECK_NEAR(b[3], 0.05, 1e-12);
    auto c = steps(s, 0.05);
    REQUIRE(c.size() == 1);
    CHECK(steps(s, 0.0).empty());
}
