// Tests des MissionHost der Engine ohne Fenster (Paket w5-zusammenbau, app/mission_host.h): Wahl des Einsatzes aus dem
// Front End, Eingabe-Empfänger, Welt-Phasen und Zeichenebene Welt an einer echten TickRunner (wie MainLoop), eigene
// Griffe, Übergang aus der Ablaufsteuerung, Szene ohne Einhänger, Ladebildschirm des Übergangs auch in
// MainLoop::loading_frame (TickRunner::draw_loading). Seit Welle 6 (w6-zusammenbau): add_tick ohne Pause, Ladetexte,
// Schlussblende über die Blende der Wurzel, Eingabe über den Eingabe-Task Klasse 2, Ort und Schreiben eigener
// Spielstände (13.14), Zug des Einsatzes, Klickziele art:name und world:, Laufzeitzustand der Szene.
#include "test.h"

#include "app/debug_console.h"
#include "app/flow_host.h"
#include "app/front_end_host.h"
#include "app/mission_host.h"
#include "app/mission_scene.h"
#include "app/tick_runner.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/math.h"
#include "core/random.h"
#include "core/result.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/events.h"
#include "game/fade.h"
#include "game/flow.h"
#include "game/transition.h"
#include "game/units/unit.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "input/input_task.h"
#include "mission/commands.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "ui/canvas.h"
#include "ui/loading_screen.h"
#include "world/camera.h"

#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using app::DrawLayers;
using app::EngineFrontEndHost;
using app::EngineMissionHost;
using app::InputReceiver;
using app::LoadingLayer;
using app::Phase;
using app::TickRunner;

namespace {

constexpr double kStep = 1.0 / 30.0;

// Szene, die nichts tut (Attrappe der Schnittstelle mission::MissionScene).
class IdleScene final : public mission::MissionScene {
public:
    int load_step_count() const override { return 0; }
    std::string_view load_step_name(int) const override { return {}; }
    Status load_step(int, Diagnostics*) override { return Ok{}; }
    void start() override {}
    void input(const input::InputFrame&, const FrameTime&) override {}
    void world_phase(int, const FrameTime&) override {}
    void draw(const DrawTime&) override {}
    mission::MissionOutcome outcome() const override { return mission::MissionOutcome::Running; }
};

// Front End, das sich beim Anlegen merkt (Attrappe der Klasse 0x22 für die Ablaufsteuerung).
class FrontEndStub final : public Task {
public:
    explicit FrontEndStub(TaskId* out) : out_(out) {}
    int64_t on_message(TaskKernel&, Msg msg, const MsgArgs&) override {
        if (msg == Msg::Create) *out_ = id();
        return 0;
    }

private:
    TaskId* out_;
};

// Engine ohne Fenster: Front End, MissionHost und Hauptschleife (TickRunner statt MainLoop), verbunden wie in
// app::Engine (link_services).
struct Rig {
    Rig() : fs(test::temp_dir("app_mission_host")), front(fs, locale), host(front), runner(kernel, ft, mt, clock) {
        runner.configure(app::LoopConfig{});
        runner.start(0.0);
        EngineMissionHost::Links& l = host.links();
        l.levels = [] { return mission::level_table(); };
        l.add_phase = [this](Phase p, app::PhaseFn fn) { return runner.add_phase(p, std::move(fn)); };
        l.remove_phase = [this](uint32_t h) { runner.remove(h); };
        l.set_input_receiver = [this](InputReceiver r) {
            receiver = std::move(r);
            ++switches;
        };
        l.settle_clock = [this] { runner.settle(now); };
        l.loading_frame = [this] {
            runner.draw_loading(now);
            return !runner.quit_requested();
        };
        // Wie Engine::on_input: Eingabe-Phase an den Empfänger, sonst ans Front End.
        runner.add_phase(Phase::Input, [this](const FrameTime& t) {
            const input::InputFrame in = sampler.end_tick(t.seconds);
            if (receiver) {
                const InputReceiver copy = receiver;  // wie Engine::on_input: Abmelden im Rückruf setzt receiver neu
                copy(in, t);
            } else {
                ++front_end_inputs;
            }
        });
    }
    // Genau ein Tick und ein Bild je Aufruf (wie tests/app/test_engine_flow.cpp).
    void pass() {
        now = static_cast<double>(passes++) * kStep + 0.001;
        runner.pass(now);
    }

    files::FileSystem fs;
    game_data::LocaleTable locale;
    EngineFrontEndHost front;
    EngineMissionHost host;
    TaskKernel kernel;
    FrameTimers ft;
    MsTimers mt;
    FrameClock clock;
    TickRunner runner;
    input::InputSampler sampler;
    InputReceiver receiver;
    int switches = 0;
    int front_end_inputs = 0;
    double now = 0.0;
    int passes = 0;
};

std::vector<std::string> g_order;  // Zeichenebenen und Phasen in Reihenfolge des Aufrufs

}  // namespace

TEST("app: MissionHost: Wahl aus mission_selected ergibt den Eintrag der Leveltabelle") {
    Rig r;
    CHECK(r.host.selected_level() == nullptr);  // ohne Wahl: der Task endet mit Abbruch
    CHECK(!r.host.training());

    r.front.mission_selected("C1M1A", true);
    const mission::LevelEntry* e = r.host.selected_level();
    REQUIRE(e != nullptr);
    CHECK(e == &mission::level_table()[0]);
    CHECK_EQ(std::string(e->name), std::string("C1M1A"));
    CHECK(r.host.training());

    // Ohne Groß-/Kleinschreibung wie index_by_name_59647c_4f0380; Kampagne ohne Training.
    r.front.mission_selected("c1m2", false);
    e = r.host.selected_level();
    REQUIRE(e != nullptr);
    CHECK_EQ(std::string(e->name), std::string("C1M2"));
    CHECK(!r.host.training());

    r.front.mission_selected("C9M9", false);
    CHECK(r.host.selected_level() == nullptr);
    r.front.mission_selected("C1M1A", true);
    r.host.links().levels = {};
    CHECK(r.host.selected_level() == nullptr);  // ohne Leveltabelle
}

