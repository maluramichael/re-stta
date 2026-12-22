// Tests des Zusammenbaus ohne Fenster (Paket w4-zusammenbau): Wurzel aus game::Flow über den FlowHost der Engine
// (app/flow_host.h) im Startablauf mit derselben Anbindung wie app::Engine (connect_root), Marken in der Reihenfolge
// von start-schleife.md 3.2, Filme aus der Videotabelle, Wurzel im Tick, Wechsel der Anzeige, Kampagnenzustand,
// Viereck der Blende und der FrontEndHost der Engine (app/front_end_host.h) ohne Einhänger der Integration.
#include "test.h"

#include "app/flow_host.h"
#include "app/front_end_host.h"
#include "app/startup.h"
#include "app/tick_runner.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/log.h"
#include "core/profile.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/fade.h"
#include "game/flow.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "render/display.h"
#include "ui/canvas.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using app::ClassRegistrar;
using app::EngineFlowHost;
using app::EngineFrontEndHost;
using app::StartStep;
using app::Startup;
using app::StartupOptions;

namespace {

// Fängt Logzeilen ab Stufe Info, solange das Objekt lebt.
struct LogCapture {
    LogCapture() : before(log::level()) {
        log::set_sink(
            [](log::Level, const char* t, void* u) { static_cast<std::vector<std::string>*>(u)->push_back(t); },
            &lines);
        log::set_level(log::Level::Info);
        log::set_echo(false);
    }
    ~LogCapture() {
        log::set_echo(true);
        log::set_level(before);
        log::set_sink(nullptr, nullptr);
    }
    std::vector<std::string> markers() const {
        std::vector<std::string> out;
        const std::string head = "[BTPROFILE]: [";
        for (const std::string& l : lines) {
            if (l.rfind(head, 0) != 0) continue;
            const size_t end = l.find("]->");
            if (end != std::string::npos) out.push_back(l.substr(head.size(), end - head.size()));
        }
        return out;
    }
    size_t count(std::string_view text) const {
        size_t n = 0;
        for (const std::string& l : lines) n += l == text;
        return n;
    }
    size_t count_prefix(std::string_view prefix) const {
        size_t n = 0;
        for (const std::string& l : lines) n += l.rfind(prefix, 0) == 0;
        return n;
    }
    // Index der ersten Zeile mit text bzw. der Marke name.
    size_t index(std::string_view text) const {
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i] == text) return i;
        return lines.size();
    }
    size_t marker_index(std::string_view name) const {
        const std::string want = "[BTPROFILE]: [" + std::string(name) + "]->";
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i].rfind(want, 0) == 0) return i;
        return lines.size();
    }

    std::vector<std::string> lines;
    log::Level before;
};

// Kern, Zeitgeber, Uhr, FlowHost und Startablauf wie in app::Engine, ohne Fenster.
struct Rig {
    Profiler prof;
    TaskKernel kernel;
    FrameTimers frame_timers;
    MsTimers ms_timers;
    FrameClock clock;
    render::Display display;
    EngineFlowHost host;
    std::unique_ptr<game::Flow> flow;
    std::vector<ClassRegistrar> registrars;
    Startup startup{prof};
    game::FlowOptions options;
    int settle = 0, init_sound = 0, close_sound = 0, quit = 0, after_stop = 0, root_ticks = 0, fade_reloads = 0;
    bool paused = true;

    Rig() {
        app::FlowLinks& l = host.links();
        l.profiler = &prof;
        l.display = &display;
        l.settle_clock = [this] { ++settle; };
        l.init_sound = [this] {
            ++init_sound;
            log::info("Test: Ton-Init");
        };
        l.close_sound = [this] { ++close_sound; };
        l.request_quit = [this] { ++quit; };
        l.set_world_paused = [this](bool p) { paused = p; };
        l.root_tick = [this] { ++root_ticks; };
        l.reload_fade_image = [this] { ++fade_reloads; };
        // Wie Engine: Display-Schritt stellt das Front End ein, RootStart legt die Wurzel über connect_root an.
        startup.set(StartStep::Display, [this] { return host.set_display_front_end(); });
        app::connect_root(
            startup, kernel,
            [this]() -> game::Flow* {
                flow = std::make_unique<game::Flow>(kernel, frame_timers, clock, host, options);
                return flow.get();
            },
            registrars, [this] { ++after_stop; });
    }

