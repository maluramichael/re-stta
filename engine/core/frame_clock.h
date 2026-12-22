// Zeit eines Logik-Ticks und Bildstatistik. Regeln wie frame_stats_update 0x533d10, set_time_scale 0x536630,
// time_update 0x537790, time_now 0x533ef0, frame_stats_warmup 0x533f50 (docs/engine/start-schleife.md 3.4, 3.6).
// Teilschritte wie time_step 0x49bdf0 / 0x49ea90.
//
// Abgrenzung zu core/clock.h: FixedClock entscheidet, WANN ein Tick fällig ist (feste 30 Hz, Entscheidung in
// docs/engine/architektur.md). FrameClock beschreibt, WIE LANG ein Tick für die Spiellogik dauert und liefert die
// Größen, die das Original je Frame bereitstellt.
//
// Zwei Instanzen in der Schleife (app/loop.h): Die Spiel-Uhr bekommt in begin_step feste Schritte
// (1/30 s); ihre FrameTime nutzen Spiellogik und Zeitgeber, ihr scale ist damit fest 1,111. Die Mess-Uhr bekommt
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
    // Neuer Tick mit fester Dauer (Spiel-Uhr, RST-3984). Every value depends only on the steps since the last
    // settle_steps: differences of absolute times carry rounding noise that grows with the uptime of the program, so
    // the same mission ran differently after an hour than right after the start.
    void begin_step(double seconds);
    // Zeitfaktor aus der zuletzt gemessenen Dauer übernehmen (Original: nach den Objektphasen, nur ohne Pause).
    void commit_scale();
    // Historie mit kleinen Werten füllen, damit nach dem Laden kein Zeitsprung kommt (frame_stats_warmup 0x533f50).
    void settle(double now);
    // The same for a clock driven by begin_step: no time passes, total_ms continues from its whole millisecond.
    void settle_steps();

    const FrameTime& time() const { return time_; }
    const FpsStats& fps() const { return fps_; }

private:
    void count_tick();
    void set_duration(double d);
    void close_period(double period);
    void fill_history();

    FrameTime time_;
    FpsStats fps_;
    double last_ = 0.0;
    double history_[3] = {1.0 / 30.0, 1.0 / 30.0, 1.0 / 30.0};
    uint32_t history_pos_ = 0;  // nächster Platz in history_ (0x5bc820)
    uint32_t frames_ = 0;       // Ticks der laufenden FPS-Periode, fällt nach der Periode auf 0 (0x5bca58)
    double period_start_ = 0.0;
    uint32_t periods_ = 0;
    bool fps_min_set_ = false;    // Original: fps_min startet mit FLT_MAX
    double total_seconds_ = 0.0;  // Summe der Tick-Dauern ohne Klemme, Quelle von total_ms
    uint64_t steps_ = 0;          // begin_step since the last settle_steps
    uint64_t steps_base_ms_ = 0;  // total_ms at the last settle_steps
};

// Zeitfaktor der Welt aus der Tick-Dauer in ms (set_time_scale 0x536630): ms / 30, höchstens 10; bei ms <= 0 bleibt
// der bisherige Faktor stehen.
constexpr double time_scale_for_ms(double ms, double previous) {
    if (!(ms > 0.0)) return previous;
    const double s = ms / 30.0;
    return s > 10.0 ? 10.0 : s;
}

// Zerlegt eine Restzeit in Teilschritte (time_step 0x49bdf0 mit 1/30, 0x49ea90 mit 1/15).
class SubStepper {
public:
    // Konstanten der beiden Nutzer im Original (float in der Exe): 0x49bdf0 mit 0x55c6f8 (1/30), 0x55c7b4
    // (0x3d317e4b, 13/300), Schritt 1/30; 0x49ea90 mit 0x55c7bc (1/15), 0x55c7b8 (0x3d9d036a, 23/300), Schritt 1/15.
    static constexpr double kLower30 = 1.0 / 30.0, kUpper30 = 13.0 / 300.0, kStep30 = 1.0 / 30.0;
    static constexpr double kLower15 = 1.0 / 15.0, kUpper15 = 23.0 / 300.0, kStep15 = 1.0 / 15.0;
    static constexpr double kMinRemaining = 0.0001;  // darunter ist Schluss (0x55c474)

    SubStepper(double lower, double upper, double fixed_step);
    void start(double remaining);
    // false, wenn nichts mehr übrig ist; sonst Schrittweite und Kehrwert.
    bool next(double& dt, double& inv_dt);

private:
    double lower_, upper_, fixed_step_;
    double remaining_ = 0.0;
};

}  // namespace restta