TEST("app: MissionHost: add_input schaltet den Empfänger auf den Einsatz, remove zurück") {
    Rig r;
    r.pass();
    CHECK_EQ(r.front_end_inputs, 1);
    std::vector<uint32_t> seen_a, seen_b;
    const uint32_t a =
        r.host.add_input([&](const input::InputFrame&, const FrameTime& t) { seen_a.push_back(t.tick); });
    CHECK(r.host.input_active());
    CHECK_EQ(r.switches, 1);
    const uint32_t b =
        r.host.add_input([&](const input::InputFrame&, const FrameTime& t) { seen_b.push_back(t.tick); });
    CHECK_EQ(r.switches, 1);  // schon auf dem Einsatz
    CHECK(a != 0 && b != 0 && a != b);
    CHECK_EQ(r.host.input_count(), size_t{2});

    r.pass();
    CHECK_EQ(r.front_end_inputs, 1);  // Front End bekommt nichts mehr
    REQUIRE(seen_a.size() == 1);
    REQUIRE(seen_b.size() == 1);
    CHECK_EQ(seen_a[0], r.clock.time().tick);  // FrameTime des Ticks kommt mit
    CHECK_EQ(seen_b[0], seen_a[0]);

    r.host.remove(a);
    CHECK(r.host.input_active());  // ein Eingabe-Griff lebt noch
    r.pass();
    CHECK_EQ(seen_a.size(), size_t{1});
    CHECK_EQ(seen_b.size(), size_t{2});

    r.host.remove(b);
    CHECK(!r.host.input_active());
    CHECK_EQ(r.switches, 2);
    CHECK(!r.receiver);  // leerer Empfänger: zurück auf das Front End
    r.pass();
    CHECK_EQ(r.front_end_inputs, 2);
    r.host.remove(b);  // zweimal abmelden: keine Wirkung
    CHECK_EQ(r.switches, 2);

    // Abmelden im eigenen Rückruf (Einsatz endet mitten in der Eingabe).
    uint32_t self = 0;
    int calls = 0;
    self = r.host.add_input([&](const input::InputFrame&, const FrameTime&) {
        ++calls;
        r.host.remove(self);
    });
    r.pass();
    r.pass();
    CHECK_EQ(calls, 1);
    CHECK(!r.host.input_active());
    CHECK_EQ(r.host.input_count(), size_t{0});
}

TEST("app: MissionHost: Welt-Phasen landen in Phase::WorldA + phase, eigene Griffe") {
    Rig r;
    g_order.clear();
    static const char* const kNames[] = {"A", "B", "C", "D", "E"};
    for (int p = 0; p < 5; ++p) {
        const char* name = kNames[p];
        r.runner.add_phase(static_cast<Phase>(static_cast<int>(Phase::WorldA) + p),
                           [name](const FrameTime&) { g_order.push_back(name); });
    }
    const uint32_t h = r.host.add_world_phase(2, [](const FrameTime&) { g_order.push_back("Einsatz"); });
    REQUIRE(h != 0);
    CHECK_EQ(r.host.phase_count(), size_t{1});
    CHECK_EQ(r.host.add_world_phase(5, [](const FrameTime&) {}), uint32_t{0});
    CHECK_EQ(r.host.add_world_phase(-1, [](const FrameTime&) {}), uint32_t{0});

    r.pass();
    const std::vector<std::string> want = {"A", "B", "C", "Einsatz", "D", "E"};
    CHECK(g_order == want);

    // Pause der Welt: keine Welt-Phasen.
    r.host.links().set_world_paused = [&](bool p) { r.runner.set_world_paused(p); };
    r.host.set_world_paused(true);
    g_order.clear();
    r.pass();
    CHECK(g_order.empty());
    r.host.set_world_paused(false);

    // Griffe des Hosts sind eigene Nummern: remove eines Eingabe-Griffs trifft nie einen Einhänger der Schleife mit
    // derselben Nummer.
    const uint32_t in = r.host.add_input([](const input::InputFrame&, const FrameTime&) {});
    r.host.remove(in);
    g_order.clear();
    r.pass();
    CHECK(g_order == want);  // alle Einhänger der Schleife leben noch

    r.host.remove(h);
    CHECK_EQ(r.host.phase_count(), size_t{0});
    g_order.clear();
    r.pass();
    const std::vector<std::string> without = {"A", "B", "C", "D", "E"};
    CHECK(g_order == without);
}

TEST("app: Zeichenebene Welt vor der Oberfläche, auch beim Laden (loading_frame)") {
    Rig r;
    g_order.clear();
    DrawLayers layers;
    layers.begin_frame = [](const DrawTime&) { g_order.push_back("begin"); };
    layers.world = [&r](const DrawTime& t) { r.host.draw_world(t); };
    layers.surface = [](const DrawTime&) { g_order.push_back("Oberfläche"); };
    layers.loading = [](const DrawTime&) { g_order.push_back("Ladebildschirm"); };
    layers.fade = [](const DrawTime&) { g_order.push_back("Blende"); };
    layers.cursor = [](const DrawTime&) { g_order.push_back("Zeiger"); };
    layers.end_frame = [](const DrawTime&) { g_order.push_back("end"); };
    const std::vector<uint32_t> handles =
        app::add_draw_layers([&r](app::DrawFn fn) { return r.runner.add_draw(std::move(fn)); }, layers);
    CHECK_EQ(handles.size(), size_t{7});  // shot und scripted leer: nicht eingehängt

    // Der Einsatz meldet seinen Zeichner erst nach dem Einhängen der Ebenen an; er läuft trotzdem in der Ebene Welt.
    float alpha_seen = -1.0f;
    const uint32_t d = r.host.add_draw([&](const DrawTime& t) {
        g_order.push_back("Welt");
        alpha_seen = t.alpha;
    });
    CHECK_EQ(r.host.draw_count(), size_t{1});
    r.pass();
    const std::vector<std::string> want = {"begin", "Welt", "Oberfläche", "Ladebildschirm", "Blende", "Zeiger", "end"};
    CHECK(g_order == want);

    // MainLoop::loading_frame (frame_step_402410): dieselben Ebenen mit alpha 1, über den Einhänger des Hosts.
    g_order.clear();
    CHECK(r.host.loading_frame());
    CHECK(g_order == want);
    CHECK_NEAR(alpha_seen, 1.0f, 1e-6f);

    r.host.remove(d);
    g_order.clear();
    r.pass();
    const std::vector<std::string> without = {"begin", "Oberfläche", "Ladebildschirm", "Blende", "Zeiger", "end"};
    CHECK(g_order == without);
}