    bool start() {
        StartupOptions o;
        o.no_movies = !options.play_movies;
        o.root_from_flow = true;
        return startup.start(o);
    }
};

// Front-End-Task als Attrappe (Klasse 0x22): merkt sich Id und Modus; die echte Klasse kommt von w4-frontend.
struct FakeFrontEnd final : Task {
    TaskId* id_out;
    int64_t* mode_out;
    FakeFrontEnd(TaskId* id, int64_t* mode) : id_out(id), mode_out(mode) {}
    int64_t on_message(TaskKernel&, Msg m, const MsgArgs& a) override {
        if (m == Msg::Create) {
            *id_out = id();
            *mode_out = a.a;
        }
        return 0;
    }
};

const std::vector<std::string> kRootMarkers = {"ROOT: Sound Init",
                                               "START",
                                               "PRECACHE",
                                               "ROOT: START",
                                               "ROOT: Load Fonts",
                                               "ROOT: Platman Init",
                                               "ROOT: Transition controller",
                                               "ROOT: Input task",
                                               "ROOT: First task created",
                                               "ROOT: Done",
                                               "CREATEGAME"};

}  // namespace

TEST("app: Wurzel aus der Ablaufsteuerung im Startablauf, Marken und Filme genau einmal") {
    const LogCapture cap;
    Rig rig;
    rig.display.set_logical_size(800, 600);  // der Display-Schritt stellt 640x480 ein
    bool registrar_ran = false;
    rig.registrars.push_back([&](TaskKernel& k) {
        registrar_ran = true;
        CHECK(!k.class_name(game::kRootClass).empty());  // Wurzel, Blende, Übergang stehen schon
    });
    REQUIRE(rig.start());
    CHECK(registrar_ran);
    REQUIRE(rig.flow != nullptr);
    CHECK(static_cast<bool>(rig.flow->root()));
    CHECK(static_cast<bool>(rig.flow->fade()));

    // Marken in der Reihenfolge von start-schleife.md 3.2, jede genau einmal.
    const std::vector<std::string> got = cap.markers();
    CHECK_EQ(got.size(), kRootMarkers.size());
    for (size_t i = 0; i < kRootMarkers.size() && i < got.size(); ++i) CHECK_EQ(got[i], kRootMarkers[i]);
    // Filme: genau eine Zeile "[ROOT]: Play movies!"; die Filme selbst spielt seit der Vorbereitung von Welle 7 der
    // Filmbildschirm des Front Ends (Modus 4, Entscheidung 13.17), die Wurzel schreibt keine Zeile je Film mehr.
    CHECK_EQ(cap.count("[ROOT]: Play movies!"), size_t{1});
    CHECK_EQ(cap.count_prefix("Video übersprungen: "), size_t{0});
    CHECK(cap.marker_index("ROOT: Input task") < cap.index("[ROOT]: Play movies!"));
    CHECK(cap.index("[ROOT]: Play movies!") < cap.marker_index("ROOT: First task created"));
    // Ton-Init der Wurzel zwischen "ROOT: Load Fonts" und "ROOT: Platman Init" (3.1.3 Nr. 6).
    CHECK_EQ(rig.init_sound, 1);
    CHECK(cap.marker_index("ROOT: Load Fonts") < cap.index("Test: Ton-Init"));
    CHECK(cap.index("Test: Ton-Init") < cap.marker_index("ROOT: Platman Init"));
    // Anzeige Front End, Uhr beruhigt (ROOT: Done).
    CHECK_EQ(rig.display.logical_width(), 640);
    CHECK_EQ(rig.display.logical_height(), 480);
    CHECK(rig.settle >= 1);

    // Herunterfahren: Wurzel weg, Ton zu, Schleife beendet, danach der Einhänger der Engine.
    const TaskId root = rig.flow->root();
    rig.startup.stop();
    CHECK(rig.kernel.get(root) == nullptr);
    CHECK_EQ(rig.close_sound, 1);
    CHECK_EQ(rig.quit, 1);
    CHECK_EQ(rig.after_stop, 1);
}

