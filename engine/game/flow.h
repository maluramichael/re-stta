// Ablaufsteuerung: Wurzel-Task (Klasse 1, Handler 0x4025f0) mit Blende (0x3a) und Übergang (0x3b), Tabelle 3.7 in
// docs/engine/start-schleife.md. Die Wurzel schaltet zwischen Front End (0x22), Einsatz (4) und Demo (0xfb) und
// beendet das Programm.
//
// Die Ablaufsteuerung kennt app::MainLoop nicht. Alles, was sie von außen braucht (Anzeige, Fenster, Ton, Log,
// Locale, Kampagnenzustand, Ende, Pause der Welt, Uhr), geht über FlowHost. Front End, Einsatz, Eingabe-Task und Demo
// tragen ihre Klassen selbst beim Kern ein (Module ui, mission, input); fehlt eine Klasse, legt die Wurzel nichts an
// (TaskKernel::spawn warnt) und läuft weiter.
//
// Videos: Die einzige Stelle der Tabelle 3.7 mit Filmen ist das Anlegen der Wurzel ohne `nomovies`: Das Original legt
// das Front End mit Modus 4 an, das zeigt die drei Filme der Videotabelle 0x58cf04 (Bildschirm 0x32,
// entry_32_message_52d1a0) und danach das Hauptmenü 0x23 (entry_22_message_52abf0). Seit der Vorbereitung von Welle 7
// (Entscheidung 13.17) tut die Wurzel das ebenso; bis dahin schrieb sie "Video übersprungen" (13.3, aufgehoben).
#pragma once

#include "core/frame_clock.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/fade.h"
#include "game/transition.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace restta::game {

// Klassen der großen Zustände (start-schleife.md 3.5.1).
inline constexpr TaskClass kRootClass = 1;
inline constexpr TaskClass kInputTaskClass = 2;
inline constexpr TaskClass kMissionClass = 4;
inline constexpr TaskClass kFrontEndClass = 0x22;
inline constexpr TaskClass kDemoClass = 0xfb;

// Modus des Front Ends (a in Create, Fallunterscheidung in 0x52abf0 ab 0x52adc2): 0 Hauptmenü (0x23),
// 1 Kampagne mit dem Zug (0x28, b weitergereicht), 3 Trainingsauswahl (0x31), 4 Filme (0x32). Namen vermutet aus
// den Bildschirmen, die sie anlegen.
inline constexpr int64_t kFrontEndMainMenu = 0;
inline constexpr int64_t kFrontEndCampaign = 1;
inline constexpr int64_t kFrontEndTraining = 3;
inline constexpr int64_t kFrontEndMovies = 4;

// Ergebnisse von Front End und Einsatz (b von ChildEnded). Werte belegt (0x4025f0). Beim Einsatz ist seit Welle 5 auch
// die Bedeutung belegt (architektur.md 16, Befund w5-einsatz an der Nachricht 0x924 in fn_4edb00): 0 Abbruch durch den
// Spieler, 1 Ziele erreicht, 2 Ziele verfehlt, 3 Leutnant tot, 4 Neustart.
inline constexpr int64_t kFrontEndQuit = 0;  // Programmende
inline constexpr int64_t kFrontEndStartMission = 1;
inline constexpr int64_t kMissionAborted = 0;         // 0x924(0), Logzeile 0x585048
inline constexpr int64_t kMissionWon = 1;             // 0x924(1), Logzeile 0x584fbc
inline constexpr int64_t kMissionLost = 2;            // 0x924(2), Logzeile 0x584f40
inline constexpr int64_t kMissionLieutenantDead = 3;  // 0x924(3), Logzeile 0x584ee0
inline constexpr int64_t kMissionRestart = 4;         // Übergang wie vom Front End, neuer Einsatz
// Kampagnenstufe, nach der die Wurzel ins Hauptmenü statt in die Kampagne geht (0x402c4e: Index 0x18, letzter
// Eintrag der Leveltabelle 0x596478 mit 25 Einträgen; Bedeutung "letzter Einsatz" vermutet).
inline constexpr int kLastCampaignLevel = 0x18;

