// app::Engine: besitzt die Dienste für die ganze Laufzeit, baut sie in der Startreihenfolge auf (app/startup.h,
// start-schleife.md 3.1) und beim Beenden umgekehrt ab (architektur.md 6). Subsysteme bekommen Referenzen auf genau
// die Dienste, die sie brauchen, nie die ganze Engine.
//
// Stand Welle 3: Dateien, Fenster, Ton-Gerät, Task-Kern, Zeitgeber, Spiel-Uhr, Hauptschleife, Profiler, Startablauf.
// Dienste paralleler Pakete (config::Settings mit restta.ini, game_data::LocaleTable, render::Renderer,
// audio::SoundSystem, input::InputSampler, Ablaufsteuerung) kommen bei der Integration dazu: als Mitglieder an der
// Stelle aus architektur.md 6 und als Einhänger der Startschritte (startup().set(...)). Darum bindet dieser Header
// kein Welle-3-Modul ein.
//
// Vorgaben der Engine für Startschritte:
//   CommandLine  Warnungen der Startschalter ins Log
//   EngineInit   Uhr beruhigen (frame_stats_warmup 0x533f50 am Ende von engine_init 0x533910)
//   Window       Fenster 640x480 mit OpenGL öffnen, OpenGL-Version ins Log; scheitert es, endet der Start
//   Platman      Ton-Gerät öffnen (Stille, mit --tone 0,5 s Sinus 440 Hz), außer mit --nosound oder "sound 0"
//   RootDone     Uhr beruhigen (0x533f50 in der Wurzel)
// und für das Herunterfahren: Root schließt das Ton-Gerät (Wurzel Art 2 schließt den Ton), Display das Fenster.
#pragma once

#include "app/command_line.h"
#include "app/loop.h"
#include "app/startup.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/profile.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "platform/platform.h"

#include <atomic>
#include <string>

namespace restta::app {

// Ordner mit Locale, units und missions (Schreibweise egal).
bool looks_like_game_dir(const std::string& dir);
// Spielordner: --data, sonst Ordner der Exe, dann RESTTA_DATA, dann Arbeitsverzeichnis.
std::string find_game_dir(const std::string& data_dir);

class Engine {
public:
    explicit Engine(const CommandLine& command_line);
    ~Engine();  // ruft stop()
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Startablauf. false: ein Schritt ist gescheitert (Log), Exit-Code ungleich 0.
    bool start();
    // Hauptschleife mit den Grenzen aus den Startschaltern (--frames, --ticks, --novsync). Rückgabe: Exit-Code.
    int run();
    // Herunterfahren (einmalig, auch nach gescheitertem Start).
    void stop();

    // Einstellungen der Schleife aus den Startschaltern.
    LoopConfig loop_config() const;

    const CommandLine& command_line() const { return command_line_; }
    const std::string& game_dir() const { return game_dir_; }
    bool has_game_data() const { return has_game_data_; }

    Profiler& profiler() { return profiler_; }
    files::FileSystem& files() { return files_; }
    platform::Window& window() { return window_; }
    platform::AudioDevice& audio() { return audio_; }
    TaskKernel& kernel() { return kernel_; }
    FrameTimers& frame_timers() { return frame_timers_; }
    MsTimers& ms_timers() { return ms_timers_; }
    FrameClock& game_clock() { return game_clock_; }
    MainLoop& loop() { return loop_; }
    Startup& startup() { return startup_; }

private:
    bool open_window();
    bool open_audio();

    // Reihenfolge der Mitglieder = Reihenfolge des Aufbaus (architektur.md 6), Abbau umgekehrt.
    CommandLine command_line_;
    std::string game_dir_;
    bool has_game_data_ = false;
    Profiler profiler_;
    files::FileSystem files_;
    platform::Window window_;
    std::atomic<int> tone_frames_{0};  // vor audio_: der Ton-Thread liest es bis audio_.close()
    platform::AudioDevice audio_;
    TaskKernel kernel_;
    FrameTimers frame_timers_;
    MsTimers ms_timers_;
    FrameClock game_clock_;  // Spiel-Uhr, logische Zeit ab 0 (app/tick_runner.h)
    MainLoop loop_;
    Startup startup_;
};

}  // namespace restta::app
