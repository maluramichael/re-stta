// Tests des Einsatz-Tasks (mission/mission_task.h) mit echtem Kern, Zeitgebern, Spiel-Uhr und der Wurzel aus
// game/flow (Blende und Übergang aus game/fade und game/transition). Attrappen im anonymen Namensraum: FlowHost und
// MissionHost (eine Klasse, wie die Engine beide über dieselbe Schleife bedient), Front End 0x22 (endet beim Anlegen
// mit kFrontEndStartMission, solange Starts übrig sind), Eingabe-Task 2 und die Szene des Einsatzes.
#include "test.h"

#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/result.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "exe_image.h"
#include "game/flow.h"
#include "game/transition.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using restta::Diagnostic;
using restta::Diagnostics;
using restta::DrawTime;
using restta::Error;
using restta::FrameClock;
using restta::FrameTime;
using restta::FrameTimers;
using restta::Msg;
using restta::MsgArgs;
using restta::Ok;
using restta::Status;
using restta::Task;
using restta::TaskId;
using restta::TaskKernel;
using restta::game::Flow;
using restta::game::FlowHost;
using restta::game::FlowOptions;
using restta::game::TransitionState;
using restta::mission::LevelEntry;
using restta::mission::MissionHost;
using restta::mission::MissionOutcome;
using restta::mission::MissionScene;
namespace game = restta::game;
namespace mission = restta::mission;
namespace input = restta::input;

namespace {

using Calls = std::vector<std::string>;

struct Bench;

// Szene: zeichnet jeden Aufruf in Bench::calls auf.
class FakeScene : public MissionScene {
public:
    explicit FakeScene(Bench& b);
    ~FakeScene() override;
    int load_step_count() const override;
    std::string_view load_step_name(int step) const override;
    Status load_step(int step, Diagnostics* diag) override;
    void start() override;
    void input(const input::InputFrame& in, const FrameTime& t) override;
    void world_phase(int phase, const FrameTime& t) override;
    void draw(const DrawTime& t) override;
    MissionOutcome outcome() const override;

private:
    Bench& b_;
};

// Front End 0x22: merkt sich Modus und Wert, endet beim Anlegen mit "Einsatz starten", solange Starts übrig sind.
class FrontEndProbe : public Task {
public:
    explicit FrontEndProbe(Bench& b) : b_(b) {}
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override;

private:
    Bench& b_;
};

class IdleTask : public Task {
public:
    int64_t on_message(TaskKernel&, Msg, const MsgArgs&) override { return 0; }
};

// FlowHost und MissionHost in einem: dieselbe Pause der Welt, dieselbe Uhr, dasselbe Log. tick() läuft wie
// app::MainLoop (architektur.md 3): Eingabe, flush, Tick-Zeitgeber, flush, ohne Pause die fünf Welt-Phasen mit
// flush, dann ein Bild.
struct Bench : FlowHost, MissionHost {
    // Einstellungen der Fälle
    int steps = 3;
    int fail_step = -1;   // load_step liefert hier Error
    int frame_fail = -1;  // dieses loading_frame (ab 1) liefert false
    bool no_scene = false;
    bool no_level = false;
    int front_end_starts = 1;
    MissionOutcome outcome = MissionOutcome::Running;
    // Welle 6: Ergänzungen an MissionHost (ohne: Vorgaben des Headers wie ein Host aus Welle 5).
    bool with_tick = false;  // add_tick liefert einen Griff, Einhänger laufen je Tick auch bei Pause und Sperre
    bool with_fade = false;  // begin_end_fade liefert true, fertig nach fade_ticks Ticks
    int fade_ticks = 3;
    LevelEntry level;

