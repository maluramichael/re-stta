// Ablaufsteuerung der Wurzel (docs/engine/start-schleife.md 3.1.3, 3.7). Beleg: Handler 0x4025f0 (Nachbau
// src/re/game/text_w24_1.cpp), change_resolution_640x480_402e80, table_entry_1_register_402580; Logtexte und Marken
// aus der Nvidia-Exe (0x5605d0, 0x5605ac, 0x5607d0, 0x5607c4, 0x56079c, 0x560904, 0x560824, 0x560894 bis 0x5607fc).
//
// Gesperrter Elter und ChildEnded (offene Frage aus Welle 2): Im Original ist es genauso. ChildEnded (Art 5) geht in
// message_on_2_release_notify 0x538140 über message_deliver 0x537db0, der für gesperrte Empfänger nur Art 2 und Arten
// ab 0x13 durchlässt. Die Ablaufsteuerung betrifft das nicht: Die Wurzel liegt nie in einem gesperrten Teilbaum.
// Gesperrt werden nur der Einsatz selbst (0x4edb00 sperrt sich nach dem Laden, receivers_block_538320(self)) und der
// Teilbaum des Elters der Klassen 0x34 (entry_34_message_52b9f0) und 0x20 (0x530d80), beide Kinder des Einsatzes
// (0x4edb00 legt sie an, 0x34 mit Elter self, 0x20 über table_instance_new_20_530c30 mit Elter 0x5b7e88). Die
// Sperre wirkt nur abwärts (list_walk_recursive 0x537b60), also nie auf die Wurzel. Darum bleibt der Kern
// originalgetreu; Test "game: Flow gesperrter Einsatz meldet sein Ende trotzdem der Wurzel".
#include "game/flow.h"

#include "core/log.h"

#include <cstdio>
#include <memory>

