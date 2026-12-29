// Tests des Speed-Modus (app/speed.h und die Zeitraffer-Teile von app/tick_runner.h) mit erfundener Zeit: gleiche
// Tickfolge und gleiche Aufrufe after_tick für Faktor 1, 4 und 0, kopflos nur auf Wunsch gezeichnet, Zeitscheibe,
// Faktorwechsel, Ende, Schlusszeile und die Regeln, welcher Befehl ein Bild braucht.
#include "test.h"

#include "app/debug_console.h"
#include "app/key_combo.h"
#include "app/speed.h"
#include "app/tick_runner.h"
#include "core/interp.h"
#include "input/input_frame.h"

#include <string>
#include <vector>

using restta::DrawTime;
using restta::FrameTime;
using restta::app::LoopConfig;
using restta::app::Phase;
using restta::app::PictureNeed;
using restta::app::TickRunner;

namespace {

// Kopflos (Parameter headless) als benannter Wert.
constexpr bool kHeadless = true;
constexpr bool kWithWindow = false;

constexpr double kStep = 1.0 / 30.0;

struct Rig {
    Rig() : runner(kernel, frame_timers, ms_timers, clock) {
        runner.add_phase(Phase::Input, [this](const FrameTime& t) { log.push_back("t" + std::to_string(t.tick)); });
        runner.add_phase(Phase::WorldA, [this](const FrameTime& t) {
            // "Spielzustand": hängt an Ticknummer und Zeitfaktor.
            state = state * 31 + t.tick + static_cast<uint64_t>(t.scale * 1000.0);
            now += tick_cost;
        });
        runner.add_draw([this](const DrawTime& t) {
            drawn.push_back(t.tick);
            alphas.push_back(t.alpha);
        });
    }

    void begin(const LoopConfig& c) {
        runner.configure(c);
        runner.set_clock([this] { return now; });
        runner.set_present([this] { ++presents; });
        runner.start(now);
    }
    // Durchläufe, bis wenigstens `ticks` Ticks gelaufen sind; je Durchlauf vergeht kStep echte Zeit.
    void run_until(uint64_t ticks) {
        for (int i = 0; i < 100000 && !runner.finished() && runner.ticks() < ticks; ++i) {
            runner.pass(now);
            now += kStep;
        }
    }

    restta::TaskKernel kernel;
    restta::FrameTimers frame_timers;
    restta::MsTimers ms_timers;
    restta::FrameClock clock;
    TickRunner runner;

    double now = 100.0;
    double tick_cost = 0.0;  // erfundene Rechenzeit eines Ticks
    std::vector<std::string> log;
    std::vector<uint64_t> drawn;
    std::vector<float> alphas;
    uint64_t state = 1;
    int presents = 0;
};

struct Result {
    std::vector<std::string> log;
    uint64_t state = 0;
};

Result run_with(int speed, bool headless, int max_ticks) {
    Rig rig;
    LoopConfig c;
    c.speed = speed;
    c.headless = headless;
    c.max_ticks = max_ticks;
    c.after_tick = [&rig](uint64_t tick) { rig.log.push_back("a" + std::to_string(tick)); };
    rig.tick_cost = speed == 0 ? 0.001 : 0.0;
    rig.begin(c);
    rig.run_until(static_cast<uint64_t>(max_ticks));
    CHECK(rig.runner.finished());
    CHECK_EQ(rig.runner.ticks(), static_cast<uint64_t>(max_ticks));
    return {rig.log, rig.state};
}

restta::debug::Args args_of(const char* line) {
    return restta::debug::parse_line(line)->args;
}

PictureNeed need(const char* line) {
    const auto p = restta::debug::parse_line(line);
    return restta::app::picture_need(p->name, p->args);
}

}  // namespace

