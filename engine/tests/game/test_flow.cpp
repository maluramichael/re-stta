// Tests der Ablaufsteuerung (game/flow.h): jede Zeile der Tabelle 3.7 in docs/engine/start-schleife.md, mit
// Attrappen für Front End, Einsatz, Eingabe, Demo und FlowHost.
#include "test.h"

#include "core/files.h"
#include "core/frame_clock.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "exe_image.h"
#include "game/fade.h"
#include "game/flow.h"
#include "game/transition.h"

#include <memory>
#include <ranges>
#include <source_location>
#include <string>
#include <vector>

using restta::FrameClock;
using restta::FrameTimers;
using restta::Msg;
using restta::MsgArgs;
using restta::Task;
using restta::TaskClass;
using restta::TaskId;
using restta::TaskKernel;
using namespace restta::game;

namespace {

using Calls = std::vector<std::string>;

class FakeHost : public FlowHost {
public:
    Calls calls;
    bool display_ok = true;
    bool fresh = false;
    bool teleported = false;
    int level = 3;
    int root_ticks = 0;
    int volumes = 0;

    bool set_display_front_end() override {
        calls.push_back("display_front_end");
        return display_ok;
    }
    bool set_display_game() override {
        calls.push_back("display_game");
        return display_ok;
    }
    void center_window() override { calls.push_back("center"); }
    void init_sound() override { calls.push_back("init_sound"); }
    void bind_sound_to_window() override { calls.push_back("bind_sound"); }
    void close_sound_streams() override { calls.push_back("streams_close"); }
    void play_stream_after_load() override { calls.push_back("play_stream"); }
    void set_sfx_volume(float) override { ++volumes; }
    void close_sound() override { calls.push_back("close_sound"); }
    void load_fonts() override { calls.push_back("fonts"); }
    void reload_fade_image() override { calls.push_back("fade_image"); }
    void log_line(std::string_view line) override { calls.push_back("log:" + std::string(line)); }
    void checkpoint(std::string_view name) override { calls.push_back("mark:" + std::string(name)); }
    std::string locale_text(int line) override { return "TEXT" + std::to_string(line); }
    bool campaign_fresh_start() override { return fresh; }
    bool take_teleported() override {
        const bool was = teleported;
        teleported = false;
        return was;
    }
    int campaign_level_index() override { return level; }
    void request_quit() override { calls.push_back("quit"); }
    void set_world_paused(bool paused) override { calls.push_back(paused ? "pause:1" : "pause:0"); }
    void settle_clock() override { calls.push_back("settle"); }
    void root_tick() override { ++root_ticks; }
};

struct Rec {
    TaskClass cls;
    Msg msg;
    int64_t a;
    int64_t b;
    TaskId id;
};

struct World {
    std::vector<Rec> log;
};

// Attrappe für Front End, Einsatz, Eingabe, Demo und Pausenmenü: zeichnet auf. Der Einsatz sperrt sich beim Anlegen
// wie 0x4edb00 (receivers_block_538320(self) nach dem Laden), das Pausenmenü 0x34 sperrt den Teilbaum des Elters und
// entsperrt sich selbst (entry_34_message_52b9f0).
class Probe : public Task {
public:
    explicit Probe(World& w) : w_(w) {}
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        w_.log.push_back({task_class(), msg, args.a, args.b, id()});
        if (msg == Msg::Create && task_class() == kMissionClass) k.set_blocked(id(), true);
        if (msg == Msg::Create && task_class() == 0x34) {
            k.set_blocked(parent(), true);
            k.set_blocked(id(), false);
        }
        return 0;
    }

private:
    World& w_;
};

constexpr TaskClass kPauseMenu = 0x34;

struct Harness {
    TaskKernel k;
    FrameTimers timers;
    FrameClock clock;
    FakeHost host;
    World w;
    Flow flow;
    double now = 0.0;
    int ticks_run = 0;