    // Aufzeichnung (vor dem Kern deklariert: lebt länger als die Tasks, die beim Abbau noch hineinschreiben)
    Calls calls;
    Calls log;
    bool paused = false;
    int scenes_made = 0;
    int scenes_alive = 0;
    int frames = 0;
    int inputs_added = 0;
    int draws_added = 0;
    int bad_removes = 0;
    std::vector<TaskId> transitions_seen;
    std::vector<std::pair<int64_t, int64_t>> front_ends;
    std::map<uint32_t, InputFn> inputs;
    std::map<uint32_t, std::pair<int, TickFn>> phases;
    std::map<uint32_t, DrawFn> draws;
    std::map<uint32_t, TickFn> tick_hooks;
    std::vector<int> texts;  // set_loading_text je Aufruf
    int fades_started = 0;
    int fade_left = -1;  // Ticks bis end_fade_done, -1 ohne Blende
    float fade_seconds = 0.0f;
    uint32_t next_handle = 1;

    TaskKernel k;
    FrameTimers timers;
    FrameClock clock;
    std::unique_ptr<Flow> flow;
    double now = 0.0;
    uint64_t ticks = 0;

    Bench() {
        level.name = "C1M1A";
        flow = std::make_unique<Flow>(k, timers, clock, static_cast<FlowHost&>(*this), FlowOptions{false});
        flow->register_classes();
        k.register_class(
            game::kFrontEndClass, [this] { return std::make_unique<FrontEndProbe>(*this); }, "Attrappe Front End");
        k.register_class(game::kInputTaskClass, [] { return std::make_unique<IdleTask>(); }, "Attrappe Eingabe");
        mission::register_mission_class(k, static_cast<MissionHost&>(*this));
    }
    Bench(const Bench&) = delete;
    Bench& operator=(const Bench&) = delete;

    void start() { REQUIRE(flow->start()); }

    // ---------------------------------------------------------------- gemeinsam
    void log_line(std::string_view line) override { log.emplace_back(line); }
    void set_world_paused(bool p) override {
        paused = p;
        calls.push_back(p ? "pause:1" : "pause:0");
    }
    void settle_clock() override { calls.push_back("settle"); }

    // ---------------------------------------------------------------- FlowHost
    bool set_display_front_end() override { return true; }
    bool set_display_game() override { return true; }
    void center_window() override {}
    void play_stream_after_load() override { calls.push_back("play_stream"); }
    std::string locale_text(int line) override { return "TEXT" + std::to_string(line); }
    bool campaign_fresh_start() override { return false; }
    int campaign_level_index() override { return 3; }
    void request_quit() override { calls.push_back("quit"); }

    // ---------------------------------------------------------------- MissionHost
    const LevelEntry* selected_level() const override { return no_level ? nullptr : &level; }
    bool training() const override { return true; }
    std::unique_ptr<MissionScene> make_scene(const LevelEntry& l) override {
        ++scenes_made;
        calls.push_back("make_scene:" + std::string(l.name));
        if (no_scene) return nullptr;
        return std::make_unique<FakeScene>(*this);
    }
    bool loading_frame() override {
        ++frames;
        const TaskId t = flow->transition();
        transitions_seen.push_back(t);
        const TransitionState* s = game::transition_state(k, t);
        calls.push_back(s ? "frame " + std::to_string(s->flag_a) + "/" + std::to_string(s->flag_b) : "frame -");
        return frames != frame_fail;
    }
    uint32_t add_input(InputFn fn) override {
        ++inputs_added;
        inputs[next_handle] = std::move(fn);
        return next_handle++;
    }
    uint32_t add_world_phase(int phase, TickFn fn) override {
        phases[next_handle] = {phase, std::move(fn)};
        return next_handle++;
    }
    uint32_t add_draw(DrawFn fn) override {
        ++draws_added;
        draws[next_handle] = std::move(fn);
        return next_handle++;
    }
    void remove(uint32_t h) override {
        const size_t n = inputs.erase(h) + phases.erase(h) + draws.erase(h) + tick_hooks.erase(h);
        if (n != 1) ++bad_removes;
    }
    TaskId transition() const override { return flow->transition(); }
    uint32_t add_tick(TickFn fn) override {
        if (!with_tick) return 0;
        tick_hooks[next_handle] = std::move(fn);
        return next_handle++;
    }
    void set_loading_text(int line) override { texts.push_back(line); }
    bool begin_end_fade(float seconds) override {
        calls.push_back("fade_start");
        if (!with_fade) return false;
        ++fades_started;
        fade_seconds = seconds;
        fade_left = fade_ticks;
        return true;
    }
    bool end_fade_done() const override { return fade_left <= 0; }