TEST("app: Speed Faktor 1, 4 und 0 ergeben dieselbe Tickfolge mit denselben Aufrufen after_tick") {
    const Result real = run_with(1, kWithWindow, 200);
    const Result four = run_with(4, kWithWindow, 200);
    const Result max = run_with(0, kWithWindow, 200);
    const Result headless = run_with(0, kHeadless, 200);
    REQUIRE(real.log.size() == 401);  // after_tick(0) vor dem ersten Tick, dann je Tick Eingabe und after_tick
    CHECK_EQ(real.log[0], std::string("a0"));
    CHECK_EQ(real.log[1], std::string("t1"));
    CHECK_EQ(real.log[2], std::string("a1"));
    CHECK_EQ(real.log.back(), std::string("a200"));
    CHECK(real.log == four.log);
    CHECK(real.log == max.log);
    CHECK(real.log == headless.log);
    CHECK_EQ(real.state, four.state);
    CHECK_EQ(real.state, max.state);
    CHECK_EQ(real.state, headless.state);
}

TEST("app: Speed Faktor N rechnet N Ticks je Schritt und holt höchstens max_catch_up Schritte nach") {
    Rig rig;
    LoopConfig c;
    c.speed = 4;
    rig.begin(c);
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 4);  // der erste Schritt ist sofort fällig
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 0);
    CHECK(rig.runner.wait_seconds(rig.now) > 0.0);
    rig.now += kStep + 1e-9;
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 4);
    rig.now += 100.0 * kStep;  // Hänger: 5 Schritte zu 4 Ticks, der Rest fällt weg
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 20);
    CHECK_EQ(rig.runner.dropped_ticks(), static_cast<uint64_t>(95 * 4));
}

TEST("app: Speed Zeitscheibe: teure Ticks geben nach 1/30 s zurück, der Rest bleibt offen") {
    Rig rig;
    LoopConfig c;
    c.speed = 8;
    rig.tick_cost = 0.01;
    rig.begin(c);
    const int first = rig.runner.run_due_ticks(rig.now);
    CHECK_EQ(first, 4);                               // 4 x 10 ms >= 33 ms
    CHECK_EQ(rig.runner.wait_seconds(rig.now), 0.0);  // vier Ticks sind noch offen
    CHECK(rig.runner.run_due_ticks(rig.now) >= 4);

    Rig max;
    LoopConfig m;
    m.speed = 0;
    max.tick_cost = 0.001;
    max.begin(m);
    const int n = max.runner.run_due_ticks(max.now);
    CHECK(n >= 33 && n <= 35);
    CHECK_EQ(max.runner.wait_seconds(max.now), 0.0);

    // Ohne Uhr (set_clock nie gerufen) eine feste Zahl je Durchlauf.
    Rig plain;
    plain.runner.configure(m);
    plain.runner.start(0.0);
    CHECK_EQ(plain.runner.run_due_ticks(0.0), restta::app::kUnclockedBatch);
}

TEST("app: Speed mit Fenster zeichnet höchstens etwa 30 Bilder je Sekunde mit alpha 1") {
    Rig rig;
    LoopConfig c;
    c.speed = 0;
    rig.tick_cost = 0.001;
    rig.begin(c);
    const double start = rig.now;
    while (rig.now - start < 1.0) rig.runner.pass(rig.now);
    CHECK(rig.runner.ticks() > 900);
    CHECK(rig.drawn.size() >= 25 && rig.drawn.size() <= 34);
    for (const float a : rig.alphas) CHECK_EQ(a, 1.0f);
    CHECK_EQ(rig.presents, 0);  // nur verlangte Bilder tauschen selbst
}