    explicit Harness(bool movies = false) : Harness(FlowOptions{movies}) {}
    explicit Harness(FlowOptions options) : flow(k, timers, clock, host, options) {
        flow.register_classes();
        for (const TaskClass c : {kInputTaskClass, kMissionClass, kFrontEndClass, kDemoClass, kPauseMenu})
            k.register_class(c, [this] { return std::make_unique<Probe>(w); }, "Attrappe");
        flow.start();
    }

    void tick() {
        now += 1.0 / 30.0;
        clock.begin_tick(now);
        timers.update(k, clock.time().ticks_in_period);
        k.flush();
        ++ticks_run;
    }
    // Ticks, bis pred gilt (höchstens limit). Rückgabe: ob pred gilt.
    template <typename Pred>
    bool run_until(Pred pred, int limit = 600) {
        for (int i = 0; i < limit && !pred(); ++i) tick();
        return pred();
    }
    void run(int n) {
        for (int i = 0; i < n; ++i) tick();
    }

    std::vector<Rec> creates(TaskClass cls) const {
        std::vector<Rec> r;
        for (const Rec& e : w.log)
            if (e.cls == cls && e.msg == Msg::Create) r.push_back(e);
        return r;
    }
    size_t count(TaskClass cls, Msg msg) const {
        size_t n = 0;
        for (const Rec& e : w.log)
            if (e.cls == cls && e.msg == msg) ++n;
        return n;
    }
    // Zuletzt angelegter, noch lebender Task der Klasse.
    TaskId live(TaskClass cls) const {
        const auto c = creates(cls);
        for (const Rec& e : std::views::reverse(c))
            if (k.get(e.id)) return e.id;
        return {};
    }
    void end(TaskClass cls, int64_t result) {
        const TaskId t = live(cls);
        REQUIRE(t);
        k.finish(t, result);
        k.flush();
    }
    // Vom Start bis zum laufenden Einsatz (Front End Ergebnis 1, Übergang ein und aus).
    TaskId to_mission() {
        end(kFrontEndClass, kFrontEndStartMission);
        REQUIRE(run_until([&] { return !flow.transition() && live(kMissionClass); }));
        return live(kMissionClass);
    }
    bool has(const std::string& call) const {
        for (const auto& c : host.calls)
            if (c == call) return true;
        return false;
    }
    const FadeState& fade() const { return *flow.fade_state(); }
};

std::string show(const Calls& c) {
    std::string s;
    for (const auto& x : c) s += "[" + x + "]";
    return s;
}

// Vergleich der Aufrufe; meldet die Zeile des Aufrufers.
void check_calls(const Calls& got, const Calls& want, std::source_location at = std::source_location::current()) {
    if (got != want)
        test::fail(at.file_name(), static_cast<int>(at.line()), "Aufrufe " + show(got) + " != " + show(want));
}

}  // namespace

TEST("game: Flow Art 1 Reihenfolge und Marken (nomovies)") {
    Harness h(false);
    REQUIRE(h.flow.root());
    check_calls(h.host.calls,
                {"mark:ROOT: START", "fonts", "mark:ROOT: Load Fonts", "init_sound", "mark:ROOT: Platman Init",
                 "fade_image", "mark:ROOT: Transition controller", "mark:ROOT: Input task",
                 "mark:ROOT: First task created", "bind_sound", "settle", "mark:ROOT: Done"});
    REQUIRE(h.flow.fade());
    CHECK(h.k.get(h.flow.fade())->parent() == h.flow.root());
    CHECK(h.flow.input_task());
    const auto fe = h.creates(kFrontEndClass);
    REQUIRE(fe.size() == 1);
    CHECK_EQ(fe[0].a, kFrontEndMainMenu);
    CHECK_EQ(fe[0].b, int64_t{0});
    CHECK(h.k.get(fe[0].id)->parent() == h.flow.root());
    // Reihenfolge der Kinder: Blende, Eingabe, Front End.
    CHECK_EQ(h.creates(kInputTaskClass).size(), size_t{1});
    CHECK(h.flow.fade().index < h.flow.input_task().index);
    CHECK(h.flow.input_task().index < fe[0].id.index);
    CHECK_EQ(h.k.live_count(), size_t{4});
}