    // ---------------------------------------------------------------- Schleife
    template <typename Map>
    static std::vector<uint32_t> handles(const Map& m) {
        std::vector<uint32_t> r;
        for (const auto& e : m) r.push_back(e.first);
        return r;
    }

    void tick() {
        now += 1.0 / 30.0;
        clock.begin_tick(now);
        ++ticks;
        const FrameTime t = clock.time();
        const input::InputFrame in;
        for (const uint32_t h : handles(inputs)) {
            const auto it = inputs.find(h);
            if (it == inputs.end()) continue;
            const InputFn fn = it->second;
            fn(in, t);
        }
        // add_tick: in der Engine Einhänger der Phase Input, also je Tick, auch bei Pause und Sperre.
        if (fade_left > 0) --fade_left;
        for (const uint32_t h : handles(tick_hooks)) {
            const auto it = tick_hooks.find(h);
            if (it == tick_hooks.end()) continue;
            const TickFn fn = it->second;
            fn(t);
        }
        k.flush();
        timers.update(k, t.ticks_in_period);
        k.flush();
        if (!paused) {
            for (int p = 0; p < 5; ++p) {
                for (const uint32_t h : handles(phases)) {
                    const auto it = phases.find(h);
                    if (it == phases.end() || it->second.first != p) continue;
                    const TickFn fn = it->second.second;
                    fn(t);
                }
                k.flush();
            }
        }
        DrawTime dt;
        dt.tick = ticks;
        dt.frame = ticks;
        for (const uint32_t h : handles(draws)) {
            const auto it = draws.find(h);
            if (it == draws.end()) continue;
            const DrawFn fn = it->second;
            fn(dt);
        }
    }
    template <typename Pred>
    bool run_until(Pred pred, int limit = 900) {
        for (int i = 0; i < limit && !pred(); ++i) tick();
        return pred();
    }

    // ---------------------------------------------------------------- Abfragen
    bool mission_alive() const { return k.get(flow->mission()) != nullptr; }
    bool mission_blocked() const { return k.is_blocked(flow->mission()); }
    size_t hooks() const { return inputs.size() + phases.size() + draws.size() + tick_hooks.size(); }
    // Einsatz geladen, entsperrt, Übergang fertig.
    bool running() const { return mission_alive() && !mission_blocked() && !flow->transition() && !paused; }
    size_t count(std::string_view c) const {
        size_t n = 0;
        for (const std::string& s : calls)
            if (s == c) ++n;
        return n;
    }
    bool logged(std::string_view prefix) const {
        for (const std::string& s : log)
            if (std::string_view(s).substr(0, prefix.size()) == prefix) return true;
        return false;
    }
    // Aufrufe ab dem ersten Auftreten von first.
    Calls calls_from(std::string_view first) const {
        for (size_t i = 0; i < calls.size(); ++i)
            if (calls[i] == first) return Calls(calls.begin() + static_cast<std::ptrdiff_t>(i), calls.end());
        return {};
    }
    // Der Übergang von 0x22 hat sein Protokoll zu Ende gebracht: Welt fortgesetzt, Ton gestartet, Task weg.
    void check_first_transition_done() const {
        CHECK(count("pause:0") >= 1);
        CHECK(count("play_stream") >= 1);
        // Den Übergang kennt der Test nur aus loading_frame (ohne Level oder Szene gibt es kein Bild).
        if (!transitions_seen.empty()) CHECK(game::transition_state(k, transitions_seen.front()) == nullptr);
        CHECK(!flow->transition());
    }
};

FakeScene::FakeScene(Bench& b) : b_(b) {
    ++b_.scenes_alive;
}
FakeScene::~FakeScene() {
    --b_.scenes_alive;
    b_.calls.push_back("scene_freed");
}
int FakeScene::load_step_count() const {
    return b_.steps;
}
std::string_view FakeScene::load_step_name(int step) const {
    static const char* const names[] = {"welt", "terrain", "kamera", "rest"};
    return names[step < 3 ? step : 3];
}
Status FakeScene::load_step(int step, Diagnostics* diag) {
    b_.calls.push_back("step:" + std::to_string(step));
    if (diag) diag->push_back(Diagnostic{7, "X1", "Hinweis"});
    if (step == b_.fail_step) return Error{"Datei fehlt"};
    return Ok{};
}
void FakeScene::start() {
    b_.calls.push_back("start");
}
void FakeScene::input(const input::InputFrame&, const FrameTime&) {
    b_.calls.push_back("input");
}
void FakeScene::world_phase(int phase, const FrameTime&) {
    b_.calls.push_back("world:" + std::to_string(phase));
}
void FakeScene::draw(const DrawTime&) {
    b_.calls.push_back("draw");
}
MissionOutcome FakeScene::outcome() const {
    return b_.outcome;
}

int64_t FrontEndProbe::on_message(TaskKernel& k, Msg msg, const MsgArgs& args) {
    if (msg == Msg::Create) {
        b_.front_ends.emplace_back(args.a, args.b);
        if (b_.front_end_starts > 0) {
            --b_.front_end_starts;
            k.finish(id(), game::kFrontEndStartMission);
        }
    }
    return 0;
}

bool has_prefix(const std::string& s, std::string_view p) {
    return std::string_view(s).substr(0, p.size()) == p;
}

}  // namespace