TEST("app: MissionHost ohne Einhänger: Szene nullptr, Übergang ungültig, loading_frame weiter") {
    const files::FileSystem fs(test::temp_dir("app_mission_host_bare"));
    const game_data::LocaleTable locale;
    EngineFrontEndHost front(fs, locale);
    EngineMissionHost host(front);
    const mission::LevelEntry& c1m1a = mission::level_table()[0];
    CHECK(host.make_scene(c1m1a) == nullptr);  // Szene steckt erst die Integration von Welle 5 ein
    CHECK(!host.transition());
    CHECK(host.loading_frame());
    host.settle_clock();
    host.set_world_paused(true);
    host.log_line("Zeile ohne Einhänger");
    host.checkpoint("MISSION: probe");
    // Welt-Phase und Eingabe ohne Schleife: Griffe gibt es trotzdem, remove wirkt.
    const uint32_t p = host.add_world_phase(0, [](const FrameTime&) {});
    const uint32_t i = host.add_input([](const input::InputFrame&, const FrameTime&) {});
    CHECK(p != 0 && i != 0);
    CHECK(host.input_active());
    host.remove(i);
    host.remove(p);
    CHECK(!host.input_active());
    CHECK_EQ(host.phase_count(), size_t{0});

    // Mit Einhänger: die Szene der Integration.
    std::string asked;
    host.links().make_scene = [&](const mission::LevelEntry& l) -> std::unique_ptr<mission::MissionScene> {
        asked = std::string(l.name);
        return std::make_unique<IdleScene>();
    };
    CHECK(host.make_scene(c1m1a) != nullptr);
    CHECK_EQ(asked, std::string("C1M1A"));
}

TEST("app: MissionHost: Übergang aus der Ablaufsteuerung, Ladebildschirm solange er lebt") {
    Rig r;
    app::EngineFlowHost flow_host;  // ohne Einhänger (Anzeige, Ton): die Wurzel läuft trotzdem
    game::Flow flow(r.kernel, r.ft, r.clock, flow_host);
    TaskId fe;
    r.kernel.register_class(
        game::kFrontEndClass, [&fe]() { return std::make_unique<FrontEndStub>(&fe); }, "FrontEndStub");
    flow.register_classes();
    REQUIRE(static_cast<bool>(flow.start()));
    r.kernel.flush();
    REQUIRE(static_cast<bool>(fe));
    r.host.links().transition = [&flow] { return flow.transition(); };
    CHECK(!r.host.transition());

    // LaunchTeam: das Front End endet mit kFrontEndStartMission, die Wurzel legt den Übergang 0x3b an.
    r.kernel.finish(fe, game::kFrontEndStartMission);
    r.kernel.flush();
    const TaskId t = r.host.transition();
    REQUIRE(static_cast<bool>(t));
    CHECK(t == flow.transition());
    REQUIRE(game::transition_state(r.kernel, t) != nullptr);

    // Ladebildschirm als Ebene (ohne Spieldateien fehlen die Rahmen, das schwarze Viereck kommt trotzdem).
    LoadingLayer layer(r.fs, [](std::string_view) { return ui::TextureId{1}; });
    ui::RecordingCanvas canvas;
    int shown = 0, frames = 0;
    DrawLayers layers;
    layers.loading = [&](const DrawTime&) {
        ++frames;
        if (!layer.update(game::transition_state(r.kernel, r.host.transition()), r.host.transition(), nullptr)) return;
        ++shown;
        canvas.clear();
        layer.draw(canvas, 640, 480);
    };
    app::add_draw_layers([&r](app::DrawFn fn) { return r.runner.add_draw(std::move(fn)); }, layers);

    // Fortschritt wie der Einsatz beim Laden: TransitionFlagA = Schritte, TransitionFlagB = erledigt.
    game::transition_swap_flag_a(r.kernel, t, 4);
    game::transition_swap_flag_b(r.kernel, t, 1);
    CHECK(r.host.loading_frame());  // Bild beim Laden zeigt den Ladebildschirm
    CHECK_EQ(shown, 1);
    REQUIRE(layer.screen() != nullptr);
    CHECK_NEAR(layer.screen()->progress(), 0.25f, 1e-6f);
    REQUIRE(!canvas.quads().empty());
    CHECK(canvas.quads()[0].colour == 0xff000000u);  // 0x52c760: schwarz über die ganze Fläche
    CHECK(canvas.quads()[0].dst == ui::RectF::xywh(0, 0, 640, 480));

    // Einblende, TransitionShown (Klasse 4 fehlt: kein Einsatz), Ausblende, Ende des Übergangs.
    for (int i = 0; i < 90 && r.host.transition(); ++i) r.pass();
    CHECK(!r.host.transition());
    CHECK(shown > 20);  // 2 x 14 Ticks der Blenden
    const int before = shown;
    r.pass();
    CHECK_EQ(shown, before);
    CHECK(!layer.active());
    CHECK(frames > shown);
    flow.shutdown();  // Wurzel vor der Ablaufsteuerung abbauen (sie hält eine Referenz darauf)
    r.kernel.flush();
}

TEST("app: Ladebildschirm auf größerer Anzeige gestreckt (Anzeige / 640, / 480)") {
    ui::RecordingCanvas rec;
    app::ScaledCanvas c(rec, 1.25f, 1.6f);
    c.quad(ui::TextureId{3}, ui::RectF::xywh(8, 10, 32, 20), ui::RectF{0, 0, 0.5f, 1}, 0x80ffffffu);
    c.quad_rotated(ui::TextureId{3}, ui::RectF::xywh(0, 0, 4, 4), ui::RectF{0, 0, 1, 1}, 0xffffffffu, 0.5f, 2, 5);
    c.push_clip(ui::RectF::xywh(0, 0, 640, 480));
    c.set_layer(300);
    c.pop_clip();
    const std::vector<ui::DrawCall>& calls = rec.calls();
    REQUIRE(calls.size() == 5);
    CHECK(calls[0].dst == (ui::RectF{10, 16, 50, 48}));
    CHECK(calls[0].uv == (ui::RectF{0, 0, 0.5f, 1}));  // UV und Farbe bleiben
    CHECK(calls[0].colour == 0x80ffffffu);
    CHECK_NEAR(calls[1].pivot_x, 2.5f, 1e-6f);
    CHECK_NEAR(calls[1].pivot_y, 8.0f, 1e-6f);
    CHECK_NEAR(calls[1].angle, 0.5f, 1e-6f);
    CHECK(calls[2].dst == (ui::RectF{0, 0, 800, 768}));
    CHECK_EQ(calls[3].layer, 300);
    CHECK(rec.clip_depth() == 0);
}