TEST("game: Flow Art 1 mit Filmen: Front End mit Modus 4 (Filmbildschirm 0x32)") {
    // Seit der Vorbereitung von Welle 7 (Entscheidung 13.17): wie das Original Modus 4; die Filme spielt (oder
    // überspringt) der Filmbildschirm im Front End, die Wurzel schreibt nur "[ROOT]: Play movies!".
    const Harness h(true);
    check_calls(h.host.calls,
                {"mark:ROOT: START", "fonts", "mark:ROOT: Load Fonts", "init_sound", "mark:ROOT: Platman Init",
                 "fade_image", "mark:ROOT: Transition controller", "mark:ROOT: Input task", "log:[ROOT]: Play movies!",
                 "mark:ROOT: First task created", "bind_sound", "settle", "mark:ROOT: Done"});
    const auto fe = h.creates(kFrontEndClass);
    REQUIRE(fe.size() == 1);
    CHECK_EQ(fe[0].a, kFrontEndMovies);
    CHECK_EQ(fe[0].b, int64_t{0});
}

TEST("game: Flow Front End Ergebnis 0 beendet das Programm") {
    Harness h;
    h.host.calls.clear();
    h.end(kFrontEndClass, kFrontEndQuit);
    CHECK(!h.k.get(h.flow.root()));
    CHECK(!h.flow.root());
    CHECK(h.has("quit"));
    CHECK(h.has("close_sound"));
    CHECK(!h.has("display_front_end"));
    CHECK(!h.has("display_game"));
    CHECK_EQ(h.k.live_count(), size_t{0});
}

TEST("game: Flow Front End Ergebnis 1: Benutzerauflösung, Rundruf, Übergang, Einsatz") {
    Harness h;
    h.host.calls.clear();
    h.end(kFrontEndClass, kFrontEndStartMission);
    // Moduswechsel-Reihenfolge wie change_resolution_640x480_402e80; GraphicsReload an den ganzen Baum (Wurzel lädt
    // Schriften, Blende ihr Bild, Eingabe bekommt es auch); danach legt der Übergang an und schließt die Tonströme.
    check_calls(h.host.calls, {"log:Changing to user defined resolution of 640x480 for the game.", "display_game",
                               "center", "fonts", "fade_image", "settle", "streams_close"});
    CHECK_EQ(h.count(kInputTaskClass, Msg::GraphicsReload), size_t{1});
    const TaskId t = h.flow.transition();
    REQUIRE(t);
    const TransitionState* st = transition_state(h.k, t);
    REQUIRE(st);
    CHECK_EQ(st->origin, int64_t{kFrontEndClass});
    CHECK_EQ(st->result, int64_t{0});
    CHECK(h.creates(kMissionClass).empty());

    // Eingeblendet: Einsatz anlegen (0, 0), dann TransitionNext an den Übergang.
    REQUIRE(h.run_until([&] { return !h.creates(kMissionClass).empty(); }));
    const auto m = h.creates(kMissionClass);
    CHECK_EQ(m[0].a, int64_t{0});
    CHECK_EQ(m[0].b, int64_t{0});
    CHECK(h.flow.mission() == m[0].id);
    CHECK(h.k.is_blocked(m[0].id));   // der Einsatz sperrt sich nach dem Laden
    CHECK_EQ(h.fade().target, 0.0f);  // Übergang blendet aus
    CHECK(!h.has("play_stream"));

    // Ausgeblendet: Welt läuft, Sperre gelöst, Blende auf 1.0 in 0,4 s ohne Rückmeldung, Tonstrom.
    h.host.calls.clear();
    REQUIRE(h.run_until([&] { return h.has("play_stream"); }));
    check_calls(h.host.calls, {"pause:0", "play_stream"});
    CHECK(!h.flow.transition());
    CHECK(!h.k.get(t));
    CHECK(!h.k.is_blocked(m[0].id));
    CHECK_EQ(h.fade().request.mode, 1);
    CHECK_EQ(h.fade().target, 1.0f);
    CHECK_EQ(h.fade().duration, kTransitionFadeSeconds);
    CHECK(!h.fade().request.notify);
}