TEST("mission: outcome_result nach 0x924 in fn_4edb00") {
    CHECK_EQ(mission::outcome_result(MissionOutcome::LieutenantDead), int64_t{3});
    CHECK_EQ(mission::outcome_result(MissionOutcome::Running), int64_t{-1});
    CHECK_EQ(mission::outcome_result(MissionOutcome::Aborted), int64_t{0});
    CHECK_EQ(mission::outcome_result(MissionOutcome::Won), int64_t{1});
    CHECK_EQ(mission::outcome_result(MissionOutcome::Lost), int64_t{2});
    CHECK_EQ(mission::outcome_result(MissionOutcome::Restart), game::kMissionRestart);
}

TEST("mission: Einsatz lädt nach dem Front End in Schritten, Sperre bis TransitionNext, dann Ticks und Bilder") {
    Bench b;
    b.start();
    REQUIRE(b.run_until([&] { return b.scenes_made == 1; }));
    // Laden synchron in Create: ein Bild vor dem ersten und nach jedem Schritt, Flag A = 3, Flag B zählt hoch.
    const Calls seq = b.calls_from("make_scene:C1M1A");
    const Calls want = {"make_scene:C1M1A", "frame 3/0", "step:0", "frame 3/1", "step:1", "frame 3/2",
                        "step:2",           "frame 3/3", "start",  "settle",    "pause:1"};
    REQUIRE(seq.size() >= want.size());
    for (size_t i = 0; i < want.size(); ++i) CHECK_EQ(seq[i], want[i]);
    CHECK_EQ(b.frames, 4);
    for (const TaskId t : b.transitions_seen) CHECK(t == b.transitions_seen.front());
    CHECK(b.transitions_seen.front());
    // Logzeilen für die Integration.
    CHECK(b.logged("Ladeschritt 1/3: welt"));
    CHECK(b.logged("Ladeschritt 3/3: kamera"));
    CHECK(b.logged("Einsatz C1M1A, terrain: [X1] Zeile 7: Hinweis"));
    CHECK(b.logged("Einsatz geladen: C1M1A, 3 Schritte, "));
    // Ende von Create: gesperrt, Welt angehalten, Einhänger da.
    CHECK(b.mission_alive());
    CHECK(b.mission_blocked());
    CHECK(b.paused);
    CHECK_EQ(b.inputs.size(), size_t{1});
    CHECK_EQ(b.phases.size(), size_t{5});
    CHECK_EQ(b.draws.size(), size_t{1});

    // Bis die Wurzel entsperrt: keine Eingabe und keine Welt-Phase an die Szene, gezeichnet wird.
    bool drew = false;
    int guard = 0;
    while (b.mission_blocked() && guard++ < 900) {
        const size_t mark = b.calls.size();
        b.tick();
        if (!b.mission_blocked()) break;  // der entsperrende Tick darf schon Welt-Phasen haben
        for (size_t i = mark; i < b.calls.size(); ++i) {
            CHECK(b.calls[i] != "input");
            CHECK(!has_prefix(b.calls[i], "world:"));
            if (b.calls[i] == "draw") drew = true;
        }
    }
    REQUIRE(!b.mission_blocked());
    CHECK(drew);
    CHECK(!b.paused);
    b.check_first_transition_done();
    CHECK(b.running());

    // Ein voller Tick: Eingabe, Welt-Phasen 0 bis 4, ein Bild.
    const size_t mark = b.calls.size();
    b.tick();
    const Calls tick(b.calls.begin() + static_cast<std::ptrdiff_t>(mark), b.calls.end());
    const Calls want_tick = {"input", "world:0", "world:1", "world:2", "world:3", "world:4", "draw"};
    CHECK_EQ(tick.size(), want_tick.size());
    for (size_t i = 0; i < tick.size() && i < want_tick.size(); ++i) CHECK_EQ(tick[i], want_tick[i]);
    CHECK(b.mission_alive());
    CHECK_EQ(b.bad_removes, 0);
}

