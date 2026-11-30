// Kern der Hauptschleife ohne Fenster: feste Ticks, Phasen, Zeichner, Uhren. Die Zeit kommt von außen, darum mit
// erfundener Zeit testbar. app::MainLoop (app/loop.h) verbindet ihn mit platform::Window.
//
// Ein Tick in der Reihenfolge von game_frame 0x402240 (start-schleife.md 3.4, architektur.md 3); "Ende?" heißt: ist
// quit_requested(), kehrt der Tick sofort zurück und es folgt kein weiterer Tick und kein Bild:
//   1 Spiel-Uhr begin_tick(n / tick_hz)                       (frame_stats_update 0x533d10)        Ende?
//   2 MsTimers.update(Tick-ms, Summe-ms)                      (time_update 0x537790, 0x5377d0)    flush, Ende?
//   3 Phase::Input                                            (input_poll 0x533660)               flush, Ende?
//   4 FrameTimers.update(ticks_in_period)                     (timers_update 0x5376d0)            flush, Ende?
//   5 ohne Pause der Welt: Phase::WorldA .. WorldE            (Objektphasen 0x536ad0 .. 0x536b70) je flush, Ende?
//   6 ohne Pause der Welt: Spiel-Uhr commit_scale             (set_time_scale 0x536630)
// Ein Bild (draw): Mess-Uhr begin_tick(jetzt), Zeichner in Einhängereihenfolge mit DrawTime, flush (views_render
// 0x5361e0 und Flush danach).
//
// Zeit (Entscheidung architektur.md 4 und 13.2): FixedClock bestimmt die fälligen Ticks (höchstens max_catch_up je
// Durchlauf, Rest verworfen). Die Spiel-Uhr bekommt die logische Zeit n / tick_hz (n = Nummer des Ticks), also bei
// 30 Hz immer 33,33 ms je Tick und Zeitfaktor 1,111; Zeitgeber und Logik hängen nur an Ticks. Die Mess-Uhr bekommt je
// Bild die echte Zeit und liefert nur Statistik (FPS) und DrawTime::seconds.
//
// ABWEICHUNG: Die ms-Zeitgeber zählen logische Zeit (Summe der Tick-Dauern). Im Original zählt time_update
// 0x537790 echte Zeit, auch die Dauer eines Ladevorgangs.
#pragma once

#include "app/loop.h"
#include "core/clock.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/tasks.h"
#include "core/timers.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace restta::app {

class TickRunner {
public:
    // game_clock: die Spiel-Uhr (Besitz beim Aufrufer, app::Engine). Erwartet eine Uhr mit Startzeit 0, weil die
    // logische Zeit bei 0 beginnt (der erste Tick ist 1 / tick_hz).
    TickRunner(TaskKernel& kernel, FrameTimers& frame_timers, MsTimers& ms_timers, FrameClock& game_clock);
    ~TickRunner();
    TickRunner(const TickRunner&) = delete;
    TickRunner& operator=(const TickRunner&) = delete;

    // Takt und Grenzen übernehmen (tick_hz, max_catch_up, max_ticks, max_frames; vsync und max_fps gehören der
    // Schleife mit Fenster). Setzt den Tick-Plan zurück; danach start().
    void configure(const LoopConfig& config);
    // Tick-Plan und Mess-Uhr auf now: der erste Tick ist sofort fällig.
    void start(double now);

    uint32_t add_phase(Phase phase, PhaseFn fn);
    uint32_t add_draw(DrawFn fn);
    // Abmelden (Phase oder Zeichner), auch aus einem laufenden Einhänger; der Eintrag wird ab sofort übersprungen.
    void remove(uint32_t handle);

    void set_world_paused(bool paused);
    bool world_paused() const { return paused_; }
    void request_quit() { quit_ = true; }
    bool quit_requested() const { return quit_; }

    // Alle jetzt fälligen Ticks ausführen (0 bis max_catch_up, nicht über max_ticks hinaus). Rückgabe: Zahl der
    // begonnenen Ticks (ein abgebrochener Tick zählt mit).
    int run_due_ticks(double now);
    // Ein Bild: Zeichner mit DrawTime{tick = ticks(), alpha = FixedClock::alpha(now), frame, seconds der Mess-Uhr}.
    DrawTime draw(double now);
    // Bild beim Laden (frame_step_402410): wie draw, aber alpha 1 (der letzte Tick ist ganz zu sehen).
    DrawTime draw_loading(double now);

    // Ein Durchlauf ohne Fenster: fällige Ticks, dann genau ein Bild, außer beim Ende mitten im Tick.
    struct Pass {
        int ticks = 0;
        bool drawn = false;
        DrawTime time;
    };
    Pass pass(double now);

    // frame_stats_warmup 0x533f50: Spiel-Uhr und Mess-Uhr beruhigen, Tick-Plan auf now (kein Nachholen).
    void settle(double now);

    // Ende erreicht: quit_requested, max_ticks oder max_frames.
    bool finished() const;

    uint64_t ticks() const { return ticks_; }
    uint64_t frames() const { return frames_; }
    uint64_t dropped_ticks() const { return fixed_.dropped(); }
    const FrameClock& game_clock() const { return game_clock_; }
    const FrameClock& measure_clock() const { return measure_; }
    double alpha(double now) const { return fixed_.alpha(now); }
    double wait_seconds(double now) const { return fixed_.wait_seconds(now); }  // bis zum nächsten Tick

private:
    struct Hook {
        uint32_t handle = 0;
        bool alive = true;
        PhaseFn phase;
        DrawFn draw;
    };
    using HookList = std::vector<std::unique_ptr<Hook>>;

    // false: Ende (quit) nach diesem Schritt.
    bool run_tick();
    bool run_phase(Phase phase);
    bool step_done();  // flush, dann Ende?
    DrawTime draw_with(double now, float alpha);
    void compact();
    HookList& phase_list(Phase phase) { return phases_[static_cast<int>(phase)]; }

    TaskKernel& kernel_;
    FrameTimers& frame_timers_;
    MsTimers& ms_timers_;
    FrameClock& game_clock_;
    FrameClock measure_;
    FixedClock fixed_;
    double tick_hz_ = 30.0;
    int max_ticks_ = 0;
    int max_frames_ = 0;

    HookList phases_[kPhaseCount];
    HookList draws_;
    uint32_t next_handle_ = 1;
    int depth_ = 0;          // laufende Aufrufe von Einhängern (verschachtelt beim Laden aus einer Phase)
    bool removed_ = false;   // es gibt abgemeldete Einträge, die beim nächsten compact() wegfallen
    bool settled_ = false;   // settle() während run_due_ticks: keine weiteren Ticks in diesem Durchlauf

    bool paused_ = false;
    bool quit_ = false;
    uint64_t ticks_ = 0;
    uint64_t frames_ = 0;
    uint64_t total_ms_ = 0;  // Summe der Spiel-Uhr beim letzten Tick (für die ms-Zeitgeber)
};

}  // namespace restta::app