TEST("game: Flow Front End anderes Ergebnis tut nichts") {
    Harness h;
    h.host.calls.clear();
    const size_t live = h.k.live_count();
    h.end(kFrontEndClass, 2);
    CHECK(h.host.calls.empty());
    CHECK_EQ(h.k.live_count(), live - 1);
    CHECK(!h.flow.transition());
    h.run(30);
    CHECK(h.creates(kMissionClass).empty());
}

TEST("game: Flow Einsatz Ergebnis 4: Front-End-Auflösung, dann wie Front End 1") {
    Harness h;
    h.to_mission();
    h.host.calls.clear();
    h.end(kMissionClass, kMissionRestart);
    check_calls(h.host.calls, {"log:Changing to default resolution of 640x480 for the front end.", "display_front_end",
                               "center", "log:>Informing all tasks of a VRAM flush...", "fonts", "fade_image",
                               "log:>Purged.", "log:Changing to user defined resolution of 640x480 for the game.",
                               "display_game", "center", "fonts", "fade_image", "settle", "streams_close"});
    REQUIRE(h.flow.transition());
    CHECK_EQ(transition_state(h.k, h.flow.transition())->origin, int64_t{kFrontEndClass});
    REQUIRE(h.run_until([&] { return h.creates(kMissionClass).size() == 2; }));
    CHECK(h.creates(kFrontEndClass).size() == 1);  // kein neues Front End
}

namespace {

// Einsatz endet mit r; Rückgabe: Zustand des Übergangs direkt danach (Kopie).
TransitionState mission_ends(Harness& h, int64_t r) {
    h.to_mission();
    h.host.calls.clear();
    h.end(kMissionClass, r);
    const TransitionState* st = transition_state(h.k, h.flow.transition());
    REQUIRE(st);
    return *st;
}

// Übergang zu Ende laufen lassen; Rückgabe: neue Front Ends (Create-Einträge) seit dem Start.
std::vector<Rec> finish_transition(Harness& h, size_t fe_before) {
    const TaskId t = h.flow.transition();
    REQUIRE(h.run_until([&] { return !h.k.get(t); }));
    auto fe = h.creates(kFrontEndClass);
    fe.erase(fe.begin(), fe.begin() + static_cast<std::ptrdiff_t>(fe_before));
    return fe;
}

}  // namespace

TEST("game: Flow Einsatz Ergebnis 3 und 2: Stil 1 bzw. 2, Blende 4 s, Front End im Hauptmenü") {
    for (const int64_t r : {3, 2}) {
        Harness h;
        const TransitionState st = mission_ends(h, r);
        check_calls(h.host.calls, {"log:Changing to default resolution of 640x480 for the front end.",
                                   "display_front_end", "center", "log:>Informing all tasks of a VRAM flush...",
                                   "fonts", "fade_image", "log:>Purged.", "streams_close"});
        CHECK_EQ(st.origin, int64_t{kMissionClass});
        CHECK_EQ(st.result, r);
        CHECK_EQ(st.style, r == 3 ? int64_t{1} : int64_t{2});
        CHECK(st.text1.empty());
        CHECK_EQ(st.flag_a, int64_t{0});
        CHECK_EQ(h.fade().target, 1.0f);
        CHECK_EQ(h.fade().duration, 4.0f);
        CHECK(h.fade().request.notify == h.flow.transition());
        const auto fe = finish_transition(h, 1);
        REQUIRE(fe.size() == 1);
        CHECK_EQ(fe[0].a, kFrontEndMainMenu);
        CHECK_EQ(fe[0].b, int64_t{0});
        // 0x1114 mit Herkunft 4: nur Blende auf 1.0 in 0,4 s, kein Tonstrom, Welt bleibt wie sie ist.
        CHECK(!h.flow.transition());
        CHECK_EQ(h.fade().target, 1.0f);
        CHECK_EQ(h.fade().duration, kTransitionFadeSeconds);
        CHECK(!h.fade().request.notify);
        CHECK(!h.has("play_stream"));
        CHECK(!h.has("pause:0"));
    }
}