namespace {

struct OutcomeCase {
    MissionOutcome outcome;
    int64_t result;
    std::string_view name;
};

// Einsatz bis zum Laufen bringen, Ausgang setzen, einen Tick laufen lassen: Task endet, alles abgemeldet.
void run_to_end(Bench& b, const OutcomeCase& c) {
    b.start();
    REQUIRE(b.run_until([&] { return b.running(); }));
    CHECK_EQ(b.hooks(), size_t{7});
    b.outcome = c.outcome;
    b.tick();
    CHECK(!b.mission_alive());
    CHECK_EQ(b.hooks(), size_t{0});
    CHECK_EQ(b.scenes_alive, 0);
    CHECK_EQ(b.bad_removes, 0);
    CHECK(b.logged("Einsatz beendet: C1M1A, " + std::string(c.name) + ", Ergebnis " + std::to_string(c.result)));
    CHECK(b.logged(">Exiting mission controller<"));
    CHECK(b.logged(">!Exiting mission controller<"));
}

}  // namespace

TEST("mission: Ausgang beendet den Einsatz, Wurzel antwortet nach Tabelle 3.7") {
    const OutcomeCase cases[] = {
        {MissionOutcome::Won, 1, "gewonnen"},
        {MissionOutcome::Lost, 2, "verloren"},
        {MissionOutcome::Aborted, 0, "abgebrochen"},
    };
    for (const OutcomeCase& c : cases) {
        Bench b;
        run_to_end(b, c);
        // Übergang von 4 mit dem Ergebnis; 0 und 1 mit Text "Returning To HQ" und Flags 1/1, 2 mit Stil 2.
        const TransitionState* s = game::transition_state(b.k, b.flow->transition());
        REQUIRE(s);
        CHECK_EQ(s->origin, int64_t{game::kMissionClass});
        CHECK_EQ(s->result, c.result);
        if (c.result == 2) {
            CHECK_EQ(s->style, int64_t{2});
        } else {
            CHECK_EQ(s->flag_a, int64_t{1});
            CHECK_EQ(s->flag_b, int64_t{1});
            CHECK_EQ(s->text1, "TEXT" + std::to_string(game::kReturningToHqLine));
        }
        REQUIRE(b.run_until([&] { return b.front_ends.size() == 2 && !b.flow->transition(); }));
        // Ergebnis 1: Kampagne (Stufe 3 ist nicht die letzte), sonst Hauptmenü.
        const int64_t want_mode = c.result == 1 ? game::kFrontEndCampaign : game::kFrontEndMainMenu;
        CHECK_EQ(b.front_ends[1].first, want_mode);
        CHECK_EQ(b.scenes_made, 1);
        b.check_first_transition_done();
    }
}