// Locale-Zeile des Übergangs nach einem Einsatz (locale_get_string(0x414) bei 0x402ae5).
inline constexpr int kReturningToHqLine = 1044;

// Die Intro-Filme stehen seit der Vorbereitung von Welle 4 nur noch in der Videotabelle video/video_table.h.

// Was die Ablaufsteuerung von außen braucht. Umgesetzt von app::Engine (w3-loop) bzw. Attrappen im Test.
class FlowHost {
public:
    virtual ~FlowHost() = default;

    // Anzeige: Front End 640x480 (Renderertabelle +0x1c, Flags 0x83, 0x4029ab) bzw. Benutzerauflösung (Flags 0x40,
    // change_resolution_640x480_402e80). false: Fehler "Unable to reinitialise the driver!" (bt_fatal), die Wurzel
    // läuft weiter wie das Original ohne debuglog.
    virtual bool set_display_front_end() = 0;
    virtual bool set_display_game() = 0;
    virtual void center_window() = 0;  // main_window_center

    // Ton.
    virtual void init_sound() {}                // Wurzel Create: Ton-Init (sound_init_4f3ab0) und Dienste der Welt
    virtual void bind_sound_to_window() {}      // sound_set_window, Ende von Create
    virtual void close_sound_streams() {}       // sound_stream_close_all_4f5230 (Übergang)
    virtual void play_stream_after_load() = 0;  // sound_stream_close_then_play_field_70_4f2300 (nach dem Einsatz-Laden)
    virtual void set_sfx_volume(float) {}       // sound_set_sfx_master_volume_4f5720 (Blende)
    virtual void close_sound() {}               // Wurzel Destroy

    // Grafik.
    virtual void load_fonts() {}         // fonts_load_402dc0: Create und GraphicsReload
    virtual void reload_fade_image() {}  // Blende bei GraphicsReload (fadeblank.ppm)

    // Log und Texte. log_line bekommt die Zeilen des Originals ohne Zeilenumbruch; checkpoint die Profiler-Marken
    // (profile_checkpoint 0x534c10, "ROOT: START" ...).
    virtual void log_line(std::string_view line) = 0;
    virtual void checkpoint(std::string_view name) { (void)name; }
    virtual std::string locale_text(int line) = 0;

    // Kampagnenzustand (0x1113 mit Herkunft 4 und Ergebnis 1).
    // 0x5bb1a4 == 1: der Zug ist ein Trainingszug (gesetzt von der Trainingsauswahl 0x52abf0 Fall 5, gelöscht vom
    // Hauptmenü 0x529c00; Befund w7-ablauf). Nach einem Sieg führt die Wurzel dann in die Trainingsauswahl (Modus 3).
    virtual bool campaign_fresh_start() = 0;
    // Index der Stufe des laufenden Zugs (index_by_name_59647c_4f0380 auf den Namen +0xd8 des Objekts aus
    // 0x4af440(0x5bb1a8)); -1, wenn unbekannt.
    virtual int campaign_level_index() = 0;
    // Whether the mission that just ended was entered by the teleporter for testers (asked once per end, then false
    // again): its win leads to the main menu, the debriefing would overwrite the saved campaign. No original.
    virtual bool take_teleported() { return false; }

    // Schleife.
    virtual void request_quit() = 0;                 // quit_request 0x533f60
    virtual void set_world_paused(bool paused) = 0;  // unk_5b18a8_set 0x402470
    virtual void settle_clock() = 0;                 // frame_stats_warmup 0x533f50

    // Art 8 der Wurzel (jeden Tick): Das Original schreibt die Uhrzeit als ctime-Text nach 0x5b1a21 (Nutzer offen,
    // start-schleife.md 7 Frage 12).
    virtual void root_tick() {}

protected:
    FlowHost() = default;
    FlowHost(const FlowHost&) = default;
    FlowHost& operator=(const FlowHost&) = default;
    FlowHost(FlowHost&&) = default;
    FlowHost& operator=(FlowHost&&) = default;
};