namespace restta::game {

namespace {

// Nachricht mit a und b (input_dispatch bzw. table_instance_new mit zwei Werten).
MsgArgs ab(int64_t a, int64_t b) {
    MsgArgs m;
    m.a = a;
    m.b = b;
    return m;
}

// Zweites Argument von TaskKernel::set_blocked: Sperre lösen.
constexpr bool kUnblocked = false;

}  // namespace

// --- Flow ---

Flow::Flow(TaskKernel& kernel, FrameTimers& timers, const FrameClock& clock, FlowHost& host, FlowOptions options)
    : kernel_(kernel), timers_(timers), clock_(clock), host_(host), options_(options) {}

double Flow::tick_seconds() const {
    return clock_.time().seconds;
}

void Flow::register_classes() {
    // table_entry_1_register_402580: Klasse 1, Handler 0x4025f0, Daten 4 Byte.
    kernel_.register_class(kRootClass, [this]() { return std::make_unique<RootTask>(*this); }, "Root");

    FadeServices fs;
    fs.timers = &timers_;
    fs.tick_seconds = [this]() { return static_cast<float>(tick_seconds()); };
    fs.set_sfx_volume = [this](float v) { host_.set_sfx_volume(v); };
    fs.reload_image = [this]() { host_.reload_fade_image(); };
    fs.announce = [this](TaskId id) { fade_ = id; };
    register_fade_class(kernel_, fs);

    TransitionServices ts;
    ts.timers = &timers_;
    ts.tick_seconds = [this]() { return static_cast<float>(tick_seconds()); };
    ts.fade = [this]() { return fade_; };
    ts.close_sound_streams = [this]() { host_.close_sound_streams(); };
    register_transition_class(kernel_, ts);
}

TaskId Flow::start() {
    const TaskId r = kernel_.spawn(kRootClass, {});
    // Original: ohne Wurzel "Reinstall Required" (reinstall_message 0x401e30) und Ende.
    if (!r) log::error("Ablaufsteuerung: Wurzel nicht angelegt");
    return r;
}

void Flow::shutdown() {
    if (kernel_.get(root_)) kernel_.destroy_now(root_, 0);
}

// --- RootTask ---

RootTask::RootTask(Flow& flow) : flow_(flow) {}

int64_t RootTask::on_message(TaskKernel& k, Msg msg, const MsgArgs& args) {
    // ABWEICHUNG: Nach Destroy nimmt die Wurzel nichts mehr an. Das Original kehrt bei Art 2 ohne 0x538140 zurück; die
    // Kinder bekommen dort kein Art 2 und melden sich nicht. Der Kern baut die Kinder immer ab und schickt der Wurzel
    // dabei ChildEnded, auf das sie sonst mit Moduswechseln und neuen Zuständen antworten würde.
    if (dying_) return 0;
    switch (msg) {
        case Msg::Create:
            on_create(k);
            return 0;
        case Msg::Destroy:
            on_destroy(k);
            return 0;
        case Msg::ChildEnded:
            on_child_ended(k, args);
            return 0;
        case Msg::FrameTimer:
            flow_.host_.root_tick();
            return 0;
        case Msg::QuitKey:
            flow_.host_.log_line("Alt-F4 has been pressed!...Exiting...");
            k.finish(id(), 0);
            return 0;
        case Msg::GraphicsReload:
            flow_.host_.load_fonts();
            return 0;
        case Msg::TransitionShown:
            on_transition_shown(k, args);
            return 0;
        case Msg::TransitionNext:
            on_transition_next(k, args);
            return 0;
        default:
            return 0;
    }
}

// Art 1 (0x402626), Reihenfolge 3.1.3 mit den Marken aus 3.2.
void RootTask::on_create(TaskKernel& k) {
    FlowHost& host = flow_.host_;
    // Block 0x5b18f0 nullen, 0x5b1b24 = Wurzel. 0x5d2230 = 1 schaltet im Original "Version expired..." ab (entfällt),
    // Startzeit als ctime-Text nach 0x5b1920 (Nutzer offen), Klassen eintragen (tables_register_all_403110: hier
    // register_classes und die Module selbst), Vollbild-Ansicht mit schwarzem Hintergrund (gehört dem Renderer).
    flow_.root_ = id();
    flow_.transition_ = {};
    flow_.mission_ = {};
    timer_ = flow_.timers_.add(id(), 1, TimerRepeat);
    host.checkpoint("ROOT: START");
    host.load_fonts();
    host.checkpoint("ROOT: Load Fonts");
    // Ton-Init, Gitterobjekt 0x481610, Knotenpool (500), global_5b7b3c_reload_4aed70.
    host.init_sound();
    host.checkpoint("ROOT: Platman Init");
    // Blende; ihr Create meldet sich über FadeServices::announce (0x5b1bb0).
    k.spawn(kFadeClass, id());
    host.checkpoint("ROOT: Transition controller");
    // Eingabe-Task. ABWEICHUNG: eigenes Feld; im Original landen Blende und Eingabe nacheinander in 0x5b1900.
    flow_.input_ = k.spawn(kInputTaskClass, id());
    host.checkpoint("ROOT: Input task");
    if (flow_.options_.start_mission) {
        // Startschalter --mission (Testläufe, eigener Weg): ohne Front End und Filme wie nach LaunchTeam weiter. Den
        // Fall "Zustand endet in seinem eigenen Create" (architektur.md 16) trifft das nicht: Die Wurzel endet hier
        // nicht, der Übergang entsteht wie nach ChildEnded des Front Ends, und der Einsatz verschiebt ein Ende beim
        // Laden bis nach dem Entsperren (mission/mission_task.cpp abort_load).
        host.log_line("[ROOT]: Startschalter --mission: Einsatz ohne Front End");
        change_to_game_display(k);
        host.checkpoint("ROOT: First task created");
        host.bind_sound_to_window();
        host.settle_clock();
        host.checkpoint("ROOT: Done");
        return;
    }
    // Seit der Vorbereitung von Welle 7 (Entscheidung 13.17, hebt 13.3 auf): wie das Original das Front End mit Modus 4
    // (0x32 je Film der Videotabelle, danach 0x23). Spielen oder überspringen entscheidet der Filmbildschirm
    // (ui/movie_screen.h); ohne Filmspieler schreibt er je Film "Video übersprungen".
    if (flow_.options_.play_movies) {
        host.log_line("[ROOT]: Play movies!");
        k.spawn(kFrontEndClass, id(), ab(kFrontEndMovies, 0));
    } else {
        k.spawn(kFrontEndClass, id(), ab(kFrontEndMainMenu, 0));
    }
    host.checkpoint("ROOT: First task created");
    host.bind_sound_to_window();
    host.settle_clock();
    host.checkpoint("ROOT: Done");
}

// Art 2 (0x402890).
void RootTask::on_destroy(TaskKernel& k) {
    dying_ = true;
    FlowHost& host = flow_.host_;
    // Ton schließen (0x55c290); Spielerdaten (0x4aeda0), Listen (0x491f60), die vier Schriften und die Ansicht gehören
    // im Neubau ihren Modulen.
    host.close_sound();
    if (timer_ != 0) flow_.timers_.remove(timer_);
    timer_ = 0;
    host.request_quit();
    k.clear_queue();
    flow_.root_ = {};
}

// Art 5 (0x402947): a = Klasse des Kindes, b = Ergebnis. Beim Einsatz liest das Original *b (Zeiger), hier ist b der
// Wert selbst (Abweichung im Protokoll des Kerns, start-schleife.md 4.3).
void RootTask::on_child_ended(TaskKernel& k, const MsgArgs& args) {
    FlowHost& host = flow_.host_;
    const int64_t r = args.b;
    switch (static_cast<TaskClass>(args.a)) {
        case kFrontEndClass:
            if (r == kFrontEndQuit)
                k.finish(id(), 0);
            else if (r == kFrontEndStartMission)
                change_to_game_display(k);
            return;
        case kMissionClass: {
            char line[96];
            std::snprintf(line, sizeof line, "Changing to default resolution of %dx%d for the front end.", 640, 480);
            host.log_line(line);
            if (!host.set_display_front_end()) host.log_line("Unable to reinitialise the driver!");
            host.center_window();
            host.log_line(">Informing all tasks of a VRAM flush...");
            k.broadcast(id(), Msg::GraphicsReload);
            host.log_line(">Purged.");
            if (r == kMissionRestart) {
                change_to_game_display(k);
                return;
            }
            const TaskId t = k.spawn(kTransitionClass, id(), ab(kMissionClass, r));
            flow_.transition_ = t;
            if (r == 3 || r == 2) {
                // 0x111a(1) bei 3, 0x111a(2) bei 2; Blende auf 1.0 in 4.0 s mit Rückmeldung an den Übergang.
                transition_set_style(k, t, r == 3 ? 1 : 2);
                fade_start(k, flow_.fade_, {t, 0, 0}, {1.0f, 4.0f});
            } else {
                transition_swap_flag_a(k, t, 1);  // send_1117_to_5b191c_52c9c0(1)
                transition_swap_flag_b(k, t, 1);  // send_1118_to_5b191c_52c9f0(1)
                transition_set_text1(k, t, host.locale_text(kReturningToHqLine), -1);
                fade_start(k, flow_.fade_, {t, 0, 0}, {1.0f, kTransitionFadeSeconds});
            }
            return;
        }
        case kDemoClass:
            k.spawn(kFrontEndClass, id(), ab(kFrontEndMainMenu, 0));
            return;
        default:
            return;
    }
}

// change_resolution_640x480_402e80. ORIGINAL: Die Logzeile nennt immer 640x480, auch für die Benutzerauflösung.
void RootTask::change_to_game_display(TaskKernel& k) {
    FlowHost& host = flow_.host_;
    char line[96];
    std::snprintf(line, sizeof line, "Changing to user defined resolution of %dx%d for the game.", 640, 480);
    host.log_line(line);
    if (!host.set_display_game()) host.log_line("Unable to reinitialise the driver!");
    host.center_window();
    k.broadcast(id(), Msg::GraphicsReload);
    host.settle_clock();
    flow_.transition_ = k.spawn(kTransitionClass, id(), ab(kFrontEndClass, 0));
}

// 0x1113 (0x402bc8): der Übergang ist eingeblendet, a = Herkunft, b = Ergebnis.
void RootTask::on_transition_shown(TaskKernel& k, const MsgArgs& args) {
    FlowHost& host = flow_.host_;
    if (args.a == kFrontEndClass) {
        // Einsatz anlegen; er lädt synchron in seinem Create. 0x5b7e88 setzt im Original der Einsatz selbst.
        flow_.mission_ = k.spawn(kMissionClass, id(), ab(0, 0));
        k.send(flow_.transition_, Msg::TransitionNext);
        return;
    }
    if (args.a != kMissionClass) return;
    const int64_t r = args.b;
    const bool teleported = host.take_teleported();
    // Vergleich ohne Vorzeichen (ja bei 0x402c0a): negative Werte zählen als groß.
    if (r >= 0 && r <= 3) {
        if (r == 1 && !teleported) {
            if (host.campaign_fresh_start()) {
                k.spawn(kFrontEndClass, id(), ab(kFrontEndTraining, 0));
            } else if (host.campaign_level_index() == kLastCampaignLevel) {
                k.spawn(kFrontEndClass, id(), ab(kFrontEndMainMenu, 0));
            } else {
                // Original reicht den Zeiger auf das Ergebnis weiter, hier den Wert.
                k.spawn(kFrontEndClass, id(), ab(kFrontEndCampaign, r));
            }
        } else {
            k.spawn(kFrontEndClass, id(), ab(kFrontEndMainMenu, 0));
        }
    }
    k.send(flow_.transition_, Msg::TransitionNext);
}

// 0x1114 (0x402b3b): der Übergang ist ausgeblendet und beendet sich, a = Herkunft.
void RootTask::on_transition_next(TaskKernel& k, const MsgArgs& args) {
    FlowHost& host = flow_.host_;
    flow_.transition_ = {};
    if (args.a == kMissionClass || args.a == kDemoClass) {
        fade_start(k, flow_.fade_, {}, {1.0f, kTransitionFadeSeconds});
    } else if (args.a == kFrontEndClass) {
        host.set_world_paused(false);
        // receivers_unblock_538370(0x5b7e88): Sperre des Einsatzes nach dem Laden lösen. Ohne Einsatz (veraltete Id)
        // geschieht nichts; im Original zeigte 0x5b7e88 dann auf einen alten Einsatz.
        k.set_blocked(flow_.mission_, kUnblocked);
        fade_start(k, flow_.fade_, {}, {1.0f, kTransitionFadeSeconds});
        host.play_stream_after_load();
    }
}

}  // namespace restta::game