TEST("mission: Neustart legt über den Übergang von 0x22 einen neuen Einsatz an") {
    Bench b;
    run_to_end(b, {MissionOutcome::Restart, game::kMissionRestart, "Neustart"});
    // Wurzel: Benutzerauflösung und Übergang wie vom Front End, dann neuer Einsatz.
    const TransitionState* s = game::transition_state(b.k, b.flow->transition());
    REQUIRE(s);
    CHECK_EQ(s->origin, int64_t{game::kFrontEndClass});
    b.outcome = MissionOutcome::Running;
    REQUIRE(b.run_until([&] { return b.scenes_made == 2 && b.running(); }));
    CHECK_EQ(b.front_ends.size(), size_t{1});
    CHECK_EQ(b.hooks(), size_t{7});
    CHECK_EQ(b.count("pause:0"), size_t{2});
    CHECK_EQ(b.count("play_stream"), size_t{2});
    CHECK(!b.flow->transition());
}

namespace {

// Abbruch beim Laden: keine Szene, keine Eingabe, kein Zeichnen; Ende erst nach dem Übergang mit Ergebnis 0.
void check_abort(Bench& b, std::string_view reason) {
    CHECK(b.logged("Einsatz " + std::string(b.no_level ? "?" : "C1M1A") + " abgebrochen: " + std::string(reason)));
    CHECK_EQ(b.count("start"), size_t{0});
    CHECK_EQ(b.scenes_alive, 0);
    CHECK_EQ(b.inputs_added, 0);
    CHECK_EQ(b.draws_added, 0);
    REQUIRE(b.run_until([&] { return b.front_ends.size() == 2 && !b.flow->transition(); }));
    CHECK(!b.mission_alive());
    CHECK_EQ(b.hooks(), size_t{0});
    CHECK_EQ(b.bad_removes, 0);
    CHECK_EQ(b.front_ends[1].first, game::kFrontEndMainMenu);
    CHECK(b.logged("Einsatz beendet: " + std::string(b.no_level ? "?" : "C1M1A") + ", abgebrochen, Ergebnis 0"));
    // Bei einem Abbruch keine Zeile des Originals zum Spielerabbruch.
    CHECK(!b.logged(">[MISSIONCONTROLLER] The mission controller has been informed that the player wants to quit!"));
    b.check_first_transition_done();
}

}  // namespace

TEST("mission: Error in load_step bricht ab, nichts bleibt eingehängt") {
    Bench b;
    b.fail_step = 1;
    b.start();
    REQUIRE(b.run_until([&] { return b.scenes_made == 1; }));
    const Calls seq = b.calls_from("make_scene:C1M1A");
    const Calls want = {"make_scene:C1M1A", "frame 3/0", "step:0", "frame 3/1", "step:1", "scene_freed", "pause:1"};
    REQUIRE(seq.size() >= want.size());
    for (size_t i = 0; i < want.size(); ++i) CHECK_EQ(seq[i], want[i]);
    CHECK(b.mission_blocked());
    check_abort(b, "Ladeschritt terrain fehlgeschlagen: Datei fehlt");
}

TEST("mission: loading_frame false bricht das Laden ab") {
    Bench b;
    b.frame_fail = 2;
    b.start();
    REQUIRE(b.run_until([&] { return b.scenes_made == 1; }));
    const Calls seq = b.calls_from("make_scene:C1M1A");
    const Calls want = {"make_scene:C1M1A", "frame 3/0", "step:0", "frame 3/1", "scene_freed", "pause:1"};
    REQUIRE(seq.size() >= want.size());
    for (size_t i = 0; i < want.size(); ++i) CHECK_EQ(seq[i], want[i]);
    check_abort(b, "Programmende beim Laden");
}

TEST("mission: make_scene nullptr bricht ab") {
    Bench b;
    b.no_scene = true;
    b.start();
    REQUIRE(b.run_until([&] { return b.scenes_made == 1; }));
    CHECK_EQ(b.frames, 0);
    check_abort(b, "Szene nicht angelegt");
}