TEST("app: Ladebildschirm mit den Rahmen der Installation (load_1, load_bar)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::map<std::string, ui::TextureId> ids;
    LoadingLayer layer(fs, [&ids](std::string_view path) {
        const auto [it, added] = ids.emplace(std::string(path), static_cast<ui::TextureId>(ids.size() + 1));
        return it->second;
    });
    game::TransitionState s;
    s.flag_a = 2;
    s.flag_b = 1;
    REQUIRE(layer.update(&s, TaskId{1, 1}, nullptr));
    REQUIRE(layer.screen() != nullptr);
    REQUIRE(layer.screen()->frame(0) != nullptr);                     // load_1
    REQUIRE(layer.screen()->frame(ui::kLoadingBarFrame) != nullptr);  // load_bar
    ui::RecordingCanvas a;
    layer.draw(a, 640, 480);
    const std::vector<ui::DrawCall> qa = a.quads();
    REQUIRE(qa.size() > 2);  // schwarz, Bilder von load_1, Balken
    CHECK(qa[0].dst == ui::RectF::xywh(0, 0, 640, 480));
    CHECK(!ids.empty());

    // Auf 800x600 gestreckt: dieselben Aufrufe, Lagen mal 1,25.
    ui::RecordingCanvas b;
    layer.draw(b, 800, 600);
    const std::vector<ui::DrawCall> qb = b.quads();
    REQUIRE(qb.size() == qa.size());
    CHECK(qb[0].dst == ui::RectF::xywh(0, 0, 800, 600));
    for (size_t i = 0; i < qa.size(); ++i) {
        CHECK_NEAR(qb[i].dst.x0, qa[i].dst.x0 * 1.25f, 1e-3f);
        CHECK_NEAR(qb[i].dst.y1, qa[i].dst.y1 * 1.25f, 1e-3f);
        CHECK(qb[i].texture == qa[i].texture);
    }

    // Derselbe Übergang: kein Neubau; ein anderer: neu gebaut; keiner: frei.
    const ui::LoadingScreen* first = layer.screen();
    REQUIRE(layer.update(&s, TaskId{1, 1}, nullptr));
    CHECK(layer.screen() == first);
    s.flag_b = 2;
    REQUIRE(layer.update(&s, TaskId{2, 1}, nullptr));
    CHECK_NEAR(layer.screen()->progress(), 1.0f, 1e-6f);
    CHECK(!layer.update(nullptr, TaskId{}, nullptr));
    CHECK(!layer.active());
}

// ---------------------------------------------------------------- Welle 6 (w6-zusammenbau)

namespace {

// Rig mit Ablaufsteuerung: Wurzel, Blende, Übergang und Eingabe-Task Klasse 2 am selben Kern; der Host bekommt Kern,
// Blende, Übergang, Locale und Eingabe-Task wie in app::Engine::link_services.
struct FlowRig : Rig {
    FlowRig() : flow(kernel, ft, clock, flow_host) {
        kernel.register_class(
            game::kFrontEndClass, [this]() { return std::make_unique<FrontEndStub>(&fe); }, "FrontEndStub");
        input::register_input_task_class(kernel);
        flow.register_classes();
        REQUIRE(static_cast<bool>(flow.start()));
        kernel.flush();
        locale.set_line(0x415, "Lade 415");
        locale.set_line(0x416, "Lade 416");
        EngineMissionHost::Links& l = host.links();
        l.kernel = &kernel;
        l.transition = [this] { return flow.transition(); };
        l.fade = [this] { return flow.fade(); };
        l.locale_text = [this](int line) { return std::string(locale.line(line)); };
        l.input_task = [this]() { return input::find_input_task(kernel, flow.input_task()); };
        l.sampler = &sampler;
        l.display_size = [](int& w, int& h) {
            w = 800;
            h = 600;
        };
    }
    ~FlowRig() {
        flow.shutdown();  // Wurzel vor der Ablaufsteuerung abbauen (sie hält eine Referenz darauf)
        kernel.flush();
    }
    app::EngineFlowHost flow_host;  // ohne Einhänger (Anzeige, Ton): die Wurzel läuft trotzdem
    game::Flow flow;
    TaskId fe;
};

}  // namespace

TEST("app: MissionHost add_tick läuft in jedem Tick, auch bei Pause der Welt") {
    Rig r;
    r.host.links().set_world_paused = [&](bool p) { r.runner.set_world_paused(p); };
    std::vector<std::string> order;
    r.runner.add_phase(Phase::WorldA, [&](const FrameTime&) { order.push_back("A"); });
    const uint32_t in = r.host.add_input([&](const input::InputFrame&, const FrameTime&) { order.push_back("in"); });
    const uint32_t tk = r.host.add_tick([&](const FrameTime&) { order.push_back("tick"); });
    REQUIRE(tk != 0);
    CHECK_EQ(r.host.tick_count(), size_t{1});
    CHECK_EQ(r.host.phase_count(), size_t{0});
    r.pass();
    const std::vector<std::string> want = {"in", "tick", "A"};  // nach der Eingabe, vor der Welt
    CHECK(order == want);

    r.host.set_world_paused(true);
    order.clear();
    r.pass();
    r.pass();
    const std::vector<std::string> paused = {"in", "tick", "in", "tick"};
    CHECK(order == paused);

    r.host.remove(tk);
    CHECK_EQ(r.host.tick_count(), size_t{0});
    order.clear();
    r.pass();
    CHECK(order == std::vector<std::string>{"in"});
    r.host.remove(in);

    // Ohne Schleife: Griff trotzdem, remove wirkt.
    const files::FileSystem fs(test::temp_dir("app_mission_host_tick"));
    const game_data::LocaleTable locale;
    EngineFrontEndHost front(fs, locale);
    EngineMissionHost bare(front);
    const uint32_t h = bare.add_tick([](const FrameTime&) {});
    CHECK(h != 0);
    bare.remove(h);
    CHECK_EQ(bare.tick_count(), size_t{0});
}

TEST("app: MissionHost Ladetexte über Text 1 des Übergangs (Locale 0x415 bis 0x41e)") {
    FlowRig r;
    r.host.set_loading_text(0x415);  // ohne Übergang: nur gemerkt
    CHECK_EQ(r.host.loading_text_line(), 0x415);
    r.kernel.finish(r.fe, game::kFrontEndStartMission);
    r.kernel.flush();
    const TaskId t = r.host.transition();
    REQUIRE(static_cast<bool>(t));
    r.host.set_loading_text(0x416);
    const game::TransitionState* s = game::transition_state(r.kernel, t);
    REQUIRE(s != nullptr);
    CHECK_EQ(s->text1, std::string("Lade 416"));
    CHECK_EQ(s->text_arg, int64_t{-1});  // Farbe -1 wie send_1115_to_5b191c_52c990 in fn_4edb00
    r.host.set_loading_text(0x41e);      // Zeile ohne Text: leer
    CHECK(s->text1.empty());
    CHECK_EQ(r.host.loading_text_line(), 0x41e);
}