TEST("app: Speed kopflos zeichnet nur die von draw_wanted verlangten Ticks, direkt danach") {
    for (const int speed : {0, 1, 3}) {
        Rig rig;
        LoopConfig c;
        c.speed = speed;
        c.headless = true;
        c.max_ticks = 50;
        c.draw_wanted = [](uint64_t tick) { return tick == 7 || tick == 50; };
        c.after_tick = [&rig](uint64_t tick) {
            if (tick == 7) CHECK(rig.drawn.empty());  // after_tick kommt vor dem verlangten Bild
        };
        rig.begin(c);
        rig.run_until(50);
        REQUIRE(rig.drawn.size() == 2);
        CHECK_EQ(rig.drawn[0], static_cast<uint64_t>(7));
        CHECK_EQ(rig.drawn[1], static_cast<uint64_t>(50));
        CHECK_EQ(rig.alphas[0], 1.0f);
        CHECK_EQ(rig.presents, 2);
        CHECK_EQ(rig.runner.frames(), static_cast<uint64_t>(2));
        CHECK(!rig.runner.frame_due(rig.now + 10.0));
    }
}

TEST("app: Speed Ende aus after_tick: das verlangte Bild kommt noch, kein weiterer Tick") {
    Rig rig;
    LoopConfig c;
    c.speed = 0;
    c.headless = true;
    c.draw_wanted = [](uint64_t tick) { return tick == 5; };
    c.after_tick = [&rig](uint64_t tick) {
        if (tick == 5) rig.runner.request_quit();
    };
    rig.begin(c);
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 5);
    CHECK(rig.runner.quit_requested());
    CHECK_EQ(rig.drawn.size(), static_cast<size_t>(1));
}

TEST("app: Speed Faktorwechsel im Lauf gilt nach dem laufenden Tick, ohne Nachholen") {
    Rig rig;
    LoopConfig c;
    c.speed = 0;
    rig.tick_cost = 0.001;
    c.after_tick = [&rig](uint64_t tick) {
        if (tick == 10) rig.runner.set_speed(1);
    };
    rig.begin(c);
    CHECK(rig.runner.speed_used());
    rig.now += 60.0;  // lange Wiederholung
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 10);
    CHECK_EQ(rig.runner.speed(), 1);
    CHECK(!rig.runner.speed_mode());
    CHECK(rig.runner.frame_due(rig.now));
    // Danach Echtzeit: ein Tick sofort, kein Rückstand aus der Zeit mit Faktor 0.
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 1);
    CHECK_EQ(rig.runner.dropped_ticks(), static_cast<uint64_t>(0));
}

TEST("app: Speed settle verwirft offene Ticks (Laden mitten im Tick)") {
    Rig rig;
    LoopConfig c;
    c.speed = 8;
    rig.begin(c);
    rig.runner.add_phase(Phase::WorldB, [&rig](const FrameTime& t) {
        if (t.tick == 2) rig.runner.settle(rig.now);
    });
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 2);
    CHECK_EQ(rig.runner.run_due_ticks(rig.now), 8);
}

TEST("app: Speed Ladebild: kopflos nur Flush, sonst ein Bild") {
    Rig rig;
    LoopConfig c;
    c.headless = true;
    c.speed = 0;
    rig.begin(c);
    CHECK(!rig.runner.loading_step(rig.now));
    CHECK(rig.drawn.empty());
    c.headless = false;
    rig.begin(c);
    CHECK(rig.runner.loading_step(rig.now));
    CHECK_EQ(rig.drawn.size(), static_cast<size_t>(1));
}

TEST("app: Speed kopflos zählt max_frames als Ticks") {
    Rig rig;
    LoopConfig c;
    c.headless = true;
    c.speed = 0;
    c.max_frames = 12;
    rig.begin(c);
    rig.run_until(1000);
    CHECK(rig.runner.finished());
    CHECK_EQ(rig.runner.ticks(), static_cast<uint64_t>(12));
}

TEST("app: Speed ohne Schalter bleibt die Schleife wie bisher") {
    Rig rig;
    rig.begin(LoopConfig{});
    CHECK(!rig.runner.speed_mode());
    CHECK(!rig.runner.speed_used());
    const TickRunner::Pass p = rig.runner.pass(rig.now + 0.5 * kStep);
    CHECK_EQ(p.ticks, 1);
    CHECK(p.drawn);
    CHECK_NEAR(p.time.alpha, 0.5, 1e-3);
    CHECK_EQ(rig.log.size(), static_cast<size_t>(1));  // kein after_tick
    CHECK(rig.runner.frame_due(rig.now));
}