TEST("mission: ohne gewählten Level Abbruch ohne Szene") {
    Bench b;
    b.no_level = true;
    b.start();
    REQUIRE(b.run_until([&] { return b.mission_alive(); }));
    CHECK_EQ(b.scenes_made, 0);
    CHECK_EQ(b.frames, 0);
    check_abort(b, "kein Level gewählt");
}

// ---------------------------------------------------------------- Welle 6 (w6-zusammenbau)

TEST("mission: Schlussblende verzögert das Ende bis end_fade_done (Einhänger über add_tick)") {
    Bench b;
    b.with_tick = true;
    b.with_fade = true;
    b.fade_ticks = 4;
    b.start();
    REQUIRE(b.run_until([&] { return b.running(); }));
    CHECK_EQ(b.tick_hooks.size(), size_t{1});
    CHECK_EQ(b.hooks(), size_t{8});
    b.outcome = MissionOutcome::Won;
    b.tick();
    // Ausgang steht fest, Logzeilen sofort, Blende auf Schwarz in 1.0 s (0x5b7f10), Ende erst danach.
    CHECK_EQ(b.fades_started, 1);
    CHECK_NEAR(b.fade_seconds, 1.0f, 1e-6f);
    CHECK(
        b.logged(">[MISSIONCONTROLLER] A mission task has informed the mission controller that the missioned "
                 "objectives have been met! SUCCESS!! Hooray!!! :)"));
    CHECK(b.logged("Einsatz beendet: C1M1A, gewonnen, Ergebnis 1"));
    CHECK(b.mission_alive());
    // Während der Blende: Welt läuft weiter, keine Eingabe mehr an die Szene, kein zweites Ende.
    const size_t mark = b.calls.size();
    b.tick();
    bool world = false;
    for (size_t i = mark; i < b.calls.size(); ++i) {
        CHECK(b.calls[i] != "input");
        if (b.calls[i] == "world:0") world = true;
    }
    CHECK(world);
    CHECK(b.mission_alive());
    b.outcome = MissionOutcome::Lost;  // ein späterer Ausgang zählt nicht mehr
    REQUIRE(b.run_until([&] { return !b.mission_alive(); }, 20));
    CHECK_EQ(b.fades_started, 1);
    CHECK(!b.logged("Einsatz beendet: C1M1A, verloren"));
    CHECK_EQ(b.hooks(), size_t{0});
    CHECK_EQ(b.bad_removes, 0);
    const TransitionState* s = game::transition_state(b.k, b.flow->transition());
    REQUIRE(s);
    CHECK_EQ(s->origin, int64_t{game::kMissionClass});
    CHECK_EQ(s->result, int64_t{1});
}

TEST("mission: Schlussblende auch bei angehaltener Welt; ohne add_tick fragt die Eingabe") {
    {
        Bench b;
        b.with_tick = true;
        b.with_fade = true;
        b.start();
        REQUIRE(b.run_until([&] { return b.running(); }));
        b.outcome = MissionOutcome::Aborted;
        b.tick();
        REQUIRE(b.mission_alive());
        b.set_world_paused(true);  // Pausenmenü: Welt-Phasen ruhen, der Tick-Einhänger läuft
        REQUIRE(b.run_until([&] { return !b.mission_alive(); }, 20));
        CHECK(b.logged("Einsatz beendet: C1M1A, abgebrochen, Ergebnis 0"));
    }
    {
        Bench b;  // Host ohne add_tick (Vorgabe 0): die Eingabe fragt die Blende ab
        b.with_fade = true;
        b.start();
        REQUIRE(b.run_until([&] { return b.running(); }));
        CHECK_EQ(b.hooks(), size_t{7});
        b.outcome = MissionOutcome::Won;
        b.tick();
        REQUIRE(b.mission_alive());
        REQUIRE(b.run_until([&] { return !b.mission_alive(); }, 20));
        CHECK_EQ(b.hooks(), size_t{0});
    }
}