TEST("app: MissionHost Schlussblende über die Blende der Wurzel") {
    FlowRig r;
    CHECK(r.host.end_fade_done());  // ohne Blende nichts zu warten
    // Bild sichtbar wie nach TransitionNext der Wurzel (Blende auf 1.0 in 0,4 s), dann auf Schwarz in 1.0 s.
    game::fade_start(r.kernel, r.flow.fade(), TaskId{}, 0, 0, 1.0f, game::kTransitionFadeSeconds);
    for (int i = 0; i < 30; ++i) r.pass();
    REQUIRE(r.flow.fade_state() != nullptr);
    REQUIRE(r.flow.fade_state()->value == 1.0f);
    REQUIRE(r.host.begin_end_fade(1.0f));
    CHECK(!r.host.end_fade_done());
    CHECK(r.host.end_fade_running());
    int ticks = 0;
    while (!r.host.end_fade_done() && ticks < 120) {
        r.pass();
        ++ticks;
    }
    CHECK(r.host.end_fade_done());
    CHECK(ticks >= 30 && ticks <= 32);  // 1.0 s bei 30 Ticks, festgestellt im Tick danach (game/fade.h)
    const game::FadeState* f = r.flow.fade_state();
    REQUIRE(f != nullptr);
    CHECK_NEAR(f->value, 0.0f, 1e-6f);

    // Ohne Kern oder Blende: false, der Task endet sofort (Vorgabe des Headers).
    r.host.links().fade = {};
    CHECK(!r.host.begin_end_fade(1.0f));
}

TEST("app: MissionHost Eingabe im Einsatz über den Eingabe-Task Klasse 2 (Sperre, Cursorbereich)") {
    FlowRig r;
    input::InputTask* task = input::find_input_task(r.kernel, r.flow.input_task());
    REQUIRE(task != nullptr);
    CHECK(task->enabled());  // Create: swap_5b1cd4_47a540(1)
    int got = 0, ticks = 0;
    uint64_t seen_tick = 0;
    const uint32_t in = r.host.add_input([&](const input::InputFrame&, const FrameTime& t) {
        ++got;
        seen_tick = t.tick;
    });
    const uint32_t tk = r.host.add_tick([&](const FrameTime&) { ++ticks; });
    CHECK(task->has_receiver());  // send_15_479fc0: Empfänger ist der Einsatz
    r.pass();
    CHECK_EQ(got, 1);
    CHECK_EQ(seen_tick, r.clock.time().tick);  // FrameTime des Ticks kommt durch den Task
    // Cursorbereich folgt der Anzeige (0x5b1cd0, L_479717).
    CHECK_EQ(r.sampler.cursor_area().w, 800);
    CHECK_EQ(r.sampler.cursor_area().h, 600);

    // Sperre wie set_input_locked_52cfe0(0) bei Skriptfahrten der Kamera: nichts kommt an, der Tick läuft.
    CHECK(r.host.set_input_enabled(false));
    CHECK(!r.host.input_enabled());
    r.pass();
    r.pass();
    CHECK_EQ(got, 1);
    CHECK_EQ(ticks, 3);
    CHECK(!r.host.set_input_enabled(true));
    r.pass();
    CHECK_EQ(got, 2);

    // Letzter Eingabe-Griff weg: Empfänger des Tasks frei, Eingabe frei, Engine zurück aufs Front End.
    r.host.set_input_enabled(false);
    r.host.remove(in);
    CHECK(!task->has_receiver());
    CHECK(task->enabled());
    CHECK(!r.receiver);
    r.host.remove(tk);

    // Ohne Task: direkt an den Einsatz.
    r.host.links().input_task = {};
    int direct = 0;
    const uint32_t d = r.host.add_input([&](const input::InputFrame&, const FrameTime&) { ++direct; });
    r.pass();
    CHECK_EQ(direct, 1);
    CHECK(r.host.input_enabled());
    r.host.remove(d);
}

TEST("app: Ort der eigenen Spielstände nach 13.14") {
    using app::choose_save_root;
    using app::SavePlace;
    int asked = 0;
    const auto yes = [&](const std::string&) {
        ++asked;
        return true;
    };
    const auto no = [&](const std::string&) {
        ++asked;
        return false;
    };
    // --settings: daneben, der Spielordner wird nicht einmal geprüft (Prüfläufe schreiben dort nie).
    auto a = choose_save_root("D:/Spiel", "C:/Users/x/AppData/Roaming/restta", "C:/Temp/lauf/", yes);
    CHECK(a.place == SavePlace::SettingsDir);
    CHECK_EQ(a.dir, std::string("C:/Temp/lauf/"));
    CHECK_EQ(asked, 0);
    auto b = choose_save_root("D:/Spiel", "C:/u", "", yes);
    CHECK(b.place == SavePlace::GameDir);
    CHECK_EQ(b.dir, std::string("D:/Spiel"));
    CHECK_EQ(asked, 1);
    auto c = choose_save_root("D:/Spiel", "C:/u", "", no);
    CHECK(c.place == SavePlace::UserDir);
    CHECK_EQ(c.dir, std::string("C:/u"));
    auto d = choose_save_root("D:/Spiel", "", "", no);  // kein Benutzerordner bekannt
    CHECK(d.place == SavePlace::GameDir);

    CHECK(app::valid_platoon_file_name("training.plt"));
    CHECK(app::valid_platoon_file_name("sg3.plt"));
    for (const std::string_view bad : {"", ".", "..", "../x.plt", "a/b.plt", "a\\b.plt", "C:x.plt", "x..plt"})
        CHECK(!app::valid_platoon_file_name(bad));
}

TEST("app: write_platoon schreibt nach platoons/ unter der Wurzel der eigenen Stände") {
    const std::string game = test::temp_dir("app_wp_spiel");
    const std::string own = test::temp_dir("app_wp_eigen");
    files::FileSystem fs(own);  // wie die Engine: eigene Stände zuerst, dann der Spielordner
    fs.add_root(game);
    const game_data::LocaleTable locale;
    EngineFrontEndHost front(fs, locale);
    int changed = 0;
    front.links().files_changed = [&] {
        ++changed;
        fs.clear_cache();
    };
    game_data::PlatoonFile p;
    p.save_name = "Probe";
    p.current_level = "C1M1A";
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, "Thu Dec  3 12:00:00 2026\n");
    REQUIRE(!bytes.empty());

    CHECK(!front.write_platoon("training.plt", bytes));  // ohne Wurzel
    front.set_save_root(app::SaveRoot{own, app::SavePlace::SettingsDir});
    CHECK(!front.write_platoon("../training.plt", bytes));
    CHECK(!front.write_platoon("training.plt", {}));
    CHECK_EQ(changed, 0);
    REQUIRE(front.write_platoon("training.plt", bytes));
    CHECK_EQ(changed, 1);
    // Geschrieben unter der eigenen Wurzel, nie im Spielordner.
    CHECK(files::FileSystem(own).exists("platoons/training.plt"));
    CHECK(!files::FileSystem(game).exists("platoons/training.plt"));
    auto back = game_data::load_platoon(fs, game_data::kSlotTraining);
    REQUIRE(back.ok());
    CHECK_EQ(back->save_name, std::string("Probe"));
    // Über die Schnittstelle des Front Ends (ui/frontend/front_end.h).
    ui::frontend::FrontEndHost& as_host = front;
    CHECK(as_host.write_platoon("sg1.plt", bytes));
    CHECK(files::FileSystem(own).exists("platoons/sg1.plt"));
}