TEST("game: Flow Einsatz Ergebnis 0: Text 1044, Schalter, Blende 0,4 s, Front End im Hauptmenü") {
    Harness h;
    const TransitionState st = mission_ends(h, 0);
    CHECK_EQ(st.text1, std::string("TEXT1044"));
    CHECK_EQ(st.text_arg, int64_t{-1});
    CHECK_EQ(st.flag_a, int64_t{1});
    CHECK_EQ(st.flag_b, int64_t{1});
    CHECK_EQ(st.style, int64_t{0});
    CHECK_EQ(h.fade().duration, kTransitionFadeSeconds);
    CHECK(h.fade().request.notify == h.flow.transition());
    const auto fe = finish_transition(h, 1);
    REQUIRE(fe.size() == 1);
    CHECK_EQ(fe[0].a, kFrontEndMainMenu);
}

TEST("game: Flow Einsatz Ergebnis 1: Kampagne, Training oder Hauptmenü") {
    {
        Harness h;  // weder frisch noch letzte Stufe: Front End Modus 1 mit dem Ergebnis
        const TransitionState st = mission_ends(h, 1);
        CHECK_EQ(st.text1, std::string("TEXT1044"));
        const auto fe = finish_transition(h, 1);
        REQUIRE(fe.size() == 1);
        CHECK_EQ(fe[0].a, kFrontEndCampaign);
        CHECK_EQ(fe[0].b, int64_t{1});
    }
    {
        Harness h;
        h.host.fresh = true;  // 0x5bb1a4 == 1
        mission_ends(h, 1);
        const auto fe = finish_transition(h, 1);
        REQUIRE(fe.size() == 1);
        CHECK_EQ(fe[0].a, kFrontEndTraining);
        CHECK_EQ(fe[0].b, int64_t{0});
    }
    {
        Harness h;
        h.host.level = kLastCampaignLevel;
        mission_ends(h, 1);
        const auto fe = finish_transition(h, 1);
        REQUIRE(fe.size() == 1);
        CHECK_EQ(fe[0].a, kFrontEndMainMenu);
    }
    {
        Harness h;  // teleporter for testers: no debriefing, it would write platoons/inplay.plt
        h.host.teleported = true;
        mission_ends(h, 1);
        const auto fe = finish_transition(h, 1);
        REQUIRE(fe.size() == 1);
        CHECK_EQ(fe[0].a, kFrontEndMainMenu);
        CHECK(!h.host.teleported);
    }
}

TEST("game: Flow Einsatz Ergebnis außerhalb 0..3: Übergang läuft, kein Front End") {
    for (const int64_t r : {5, -1}) {
        Harness h;
        const TransitionState st = mission_ends(h, r);
        CHECK_EQ(st.text1, std::string("TEXT1044"));  // sonst-Zweig beim Anlegen
        const auto fe = finish_transition(h, 1);
        CHECK(fe.empty());
        CHECK(!h.flow.transition());
        CHECK_EQ(h.fade().duration, kTransitionFadeSeconds);
    }
}

TEST("game: Flow Demo endet: neues Front End; 0x1114 von der Demo blendet ein") {
    Harness h;
    h.k.spawn(kDemoClass, h.flow.root());
    h.end(kDemoClass, 0);
    const auto fe = h.creates(kFrontEndClass);
    REQUIRE(fe.size() == 2);
    CHECK_EQ(fe[1].a, int64_t{0});
    CHECK_EQ(fe[1].b, int64_t{0});
    MsgArgs m;
    m.a = kDemoClass;
    h.k.send(h.flow.root(), Msg::TransitionNext, m);
    CHECK_EQ(h.fade().request.mode, 1);
    CHECK_EQ(h.fade().target, 1.0f);
    CHECK_EQ(h.fade().duration, kTransitionFadeSeconds);
}