TEST("mission: LieutenantDead ergibt 3, Übergang mit Stil 1") {
    Bench b;
    run_to_end(b, {MissionOutcome::LieutenantDead, 3, "Leutnant tot"});
    CHECK(b.logged(">[MISSIONCONTROLLER] The HUD has informed the mission controller that the lieutenant has died!"));
    const TransitionState* s = game::transition_state(b.k, b.flow->transition());
    REQUIRE(s);
    CHECK_EQ(s->result, int64_t{3});
    CHECK_EQ(s->style, int64_t{1});
    REQUIRE(b.run_until([&] { return b.front_ends.size() == 2 && !b.flow->transition(); }));
    CHECK_EQ(b.front_ends[1].first, game::kFrontEndMainMenu);
}

TEST("mission: Ladetexte und Flags je Schritt wie fn_4edb00 (10 Abschnitte)") {
    Bench b;
    b.steps = 10;
    b.start();
    REQUIRE(b.run_until([&] { return b.scenes_made == 1; }));
    // ORIGINAL: Flag A = 10; nach dem ersten Abschnitt (Zug) bleibt B 0 und Text 1 gleich, danach B = 2..10.
    const Calls seq = b.calls_from("make_scene:C1M1A");
    const Calls want = {"make_scene:C1M1A", "frame 10/0", "step:0", "frame 10/0",  "step:1", "frame 10/2",
                        "step:2",           "frame 10/3", "step:3", "frame 10/4",  "step:4", "frame 10/5",
                        "step:5",           "frame 10/6", "step:6", "frame 10/7",  "step:7", "frame 10/8",
                        "step:8",           "frame 10/9", "step:9", "frame 10/10", "start"};
    REQUIRE(seq.size() >= want.size());
    for (size_t i = 0; i < want.size(); ++i) CHECK_EQ(seq[i], want[i]);
    CHECK_EQ(b.frames, 11);  // wie die 11 Aufrufe von frame_step_402410
    // Text 1: Locale 0x415 vor dem ersten Bild, dann 0x416 bis 0x41e (send_1115_to_5b191c_52c990).
    const std::vector<int> want_texts = {0x415, 0x416, 0x417, 0x418, 0x419, 0x41a, 0x41b, 0x41c, 0x41d, 0x41e};
    CHECK(b.texts == want_texts);
}

TEST("mission: Ladetexte bei anderer Zahl von Schritten auf die zehn Abschnitte umgerechnet") {
    Bench b;  // 3 Schritte
    b.start();
    REQUIRE(b.run_until([&] { return b.scenes_made == 1; }));
    const std::vector<int> want = {0x415, 0x417, 0x41a, 0x41e};
    CHECK(b.texts == want);
}

TEST("mission: Destroy schreibt die Zeilen des Originals in seiner Reihenfolge") {
    Bench b;
    run_to_end(b, {MissionOutcome::Won, 1, "gewonnen"});
    // L_4eea3c: ">Exiting mission controller<" ... ">!Exiting mission controller<", ">Purging all texture data...".
    size_t exit = b.log.size(), exited = b.log.size(), purge = b.log.size();
    for (size_t i = 0; i < b.log.size(); ++i) {
        if (b.log[i] == ">Exiting mission controller<") exit = i;
        if (b.log[i] == ">!Exiting mission controller<") exited = i;
        if (b.log[i] == ">Purging all texture data...") purge = i;
    }
    REQUIRE(purge < b.log.size());
    CHECK(exit < exited);
    CHECK(exited < purge);
}

TEST("mission: Logzeilen des Endes wie die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x5850e0), std::string(">Purging all texture data...\n"));
    CHECK_EQ(exe.cstring(0x585100), std::string(">!Exiting mission controller<\n"));
    CHECK_EQ(exe.cstring(0x5851c4), std::string(">Exiting mission controller<\n"));
    CHECK_EQ(exe.cstring(0x584ee0),
             std::string(">[MISSIONCONTROLLER] The HUD has informed the mission controller that the lieutenant has "
                         "died!"));  // in der Exe ohne Zeilenumbruch
}