TEST("app: Zug des Einsatzes: training.plt bzw. Vorlage 0, sonst inplay.plt; eigene Stände zuerst") {
    const std::string game = test::temp_dir("app_zug_spiel");
    const std::string own = test::temp_dir("app_zug_eigen");
    CHECK_EQ(app::mission_platoon_slot(true), game_data::kSlotTraining);
    CHECK_EQ(app::mission_platoon_slot(false), game_data::kSlotInPlay);
    game_data::PlatoonFile camp;
    camp.save_name = "Kampagne";
    camp.current_level = "C2M3";
    REQUIRE(files::FileSystem(game).write_all(game_data::platoon_path(game_data::kSlotInPlay),
                                              game_data::write_platoon(camp, "Thu Dec  3 12:00:00 2026\n")));
    files::FileSystem fs(own);
    fs.add_root(game);
    int presets = 0;
    const auto preset = [&]() -> Result<game_data::PlatoonFile> {
        ++presets;
        game_data::PlatoonFile p;
        p.save_name = "Vorlage";
        return p;
    };

    auto c = app::load_mission_platoon(fs, false, preset);
    REQUIRE(c.ok());
    CHECK_EQ(c->file.save_name, std::string("Kampagne"));
    CHECK(!c->from_preset);
    CHECK_EQ(c->source, std::string("platoons/inplay.plt"));

    auto t = app::load_mission_platoon(fs, true, preset);  // training.plt fehlt: Vorlage 0
    REQUIRE(t.ok());
    CHECK(t->from_preset);
    CHECK_EQ(t->file.save_name, std::string("Vorlage"));
    CHECK_EQ(presets, 1);

    // Eigener Stand liegt vor dem des Spielordners.
    game_data::PlatoonFile mine = camp;
    mine.save_name = "Eigen";
    REQUIRE(files::FileSystem(own).write_all(game_data::platoon_path(game_data::kSlotInPlay),
                                             game_data::write_platoon(mine, "Thu Dec  3 12:00:00 2026\n")));
    fs.clear_cache();
    auto e = app::load_mission_platoon(fs, false, preset);
    REQUIRE(e.ok());
    CHECK_EQ(e->file.save_name, std::string("Eigen"));

    // Kampagne ohne inplay.plt: Fehler (keine Vorlage außerhalb des Trainings).
    const files::FileSystem empty(test::temp_dir("app_zug_leer"));
    CHECK(!app::load_mission_platoon(empty, false, preset).ok());
    CHECK(!app::load_mission_platoon(empty, true, {}).ok());
    CHECK_EQ(presets, 1);
}

TEST("app: Klickziele art:name über ein eigenes Register (click, drag, waitfor ui)") {
    debug::Registry reg;
    reg.add_target("unit", "unit:LABEL|ID",
                   [](std::string_view name, std::string& error) -> std::optional<debug::Point> {
                       if (name == "Reid") return debug::Point{100, 200};
                       if (name == "Fern") return debug::Point{900, 10};
                       error = "keine Einheit " + std::string(name);
                       return std::nullopt;
                   });
    const app::TargetPoint a = app::resolve_target_point(reg, "unit:Reid", 640, 480);
    CHECK(a.target);
    CHECK(a.ok);
    CHECK_EQ(a.x, 100);
    CHECK_EQ(a.y, 200);
    const app::TargetPoint b = app::resolve_target_point(reg, "UNIT:Bug", 640, 480);
    CHECK(b.target);
    CHECK(!b.ok);
    CHECK(b.error.find("keine Einheit Bug") != std::string::npos);
    const app::TargetPoint c = app::resolve_target_point(reg, "unit:Fern", 640, 480);  // nur Bildschirmpunkte (13.13)
    CHECK(c.target);
    CHECK(!c.ok);
    // Keine Klickziele dieser Form: der Aufrufer versucht X,Y und Namen.
    for (const std::string_view other : {"Training", "320,240", "world:1,2", "0x93"}) {
        const app::TargetPoint d = app::resolve_target_point(reg, other, 640, 480);
        CHECK(!d.target);
        CHECK(d.error.empty());
    }
}

TEST("app: Klickziel world: Weltpunkt zum Bildschirmpunkt der zuletzt gezeichneten Ansicht") {
    // Ansicht von Hand: Welt gleich Sichtraum (Blick entlang -z), Mitte 320,240, Maßstab 100 (render/projection.h).
    world::CameraView cv;
    cv.width = 640;
    cv.height = 480;
    cv.view.near_z = 1.0f;
    cv.view.far_z = 1200.0f;
    cv.view.depth_min = 0.2f;
    cv.view.depth_max = 0.9999f;
    cv.view.scale_x = 100.0f;
    cv.view.scale_y = -100.0f;
    cv.view.center_x = 320.0f;
    cv.view.center_y = 240.0f;
    std::string error;
    auto mid = app::world_to_screen(cv, vec3{0.0f, 0.0f, -10.0f}, error);
    REQUIRE(mid.has_value());
    CHECK(*mid == (debug::Point{320, 240}));  // geradeaus: Mitte der Fläche (Konvention world/camera.h)
    auto right_up = app::world_to_screen(cv, vec3{1.0f, 1.0f, -10.0f}, error);
    REQUIRE(right_up.has_value());
    CHECK(*right_up == (debug::Point{330, 230}));  // x rechts, y oben im Sichtraum, y unten auf dem Bildschirm
    CHECK(!app::world_to_screen(cv, vec3{0.0f, 0.0f, 5.0f}, error).has_value());      // hinter der Kamera
    CHECK(!app::world_to_screen(cv, vec3{0.0f, 0.0f, -0.5f}, error).has_value());     // vor der nahen Ebene
    CHECK(!app::world_to_screen(cv, vec3{100.0f, 0.0f, -10.0f}, error).has_value());  // außerhalb
    CHECK(error.find("außerhalb") != std::string::npos);
    // Verschobene Kamera: world_to_view bildet die Welt ab.
    cv.world_to_view = mat4::translate(vec3{-5.0f, 0.0f, 0.0f});
    auto moved = app::world_to_screen(cv, vec3{5.0f, 0.0f, -10.0f}, error);
    REQUIRE(moved.has_value());
    CHECK(*moved == (debug::Point{320, 240}));

    // "X,Y[,Z]" in m; ohne Z die Bodenhöhe.
    const app::GroundQuery ground = [](float x, float) -> std::optional<float> {
        if (x < 0.0f) return std::nullopt;
        return 7.5f;
    };
    auto p = app::parse_world_point("290.2,153.7", ground, error);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->x, 290.2f, 1e-4f);
    CHECK_NEAR(p->z, 7.5f, 1e-6f);
    auto q = app::parse_world_point("1,2,3", ground, error);
    REQUIRE(q.has_value());
    CHECK_NEAR(q->z, 3.0f, 1e-6f);
    CHECK(!app::parse_world_point("-1,2", ground, error).has_value());  // außerhalb der Karte
    CHECK(!app::parse_world_point("1,2", {}, error).has_value());
    CHECK(!app::parse_world_point("1", ground, error).has_value());
    CHECK(!app::parse_world_point("1,x", ground, error).has_value());
    CHECK(!app::parse_world_point("1,2,3,4", ground, error).has_value());
}

