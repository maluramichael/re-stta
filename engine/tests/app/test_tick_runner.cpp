// Tests der Hauptschleife ohne Fenster (app/tick_runner.h) mit erfundener Zeit: Reihenfolge eines Ticks wie
// game_frame 0x402240, Ende mitten im Tick, Nachholgrenze, Pause, settle, Zeitfaktor, DrawTime und Zwischenbilder.
#include "test.h"

#include "app/tick_runner.h"
#include "core/interp.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

using restta::DrawTime;
using restta::FrameTime;
using restta::Msg;
using restta::MsgArgs;
using restta::TaskId;
using restta::TaskKernel;
using restta::app::LoopConfig;
using restta::app::Phase;
using restta::app::TickRunner;

namespace {

constexpr double kStep = 1.0 / 30.0;

// Task, der seine Nachrichten in eine Liste schreibt und optional einen Rückruf ruft.
struct Recorder : restta::Task {
    std::vector<std::string>* out = nullptr;
    std::function<void(Msg)> on_msg;
    int64_t on_message(TaskKernel&, Msg m, const MsgArgs&) override {
        switch (m) {
            case Msg::MsTimer:
                out->push_back("ms");
                break;
            case Msg::FrameTimer:
                out->push_back("frame");
                break;
            case Msg::GraphicsReload:
                out->push_back("post");
                break;
            default:
                break;
        }
        if (on_msg) on_msg(m);
        return 0;
    }
};

struct Rig {
    explicit Rig(double clock_start = 0.0) : clock(clock_start), runner(kernel, frame_timers, ms_timers, clock) {}

    // Legt einen Recorder an; Nachrichten landen in log.
    TaskId recorder(const std::function<void(Msg)>& on_msg = {}) {
        kernel.register_class(
            0x50,
            [this, on_msg] {
                auto r = std::make_unique<Recorder>();
                r->out = &log;
                r->on_msg = on_msg;
                return r;
            },
            "Recorder");
        return kernel.spawn(0x50, TaskId{});
    }
    void mark(Phase p, const char* name) {
        runner.add_phase(p, [this, name](const FrameTime&) { log.push_back(name); });
    }

    std::vector<std::string> log;
    TaskKernel kernel;
    restta::FrameTimers frame_timers;
    restta::MsTimers ms_timers;
    restta::FrameClock clock;
    TickRunner runner;
};

}  // namespace

TEST("app: TickRunner Schritte eines Ticks in Reihenfolge, Flush nach jedem Schritt") {
    Rig rig;
    const TaskId id = rig.recorder();
    REQUIRE(id);
    rig.ms_timers.add(id, 1, restta::TimerRepeat);
    rig.frame_timers.add(id, 1, restta::TimerRepeat);
    // In verdrehter Reihenfolge einhängen: es zählt die Phase, nicht die Reihenfolge des Einhängens.
    rig.mark(Phase::WorldE, "E");
    rig.mark(Phase::WorldD, "D");
    rig.runner.add_phase(Phase::WorldC, [&](const FrameTime&) {
        rig.log.push_back("C");
        rig.kernel.post(id, Msg::GraphicsReload);  // kommt mit dem Flush nach Phase C an, vor D
    });
    rig.mark(Phase::WorldB, "B");
    rig.mark(Phase::WorldA, "A");
    rig.runner.add_phase(Phase::Input, [&](const FrameTime&) {
        rig.log.push_back("Input");
        rig.kernel.post(id, Msg::GraphicsReload);  // vor den Tick-Zeitgebern zugestellt
    });
    rig.runner.add_draw([&](const DrawTime&) {
        rig.log.push_back("Draw");
        rig.kernel.post(id, Msg::GraphicsReload);  // Flush nach dem Zeichnen
    });
    rig.runner.start(0.0);
    const TickRunner::Pass p = rig.runner.pass(0.0);
    CHECK_EQ(p.ticks, 1);
    CHECK(p.drawn);
    const std::vector<std::string> want = {"ms", "Input", "post", "frame", "A",    "B",
                                           "C",  "post",  "D",    "E",     "Draw", "post"};
    CHECK_EQ(rig.log.size(), want.size());
    for (size_t i = 0; i < want.size() && i < rig.log.size(); ++i) CHECK_EQ(rig.log[i], want[i]);
}