struct FlowOptions {
    bool play_movies = true;  // ohne Startschalter nomovies (0x5b1b28)
    // Startschalter --mission (seit Welle 6, w6-zusammenbau; kein Gegenstück im Original): Die Wurzel legt in Create
    // kein Front End an und spielt keine Filme, sondern startet wie nach LaunchTeam (Front End Ergebnis 1)
    // Benutzerauflösung, Rundruf und Übergang von 0x22 (change_resolution_640x480_402e80); ist er eingeblendet, folgt
    // der Einsatz (Klasse 4) wie gewohnt. Welcher Level, sagt der MissionHost (gewählt vor dem Anlegen der Wurzel).
    // Nach dem Einsatz geht es nach Tabelle 3.7 ins Front End zurück. Hinten angehängt: FlowOptions{movies} bleibt.
    // Seit Welle 7 nutzt auch --sweep diesen Weg (app/sweep.h); jeder weitere Einsatz kommt dort über Ergebnis 4
    // (Neustart). Filme spielt die Wurzel auf diesem Weg nie, auch ohne nomovies (13.17 gilt nur für den Start im
    // Front End).
    bool start_mission = false;
};

// Wurzel-Task. Zustand der Wurzel aus dem Block 0x5b18f0 mit eigenen Feldern statt der Globals.
class Flow;
class RootTask : public Task {
public:
    explicit RootTask(Flow& flow);
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override;

private:
    void on_create(TaskKernel& k);
    void on_destroy(TaskKernel& k);
    void on_child_ended(TaskKernel& k, const MsgArgs& args);
    void on_transition_shown(TaskKernel& k, const MsgArgs& args);
    void on_transition_next(TaskKernel& k, const MsgArgs& args);
    // change_resolution_640x480_402e80: Benutzerauflösung, Rundruf, Uhr, Übergang von 0x22.
    void change_to_game_display(TaskKernel& k);
    Flow& flow_;
    uint32_t timer_ = 0;
    bool dying_ = false;
};

// Besitzt die Verbindungen der drei Klassen (Kern, Zeitgeber, Uhr, FlowHost) und die Ids, die das Original in Globals
// hält. Lebt länger als die Tasks (wie app::Engine).
class Flow {
public:
    // clock ist die Spiel-Uhr: time().seconds ist die Dauer des laufenden Ticks (Blende und Übergang).
    Flow(TaskKernel& kernel, FrameTimers& timers, const FrameClock& clock, FlowHost& host, FlowOptions options = {});
    ~Flow() = default;
    Flow(const Flow&) = delete;
    Flow& operator=(const Flow&) = delete;
    Flow(Flow&&) = delete;
    Flow& operator=(Flow&&) = delete;

    // Trägt Wurzel (1), Blende (0x3a) und Übergang (0x3b) ein (Teil von tables_register_all_403110).
    void register_classes();
    // Legt die Wurzel ohne Elter an (table_entry_1_register_402580, Instanz nach 0x5b1b24). Ungültig bei Fehler.
    TaskId start();
    // Herunterfahren: Wurzel sofort beenden, falls sie noch lebt (global_5b1b24_release 0x402d10).
    void shutdown();

    TaskId root() const { return root_; }              // 0x5b1b24
    TaskId fade() const { return fade_; }              // 0x5b1bb0
    TaskId transition() const { return transition_; }  // 0x5b191c
    TaskId mission() const { return mission_; }        // 0x5b7e88 (setzt im Original der Einsatz selbst)
    TaskId input_task() const { return input_; }
    // Für den Zeichner der Blende (letzte Ebene); nullptr ohne Blende.
    const FadeState* fade_state() const { return game::fade_state(kernel_, fade_); }

private:
    friend class RootTask;
    // Dauer des laufenden Ticks; Blende und Übergang bekommen sie als float wie frame_seconds_get.
    double tick_seconds() const;

    TaskKernel& kernel_;
    FrameTimers& timers_;
    const FrameClock& clock_;
    FlowHost& host_;
    FlowOptions options_;
    TaskId root_;
    TaskId fade_;
    TaskId transition_;
    TaskId mission_;
    TaskId input_;
};

}  // namespace restta::game
