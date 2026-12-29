// Hauptschleife: ein Tick in der Reihenfolge von game_frame 0x402240 (docs/engine/start-schleife.md 3.4), feste
// Logik-Taktung 30 Hz, gezeichnet wird so oft wie der Bildschirm mit Zwischenbildern (Entscheidungen
// docs/engine/architektur.md 4 und 13.2). Subsysteme hängen sich über Phasen und Zeichner ein, die Schleife selbst
// kennt keinen Spielcode.
//
// Ablauf je Durchlauf:
//   Window::pump, poll_event -> Event-Sink (die Eingabe sammelt bis zum nächsten Tick)
//   je fälligem Tick (FixedClock, höchstens max_catch_up, Rest verworfen), nach jedem Schritt mit (F) kernel.flush()
//   und Abbruch bei Ende:
//     1 Spiel-Uhr FrameClock.begin_step(1 / tick_hz) (1 frame_stats_update)
//     2 MsTimers.update                      (2, 3 time_update, timers_ms_update)  (F)
//     3 Phase::Input                         (4 input_poll)                         (F)
//     4 FrameTimers.update                   (5 timers_update)                      (F)
//     5 Phase::WorldA .. WorldE, nur ohne Pause der Welt   (6 Objektphasen a..e)    je (F)
//     6 FrameClock.commit_scale, nur ohne Pause            (7 set_time_scale)
//   einmal je Durchlauf, auch ohne fälligen Tick: Zeichner mit DrawTime (alpha = FixedClock::alpha), in
//   Reihenfolge des Einhängens (9 views_render) (F), dann Window::swap. Die Mess-Uhr zählt die Bilder.
//
// Zwischenbilder: Wer Sichtbares bewegt, hält es als restta::Interpolated<T> (core/interp.h) und speichert es im Tick
// mit store(tick, wert); Zeichner lesen es mit at(draw_time). Ticknummer: ticks() nach dem laufenden Tick, also
// 1 im ersten Tick; DrawTime::tick ist die Nummer des zuletzt ausgeführten Ticks.
//
// Umsetzung: Welle 3 (Paket w3-loop). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/tasks.h"
#include "core/time_source.h"
#include "core/timers.h"
#include "platform/platform.h"

#include <cstdint>
#include <functional>
#include <memory>

namespace restta::app {

// Phasen eines Ticks. Gezeichnet wird nicht in einer Phase, sondern über add_draw.
enum class Phase : uint8_t { Input, WorldA, WorldB, WorldC, WorldD, WorldE };
inline constexpr int kPhaseCount = 6;

using PhaseFn = std::function<void(const FrameTime&)>;
using DrawFn = std::function<void(const DrawTime&)>;

struct LoopConfig {
    double tick_hz = 30.0;  // Entscheidung, nicht Beleg (architektur.md 4)
    int max_catch_up = 5;   // höchstens so viele Ticks je Durchlauf nachholen, Rest verwerfen
    bool vsync = true;      // Bildrate des Bildschirms (13.2); ohne vsync bremst max_fps
    int max_fps = 250;      // > 0: höchstens so viele Bilder je Sekunde (schläft bis zum nächsten Bild), 0 = frei
    int max_ticks = 0;      // > 0: nach so vielen Ticks beenden (Tests)
    int max_frames = 0;     // > 0: nach so vielen gezeichneten Bildern beenden (restta --frames N)