TEST("app: TickRunner bricht mitten im Tick ab") {
    Rig rig;
    rig.mark(Phase::Input, "Input");
    rig.mark(Phase::WorldA, "A");
    rig.runner.add_phase(Phase::WorldB, [&](const FrameTime&) {
        rig.log.push_back("B");
        rig.runner.request_quit();
    });
    rig.mark(Phase::WorldC, "C");
    rig.runner.add_draw([&](const DrawTime&) { rig.log.push_back("Draw"); });
    rig.runner.start(0.0);
    const TickRunner::Pass p = rig.runner.pass(1.0);  // fünf Ticks fällig, nur der erste beginnt
    CHECK_EQ(p.ticks, 1);
    CHECK(!p.drawn);
    CHECK_EQ(rig.runner.ticks(), uint64_t{1});
    CHECK_EQ(rig.runner.frames(), uint64_t{0});
    CHECK(rig.runner.finished());
    const std::vector<std::string> want = {"Input", "A", "B"};
    CHECK_EQ(rig.log.size(), want.size());
    for (size_t i = 0; i < want.size() && i < rig.log.size(); ++i) CHECK_EQ(rig.log[i], want[i]);
    // Weitere Durchläufe tun nichts mehr.
    CHECK_EQ(rig.runner.pass(2.0).ticks, 0);
}

TEST("app: TickRunner Ende schon beim ms-Zeitgeber, vor der Eingabe") {
    Rig rig;
    const TaskId id = rig.recorder([&](Msg m) {
        if (m == Msg::MsTimer) rig.runner.request_quit();
    });
    rig.ms_timers.add(id, 1, restta::TimerRepeat);
    rig.frame_timers.add(id, 1, restta::TimerRepeat);
    rig.mark(Phase::Input, "Input");
    rig.runner.start(0.0);
    const TickRunner::Pass p = rig.runner.pass(0.0);
    CHECK(!p.drawn);
    REQUIRE(rig.log.size() == 1);
    CHECK_EQ(rig.log[0], std::string("ms"));
}

TEST("app: TickRunner holt höchstens 5 Ticks nach und verwirft den Rest") {
    Rig rig;
    int draws = 0;
    rig.runner.add_draw([&](const DrawTime&) { ++draws; });
    rig.runner.start(0.0);
    CHECK_EQ(rig.runner.pass(0.0).ticks, 1);
    // 1,01 s später wären 31 Ticks fällig (bis 1,01): 5 laufen, 25 werden verworfen.
    const TickRunner::Pass p = rig.runner.pass(1.01);
    CHECK_EQ(p.ticks, 5);
    CHECK(p.drawn);
    CHECK_EQ(rig.runner.ticks(), uint64_t{6});
    CHECK_EQ(rig.runner.dropped_ticks(), uint64_t{25});
    CHECK_EQ(draws, 2);
    // Der Plan beginnt neu: der nächste Tick einen Schritt nach 1,01.
    CHECK_EQ(rig.runner.pass(1.01 + 0.5 * kStep).ticks, 0);
    CHECK_EQ(rig.runner.pass(1.01 + 1.1 * kStep).ticks, 1);
    CHECK_EQ(draws, 4);
}

