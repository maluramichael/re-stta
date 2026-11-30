// Hauptschleife: ein Tick in der Reihenfolge von game_frame 0x402240 (docs/engine/start-schleife.md 3.4), feste
// Taktung 30 Hz (Entscheidung docs/engine/architektur.md, Abschnitt Zeit). Subsysteme hängen sich über Phasen ein,
// die Schleife selbst kennt keinen Spielcode.
//
// Ablauf je Tick (Original-Schritt in Klammern), nach jedem Schritt mit (F) kernel.flush() und Abbruch bei Ende:
//   1 FrameClock.begin_tick(logische Zeit) (1 frame_stats_update)
//   2 MsTimers.update                      (2, 3 time_update, timers_ms_update)  (F)
//   3 Phase::Input                         (4 input_poll)                         (F)
//   4 FrameTimers.update                   (5 timers_update)                      (F)
//   5 Phase::WorldA .. WorldE, nur ohne Pause der Welt   (6 Objektphasen a..e)    je (F)
//   6 FrameClock.commit_scale, nur ohne Pause            (7 set_time_scale)
// Nach den fälligen Ticks einmal: Phase::Render (9 views_render) (F), dann Window::swap.
//
// Umsetzung: Welle 3 (Paket w3-loop). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include "core/frame_clock.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "platform/platform.h"

#include <cstdint>
#include <functional>
#include <memory>

namespace restta::app {

enum class Phase : uint8_t { Input, WorldA, WorldB, WorldC, WorldD, WorldE, Render };
inline constexpr int kPhaseCount = 7;

using PhaseFn = std::function<void(const FrameTime&)>;

struct LoopConfig {
    double tick_hz = 30.0;  // Entscheidung, nicht Beleg (architektur.md)
    int max_catch_up = 5;   // höchstens so viele Ticks je Durchlauf nachholen, Rest verwerfen
    bool vsync = false;
    int max_ticks = 0;      // > 0: nach so vielen Ticks beenden (Tests, --frames)
};

class MainLoop {
public:
    MainLoop(platform::Window& window, TaskKernel& kernel, FrameTimers& frame_timers, MsTimers& ms_timers,
             FrameClock& clock);
    ~MainLoop();

    // Mehrere Einhänger je Phase erlaubt, Aufruf in Reihenfolge des Einhängens. Rückgabe: Griff (> 0) zum Abmelden;
    // Front-End- und Einsatz-Task melden ihre Einhänger beim Beenden ab (architektur.md Abschnitt 3).
    uint32_t add_phase(Phase phase, PhaseFn fn);
    // Abmelden ist auch aus einem laufenden Einhänger heraus erlaubt; wirkt spätestens ab dem nächsten Aufruf der Phase.
    void remove_phase(uint32_t handle);
    // Plattform-Ereignisse gehen vor Schritt 1 an diesen Empfänger (die Eingabe sammelt sie für den nächsten Tick).
    void set_event_sink(std::function<void(const platform::Event&)> sink);

    void set_world_paused(bool paused);  // Global 0x5b18a8: Objektphasen und Zeitfaktor aus
    bool world_paused() const;
    void request_quit();                 // quit_request 0x533f60
    bool quit_requested() const;

    // Läuft bis request_quit, Fenster zu oder max_ticks. Rückgabe: Exit-Code.
    int run(const LoopConfig& config);
    // Kleiner Frame beim Laden (frame_step_402410): Uhr, Phase::Render, swap, flush. Keine Eingabe, keine Zeitgeber,
    // keine Welt. false, wenn beendet werden soll.
    bool loading_frame();
    // frame_stats_warmup 0x533f50: Historie der Uhr auffüllen und den Tick-Plan auf jetzt setzen, damit nach dem
    // Laden nicht max_catch_up Ticks nachgeholt werden.
    void settle_clock();

    uint64_t ticks() const;
    uint64_t frames() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::app