TEST("app: Laufzeitzustand des Einsatzes: Saat, Ereignisse je Tick, Phasen, Befehle, Ausgang") {
    app::MissionRuntime rt("C1M1A", 1);
    CHECK_EQ(rt.seed(), uint32_t{1});
    CHECK_EQ(rt.status.level, std::string("C1M1A"));
    MsvcRand same(1);
    CHECK_EQ(rt.rng.next(), same.next());  // Zufall wie srand(1)

    // Phasen in Reihenfolge des Anmeldens, Abmelden aus dem Einhänger heraus.
    std::vector<std::string> order;
    uint32_t self = 0;
    rt.add(app::MissionStage::A, [&](const FrameTime&) { order.push_back("A1"); });
    self = rt.add(app::MissionStage::A, [&](const FrameTime&) {
        order.push_back("A2");
        rt.remove(self);
    });
    rt.add(app::MissionStage::D, [&](const FrameTime&) { order.push_back("D"); });
    CHECK_EQ(rt.count(app::MissionStage::A), size_t{2});
    FrameTime t;
    for (int s = 0; s < app::kMissionStageCount; ++s) rt.run(static_cast<app::MissionStage>(s), t);
    CHECK(order == (std::vector<std::string>{"A1", "A2", "D"}));
    CHECK_EQ(rt.count(app::MissionStage::A), size_t{1});

    // EventQueue::begin_tick einmal je Tick; Ereignisse leben zwei Ticks.
    rt.begin_tick(1);
    rt.events.push(game::EventKind::CameraRotated);
    rt.begin_tick(1);  // zweiter Aufruf im selben Tick ohne Wirkung
    rt.begin_tick(2);
    CHECK_EQ(rt.events.events().size(), size_t{1});
    rt.begin_tick(3);
    CHECK(rt.events.events().empty());
    CHECK_EQ(rt.tick(), uint64_t{3});

    // Befehle über den DirectCommandSink der Szene; Strike-Team-Mitte für die Startpose.
    CHECK(!app::strike_team_centre(rt.units).has_value());
    game::units::Unit u;
    u.platoon_slot = 0;
    u.place(vec3{10.0f, 20.0f, 1.0f}, 0.0f);
    const game::units::UnitId a = rt.units.add(u);
    u.platoon_slot = 1;
    u.place(vec3{14.0f, 24.0f, 3.0f}, 0.0f);
    rt.units.add(u);
    game::units::Unit bug;
    bug.side = game::units::Side::Computer;
    bug.place(vec3{100.0f, 100.0f, 0.0f}, 0.0f);
    rt.units.add(bug);
    const auto centre = app::strike_team_centre(rt.units);
    REQUIRE(centre.has_value());
    CHECK_NEAR(centre->x, 12.0f, 1e-5f);
    CHECK_NEAR(centre->y, 22.0f, 1e-5f);
    REQUIRE(rt.units.select(a));
    mission::Command cmd;
    cmd.kind = mission::CommandKind::Move;
    cmd.point = vec3{50.0f, 60.0f, 0.0f};
    rt.commands.issue(cmd);
    CHECK_EQ(rt.commands.last_count(), 1);
    CHECK(rt.units.find(a)->order.kind == game::units::OrderKind::Move);
    CHECK_EQ(rt.events.events().back().kind, game::EventKind::OrderIssued);

    CHECK(rt.outcome() == mission::MissionOutcome::Running);
    rt.status.outcome = mission::MissionOutcome::Won;
    CHECK(rt.outcome() == mission::MissionOutcome::Won);
}

namespace {

// Strike-Team mit zwei Soldaten (Leutnant lebt, der zweite ist tot) und ein Bug, den der Leutnant getötet hat.
void fill_result_units(app::MissionRuntime& rt) {
    namespace u = game::units;
    u::Unit lt;
    lt.platoon_slot = 0;
    lt.type = 3;
    lt.flags = u::UnitStrikeTeam | u::UnitLeader;
    lt.health = 0.75f;
    lt.weapons[0].shots = 12;
    const u::UnitId leader = rt.units.add(lt);
    u::Unit second;
    second.platoon_slot = 1;
    second.type = 4;
    second.flags = u::UnitStrikeTeam | u::UnitDead;
    second.health = 0.0f;
    rt.units.add(second);
    u::Unit bug;
    bug.kind = u::UnitKind::Bug;
    bug.side = u::Side::Computer;
    bug.flags = u::UnitDead;
    bug.killer = leader;
    rt.units.add(bug);
    u::Unit reid;  // Mensch ohne Platz im Zug: nicht im Strike-Team
    reid.label = "Reid";
    rt.units.add(reid);
}

}  // namespace