TEST("app: Wurzel mit nomovies schreibt keine Filmzeilen") {
    const LogCapture cap;
    Rig rig;
    rig.options.play_movies = false;
    REQUIRE(rig.start());
    CHECK_EQ(cap.count("[ROOT]: Play movies!"), size_t{0});
    CHECK_EQ(cap.count_prefix("Video übersprungen"), size_t{0});
    CHECK_EQ(cap.markers().size(), kRootMarkers.size());
}

TEST("app: ohne Ablaufsteuerung scheitert der Start") {
    const LogCapture cap;
    Profiler prof;
    TaskKernel kernel;
    Startup startup(prof);
    const std::vector<ClassRegistrar> none;
    app::connect_root(startup, kernel, [] { return static_cast<game::Flow*>(nullptr); }, none);
    StartupOptions o;
    o.root_from_flow = true;
    CHECK(!startup.start(o));
    startup.stop();
}

TEST("app: Wurzel im Tick: Zeitgeber, Bild der Blende, Ende") {
    const LogCapture cap;
    Rig rig;
    REQUIRE(rig.start());
    app::TickRunner runner(rig.kernel, rig.frame_timers, rig.ms_timers, rig.clock);
    rig.host.links().request_quit = [&] {
        ++rig.quit;
        runner.request_quit();
    };
    runner.configure(app::LoopConfig{});
    runner.start(0.0);
    for (int i = 0; i < 3; ++i) runner.pass(i / 30.0 + 0.001);
    CHECK_EQ(runner.ticks(), uint64_t{3});
    CHECK_EQ(rig.root_ticks, 3);    // Art 8 je Tick
    CHECK_EQ(rig.fade_reloads, 1);  // GraphicsReload der Blende an sich selbst beim Anlegen (0xe13)
    const game::FadeState* fade = rig.flow->fade_state();
    REQUIRE(fade != nullptr);
    CHECK(!game::fade_draws(*fade));  // Blende aus, bis jemand sie startet
    // Front End fehlt (Klasse 0x22 kommt von w4-frontend): Wurzel läuft weiter.
    CHECK(static_cast<bool>(rig.flow->root()));
    // Alt-F4 (Msg::QuitKey): Wurzel beendet sich, die Schleife bekommt das Ende.
    rig.kernel.send(rig.flow->root(), Msg::QuitKey);
    rig.kernel.flush();
    CHECK(runner.quit_requested());
    CHECK_EQ(rig.close_sound, 1);
}

TEST("app: Front End startet einen Einsatz: Anzeige wechselt auf die Benutzerauflösung") {
    const LogCapture cap;
    Rig rig;
    TaskId fe;
    int64_t mode = -1;
    rig.registrars.push_back([&](TaskKernel& k) {
        k.register_class(
            game::kFrontEndClass, [&]() { return std::make_unique<FakeFrontEnd>(&fe, &mode); }, "FakeFrontEnd");
    });
    rig.host.links().game_width = 1024;
    rig.host.links().game_height = 768;
    REQUIRE(rig.start());
    REQUIRE(static_cast<bool>(fe));
    CHECK_EQ(mode, game::kFrontEndMovies);  // Modus 4: Filmbildschirm 0x32 (Entscheidung 13.17)
    rig.kernel.finish(fe, game::kFrontEndStartMission);
    rig.kernel.flush();
    // change_resolution_640x480_402e80: Logzeile nennt 640x480 (ORIGINAL), die Anzeige bekommt die Benutzergröße.
    CHECK_EQ(cap.count("Changing to user defined resolution of 640x480 for the game."), size_t{1});
    CHECK_EQ(rig.display.logical_width(), 1024);
    CHECK_EQ(rig.display.logical_height(), 768);
    CHECK(static_cast<bool>(rig.flow->transition()));
}