TEST("app: TickRunner Pause der Welt: keine Welt-Phasen, kein commit_scale") {
    // Spiel-Uhr mit Startzeit -0,1: der erste Tick dauert für sie 0,1333 s, ein commit_scale gäbe also 4,444 statt
    // des Startwerts 1,111. So ist sichtbar, ob commit_scale lief.
    Rig paused(-0.1);
    const TaskId id = paused.recorder();
    paused.frame_timers.add(id, 1, restta::TimerRepeat);
    paused.mark(Phase::Input, "Input");
    paused.mark(Phase::WorldA, "A");
    paused.mark(Phase::WorldE, "E");
    paused.runner.set_world_paused(true);
    CHECK(paused.runner.world_paused());
    paused.runner.start(0.0);
    paused.runner.pass(0.0);
    const std::vector<std::string> want = {"Input", "frame"};  // Eingabe und Zeitgeber laufen weiter
    CHECK_EQ(paused.log.size(), want.size());
    for (size_t i = 0; i < want.size() && i < paused.log.size(); ++i) CHECK_EQ(paused.log[i], want[i]);
    CHECK_NEAR(paused.clock.time().ms, 133.3333, 1e-3);
    CHECK_NEAR(paused.clock.time().scale, 1000.0 / 900.0, 1e-9);

    Rig running(-0.1);
    running.mark(Phase::WorldA, "A");
    running.runner.start(0.0);
    running.runner.pass(0.0);
    CHECK_EQ(running.log.size(), size_t{1});
    CHECK_NEAR(running.clock.time().scale, 133.3333 / 30.0, 1e-4);

    // Pause aufheben: ab dem nächsten Tick laufen die Welt-Phasen wieder.
    paused.runner.set_world_paused(false);
    paused.log.clear();
    paused.runner.pass(1.1 * kStep);
    CHECK_EQ(paused.log.size(), size_t{4});  // Input, frame, A, E
}

TEST("app: TickRunner settle setzt den Tick-Plan zurück") {
    Rig rig;
    bool load = false;
    rig.runner.add_phase(Phase::WorldA, [&](const FrameTime&) {
        if (!load) return;
        load = false;
        rig.runner.settle(3.0);  // Laden mitten im Tick, fertig bei 3,0 s
    });
    rig.runner.start(0.0);
    rig.runner.pass(0.0);
    load = true;
    // Zwei Ticks fällig; der erste lädt und beruhigt die Uhr, der zweite entfällt.
    CHECK_EQ(rig.runner.pass(1.1 * kStep + kStep).ticks, 1);
    CHECK_EQ(rig.runner.ticks(), uint64_t{2});
    // Nach dem Laden genau ein Tick, kein Nachholen von fast 3 s.
    CHECK_EQ(rig.runner.pass(3.0).ticks, 1);
    CHECK_EQ(rig.runner.pass(3.0 + 0.5 * kStep).ticks, 0);
    CHECK_EQ(rig.runner.dropped_ticks(), uint64_t{0});
    // Die Spiel-Uhr sieht keinen Zeitsprung: der Tick nach dem Laden dauert logisch 1/30 s.
    CHECK_NEAR(rig.clock.time().seconds, kStep, 1e-9);
    CHECK_EQ(rig.clock.time().tick, 3u);

    // Gegenprobe ohne settle: dieselbe Pause holt 5 Ticks nach.
    Rig plain;
    plain.runner.start(0.0);
    plain.runner.pass(0.0);
    plain.runner.pass(1.1 * kStep);
    CHECK_EQ(plain.runner.pass(3.0).ticks, 5);
}

TEST("app: TickRunner Zeitfaktor 1,111 bei 30 Hz und ms-Zeitgeber in logischer Zeit") {
    Rig rig;
    const TaskId id = rig.recorder();
    rig.ms_timers.add(id, 1000, 0);  // einmalig nach 1000 ms
    uint64_t fired_at = 0;
    rig.runner.add_phase(Phase::Input, [&](const FrameTime&) {
        if (fired_at == 0 && !rig.log.empty()) fired_at = rig.runner.ticks();
    });
    rig.runner.start(0.0);
    for (int i = 0; i < 40; ++i) rig.runner.pass(i * kStep + 0.001);
    CHECK_EQ(rig.runner.ticks(), uint64_t{40});
    const FrameTime& t = rig.clock.time();
    CHECK_NEAR(t.scale, 1000.0 / 900.0, 1e-9);
    CHECK_NEAR(t.ms, 1000.0 / 30.0, 1e-9);
    CHECK_NEAR(t.seconds_avg, kStep, 1e-9);
    CHECK_EQ(t.tick, 40u);
    CHECK_EQ(t.total_ms, uint64_t{1333});
    // 30 Ticks sind genau 1000 ms: der Zeitgeber feuert im 30. Tick (vor der Eingabe, Schritt 2).
    CHECK_EQ(fired_at, uint64_t{30});
}

