// Startablauf und Herunterfahren (app/startup.h).
#include "app/startup.h"

#include "core/log.h"

namespace restta::app {

namespace {

// Reihenfolge, Marken und Belege: start-schleife.md 3.1 bis 3.2, Nachbau src/re/game/winmain.cpp (0x401b10),
// init.cpp (0x533910, 0x401e70), Wurzel 0x4025f0.
constexpr StartStepInfo kSteps[kStartStepCount] = {
    {StartStep::Settings, "Einstellungen", nullptr, false, "options_read 0x402f90, options_apply 0x402fe0"},
    {StartStep::CommandLine, "Startschalter", nullptr, false, "game_winmain 0x401b10"},
    // profile_init 0x534800 setzt die Profiler-Uhr (profile_clock_reset 0x534bf0) mitten in engine_init.
    {StartStep::EngineInit, "Engine", nullptr, true, "engine_init 0x533910"},
    {StartStep::WorldFiles, "Weltdateien", nullptr, false, "0x534020, 0x534060, 0x5340a0"},
    {StartStep::Language, "Sprache", nullptr, false, "0x401700, 0x401a70"},
    {StartStep::Window, "Fenster", nullptr, false, "create_main_window 0x401fe0"},
    {StartStep::SoundProbe, "Tonprobe", "ROOT: Sound Init", false, "sound_init_4f3ab0, sound_close 0x4f4010"},
    {StartStep::Display, "Anzeige", "START", true, "driver_open 0x4013e0, display_create 0x5351e0, 0x534bf0"},
    {StartStep::Precache, "Vorladen", "PRECACHE", false, "precache_non_terrain 0x402480"},
    {StartStep::ShowWindow, "Fenster zeigen", nullptr, false, "game_init 0x401e70"},
    {StartStep::RootStart, "Wurzel", "ROOT: START", false, "0x4025f0 Art 1, tables_register_all_403110"},
    {StartStep::Fonts, "Schriften", "ROOT: Load Fonts", false, "fonts_load_402dc0"},
    {StartStep::Platman, "Ton und Gitter", "ROOT: Platman Init", false, "0x4025f0 Art 1"},
    {StartStep::Fade, "Blende", "ROOT: Transition controller", false, "Task 0x3a"},
    {StartStep::InputTask, "Eingabe-Task", "ROOT: Input task", false, "Task 2"},
    {StartStep::IntroMovies, "Intro-Filme", nullptr, false, "0x402839, 0x40284b"},
    {StartStep::FirstTask, "Front End", "ROOT: First task created", false, "Task 0x22"},
    {StartStep::RootDone, "Wurzel fertig", "ROOT: Done", false, "0x4025f0 Art 1, frame_stats_warmup 0x533f50"},
    {StartStep::GameCreated, "Spiel angelegt", "CREATEGAME", false, "table_entry_1_register_402580"},
    {StartStep::Cbugeye, "cbugeye", nullptr, false, "0x52b970(4, 1)"},
};

// Videotabelle 0x58cf04 (ton-video.md 2.4): genau drei Zeiger, ohne Endmarke (hinter dem dritten Zeiger beginnt der
// Text, Datentest in tests/app/test_command_line.cpp). Dass das Front End die Filme beim Start in dieser Reihenfolge
// zeigt, ist vermutet (ton-video.md 3.8).
constexpr const char* kIntroMovies[] = {"FMV/Hasbro Logo.avi", "FMV/Bluetongue Logo.avi", "FMV/Starship Troopers.avi"};

constexpr int index_of(StartStep s) { return static_cast<int>(s); }

}  // namespace

std::span<const StartStepInfo> start_steps() { return kSteps; }

const StartStepInfo& start_step_info(StartStep step) { return kSteps[index_of(step)]; }

std::span<const char* const> intro_movies() { return kIntroMovies; }

Startup::Startup(Profiler& profiler) : profiler_(profiler) {}

Startup::~Startup() = default;

void Startup::set(StartStep step, StartFn fn) { start_fns_[index_of(step)] = std::move(fn); }

void Startup::set(StopStep step, StopFn fn) { stop_fns_[static_cast<int>(step)] = std::move(fn); }

bool Startup::run_default(StartStep step) {
    switch (step) {
    case StartStep::Precache:
        // precache_non_terrain 0x402480: nur noch die beiden Zeilen um eine leere Zeitmessung.
        log::info(">> Begin non-terrain precaching...");
        log::info("<< End non-terrain precaching  [Took %.2f seconds]......", 0.0);
        return true;
    case StartStep::IntroMovies:
        // Entscheidung 13.3: bis Meilenstein 7 keine Videos. Ohne nomovies wie im Original die Logzeile
        // (0x40284b, Text 0x560824), dann je Film "Video übersprungen" und weiter wie nach dem Ende der Filme.
        if (!options_.no_movies) {
            log::info("[ROOT]: Play movies!");
            for (const char* path : kIntroMovies) log::info("Video übersprungen: %s", path);
        }
        return true;
    case StartStep::Cbugeye:
        if (options_.cbugeye) log::info("cbugeye: ohne Wirkung (0x52b970(4, 1), Bedeutung offen)");
        return true;
    default:
        return true;  // Vorgabe: nur die Logmarke
    }
}

bool Startup::start(const StartupOptions& options) {
    options_ = options;
    attempted_ = true;
    // Zeilen aus game_winmain 0x401b10. ABWEICHUNG: Im Original gehen sie verloren, weil das Log erst mit
    // "debuglog" angeht (start-schleife.md 3.12); hier steht das Log von Anfang an.
    log::info("WinMain: Starting...");
    log::info("STMAIN: Initialising engine...");
    log::info("STMAIN: Retrieving game options...");
    for (const StartStepInfo& s : kSteps) {
        if (s.step == StartStep::Language) log::info("STMAIN: Initialising game...");  // game_init 0x401e70
        const StartFn& fn = start_fns_[index_of(s.step)];
        const bool by_flow = options_.root_from_flow && index_of(s.step) >= index_of(StartStep::RootStart) &&
                             index_of(s.step) <= index_of(StartStep::RootDone);
        const bool ok = fn ? fn() : (by_flow || run_default(s.step));
        if (!ok) {
            // ABWEICHUNG: game_winmain beendet sich nach gescheitertem engine_init oder game_init mit 0; hier mit
            // einem Exit-Code ungleich 0 (architektur.md 9), den der Aufrufer aus false macht.
            log::error("Start abgebrochen im Schritt %s (%s)", s.name, s.source);
            return false;
        }
        if (s.reset_profiler) profiler_.reset();
        if (s.marker && !by_flow) profiler_.checkpoint("%s", s.marker);
        if (s.step == StartStep::GameCreated) log::info("STMAIN: Game initialisation successfull.");
    }
    started_ = true;
    return true;
}

void Startup::stop() {
    if (stopped_ || !attempted_) return;
    stopped_ = true;
    auto run = [this](StopStep s) {
        if (const StopFn& fn = stop_fns_[static_cast<int>(s)]) fn();
    };
    // game_winmain 0x401b10 nach der Schleife, game_shutdown 0x402100, engine_shutdown 0x533aa0.
    log::info("WinMain: Finishing...");
    log::info("STMAIN: Deinitialising game...");
    run(StopStep::Root);
    run(StopStep::Display);
    run(StopStep::Locale);
    log::info("STMAIN: Game Deinitialisation successfull.");
    run(StopStep::Engine);
}

}  // namespace restta::app