TEST("app: FlowHost der Engine ohne Einhänger") {
    const LogCapture cap;
    EngineFlowHost host;
    CHECK(!host.set_display_front_end());
    CHECK(!host.set_display_game());
    host.center_window();
    host.init_sound();
    host.close_sound();
    host.set_sfx_volume(0.5f);
    host.request_quit();
    host.settle_clock();
    CHECK_EQ(host.locale_text(5), std::string());
    CHECK_EQ(host.campaign_level_index(), -1);
    CHECK(!host.campaign_fresh_start());
    CHECK(!host.exchange_campaign_fresh_start(true));
    CHECK(host.campaign_fresh_start());
    CHECK(host.exchange_campaign_fresh_start(false));
    host.checkpoint("X");  // ohne Profiler nur eine Logzeile
    CHECK_EQ(cap.count("[BTPROFILE]: [X]"), size_t{1});

    game_data::LocaleTable locale;
    locale.set_line(1044, "Zeile 1044");
    host.links().locale = &locale;
    CHECK_EQ(host.locale_text(1044), std::string("Zeile 1044"));
    CHECK_EQ(host.locale_text(99999), std::string());

    render::Display d;
    host.links().display = &d;
    host.links().game_width = 0;  // ungültig: Größe bleibt
    CHECK(!host.set_display_game());
    CHECK_EQ(d.logical_width(), 640);
}

TEST("app: Kampagnenstufe aus platoons/inplay.plt über die Leveltabelle der Integration") {
    const LogCapture cap;
    const std::string dir = test::temp_dir("app_inplay");
    files::FileSystem fs(dir);
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.current_level = "C2M3";
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, "Wed Dec  2 12:00:00 2026\n");
    REQUIRE(!bytes.empty());
    REQUIRE(fs.write_all(game_data::platoon_path(game_data::kSlotInPlay), bytes));

    EngineFlowHost host;
    host.links().files = &fs;
    CHECK_EQ(host.campaign_level_index(), -1);  // ohne Leveltabelle
    std::string asked;
    host.links().level_index = [&](std::string_view name) {
        asked = std::string(name);
        return name == "C2M3" ? 12 : -1;
    };
    CHECK_EQ(host.campaign_level_index(), 12);
    CHECK_EQ(asked, std::string("C2M3"));

    const std::string empty = test::temp_dir("app_inplay_leer");
    const files::FileSystem none(empty);
    host.links().files = &none;
    CHECK_EQ(host.campaign_level_index(), -1);  // kein Spielstand: Warnung, -1
}

TEST("app: Kampagnenstufe aus dem Spielstand der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    if (!fs.exists(game_data::platoon_path(game_data::kSlotInPlay))) SKIP("platoons/inplay.plt fehlt");
    EngineFlowHost host;
    host.links().files = &fs;
    std::string asked;
    host.links().level_index = [&](std::string_view name) {
        asked = std::string(name);
        return 7;
    };
    CHECK_EQ(host.campaign_level_index(), 7);
    CHECK(!asked.empty());
    std::printf("    inplay.plt: CurrentLevel %s\n", asked.c_str());
}

TEST("app: Viereck der Blende vollflächig über fadeblank.ppm") {
    const auto q = app::fade_overlay_quad(0x80, 640, 480);
    CHECK_EQ(q[0].colour, render::Argb{0x80ffffffu});
    CHECK_EQ(q[2].colour, render::Argb{0x80ffffffu});
    CHECK_EQ(q[0].pos.x, 0.0f);
    CHECK_EQ(q[0].pos.y, 0.0f);
    CHECK_EQ(q[2].pos.x, 640.0f);
    CHECK_EQ(q[2].pos.y, 480.0f);
    CHECK_EQ(q[1].u, 1.0f);
    CHECK_EQ(q[3].v, 1.0f);
    CHECK_EQ(q[0].pos.z, 1.0f);
    // Wert 0 (schwarz) ergibt volle Deckkraft (fade_overlay_alpha).
    game::FadeState s;
    s.request.mode = 1;
    s.value = 0.0f;
    CHECK_EQ(app::fade_overlay_quad(game::fade_overlay_alpha(s), 640, 480)[0].colour, render::Argb{0xffffffffu});
    CHECK_EQ(std::string_view(game::kFadeImagePath), std::string_view("sprites/effects/fadeblank.ppm"));
}