TEST("app: TickRunner DrawTime: alpha zwischen den Ticks, ein Bild je Durchlauf") {
    Rig rig;
    std::vector<DrawTime> seen;
    rig.runner.add_draw([&](const DrawTime& d) { seen.push_back(d); });
    rig.runner.start(0.0);
    auto pass = [&](double now) { return rig.runner.pass(now); };

    CHECK_EQ(pass(0.0).ticks, 1);
    REQUIRE(seen.size() == 1);
    CHECK_EQ(seen[0].tick, uint64_t{1});
    CHECK_EQ(seen[0].frame, uint64_t{1});
    CHECK_NEAR(seen[0].alpha, 0.0, 1e-6);

    // Mehrere Bilder ohne Tick: alpha steigt von 0 auf 1, tick bleibt.
    const double fracs[] = {0.25, 0.5, 0.99};
    for (double f : fracs) {
        CHECK_EQ(pass(f * kStep).ticks, 0);
        CHECK_EQ(seen.back().tick, uint64_t{1});
        CHECK_NEAR(seen.back().alpha, f, 1e-5);
    }
    CHECK_EQ(seen.size(), size_t{4});
    CHECK_EQ(seen.back().frame, uint64_t{4});
    CHECK_NEAR(seen[1].seconds, 0.25 * kStep, 1e-9);  // Mess-Uhr: echte Zeit seit dem vorigen Bild

    // Nächster Tick: alpha beginnt wieder unten, tick zählt.
    CHECK_EQ(pass(1.1 * kStep).ticks, 1);
    CHECK_EQ(seen.back().tick, uint64_t{2});
    CHECK_NEAR(seen.back().alpha, 0.1, 1e-5);

    // Zwei Ticks in einem Durchlauf: genau ein Bild, tick ist der letzte.
    const size_t before = seen.size();
    CHECK_EQ(pass(3.2 * kStep).ticks, 2);
    CHECK_EQ(seen.size(), before + 1);
    CHECK_EQ(seen.back().tick, uint64_t{4});
    CHECK_NEAR(seen.back().alpha, 0.2, 1e-5);
    CHECK_EQ(seen.back().frame, uint64_t{before + 1});
    CHECK_EQ(rig.runner.frames(), uint64_t{before + 1});
}

TEST("app: TickRunner Interpolated über drei Ticks ohne Sprung") {
    // Tick n speichert 10 * n. Bild zur Zeit t zeigt dann 300 * t: gleichmäßig, mehrere Bilder je Tick, kein Sprung
    // an den Tick-Grenzen.
    Rig rig;
    restta::Interpolated<float> x(0.0f);
    rig.runner.add_phase(Phase::WorldA,
                         [&](const FrameTime& t) { x.store(t.tick, 10.0f * static_cast<float>(t.tick)); });
    std::vector<float> drawn;
    rig.runner.add_draw([&](const DrawTime& d) { drawn.push_back(x.at(d)); });
    rig.runner.start(0.0);
    for (int i = 0; i < 12; ++i) {
        const double now = i / 120.0;  // vier Bilder je Tick
        rig.runner.pass(now);
        REQUIRE(drawn.size() == static_cast<size_t>(i + 1));
        CHECK_NEAR(drawn.back(), 300.0 * now, 1e-3);
    }
    CHECK_EQ(rig.runner.ticks(), uint64_t{3});
    for (size_t i = 1; i < drawn.size(); ++i) {
        const double d = drawn[i] - drawn[i - 1];
        CHECK(d > 0.0);
        CHECK_NEAR(d, 2.5, 1e-3);
    }
}

