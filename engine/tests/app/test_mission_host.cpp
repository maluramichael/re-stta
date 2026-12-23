// Tests des MissionHost der Engine ohne Fenster (Paket w5-zusammenbau, app/mission_host.h): Wahl des Einsatzes aus dem
// Front End, Eingabe-Empfänger, Welt-Phasen und Zeichenebene Welt an einer echten TickRunner (wie MainLoop), eigene
// Griffe, Übergang aus der Ablaufsteuerung, Ladebildschirm des Übergangs auch in MainLoop::loading_frame
// (TickRunner::draw_loading). Seit Welle 6 (w6-zusammenbau): add_tick ohne Pause, Ladetexte, Schlussblende über die
// Blende der Wurzel, Eingabe über den Eingabe-Task Klasse 2. Seit Welle 7: Ergebnis des Einsatzes und Ende über
// request_end. Tests ohne Hauptschleife (Szene ohne Einhänger, Ladebildschirm allein, eigene Spielstände, Zug,
// Klickziele, Laufzeitzustand, Trainingskennzeichen) stehen in test_mission_host_standalone.cpp.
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

// Werte des Parameters training von mission_selected.
constexpr bool kTraining = true;
constexpr bool kCampaign = false;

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

// Zeichenebenen und Phasen in Reihenfolge des Aufrufs.
std::vector<std::string>& call_order() {
    static std::vector<std::string> order;
    return order;
}

}  // namespace

TEST("app: MissionHost: Wahl aus mission_selected ergibt den Eintrag der Leveltabelle") {
    Rig r;
    CHECK(r.host.selected_level() == nullptr);  // ohne Wahl: der Task endet mit Abbruch
    CHECK(!r.host.training());

    r.front.mission_selected("C1M1A", kTraining);
    const mission::LevelEntry* e = r.host.selected_level();
    REQUIRE(e != nullptr);
    CHECK(e == &mission::level_table()[0]);
    CHECK_EQ(std::string(e->name), std::string("C1M1A"));
    CHECK(r.host.training());

    // Ohne Groß-/Kleinschreibung wie index_by_name_59647c_4f0380; Kampagne ohne Training.
    r.front.mission_selected("c1m2", kCampaign);
    e = r.host.selected_level();
    REQUIRE(e != nullptr);
    CHECK_EQ(std::string(e->name), std::string("C1M2"));
    CHECK(!r.host.training());

    r.front.mission_selected("C9M9", kCampaign);
    CHECK(r.host.selected_level() == nullptr);
    r.front.mission_selected("C1M1A", kTraining);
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
    call_order().clear();
    static constexpr const char* kNames[] = {"A", "B", "C", "D", "E"};
    for (int p = 0; p < 5; ++p) {
        const char* name = kNames[p];
        r.runner.add_phase(static_cast<Phase>(static_cast<int>(Phase::WorldA) + p),
                           [name](const FrameTime&) { call_order().push_back(name); });
    }
    const uint32_t h = r.host.add_world_phase(2, [](const FrameTime&) { call_order().push_back("Einsatz"); });
    REQUIRE(h != 0);
    CHECK_EQ(r.host.phase_count(), size_t{1});
    CHECK_EQ(r.host.add_world_phase(5, [](const FrameTime&) {}), uint32_t{0});
    CHECK_EQ(r.host.add_world_phase(-1, [](const FrameTime&) {}), uint32_t{0});

    r.pass();
    const std::vector<std::string> want = {"A", "B", "C", "Einsatz", "D", "E"};
    CHECK(call_order() == want);

    // Pause der Welt: keine Welt-Phasen.
    r.host.links().set_world_paused = [&](bool p) { r.runner.set_world_paused(p); };
    r.host.set_world_paused(true);
    call_order().clear();
    r.pass();
    CHECK(call_order().empty());
    r.host.set_world_paused(false);

    // Griffe des Hosts sind eigene Nummern: remove eines Eingabe-Griffs trifft nie einen Einhänger der Schleife mit
    // derselben Nummer.
    const uint32_t in = r.host.add_input([](const input::InputFrame&, const FrameTime&) {});
    r.host.remove(in);
    call_order().clear();
    r.pass();
    CHECK(call_order() == want);  // alle Einhänger der Schleife leben noch

    r.host.remove(h);
    CHECK_EQ(r.host.phase_count(), size_t{0});
    call_order().clear();
    r.pass();
    const std::vector<std::string> without = {"A", "B", "C", "D", "E"};
    CHECK(call_order() == without);
}