TEST("app: Ergebnis des Einsatzes nach Won und Lost an FrontEndHost::last_mission_result (w7-ablauf)") {
    Rig r;
    std::vector<std::string> lines;
    r.host.links().log = [&](std::string_view l) { lines.emplace_back(l); };
    // Wie app::Engine (link_services): das Front End liest das Ergebnis des MissionHost.
    r.front.links().last_mission_result = [&] { return r.host.last_result(); };
    CHECK(r.front.last_mission_result() == nullptr);  // noch kein Einsatz beendet

    app::MissionRuntime rt("C1M2", 1);
    fill_result_units(rt);
    rt.status.outcome = mission::MissionOutcome::Won;
    rt.status.seconds = 186.24;
    r.host.store_result(rt.result(false));
    const mission::MissionResult* res = r.front.last_mission_result();
    REQUIRE(res != nullptr);
    CHECK_EQ(res->level, std::string("C1M2"));
    CHECK(res->outcome == mission::MissionOutcome::Won);
    CHECK(!res->training);
    CHECK_EQ(res->soldiers.size(), size_t{2});
    CHECK_EQ(res->soldiers_killed, 1);
    CHECK_EQ(res->enemies_killed, 1);
    REQUIRE(res->soldiers.size() == 2);
    CHECK(res->soldiers[0].leader);
    CHECK_EQ(res->soldiers[0].kills, 1);  // Bug mit killer = Leutnant
    CHECK_EQ(res->soldiers[0].shots, uint32_t{12});
    CHECK(!res->soldiers[1].alive);
    REQUIRE(!lines.empty());
    CHECK_EQ(lines.back(),
             std::string("Ergebnis des Einsatzes: C1M2 gewonnen, 2 Soldaten (1 tot), 1 Feinde tot, 186.2 s"));

    // Niederlage im Training: ersetzt das vorige Ergebnis.
    app::MissionRuntime lost("C1M1A", 2);
    fill_result_units(lost);
    lost.status.outcome = mission::MissionOutcome::Lost;
    lost.status.outcome_reason = "Ziel verfehlt";
    lost.status.seconds = 12.0;
    r.host.store_result(lost.result(true));
    res = r.front.last_mission_result();
    REQUIRE(res != nullptr);
    CHECK_EQ(res->level, std::string("C1M1A"));
    CHECK(res->outcome == mission::MissionOutcome::Lost);
    CHECK(res->training);
    CHECK_EQ(res->outcome_reason, std::string("Ziel verfehlt"));
    CHECK_EQ(lines.back(),
             std::string("Ergebnis des Einsatzes: C1M1A verloren, 2 Soldaten (1 tot), 1 Feinde tot, 12.0 s"));

    // Debug-Befehl result (nur lesen): Zeilen "schlüssel: wert", je Soldat eine Zeile.
    debug::Registry reg;
    const debug::Registry::Handle h = r.host.register_debug(reg);
    CHECK(h != 0);
    const debug::Handler* cmd = reg.find("result");
    REQUIRE(cmd != nullptr);
    debug::Output out;
    debug::Args args;
    CHECK((*cmd)(args, out).kind() == debug::Outcome::Kind::Done);
    const std::vector<std::string> want = {
        "level: C1M1A",
        "ausgang: verloren",
        "grund: Ziel verfehlt",
        "training: ja",
        "sekunden: 12.0",
        "soldaten: 2",
        "tote: 1",
        "feinde_tot: 1",
        "soldat: platz 0 einheit 1 typ 3 lebt ja leutnant ja gesundheit 0.75/1.00 abschüsse 1 schüsse 12",
        "soldat: platz 1 einheit 2 typ 4 lebt nein leutnant nein gesundheit 0.00/1.00 abschüsse 0 schüsse 0"};
    CHECK(out.lines() == want);
    for (const std::string& l : out.lines()) std::printf("    result| %s\n", l.c_str());

    // Ohne Ergebnis.
    EngineFrontEndHost front2(r.fs, r.locale);
    EngineMissionHost bare(front2);
    debug::Registry reg2;
    bare.register_debug(reg2);
    debug::Output out2;
    (*reg2.find("result"))(args, out2);
    REQUIRE(out2.lines().size() == 1);
    CHECK(out2.lines()[0].rfind("ergebnis: keins", 0) == 0);
}

TEST("app: Training setzt 0x5bb1a4 der Wurzel, Kampagne nicht (connect_training_flag, 13.18)") {
    const files::FileSystem fs(test::temp_dir("app_training_flag"));
    const game_data::LocaleTable locale;
    EngineFrontEndHost front(fs, locale);
    app::EngineFlowHost flow;
    // Ohne Verbindung (wie vor Welle 7): die Wahl lässt 0x5bb1a4 stehen, die Nachbesprechung zeigte den Kampagnenzug.
    front.mission_selected("C1M1A", true);
    CHECK(!flow.campaign_fresh_start());

    app::connect_training_flag(front, flow);
    front.mission_selected("C1M1A", true);  // Trainingsauswahl 0x52abf0 Fall 5: 1
    CHECK(flow.campaign_fresh_start());
    front.mission_selected("C1M2", false);  // Kampagne (Hauptmenü 0x529c00 setzte 0): 0
    CHECK(!flow.campaign_fresh_start());
    // --mission und --sweep wählen über preselect_mission ebenso.
    front.preselect_mission("C1M1B", true);
    CHECK(flow.campaign_fresh_start());
    front.preselect_mission("C1M3", false, "Durchlauf");
    CHECK(!flow.campaign_fresh_start());
    REQUIRE(front.selection().has_value());
    CHECK_EQ(front.selection()->level, std::string("C1M3"));
}

TEST("app: Ende über request_end vor dem Stand der Steuerung (w7-ablauf)") {
    app::MissionRuntime rt("C1M3", 1);
    CHECK(rt.outcome() == mission::MissionOutcome::Running);
    CHECK(!rt.end_requested());
    rt.request_end(mission::MissionOutcome::Running);  // ohne Wirkung
    CHECK(!rt.end_requested());
    rt.request_end(mission::MissionOutcome::Restart);
    CHECK(rt.end_requested());
    CHECK(rt.outcome() == mission::MissionOutcome::Restart);
    CHECK(rt.status.outcome == mission::MissionOutcome::Running);  // der Stand der Steuerung bleibt
    // Phase D kopiert den Stand der Steuerung je Tick: das verlangte Ende gilt weiter.
    rt.status.outcome = mission::MissionOutcome::Won;
    CHECK(rt.outcome() == mission::MissionOutcome::Restart);
    rt.request_end(mission::MissionOutcome::Aborted);  // nur das erste Verlangen zählt
    CHECK(rt.outcome() == mission::MissionOutcome::Restart);
    // Das Ergebnis trägt den Ausgang der Szene, nicht den der Steuerung.
    fill_result_units(rt);
    const mission::MissionResult res = rt.result(false);
    CHECK(res.outcome == mission::MissionOutcome::Restart);
    CHECK_EQ(res.level, std::string("C1M3"));
    CHECK_EQ(app::mission_result_line(res).rfind("Ergebnis des Einsatzes: C1M3 Neustart, 2 Soldaten", 0), size_t{0});
}