TEST("app: TickRunner Grenzen max_ticks und max_frames") {
    Rig rig;
    LoopConfig c;
    c.max_ticks = 3;
    rig.runner.configure(c);
    rig.runner.start(0.0);
    CHECK_EQ(rig.runner.pass(0.0).ticks, 1);
    CHECK(!rig.runner.finished());
    const TickRunner::Pass p = rig.runner.pass(1.0);  // fünf fällig, nur zwei bis zur Grenze
    CHECK_EQ(p.ticks, 2);
    CHECK(p.drawn);
    CHECK_EQ(rig.runner.ticks(), uint64_t{3});
    CHECK(rig.runner.finished());
    CHECK(!rig.runner.quit_requested());

    Rig frames;
    LoopConfig f;
    f.max_frames = 2;
    frames.runner.configure(f);
    frames.runner.start(0.0);
    frames.runner.pass(0.0);
    CHECK(!frames.runner.finished());
    frames.runner.pass(0.01);
    CHECK(frames.runner.finished());
    CHECK_EQ(frames.runner.frames(), uint64_t{2});
}

TEST("app: TickRunner Abmelden im eigenen Rückruf, neue Einhänger ab dem nächsten Tick") {
    Rig rig;
    int once = 0, later = 0, draws = 0;
    uint32_t self = 0;
    self = rig.runner.add_phase(Phase::WorldA, [&](const FrameTime&) {
        ++once;
        rig.runner.remove(self);
        // Viele neue Einhänger: der Vektor wächst, der laufende Eintrag bleibt gültig.
        for (int i = 0; i < 64; ++i) rig.runner.add_phase(Phase::WorldA, [&](const FrameTime&) { ++later; });
    });
    const uint32_t d = rig.runner.add_draw([&](const DrawTime&) { ++draws; });
    CHECK(self > 0);
    CHECK(d > self);
    rig.runner.start(0.0);
    rig.runner.pass(0.0);
    CHECK_EQ(once, 1);
    CHECK_EQ(later, 0);
    rig.runner.pass(1.1 * kStep);
    CHECK_EQ(once, 1);
    CHECK_EQ(later, 64);
    rig.runner.remove(d);
    rig.runner.pass(1.2 * kStep);
    CHECK_EQ(draws, 2);
}

TEST("app: TickRunner Bild beim Laden mit alpha 1 aus einer Phase heraus") {
    Rig rig;
    std::vector<DrawTime> seen;
    rig.runner.add_draw([&](const DrawTime& t) { seen.push_back(t); });
    bool loading = false;
    rig.runner.add_phase(Phase::WorldB, [&](const FrameTime&) {
        if (!loading) return;
        for (int i = 0; i < 3; ++i) rig.runner.draw_loading(0.5 + i * 0.1);
        rig.runner.settle(0.8);
    });
    rig.runner.start(0.0);
    rig.runner.pass(0.0);
    loading = true;
    rig.runner.pass(1.1 * kStep);
    // Ein Bild aus pass(0), drei Ladebilder mitten im Tick, dann das eine Bild des Durchlaufs.
    REQUIRE(seen.size() == 5);
    for (int i = 1; i <= 3; ++i) {
        CHECK_NEAR(seen[i].alpha, 1.0, 1e-9);
        CHECK_EQ(seen[i].tick, uint64_t{2});  // der laufende Tick
    }
    CHECK_EQ(seen[4].frame, uint64_t{5});
    CHECK_EQ(rig.runner.frames(), uint64_t{5});
}

// ------------------------------------------------------------------------------------------------ Zeitquelle (13.76)