TEST("app: Zeichenebene Welt vor der Oberfläche, auch beim Laden (loading_frame)") {
    Rig r;
    call_order().clear();
    DrawLayers layers;
    layers.begin_frame = [](const DrawTime&) { call_order().push_back("begin"); };
    layers.world = [&r](const DrawTime& t) { r.host.draw_world(t); };
    layers.surface = [](const DrawTime&) { call_order().push_back("Oberfläche"); };
    layers.loading = [](const DrawTime&) { call_order().push_back("Ladebildschirm"); };
    layers.fade = [](const DrawTime&) { call_order().push_back("Blende"); };
    layers.cursor = [](const DrawTime&) { call_order().push_back("Zeiger"); };
    layers.end_frame = [](const DrawTime&) { call_order().push_back("end"); };
    const std::vector<uint32_t> handles =
        app::add_draw_layers([&r](app::DrawFn fn) { return r.runner.add_draw(std::move(fn)); }, layers);
    CHECK_EQ(handles.size(), size_t{7});  // shot und scripted leer: nicht eingehängt

    // Der Einsatz meldet seinen Zeichner erst nach dem Einhängen der Ebenen an; er läuft trotzdem in der Ebene Welt.
    float alpha_seen = -1.0f;
    const uint32_t d = r.host.add_draw([&](const DrawTime& t) {
        call_order().push_back("Welt");
        alpha_seen = t.alpha;
    });
    CHECK_EQ(r.host.draw_count(), size_t{1});
    r.pass();
    const std::vector<std::string> want = {"begin", "Welt", "Oberfläche", "Ladebildschirm", "Blende", "Zeiger", "end"};
    CHECK(call_order() == want);

    // MainLoop::loading_frame (frame_step_402410): dieselben Ebenen mit alpha 1, über den Einhänger des Hosts.
    call_order().clear();
    CHECK(r.host.loading_frame());
    CHECK(call_order() == want);
    CHECK_NEAR(alpha_seen, 1.0f, 1e-6f);

    r.host.remove(d);
    call_order().clear();
    r.pass();
    const std::vector<std::string> without = {"begin", "Oberfläche", "Ladebildschirm", "Blende", "Zeiger", "end"};
    CHECK(call_order() == without);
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

// Welle 6 (w6-zusammenbau)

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
    FlowRig(const FlowRig&) = delete;
    FlowRig& operator=(const FlowRig&) = delete;
    FlowRig(FlowRig&&) = delete;
    FlowRig& operator=(FlowRig&&) = delete;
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
    const EngineFrontEndHost front(fs, locale);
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
    game::fade_start(r.kernel, r.flow.fade(), {}, {1.0f, game::kTransitionFadeSeconds});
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
    const u::UnitId leader = rt.units().add(lt);
    u::Unit second;
    second.platoon_slot = 1;
    second.type = 4;
    second.flags = u::UnitStrikeTeam | u::UnitDead;
    second.health = 0.0f;
    rt.units().add(second);
    u::Unit bug;
    bug.kind = u::UnitKind::Bug;
    bug.side = u::Side::Computer;
    bug.flags = u::UnitDead;
    bug.killer = leader;
    rt.units().add(bug);
    u::Unit reid;  // Mensch ohne Platz im Zug: nicht im Strike-Team
    reid.label = "Reid";
    rt.units().add(reid);
}

// Sieg in der Kampagne: Ergebnis am Front End und Logzeile.
void check_won_result(Rig& r, app::MissionRuntime& rt, const std::vector<std::string>& lines) {
    fill_result_units(rt);
    rt.status().outcome = mission::MissionOutcome::Won;
    rt.status().seconds = 186.24;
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
}

// Niederlage im Training: ersetzt das vorige Ergebnis.
void check_lost_result(Rig& r, app::MissionRuntime& lost, const std::vector<std::string>& lines) {
    fill_result_units(lost);
    lost.status().outcome = mission::MissionOutcome::Lost;
    lost.status().outcome_reason = "Ziel verfehlt";
    lost.status().seconds = 12.0;
    r.host.store_result(lost.result(true));
    const mission::MissionResult* res = r.front.last_mission_result();
    REQUIRE(res != nullptr);
    CHECK_EQ(res->level, std::string("C1M1A"));
    CHECK(res->outcome == mission::MissionOutcome::Lost);
    CHECK(res->training);
    CHECK_EQ(res->outcome_reason, std::string("Ziel verfehlt"));
    CHECK_EQ(lines.back(),
             std::string("Ergebnis des Einsatzes: C1M1A verloren, 2 Soldaten (1 tot), 1 Feinde tot, 12.0 s"));
}

// Debug-Befehl result (nur lesen): Zeilen "schlüssel: wert", je Soldat eine Zeile; ohne Ergebnis eine Zeile.
void check_result_command(Rig& r) {
    debug::Registry reg;
    const debug::Registry::Handle h = r.host.register_debug(reg);
    CHECK(h != 0);
    const debug::Handler* cmd = reg.find("result");
    REQUIRE(cmd != nullptr);
    debug::Output out;
    const debug::Args args;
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
    const EngineFrontEndHost front2(r.fs, r.locale);
    EngineMissionHost bare(front2);
    debug::Registry reg2;
    bare.register_debug(reg2);
    debug::Output out2;
    (*reg2.find("result"))(args, out2);
    REQUIRE(out2.lines().size() == 1);
    CHECK(out2.lines()[0].rfind("ergebnis: keins", 0) == 0);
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
    check_won_result(r, rt, lines);
    app::MissionRuntime lost("C1M1A", 2);
    check_lost_result(r, lost, lines);
    check_result_command(r);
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
    CHECK(rt.status().outcome == mission::MissionOutcome::Running);  // der Stand der Steuerung bleibt
    // Phase D kopiert den Stand der Steuerung je Tick: das verlangte Ende gilt weiter.
    rt.status().outcome = mission::MissionOutcome::Won;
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
