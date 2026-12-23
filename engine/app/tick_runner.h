// Kern der Hauptschleife ohne Fenster: feste Ticks, Phasen, Zeichner, Uhren. Die Zeit kommt von außen, darum mit
// erfundener Zeit testbar. app::MainLoop (app/loop.h) verbindet ihn mit platform::Window.
//
// Ein Tick in der Reihenfolge von game_frame 0x402240 (start-schleife.md 3.4, architektur.md 3); "Ende?" heißt: ist
// quit_requested(), kehrt der Tick sofort zurück und es folgt kein weiterer Tick und kein Bild:
//   1 Spiel-Uhr begin_step(1 / tick_hz)                       (frame_stats_update 0x533d10)        Ende?
//   2 MsTimers.update(Tick-ms, Summe-ms)                      (time_update 0x537790, 0x5377d0)    flush, Ende?
//   3 Phase::Input                                            (input_poll 0x533660)               flush, Ende?
//   4 FrameTimers.update(ticks_in_period)                     (timers_update 0x5376d0)            flush, Ende?
//   5 ohne Pause der Welt: Phase::WorldA .. WorldE            (Objektphasen 0x536ad0 .. 0x536b70) je flush, Ende?
//   6 ohne Pause der Welt: Spiel-Uhr commit_scale             (set_time_scale 0x536630)
// Ein Bild (draw): Mess-Uhr begin_tick(jetzt), Zeichner in Einhängereihenfolge mit DrawTime, flush (views_render
// 0x5361e0 und Flush danach).
//
// Zeit (Entscheidung architektur.md 4 und 13.2): FixedClock bestimmt die fälligen Ticks (höchstens max_catch_up je
// Durchlauf, Rest verworfen). Die Spiel-Uhr bekommt feste Schritte von 1 / tick_hz, also bei
// 30 Hz immer 33,33 ms je Tick und Zeitfaktor 1,111; Zeitgeber und Logik hängen nur an Ticks. Die Mess-Uhr bekommt je
// Bild die echte Zeit und liefert nur Statistik (FPS) und DrawTime::seconds.
//
// ABWEICHUNG: Die ms-Zeitgeber zählen logische Zeit (Summe der Tick-Dauern). Im Original zählt time_update
// 0x537790 echte Zeit, auch die Dauer eines Ladevorgangs.
//
// Speed-Modus (Entscheidungen 13.41 und 13.42, app/speed.h): Der Tick selbst bleibt gleich, nur wie viele je Durchlauf
// laufen und wann gezeichnet wird, ändert sich. Nach jedem Tick, in dieser Reihenfolge: LoopConfig::after_tick (Skript,
// Eingaben) und flush, dann, wenn LoopConfig::draw_wanted es will, ein Bild mit alpha 1 und der Rückruf set_present.
// Darum hängt das Ergebnis nur an Ticks und Eingaben, nie an der Uhr oder der Bildrate. Faktor N: je fälligem
// Schritt der festen Taktung N Ticks (höchstens max_catch_up * N Rückstand); Faktor 0: Ticks, bis kSpeedSlice
// verbraucht ist. Beides gibt spätestens nach kSpeedSlice die Kontrolle zurück (set_clock).
//
// Zeitquelle (Karte 3472, 13.76, core/time_source.h): Der Kern besitzt die eine TimeSource. Jeder gelaufene Tick ist
// genau ein step() zu Beginn des Ticks (während Tick n gilt also time().tick() == n), auch bei Pause der Welt, im
// Zeitraffer und kopflos; verworfene Ticks und die Dauer eines Ladevorgangs zählen nicht. Ton, Film und alles mit
// eigener Position melden sich mit on_jump an. Sprünge nur über time().jump(): Laden und Szenenwechsel ruft, wer sie
// auslöst; das Ende eines Zeitraffers (set_speed zurück auf 1) meldet der Kern selbst als Überspringen ohne
// Zeitversatz. Verworfene Ticks lösen keinen Sprung aus: Er änderte den Ablauf der Logik je nach Rechner (13.41).
// Jeder Sprung steht im Log; Debug "time" (register_debug) zeigt Stand, Sprünge und Zuhörer.
#pragma once