TEST("app: TickRunner Zeitquelle ein Schritt je Tick, auch bei Pause, nicht bei Verworfenem und Laden") {
    Rig rig;
    std::vector<uint64_t> seen;
    rig.runner.add_phase(Phase::Input, [&](const FrameTime&) { seen.push_back(rig.runner.time().tick()); });
    rig.runner.start(0.0);
    CHECK_EQ(rig.runner.time().tick(), uint64_t{0});
    rig.runner.pass(0.0);
    rig.runner.set_world_paused(true);
    rig.runner.pass(1.1 * kStep);
    // Während Tick n steht die Zeitquelle auf n.
    REQUIRE(seen.size() == 2);
    CHECK_EQ(seen[0], uint64_t{1});
    CHECK_EQ(seen[1], uint64_t{2});
    // Lange Hänger: höchstens max_catch_up Ticks, der Rest zählt nicht; nach settle (Laden) ebenso.
    rig.runner.pass(2.0);
    CHECK_EQ(rig.runner.time().tick(), rig.runner.ticks());
    CHECK(rig.runner.dropped_ticks() > 0);
    rig.runner.settle(10.0);
    CHECK_EQ(rig.runner.time().tick(), rig.runner.ticks());
    CHECK_EQ(rig.runner.time().jumps(), uint64_t{0});
    CHECK_NEAR(rig.runner.time().seconds(), static_cast<double>(rig.runner.ticks()) * kStep, 1e-9);
}

TEST("app: TickRunner Ende eines Zeitraffers ist ein Sprung Überspringen ohne Zeitversatz") {
    Rig rig;
    std::vector<restta::JumpReason> why;
    const auto id =
        rig.runner.time().on_jump([&](const restta::TimeSource&, restta::JumpReason r) { why.push_back(r); });
    rig.runner.start(0.0);
    rig.runner.pass(0.0);
    rig.runner.set_speed(8);  // Beginn: kein Sprung
    rig.runner.set_speed(0);
    CHECK(why.empty());
    rig.runner.set_speed(1);
    rig.runner.set_speed(1);  // gleicher Faktor: nichts
    REQUIRE(why.size() == 1);
    CHECK(why[0] == restta::JumpReason::Skip);
    CHECK_EQ(rig.runner.time().tick(), rig.runner.ticks());
    rig.runner.time().remove_listener(id);
}

TEST("app: TickRunner Debug time zeigt Stand, Sprünge und Zuhörer") {
    Rig rig;
    restta::debug::Registry registry;
    {
        const restta::debug::Registration reg = rig.runner.register_debug(registry);
        rig.runner.start(0.0);
        rig.runner.pass(0.0);
        auto lines = [&] {
            restta::debug::Output out;
            const restta::debug::Handler* h = registry.find("time");
            if (h) (void)(*h)(restta::debug::Args{}, out);
            return out.lines();
        };
        std::vector<std::string> l = lines();
        REQUIRE(l.size() == 8);
        CHECK_EQ(l[0], std::string("tick: 1"));
        CHECK_EQ(l[1], std::string("sekunden: 0.033"));
        CHECK_EQ(l[2], std::string("takt_hz: 30"));
        CHECK_EQ(l[3], std::string("sprünge: 0"));
        CHECK_EQ(l[4], std::string("zuhörer: 1"));  // das Log der Schleife selbst
        CHECK_EQ(l[5], std::string("letzter_sprung: -"));
        rig.runner.time().jump(90, restta::JumpReason::SceneChange);
        l = lines();
        CHECK_EQ(l[0], std::string("tick: 90"));
        CHECK_EQ(l[5], std::string("letzter_sprung: Szenenwechsel bei Tick 90"));
        CHECK_EQ(l[6], std::string("schleife_ticks: 1"));
    }
    CHECK(registry.find("time") == nullptr);
}

TEST("app: TickRunner Zeitquelle übernimmt den Takt nur vor dem ersten Tick") {
    Rig rig;
    LoopConfig c;
    c.tick_hz = 60.0;
    rig.runner.configure(c);
    CHECK_NEAR(rig.runner.time().hz(), 60.0, 1e-9);
    rig.runner.start(0.0);
    rig.runner.pass(0.0);
    c.tick_hz = 50.0;
    rig.runner.configure(c);  // Warnung im Log, Zuhörer bleiben angemeldet
    CHECK_NEAR(rig.runner.time().hz(), 60.0, 1e-9);
}