TEST("app: Speed Schlusszeile und Zeilen für state") {
    CHECK_EQ(restta::app::speed_summary(3000, 30.0, 8.0),
             std::string("Speed-Modus: 100.00 s Spielzeit in 8.00 s (12.5-fach, 3000 Ticks)"));
    CHECK_EQ(restta::app::speed_state_text(1, kWithWindow), std::string());
    CHECK_EQ(restta::app::speed_state_text(0, kHeadless), std::string("speed: 0\nkopflos: ja\n"));
    CHECK_EQ(restta::app::speed_state_text(4, kWithWindow), std::string("speed: 4\nkopflos: nein\n"));
}

TEST("app: Speed welcher Befehl ein Bild braucht") {
    CHECK(need("shot a.png") == PictureNeed::Once);
    CHECK(need("texts") == PictureNeed::Once);
    CHECK(need("ui") == PictureNeed::Once);
    CHECK(need("state") == PictureNeed::Once);
    CHECK(need("units") == PictureNeed::Once);
    CHECK(need("click world:1,2 right") == PictureNeed::Input);
    CHECK(need("drag 1,2 3,4") == PictureNeed::Input);
    CHECK(need("key F3") == PictureNeed::Input);
    CHECK(need("waitfor text \"x\"") == PictureNeed::Watch);
    CHECK(need("waitfor UI c5") == PictureNeed::Watch);
    CHECK(need("waitfor state \"dialog: -\" 10") == PictureNeed::None);
    CHECK(need("waitfor state \"tick: 60 \"") == PictureNeed::None);
    CHECK(need("waitfor state \"bildschirmblende: aus\"") == PictureNeed::None);
    CHECK(need("waitfor state \"ziel: 2\"") == PictureNeed::None);
    CHECK(need("waitfor state \"kamera: ziel=\"") == PictureNeed::Watch);
    CHECK(need("waitfor state \"Ladebildschirm: aus\"") == PictureNeed::Watch);
    CHECK(need("waitfor log \"a\"") == PictureNeed::None);
    CHECK(need("waitfor log \"Ladebildschirm aus\"") == PictureNeed::Watch);
    CHECK(need("waitcmd \"units\" \"x\"") == PictureNeed::Watch);
    CHECK(need("waitcmd \"objectives\" \"x\"") == PictureNeed::None);
    CHECK(need("simhash") == PictureNeed::None);
    CHECK(need("wait 30") == PictureNeed::None);
    CHECK(need("order stop") == PictureNeed::None);
    CHECK(restta::app::picture_need("quit", args_of("quit 0")) == PictureNeed::None);
}

TEST("app: Speed Stücke eines Skripts: Zeile für Zeile, Blöcke am Stück") {
    const std::vector<std::string> lines = {"# Kopf",     "",
                                            "echo a",     "repeat 3",
                                            "  wait 1",   "  if cmd \"units\" \"x\"",
                                            "    echo b", "  end",
                                            "end",        "while not cmd \"objectives\" \"fertig\"",
                                            "  wait 30",  "end",
                                            "shot a.png", "repeat 2",
                                            "wait 1"};
    using restta::app::next_chunk;
    auto c = next_chunk(lines, 0);
    CHECK_EQ(c.lines, static_cast<size_t>(1));
    CHECK(!c.command);
    c = next_chunk(lines, 2);
    CHECK_EQ(c.lines, static_cast<size_t>(1));
    CHECK(c.command);
    CHECK(!c.block);
    c = next_chunk(lines, 3);
    CHECK_EQ(c.lines, static_cast<size_t>(6));
    CHECK(c.block);
    CHECK(c.need == PictureNeed::Once);  // Bedingung fragt units
    c = next_chunk(lines, 9);
    CHECK_EQ(c.lines, static_cast<size_t>(3));
    CHECK(c.block);
    CHECK(c.need == PictureNeed::None);
    c = next_chunk(lines, 12);
    CHECK_EQ(c.lines, static_cast<size_t>(1));
    CHECK(c.need == PictureNeed::Once);
    c = next_chunk(lines, 13);  // offener Block: alles bis zum Ende, der Abarbeiter meldet den Fehler
    CHECK_EQ(c.lines, static_cast<size_t>(2));
    CHECK(c.block);
    CHECK_EQ(next_chunk(lines, lines.size()).lines, static_cast<size_t>(0));
}

