// Startablauf und Herunterfahren in der Reihenfolge des Originals (docs/engine/start-schleife.md 3.1, 3.1.2, 3.1.3,
// 3.11) mit den Logmarken aus 3.2 (core/profile.h als [BTPROFILE]-Ersatz).
//
// Die Schritte sind benannte Einhänger: Vorgabe je Schritt ist nichts außer der Logmarke (wenige Schritte haben eine
// kleine Vorgabe, siehe start_steps()). app::Engine und später die Integration hängen die echten Dienste ein
// (config::Settings, game_data::LocaleTable, render::Renderer, audio::SoundSystem, Ablaufsteuerung game/flow.h).
// Darum bindet dieser Header kein Modul über core ein.
//
// Reihenfolge und Marken (Marke = profile_checkpoint 0x534c10 nach dem Schritt):
//   Logzeilen "WinMain: Starting...", "STMAIN: Initialising engine...", "STMAIN: Retrieving game options..."
//   Settings        Einstellungen lesen und anwenden (options_read 0x402f90, options_apply 0x402fe0)
//   CommandLine     Startschalter wirken, überschreiben Einstellungen für diesen Lauf (game_winmain 0x401b10)
//   EngineInit      engine_init 0x533910 (Profiler-Uhr über profile_init 0x534800, Uhr warmlaufen 0x533f50)
//   WorldFiles      Pfade EXPORT/Pows/tset.dat, qtset.dat, materials.dat (0x534020, 0x534060, 0x5340a0)
//   Logzeile "STMAIN: Initialising game..." (game_init 0x401e70)
//   Language        Sprache und Locale (0x401700, 0x401a70)
//   Window          Hauptfenster 640x480 (create_main_window 0x401fe0)
//   SoundProbe      Ton-Init und sofort wieder zu (sound_init_4f3ab0, sound_close 0x4f4010)  -> "ROOT: Sound Init"
//   Display         Treiber, Anzeige, Front End 640x480 (driver_open 0x4013e0, display_create 0x5351e0), Fenster
//                   zentrieren; Profiler-Uhr neu (profile_clock_reset 0x534bf0)                -> "START"
//   Precache        precache_non_terrain 0x402480 (misst nur eine leere Zeitspanne)           -> "PRECACHE"
//   ShowWindow      zentrieren, ShowWindow
//   Wurzel-Task, Nachricht 1 an 0x4025f0 (3.1.3):
//   RootStart       Task-Klassen eintragen, Ansicht, Zeitgeber der Wurzel                      -> "ROOT: START"
//   Fonts           Schriften laden (fonts_load_402dc0)                                        -> "ROOT: Load Fonts"
//   Platman         Ton-Init, Gitter, Knotenpool                                               -> "ROOT: Platman Init"
//   Fade            Blende, Task 0x3a                                             -> "ROOT: Transition controller"
//   InputTask       Eingabe, Task 2                                                            -> "ROOT: Input task"
//   IntroMovies     ohne nomovies: "[ROOT]: Play movies!"; Videos werden übersprungen (Entscheidung 13.3)
//   FirstTask       Front End, Task 0x22                                          -> "ROOT: First task created"
//   RootDone        Ton ans Fenster, Uhr warmlaufen (0x533f50)                                 -> "ROOT: Done"
//   GameCreated     Wurzel angelegt (table_entry_1_register_402580)                            -> "CREATEGAME"
//   Logzeile "STMAIN: Game initialisation successfull."
//   Cbugeye         mit Schalter cbugeye: 0x52b970(4, 1), Bedeutung offen
#pragma once

#include "core/profile.h"

#include <cstdint>
#include <functional>
#include <span>
#include <string_view>

namespace restta::app {

enum class StartStep : uint8_t {
    Settings,
    CommandLine,
    EngineInit,
    WorldFiles,
    Language,
    Window,
    SoundProbe,
    Display,
    Precache,
    ShowWindow,
    RootStart,
    Fonts,
    Platman,
    Fade,
    InputTask,
    IntroMovies,
    FirstTask,
    RootDone,
    GameCreated,
    Cbugeye,
};
inline constexpr int kStartStepCount = 20;

// Herunterfahren (3.1 Nr. 10, 3.11): game_shutdown 0x402100, dann engine_shutdown 0x533aa0.
enum class StopStep : uint8_t {
    Root,     // Wurzel zerstören, falls sie noch lebt (global_5b1b24_release 0x402d10)
    Display,  // Fenster verstecken, Anzeige freigeben, Treiber entladen, Fenster zerstören
    Locale,   // Locale frei
    Engine,   // engine_shutdown 0x533aa0: Eingabe beenden, Pools und Speicher frei
};
inline constexpr int kStopStepCount = 4;

struct StartStepInfo {
    StartStep step;
    const char* name;       // für das Log
    const char* marker;     // Logmarke nach dem Schritt (start-schleife.md 3.2), nullptr = keine
    bool reset_profiler;    // vor der Marke (bzw. nach dem Schritt) die Profiler-Uhr auf jetzt
    const char* source;     // Beleg im Original
};

// Alle Schritte in Reihenfolge.
std::span<const StartStepInfo> start_steps();
const StartStepInfo& start_step_info(StartStep step);

// Intro-Filme, die das Original ohne "nomovies" zeigt, in der Reihenfolge der Videotabelle 0x58cf04
// (docs/engine/ton-video.md 2.4). Vorläufig hier, bis die Videotabelle als Exe-Tabelle kommt (Welle 4).
std::span<const char* const> intro_movies();

// Einhänger eines Startschritts. false bricht den Start ab (Exit-Code ungleich 0).
using StartFn = std::function<bool()>;
using StopFn = std::function<void()>;

struct StartupOptions {
    bool no_movies = false;  // Startschalter "nomovies" (0x5b1b28)
    bool cbugeye = false;    // Startschalter "cbugeye"
    // Die Wurzel kommt aus der Ablaufsteuerung (game/flow.h, Nachricht 1 an 0x4025f0) und schreibt die ROOT-Marken
    // und die Video-Zeilen selbst. Dann haben die Schritte RootStart bis RootDone weder Marke noch Vorgabe; der
    // Einhänger von RootStart legt die Wurzel an, die übrigen bleiben meist leer.
    bool root_from_flow = false;
};

class Startup {
public:
    explicit Startup(Profiler& profiler);
    ~Startup();
    Startup(const Startup&) = delete;
    Startup& operator=(const Startup&) = delete;

    // Einhänger setzen (ersetzt die Vorgabe des Schritts). Ein leerer Einhänger stellt die Vorgabe wieder her.
    void set(StartStep step, StartFn fn);
    void set(StopStep step, StopFn fn);

    // Startablauf. false: ein Schritt ist gescheitert (Log nennt ihn); was bis dahin lief, baut stop() ab.
    bool start(const StartupOptions& options);
    // Herunterfahren, auch nach gescheitertem Start. Einmalig; weitere Aufrufe tun nichts.
    void stop();

    bool started() const { return started_; }

private:
    bool run_default(StartStep step);

    Profiler& profiler_;
    StartFn start_fns_[kStartStepCount];
    StopFn stop_fns_[kStopStepCount];
    StartupOptions options_;
    bool started_ = false;
    bool attempted_ = false;
    bool stopped_ = false;
};

}  // namespace restta::app
