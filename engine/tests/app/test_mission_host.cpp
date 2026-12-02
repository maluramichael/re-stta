// Tests des MissionHost der Engine ohne Fenster (Paket w5-zusammenbau, app/mission_host.h): Wahl des Einsatzes aus dem
// Front End, Eingabe-Empfänger, Welt-Phasen und Zeichenebene Welt an einer echten TickRunner (wie MainLoop), eigene
// Griffe, Übergang aus der Ablaufsteuerung, Szene ohne Einhänger, Ladebildschirm des Übergangs auch in
// MainLoop::loading_frame (TickRunner::draw_loading).
#include "test.h"

#include "app/flow_host.h"
#include "app/front_end_host.h"
#include "app/mission_host.h"
#include "app/tick_runner.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/flow.h"
#include "game/transition.h"
#include "game_data/locale.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "ui/canvas.h"
#include "ui/loading_screen.h"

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
    const uint32_t a = r.host.add_input([&](const input::InputFrame&, const FrameTime& t) { seen_a.push_back(t.tick); });
    CHECK(r.host.input_active());
    CHECK_EQ(r.switches, 1);
    const uint32_t b = r.host.add_input([&](const input::InputFrame&, const FrameTime& t) { seen_b.push_back(t.tick); });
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
    r.kernel.register_class(game::kFrontEndClass, [&fe]() { return std::make_unique<FrontEndStub>(&fe); },
                            "FrontEndStub");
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
    REQUIRE(layer.screen()->frame(0) != nullptr);  // load_1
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
