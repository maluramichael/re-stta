// Zeit eines Logik-Ticks und Bildstatistik. Regeln wie frame_stats_update 0x533d10, set_time_scale 0x536630,
// time_update 0x537790, time_now 0x533ef0, frame_stats_warmup 0x533f50 (docs/engine/start-schleife.md 3.4, 3.6).
// Teilschritte wie time_step 0x49bdf0 / 0x49ea90.
//
// Abgrenzung zu core/clock.h: FixedClock entscheidet, WANN ein Tick fällig ist (feste 30 Hz, Entscheidung in
// docs/engine/architektur.md). FrameClock beschreibt, WIE LANG ein Tick für die Spiellogik dauert und liefert die
// Größen, die das Original je Frame bereitstellt.
//
// Zwei Instanzen in der Schleife (app/loop.h): Die Spiel-Uhr bekommt in begin_tick die logische Zeit
// (n * 1/30 s); ihre FrameTime nutzen Spiellogik und Zeitgeber, ihr scale ist damit fest 1,111. Die Mess-Uhr bekommt
// je gezeichnetem Bild die echte Zeit (platform::now_seconds); nur ihre FpsStats zählen (Log, Debug-Anzeige).
//
// Reine Logik, ruft keine Uhr. Umsetzung: Paket w2-kern (frame_clock.cpp).
#pragma once

#include <cstdint>

namespace restta {

struct FrameTime {
    double seconds = 1.0 / 30.0;      // Dauer des letzten Ticks, geklemmt auf [0.001, 1.0]
    double seconds_avg = 1.0 / 30.0;  // Mittel der letzten drei Ticks
    double ms = 1000.0 / 30.0;        // seconds * 1000, nicht abgeschnitten (ABWEICHUNG: Original schneidet ab)
    double scale = 1000.0 / 900.0;    // Zeitfaktor der Welt: ms / 30, höchstens 10; gilt ab dem nächsten Tick
    uint32_t tick = 0;                // fortlaufender Tick-Zähler (ABWEICHUNG: im Original gibt es keinen)
    uint32_t ticks_in_period = 0;     // wie time_now 0x533ef0: Ticks seit Beginn der FPS-Periode
    uint64_t total_ms = 0;            // aufsummierte Zeit (time_update 0x537790)
};

struct FpsStats {
    double fps = 0.0, fps_min = 0.0, fps_max = 0.0;  // fps_min erst ab der vierten Periode (wie 0x533d10)
};

class FrameClock {
public:
    explicit FrameClock(double start_seconds = 0.0);

    // Neuer Tick zum Zeitpunkt now (Sekunden, monoton). Rückwärts laufende Zeit zählt als 0.
    void begin_tick(double now);
    // Zeitfaktor aus der zuletzt gemessenen Dauer übernehmen (Original: nach den Objektphasen, nur ohne Pause).
    void commit_scale();
    // Historie mit kleinen Werten füllen, damit nach dem Laden kein Zeitsprung kommt (frame_stats_warmup 0x533f50).
    void settle(double now);

    const FrameTime& time() const { return time_; }
    const FpsStats& fps() const { return fps_; }

private:
    FrameTime time_;
    FpsStats fps_;
    double last_ = 0.0;
    double history_[3] = {1.0 / 30.0, 1.0 / 30.0, 1.0 / 30.0};
    double pending_scale_ = 1000.0 / 900.0;
    double period_start_ = 0.0;
    uint32_t periods_ = 0;
};

// Zerlegt eine Restzeit in Teilschritte (time_step 0x49bdf0 mit 1/30, 0x49ea90 mit 1/15).
class SubStepper {
public:
    SubStepper(double lower, double upper, double fixed_step);
    void start(double remaining);
    // false, wenn nichts mehr übrig ist; sonst Schrittweite und Kehrwert.
    bool next(double& dt, double& inv_dt);

private:
    double lower_, upper_, fixed_step_;
    double remaining_ = 0.0;
};

}  // namespace restta