TEST("app: FrontEndHost der Engine ohne Einhänger der Integration") {
    const LogCapture cap;
    const files::FileSystem fs;
    const game_data::LocaleTable locale;
    EngineFrontEndHost host(fs, locale);
    host.set_language(game_data::Language::German);
    CHECK(&host.files() == &fs);
    CHECK(&host.locale() == &locale);
    CHECK(host.language() == game_data::Language::German);
    CHECK_EQ(host.text().width(ui::FontId::FrontEnd, "abc"), 0);
    CHECK_EQ(host.text().wrap(ui::FontId::FrontEnd, "abc", 10.0f).size(), size_t{1});
    CHECK(host.levels().empty());
    CHECK(host.training_levels().empty());
    CHECK(host.make_screens() == nullptr);
    bool logged = false;
    for (const std::string& l : cap.lines) logged = logged || l.find("Bildschirmverwaltung") != std::string::npos;
    CHECK(logged);
    host.play_effect(3);
    host.play_music(1);
    host.stop_music();
    CHECK(!host.draw_surface());  // ohne Canvas nichts

    host.mission_selected("C1M1A", true);
    REQUIRE(host.selection().has_value());
    CHECK_EQ(host.selection()->level, std::string("C1M1A"));
    CHECK(host.selection()->training);
}

TEST("app: FrontEndHost verwaltet Eingabe-Empfänger und Zeichner") {
    const files::FileSystem fs;
    const game_data::LocaleTable locale;
    EngineFrontEndHost host(fs, locale);
    std::vector<std::string> trace;
    uint32_t second = 0;
    const uint32_t a = host.add_input([&](const input::InputFrame&, float dt) {
        trace.push_back("a");
        CHECK_NEAR(dt, 1.0 / 30.0, 1e-6);
        host.remove(second);  // Abmelden während des Durchlaufs: ab sofort übersprungen
        host.add_input([&](const input::InputFrame&, float) { trace.push_back("neu"); });
    });
    second = host.add_input([&](const input::InputFrame&, float) { trace.push_back("b"); });
    const uint32_t d = host.add_draw([&](ui::Canvas& c) {
        trace.push_back("draw");
        c.quad(ui::kNoTexture, ui::RectF::xywh(0, 0, 640, 480), ui::RectF::xywh(0, 0, 1, 1), 0xff000000u);
    });
    CHECK(a != second && second != d && a > 0);
    CHECK_EQ(host.input_count(), size_t{2});
    CHECK_EQ(host.draw_count(), size_t{1});

    const input::InputFrame in;
    host.deliver_input(in, 1.0f / 30.0f);
    REQUIRE(trace.size() == 1);  // b abgemeldet, "neu" erst im nächsten Tick
    CHECK_EQ(trace[0], std::string("a"));
    CHECK_EQ(host.input_count(), size_t{2});  // a und neu

    ui::RecordingCanvas canvas;
    host.links().canvas = [&]() -> ui::Canvas* { return &canvas; };
    CHECK(host.draw_surface());
    CHECK_EQ(canvas.quads().size(), size_t{1});
    host.remove(d);
    CHECK_EQ(host.draw_count(), size_t{0});
    CHECK(host.draw_surface());  // Canvas da, aber kein Zeichner
    CHECK_EQ(canvas.quads().size(), size_t{1});

    trace.clear();
    host.remove(a);
    host.deliver_input(in, 1.0f / 30.0f);
    REQUIRE(trace.size() == 1);
    CHECK_EQ(trace[0], std::string("neu"));
}

namespace {

// Einsatz (Klasse 4) als Attrappe: sperrt sich beim Anlegen wie 0x4edb00 und merkt sich seine Id.
struct FakeMission final : Task {
    TaskId* id_out;
    explicit FakeMission(TaskId* id) : id_out(id) {}
    int64_t on_message(TaskKernel& k, Msg m, const MsgArgs&) override {
        if (m == Msg::Create) {
            *id_out = id();
            k.set_blocked(id(), true);
        }
        return 0;
    }
};

// Rig mit Front End, Einsatz und EngineFrontEndHost, verbunden wie app::Engine (connect_training_flag); Ticks wie
// tests/game/test_flow.cpp (Spiel-Uhr, Tick-Zeitgeber, flush).
struct TrainingRig {
    Rig rig;
    files::FileSystem fs;
    game_data::LocaleTable locale;
    EngineFrontEndHost front{fs, locale};
    TaskId fe, mission;
    int64_t mode = -1;
    int front_ends = 0;
    double now = 0.0;