TEST("game: Flow Art 8, QuitKey, GraphicsReload, fremde Herkunft") {
    Harness h;
    h.run(7);
    CHECK_EQ(h.host.root_ticks, 7);

    h.host.calls.clear();
    h.k.send(h.flow.root(), Msg::GraphicsReload);
    check_calls(h.host.calls, {"fonts"});

    // TransitionShown und TransitionNext mit anderer Herkunft: nichts außer dem Löschen des Übergangs bei 0x1114.
    h.end(kFrontEndClass, kFrontEndStartMission);
    const TaskId t = h.flow.transition();
    REQUIRE(t);
    MsgArgs other;
    other.a = 0x55;
    h.host.calls.clear();
    h.k.send(h.flow.root(), Msg::TransitionShown, other);
    CHECK(h.host.calls.empty());
    CHECK(h.creates(kMissionClass).empty());

    h.host.calls.clear();
    h.k.send(h.flow.root(), Msg::QuitKey);
    check_calls(h.host.calls, {"log:Alt-F4 has been pressed!...Exiting..."});
    CHECK(h.k.get(h.flow.root()));  // über die Warteschlange
    h.k.flush();
    CHECK(!h.flow.root());
    CHECK(h.has("quit"));
    CHECK_EQ(h.k.live_count(), size_t{0});
}

TEST("game: Flow gesperrter Einsatz meldet sein Ende trotzdem der Wurzel") {
    Harness h;
    const TaskId m = h.to_mission();
    // Pausenmenü: Kind des Einsatzes, sperrt dessen Teilbaum und entsperrt sich (0x52b9f0).
    const TaskId pause = h.k.spawn(kPauseMenu, m);
    REQUIRE(pause);
    CHECK(h.k.is_blocked(m));
    CHECK(!h.k.is_blocked(pause));
    CHECK(!h.k.is_blocked(h.flow.root()));  // Sperre wirkt nur abwärts
    CHECK(!h.k.is_blocked(h.flow.fade()));
    // ORIGINAL (Kern): der gesperrte Einsatz verpasst ChildEnded seines Pausenmenüs.
    h.k.finish(pause, 0);
    h.k.flush();
    CHECK_EQ(h.count(kMissionClass, Msg::ChildEnded), size_t{0});
    // Der Einsatz endet gesperrt; die Wurzel ist nicht gesperrt und arbeitet die Zeile der Tabelle ab.
    h.host.calls.clear();
    h.end(kMissionClass, 0);
    CHECK(h.has("display_front_end"));
    CHECK(h.flow.transition());
}

TEST("game: Flow Herunterfahren baut alles ab ohne Moduswechsel") {
    Harness h;
    h.to_mission();
    h.host.calls.clear();
    h.flow.shutdown();
    CHECK(!h.flow.root());
    CHECK_EQ(h.k.live_count(), size_t{0});
    CHECK(h.has("close_sound"));
    CHECK(h.has("quit"));
    CHECK(!h.has("display_front_end"));
    CHECK(!h.has("display_game"));
    CHECK_EQ(h.count(kMissionClass, Msg::Destroy), size_t{1});
    h.flow.shutdown();  // zweimal schadet nicht
}

TEST("game: Flow Fehler beim Moduswechsel wird gemeldet, Ablauf geht weiter") {
    Harness h;
    h.host.display_ok = false;
    h.host.calls.clear();
    h.end(kFrontEndClass, kFrontEndStartMission);
    CHECK(h.has("log:Unable to reinitialise the driver!"));
    CHECK(h.flow.transition());
}

TEST("game: Flow Logzeilen und Marken wie die Exe") {
    // Die Intro-Filme prüft seit der Vorbereitung von Welle 4 tests/video/test_video_table.cpp (eine Videoliste).
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Logzeilen und Marken wie im Original (Stichproben).
    CHECK_EQ(exe.cstring(0x560824), std::string("[ROOT]: Play movies!\n"));
    CHECK_EQ(exe.cstring(0x560894), std::string("ROOT: START"));
    CHECK_EQ(exe.cstring(0x5607fc), std::string("ROOT: Done"));
    CHECK_EQ(exe.cstring(0x5605ac), std::string("Unable to reinitialise the driver!\n"));
    CHECK_EQ(exe.cstring(0x560904), std::string("Changing to user defined resolution of %dx%d for the game."));
}

// Welle 6: Startschalter --mission