TEST("app: speed Anmeldung an der Zeitquelle meldet sich beim Zerstören ab, Grund als Wort") {
    restta::TimeSource time;
    int calls = 0;
    {
        restta::app::JumpSubscription a(time, [&](const restta::TimeSource&, restta::JumpReason) { ++calls; });
        restta::app::JumpSubscription b = std::move(a);  // verschoben: nur eine Anmeldung
        CHECK_EQ(time.listener_count(), static_cast<size_t>(1));
        time.jump(5, restta::JumpReason::Load);
        b = restta::app::JumpSubscription(time, [&](const restta::TimeSource&, restta::JumpReason) { calls += 10; });
        CHECK_EQ(time.listener_count(), static_cast<size_t>(1));
        time.jump(6, restta::JumpReason::Skip);
    }
    CHECK_EQ(time.listener_count(), static_cast<size_t>(0));
    CHECK_EQ(calls, 11);
    CHECK(restta::app::jump_reason_name(restta::JumpReason::Load) == "Laden");
    CHECK(restta::app::jump_reason_name(restta::JumpReason::Skip) == "Überspringen");
    CHECK(restta::app::jump_reason_name(restta::JumpReason::SceneChange) == "Szenenwechsel");
    // "time" liest nur Logik und braucht kein Bild.
    CHECK(restta::app::picture_need("time", restta::debug::Args{}) == PictureNeed::None);
}

TEST("app: a slow frame does not release the modifier of a scripted key together with the key (RST-6977)") {
    Rig rig;
    restta::input::InputSampler sampler;
    std::vector<int> mods_at_release;
    restta::app::DebugConsole::Hooks h;
    h.ticks = [&rig] { return rig.runner.ticks(); };
    h.inject = [&sampler](const restta::platform::Event& e) { sampler.on_event(e); };
    restta::app::DebugConsole console({}, std::move(h));
    rig.runner.add_phase(Phase::Input, [&](const FrameTime&) {
        const restta::input::InputFrame f = sampler.end_tick(kStep);
        if (f.released(restta::platform::Key::D4)) mods_at_release.push_back(f.mods());
    });
    LoopConfig c;
    console.deliver_between_ticks(c);
    rig.begin(c);
    rig.runner.run_due_ticks(rig.now);

    // As the command "key Alt+4" does it.
    const auto combo = restta::app::key_combo_from_name("Alt+4");
    REQUIRE(combo);
    for (const restta::app::TimedKeyEvent& e : restta::app::key_combo_events(*combo, 1)) {
        if (e.after_ticks == 0)
            console.inject(e.event);
        else
            console.schedule(e.event, rig.runner.ticks() + e.after_ticks);
    }
    rig.now += 4.0 * kStep + 1e-9;  // the slow frame
    CHECK(rig.runner.run_due_ticks(rig.now) > 2);
    console.after_frame(1);
    rig.now += kStep;
    rig.runner.run_due_ticks(rig.now);

    REQUIRE(mods_at_release.size() == 1);
    CHECK_EQ(mods_at_release[0], static_cast<int>(restta::input::ModAlt));
}