    TrainingRig() {
        app::connect_training_flag(front, rig.host);
        rig.registrars.push_back([this](TaskKernel& k) {
            k.register_class(
                game::kFrontEndClass,
                [this]() {
                    ++front_ends;
                    return std::make_unique<FakeFrontEnd>(&fe, &mode);
                },
                "FakeFrontEnd");
            k.register_class(
                game::kMissionClass, [this]() { return std::make_unique<FakeMission>(&mission); }, "FakeMission");
        });
    }
    void tick() {
        now += 1.0 / 30.0;
        rig.clock.begin_tick(now);
        rig.frame_timers.update(rig.kernel, rig.clock.time().ticks_in_period);
        rig.kernel.flush();
    }
    template <typename Pred>
    bool run_until(Pred pred, int limit = 600) {
        for (int i = 0; i < limit && !pred(); ++i) tick();
        return pred();
    }
    // Front End wählt den Einsatz (mission_selected wie FrontEndRoot::launch) und endet mit 1; der Einsatz wird
    // geladen, entsperrt und endet mit result. Rückgabe: Modus des nächsten Front Ends.
    int64_t play(std::string_view level, bool training, int64_t result) {
        REQUIRE(static_cast<bool>(fe));
        front.mission_selected(level, training);
        const int before = front_ends;
        rig.kernel.finish(fe, game::kFrontEndStartMission);
        rig.kernel.flush();
        REQUIRE(run_until([&] { return rig.kernel.get(mission) != nullptr && !rig.flow->transition(); }));
        rig.kernel.finish(mission, result);
        rig.kernel.flush();
        REQUIRE(run_until([&] { return front_ends > before && !rig.flow->transition(); }));
        return mode;
    }
};

}  // namespace

TEST("app: Sieg im Training führt in die Trainingsauswahl (Modus 3), in der Kampagne in die Kampagne (Modus 1)") {
    const LogCapture cap;
    TrainingRig t;
    t.rig.options.play_movies = false;
    REQUIRE(t.rig.start());
    CHECK_EQ(t.mode, game::kFrontEndMainMenu);
    // Training C1M1A gewonnen (Ergebnis 1): 0x5bb1a4 = 1 aus der Wahl, die Wurzel legt die Trainingsauswahl an.
    CHECK_EQ(t.play("C1M1A", true, game::kMissionWon), game::kFrontEndTraining);
    CHECK(t.rig.host.campaign_fresh_start());
    // Danach das nächste Training (C1M1B, Trainingsauswahl wie 13.18): wieder zurück in die Trainingsauswahl.
    CHECK_EQ(t.play("C1M1B", true, game::kMissionWon), game::kFrontEndTraining);
    // Kampagne C1M2 gewonnen: 0x5bb1a4 = 0, Kampagne mit der Nachbesprechung (Modus 1); ohne inplay.plt ist die
    // Kampagnenstufe -1, also nicht die letzte (0x18).
    CHECK_EQ(t.play("C1M2", false, game::kMissionWon), game::kFrontEndCampaign);
    CHECK(!t.rig.host.campaign_fresh_start());
    // Niederlage im Training: Hauptmenü (Tabelle 3.7), unabhängig von 0x5bb1a4.
    CHECK_EQ(t.play("C1M1A", true, game::kMissionLost), game::kFrontEndMainMenu);
}

TEST("app: --mission und --sweep zeigen keine Filme, auch ohne nomovies (start_mission)") {
    const LogCapture cap;
    Rig rig;
    TaskId fe;
    int64_t mode = -1;
    rig.registrars.push_back([&](TaskKernel& k) {
        k.register_class(
            game::kFrontEndClass, [&]() { return std::make_unique<FakeFrontEnd>(&fe, &mode); }, "FakeFrontEnd");
    });
    rig.options.play_movies = true;    // kein nomovies
    rig.options.start_mission = true;  // wie Engine bei --mission bzw. --sweep (start_mission_)
    REQUIRE(rig.start());
    CHECK(!static_cast<bool>(fe));  // kein Front End, also auch kein Filmbildschirm (Modus 4)
    CHECK_EQ(mode, int64_t{-1});
    CHECK_EQ(cap.count("[ROOT]: Play movies!"), size_t{0});
    CHECK_EQ(cap.count_prefix("Video übersprungen"), size_t{0});
    CHECK_EQ(cap.count("[ROOT]: Startschalter --mission: Einsatz ohne Front End"), size_t{1});
    CHECK(static_cast<bool>(rig.flow->transition()));  // Übergang von 0x22 wie nach LaunchTeam
}