#include "app/loop.h"
#include "app/speed.h"
#include "core/clock.h"
#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/tasks.h"
#include "core/time_source.h"
#include "core/timers.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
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
    TickRunner(TickRunner&&) = delete;
    TickRunner& operator=(TickRunner&&) = delete;

    // Takt und Grenzen übernehmen (tick_hz, max_catch_up, max_ticks, max_frames, speed, headless, draw_wanted,
    // after_tick; vsync und max_fps gehören der Schleife mit Fenster). Setzt den Tick-Plan zurück; danach start().
    // Kopflos gibt es ohne Wunsch keine Bilder, darum zählt max_frames dort als max_ticks (falls das 0 ist).
    void configure(const LoopConfig& config);
    // Tick-Plan und Mess-Uhr auf now: der erste Tick ist sofort fällig. Mit after_tick kommt einmal after_tick(0),
    // damit der Empfänger vor dem ersten Bild weiß, dass er je Tick arbeitet.
    void start(double now);

    // Uhr für den Speed-Modus (Zeitscheibe, Abstand der Bilder); ohne sie gilt das übergebene now.
    void set_clock(std::function<double()> clock) { clock_ = std::move(clock); }
    // Nach jedem Bild, das draw_wanted verlangt hat (die Schleife tauscht dann die Puffer).
    void set_present(std::function<void()> present) { present_ = std::move(present); }
    // Faktor im Lauf ändern; wirkt nach dem laufenden Tick.
    void set_speed(int factor);
    int speed() const { return speed_; }
    bool headless() const { return headless_; }
    bool speed_mode() const;
    // War dieser Lauf seit configure() irgendwann im Speed-Modus?
    bool speed_used() const { return speed_used_; }

    uint32_t add_phase(Phase phase, PhaseFn fn);
    uint32_t add_draw(DrawFn fn);
    // Abmelden (Phase oder Zeichner), auch aus einem laufenden Einhänger; der Eintrag wird ab sofort übersprungen.
    void remove(uint32_t handle);

    void set_world_paused(bool paused);
    bool world_paused() const { return paused_; }
    void request_quit() { quit_ = true; }
    bool quit_requested() const { return quit_; }

    // Alle jetzt fälligen Ticks ausführen (0 bis max_catch_up, nicht über max_ticks hinaus; im Speed-Modus nach dem
    // Faktor, siehe oben). Rückgabe: Zahl der begonnenen Ticks (ein abgebrochener Tick zählt mit).
    int run_due_ticks(double now);
    // Soll die Schleife jetzt ein Bild zeichnen? Ohne Speed-Modus immer, kopflos nie, sonst höchstens etwa 30 je
    // Sekunde.
    bool frame_due(double now) const;
    // Ein Bild: Zeichner mit DrawTime{tick = ticks(), alpha = FixedClock::alpha(now), frame, seconds der Mess-Uhr}; im
    // Speed-Modus alpha 1.
    DrawTime draw(double now);
    // Bild beim Laden (frame_step_402410): wie draw, aber alpha 1 (der letzte Tick ist ganz zu sehen).
    DrawTime draw_loading(double now);
    // Dasselbe für die Schleife: kopflos nur flush ohne Bild (false: nichts zu tauschen).
    bool loading_step(double now);

    // Ein Durchlauf ohne Fenster: fällige Ticks, dann genau ein Bild (im Speed-Modus nur, wenn frame_due), außer beim
    // Ende mitten im Tick.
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

    // Die eine Zeitquelle (siehe oben). configure() übernimmt einen anderen Takt nur, solange noch kein Tick gelaufen
    // und niemand angemeldet ist.
    TimeSource& time() { return time_; }
    const TimeSource& time() const { return time_; }
    // Zeilen "schlüssel: wert" des Debug-Befehls "time" und die Anmeldung dazu. Der Aufrufer hält die Anmeldung und
    // gibt sie vor dem Register frei.
    std::vector<std::string> time_lines() const;
    [[nodiscard]] debug::Registration register_debug(debug::Registry& registry);

    uint64_t ticks() const { return ticks_; }
    uint64_t frames() const { return frames_; }
    uint64_t dropped_ticks() const { return dropped_; }
    const FrameClock& game_clock() const { return game_clock_; }
    const FrameClock& measure_clock() const { return measure_; }
    double alpha(double now) const { return fixed_.alpha(now); }
    // Sekunden bis zum nächsten Tick (Faktor 0 oder offene Ticks: 0).
    double wait_seconds(double now) const;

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
    bool after_tick(double now);  // after_tick, flush, verlangtes Bild
    bool limit_reached() const;   // --ticks bzw. im Speed-Modus --frames erreicht
    // Zeitscheibe des Speed-Modus: Nachrichten und Bild nicht verhungern lassen (ohne Uhr nach kUnclockedBatch).
    bool slice_over(double now, int started) const;
    double time_now(double now) const { return clock_ ? clock_() : now; }
    void take_due_steps(double now);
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
    int max_catch_up_ = 5;

    // Speed-Modus
    int speed_ = 1;
    bool headless_ = false;
    bool speed_used_ = false;
    std::function<bool(uint64_t)> draw_wanted_;
    std::function<void(uint64_t)> after_tick_;
    std::function<double()> clock_;
    std::function<void()> present_;
    uint64_t owed_ = 0;        // fällige, noch nicht gerechnete Ticks
    uint64_t dropped_ = 0;     // verworfene Ticks
    bool reschedule_ = false;  // Tick-Plan beim nächsten Durchlauf neu ansetzen (nach Faktor 0 oder Faktorwechsel)
    bool speed_changed_ = false;
    double last_draw_ = -1.0;  // Zeit des letzten Bildes, < 0: noch keines

    HookList phases_[kPhaseCount];
    HookList draws_;
    uint32_t next_handle_ = 1;
    int depth_ = 0;         // laufende Aufrufe von Einhängern (verschachtelt beim Laden aus einer Phase)
    bool removed_ = false;  // es gibt abgemeldete Einträge, die beim nächsten compact() wegfallen
    bool settled_ = false;  // settle() während run_due_ticks: keine weiteren Ticks in diesem Durchlauf

    bool paused_ = false;
    bool quit_ = false;
    uint64_t ticks_ = 0;
    uint64_t frames_ = 0;
    uint64_t total_ms_ = 0;  // Summe der Spiel-Uhr beim letzten Tick (für die ms-Zeitgeber)

    // Zeitquelle und der erste Zuhörer: Log und Merker für Debug "time".
    struct LastJump {
        uint64_t tick = 0;
        JumpReason why = JumpReason::Load;
    };
    void watch_jumps();
    TimeSource time_;
    JumpSubscription jump_log_;
    std::optional<LastJump> last_jump_;
};

}  // namespace restta::app