TEST("game: Flow --mission: Start ohne Front End direkt in den Einsatz wie nach LaunchTeam") {
    FlowOptions o;
    o.play_movies = true;  // Filme gehören zum Front End: mit --mission keine
    o.start_mission = true;
    Harness h(o);
    REQUIRE(h.flow.root());
    // Wurzel Create: Blende und Eingabe wie immer, dann statt Front End der Wechsel wie
    // change_resolution_640x480_402e80 (Benutzerauflösung, Rundruf, Übergang von 0x22), Marken bis "ROOT: Done".
    check_calls(h.host.calls, {"mark:ROOT: START",
                               "fonts",
                               "mark:ROOT: Load Fonts",
                               "init_sound",
                               "mark:ROOT: Platman Init",
                               "fade_image",
                               "mark:ROOT: Transition controller",
                               "mark:ROOT: Input task",
                               "log:[ROOT]: Startschalter --mission: Einsatz ohne Front End",
                               "log:Changing to user defined resolution of 640x480 for the game.",
                               "display_game",
                               "center",
                               "fonts",
                               "fade_image",
                               "settle",
                               "streams_close",
                               "mark:ROOT: First task created",
                               "bind_sound",
                               "settle",
                               "mark:ROOT: Done"});
    CHECK(h.creates(kFrontEndClass).empty());
    CHECK(h.flow.fade());
    CHECK(h.flow.input_task());
    const TaskId t = h.flow.transition();
    REQUIRE(t);
    const TransitionState* st = transition_state(h.k, t);
    REQUIRE(st);
    CHECK_EQ(st->origin, int64_t{kFrontEndClass});  // wie vom Front End: TransitionShown legt den Einsatz an
    CHECK_EQ(h.fade().target, 1.0f);
    CHECK(h.fade().request.notify == t);

    // Eingeblendet: Einsatz (0, 0), TransitionNext; ausgeblendet: Welt frei, Sperre gelöst, Tonstrom.
    REQUIRE(h.run_until([&] { return !h.flow.transition() && h.live(kMissionClass); }));
    const auto m = h.creates(kMissionClass);
    REQUIRE(m.size() == 1);
    CHECK_EQ(m[0].a, int64_t{0});
    CHECK_EQ(m[0].b, int64_t{0});
    CHECK(h.flow.mission() == m[0].id);
    CHECK(!h.k.is_blocked(m[0].id));
    CHECK(h.has("pause:0"));
    CHECK(h.has("play_stream"));
    CHECK(h.creates(kFrontEndClass).empty());
}

TEST("game: Flow --mission: nach dem Einsatz zurück ins Front End nach Tabelle 3.7") {
    struct Case {
        int64_t result;
        int64_t mode;
    };
    for (const Case c : {Case{kMissionWon, kFrontEndCampaign}, Case{kMissionAborted, kFrontEndMainMenu},
                         Case{kMissionLost, kFrontEndMainMenu}, Case{kMissionLieutenantDead, kFrontEndMainMenu}}) {
        FlowOptions o;
        o.start_mission = true;
        Harness h(o);
        REQUIRE(h.run_until([&] { return !h.flow.transition() && h.live(kMissionClass); }));
        h.host.calls.clear();
        h.end(kMissionClass, c.result);
        CHECK(h.has("display_front_end"));
        REQUIRE(h.flow.transition());
        CHECK_EQ(transition_state(h.k, h.flow.transition())->origin, int64_t{kMissionClass});
        const auto fe = finish_transition(h, 0);
        REQUIRE(fe.size() == 1);
        CHECK_EQ(fe[0].a, c.mode);
        CHECK(!h.flow.transition());
        CHECK(!h.live(kMissionClass));
    }
    // Neustart: wieder wie vom Front End, ohne Front End.
    FlowOptions o;
    o.start_mission = true;
    Harness h(o);
    REQUIRE(h.run_until([&] { return !h.flow.transition() && h.live(kMissionClass); }));
    h.end(kMissionClass, kMissionRestart);
    REQUIRE(h.run_until([&] { return h.creates(kMissionClass).size() == 2 && !h.flow.transition(); }));
    CHECK(h.creates(kFrontEndClass).empty());
}