    // Speed-Modus (seit der Vorbereitung von Welle 9, Entscheidungen 13.41 und 13.42, Umsetzung w9-zeitraffer; ohne
    // die Schalter gelten die Vorgaben und die Schleife läuft wie bisher):
    // speed: 1 Echtzeit; N > 1 führt je 1/30 s echter Zeit N Ticks aus, ohne vsync und ohne max_fps; 0 so viele Ticks
    // wie möglich (gezeichnet höchstens etwa 30 Bilder je Sekunde echter Zeit, kopflos nur auf Wunsch).
    int speed = 1;
    // Kopflos: kein sichtbares Fenster, gezeichnet wird nur nach Ticks, für die draw_wanted true liefert.
    bool headless = false;
    // Nach Tick n ein Bild zeichnen (--shot-tick, Skriptbefehl shot); leer: nie zusätzlich.
    std::function<bool(uint64_t tick)> draw_wanted;
    // Im Speed-Modus nach jedem Tick (statt je Bild): Skript, Live-Kanal und Testeingaben, damit Wartezeiten und
    // Eingaben an Ticks hängen und das Ergebnis nicht von der Bildrate abhängt (13.41). Leer: nichts.
    std::function<void(uint64_t tick)> after_tick;
};

class MainLoop {
public:
    MainLoop(platform::Window& window, TaskKernel& kernel, FrameTimers& frame_timers, MsTimers& ms_timers,
             FrameClock& clock);
    ~MainLoop();
    MainLoop(const MainLoop&) = delete;
    MainLoop& operator=(const MainLoop&) = delete;
    MainLoop(MainLoop&&) = delete;
    MainLoop& operator=(MainLoop&&) = delete;

    // Mehrere Einhänger je Phase erlaubt, Aufruf in Reihenfolge des Einhängens. Rückgabe: Griff (> 0) zum Abmelden;
    // Front-End- und Einsatz-Task melden ihre Einhänger beim Beenden ab (architektur.md Abschnitt 3).
    uint32_t add_phase(Phase phase, PhaseFn fn);
    // Zeichner (Welt, Effekte, HUD und Oberfläche, Blende) in dieser Reihenfolge einhängen. Griff wie add_phase.
    uint32_t add_draw(DrawFn fn);
    // Abmelden (Phase oder Zeichner) ist auch aus einem laufenden Einhänger heraus erlaubt; wirkt spätestens ab dem
    // nächsten Aufruf.
    void remove_phase(uint32_t handle);
    // Plattform-Ereignisse gehen vor Schritt 1 an diesen Empfänger (die Eingabe sammelt sie für den nächsten Tick).
    void set_event_sink(std::function<void(const platform::Event&)> sink);
    // Draws over the finished picture, before every swap (also loading screens and speed mode).
    void set_overlay(std::function<void()> draw);

    void set_world_paused(bool paused);  // Global 0x5b18a8: Objektphasen und Zeitfaktor aus
    bool world_paused() const;
    void request_quit();  // quit_request 0x533f60
    bool quit_requested() const;

    // Läuft bis request_quit, Fenster zu, max_ticks oder max_frames. Rückgabe: Exit-Code.
    int run(const LoopConfig& config);
    // Kleiner Frame beim Laden (frame_step_402410): Zeichner mit alpha 1, swap, flush. Keine Eingabe, keine
    // Zeitgeber, keine Welt. false, wenn beendet werden soll.
    bool loading_frame();
    // frame_stats_warmup 0x533f50: Historie der Uhr auffüllen und den Tick-Plan auf jetzt setzen, damit nach dem
    // Laden nicht max_catch_up Ticks nachgeholt werden.
    void settle_clock();
    // Speed-Faktor während des Laufs ändern (wie LoopConfig::speed; seit der Vorbereitung von Welle 9: Zeitraffer bis
    // zum Ende einer Wiederholung, app/replay.h). Wirkt nach dem laufenden Tick.
    void set_speed(int factor);
    int speed() const;  // laufender Faktor (für "state", app/speed.h speed_state_text)

    // Ergänzt in Welle 10 (w10-zeitquelle, Karte 3472, 13.76): die eine Zeitquelle für Logik, Bild und Ton, ein Schritt
    // je gelaufenem Tick (app/tick_runner.h). Sprünge nur über time().jump(). Lebt so lange wie die Schleife. run()
    // meldet den Debug-Befehl "time" an, solange es läuft.
    TimeSource& time();

    uint64_t ticks() const;   // ausgeführte Ticks
    uint64_t frames() const;  // gezeichnete Bilder
    // Ergänzt in Welle 4 (w4-zusammenbau, Wunsch aus Welle 3): verworfene Ticks (Rückstand über max_catch_up) und
    // FPS-Statistik der Mess-Uhr (echte Zeit je gezeichnetem Bild; Debug-Anzeige, Log).
    uint64_t dropped_ticks() const;
    const FpsStats& fps() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::app
