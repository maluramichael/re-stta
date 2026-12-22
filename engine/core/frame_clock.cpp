// Zeit eines Logik-Ticks und Bildstatistik (docs/engine/start-schleife.md 3.6). Regeln aus frame_stats_update
// 0x533d10, set_time_scale 0x536630, time_update 0x537790, time_now 0x533ef0, frame_stats_warmup 0x533f50 und
// time_step 0x49bdf0 / 0x49ea90.
//
// ABWEICHUNG: Das Original rechnet in float mit der Zeit seit Systemstart (timeGetTime * 0.001); die Auflösung sinkt
// mit der Laufzeit des Rechners (3.6.1). Hier double und Zeit von außen (ab Programmstart oder logisch).
#include "core/frame_clock.h"

#include <cmath>

namespace restta {

namespace {

constexpr double kMinTick = 0.001;  // untere Grenze und Ersatzwert (0x533d10)
constexpr double kMaxTick = 1.0;    // darüber gilt ebenfalls kMinTick
constexpr double kFpsPeriod = 1.0;  // FPS-Periode: erst bei mehr als 1 s ausgewertet

}  // namespace

FrameClock::FrameClock(double start_seconds) : last_(start_seconds), period_start_(start_seconds) {}

void FrameClock::count_tick() {
    // Zähler wie 0x533d10: frames += 1, time_now liefert den Stand nach dem Hochzählen (0x5bc82c).
    ++frames_;
    time_.ticks_in_period = frames_;
    ++time_.tick;
}

void FrameClock::set_duration(double d) {
    // ORIGINAL: Unter 0.001 s UND über 1.0 s gilt 0.001 s (0x533d10: "dauer < 0.001 oder dauer > 1.0: dauer = 0.001"),
    // ein langer Hänger ergibt also einen winzigen Tick statt eines Sprungs. Test "core: FrameClock Klemme".
    if (d < kMinTick || d > kMaxTick) d = kMinTick;
    time_.seconds = d;
    time_.ms = d * 1000.0;  // ABWEICHUNG: frame_time_ms 0x533f30 schneidet auf ganze ms ab
    history_[history_pos_] = d;
    history_pos_ = (history_pos_ + 1) % 3;
    time_.seconds_avg = (history_[0] + history_[1] + history_[2]) / 3.0;
}

void FrameClock::close_period(double period) {
    const double fps = static_cast<double>(frames_) / period;
    fps_.fps = fps;
    // fps_min erst, wenn vorher schon mehr als zwei Perioden liefen, also ab der vierten (0x533d10, Start FLT_MAX).
    if (periods_ > 2) {
        if (!fps_min_set_ || fps <= fps_.fps_min) fps_.fps_min = fps;
        fps_min_set_ = true;
    }
    if (!(fps_.fps_max > fps)) fps_.fps_max = fps;
    ++periods_;
    // ORIGINAL: Nur der interne Zähler fällt auf 0; ticks_in_period behält in diesem Tick den Stand der
    // abgeschlossenen Periode und zeigt im nächsten Tick 1 (time_now 0x533ef0 liefert 0x5bc82c).
    frames_ = 0;
}

void FrameClock::begin_tick(double now) {
    count_tick();
    double d = now - last_;
    // Rückwärts laufende Zeit zählt als 0 (ältere Mehrkern-Rechner); die Klemme macht daraus kMinTick.
    if (d < 0.0) d = 0.0;
    // Gesamtzeit wie time_update 0x537790 aus den ungeklemmten Differenzen. Gerundet aus der Summe, damit 1/30 s je
    // Tick nicht durch Abschneiden je Tick wegdriftet.
    total_seconds_ += d;
    time_.total_ms = static_cast<uint64_t>(std::llround(total_seconds_ * 1000.0));
    last_ = now;
    set_duration(d);

    // FPS je Periode von mehr als 1 s.
    const double period = now - period_start_;
    if (period > kFpsPeriod) {
        close_period(period);
        period_start_ = now;
    }
}

void FrameClock::begin_step(double seconds) {
    count_tick();
    ++steps_;
    time_.total_ms =
        steps_base_ms_ + static_cast<uint64_t>(std::llround(static_cast<double>(steps_) * seconds * 1000.0));
    set_duration(seconds);
    const double period = static_cast<double>(frames_) * seconds;
    if (period > kFpsPeriod) close_period(period);
}

void FrameClock::commit_scale() {
    // set_time_scale(frame_time_ms()) 0x536630: nach den Objektphasen, wirkt also erst im nächsten Tick.
    time_.scale = time_scale_for_ms(time_.ms, time_.scale);
}

void FrameClock::settle(double now) {
    // frame_stats_warmup 0x533f50 ruft 0x533d10 hundertmal ohne Pause: jede Dauer wird auf 0.001 s geklemmt, die
    // Historie enthält danach nur noch 0.001. Hier direkt gesetzt.
    double d = now - last_;
    if (d < 0.0) d = 0.0;
    total_seconds_ +=
        d;  // Ladezeit zählt wie im Original in die Gesamtzeit (time_update addiert sie beim nächsten Mal)
    time_.total_ms = static_cast<uint64_t>(std::llround(total_seconds_ * 1000.0));
    last_ = now;
    fill_history();
    // ABWEICHUNG: Die FPS-Periode beginnt neu, ohne die unterbrochene auszuwerten. Im Original schließen die hundert
    // Aufrufe nach einer langen Ladezeit eine Periode mit winziger Bildrate ab und verfälschen fps_min; außerdem zählen
    // sie hundert Bilder mit. Der Tick-Zähler bleibt stehen (settle ist kein Tick).
    period_start_ = now;
}

void FrameClock::settle_steps() {
    steps_ = 0;
    steps_base_ms_ = time_.total_ms;
    fill_history();
}

void FrameClock::fill_history() {
    for (double& h : history_) h = kMinTick;
    history_pos_ = 0;
    time_.seconds = kMinTick;
    time_.seconds_avg = kMinTick;
    time_.ms = kMinTick * 1000.0;
    frames_ = 0;
    time_.ticks_in_period = 0;
}

SubStepper::SubStepper(double lower, double upper, double fixed_step)
    : lower_(lower), upper_(upper), fixed_step_(fixed_step) {}

void SubStepper::start(double remaining) {
    remaining_ = remaining;
}

bool SubStepper::next(double& dt, double& inv_dt) {
    // Regel aus time_step 0x49bdf0 / 0x49ea90 (Vergleiche wie dort):
    //   lower < t < upper: Schritt t / 2 (Konstante 0x55c308 = 0.5)
    //   t < lower:         Rest t, unter 0.0001 Ende (alles 0, Rückgabe 0)
    //   sonst (t == lower oder t >= upper): fester Schritt
    // danach t -= Schritt.
    const double t = remaining_;
    if (lower_ < t && t < upper_) {
        dt = t * 0.5;
    } else if (!(t >= lower_)) {
        if (!(t >= kMinRemaining)) {
            remaining_ = 0.0;
            dt = 0.0;
            inv_dt = 0.0;
            return false;
        }
        dt = t;
    } else {
        dt = fixed_step_;
    }
    // ABWEICHUNG: Der Kehrwert des festen Schritts ist im Original eine eigene float-Konstante (0x41efffff = 29.999998
    // bzw. 0x416fffff = 14.999999); hier 1 / Schritt.
    inv_dt = 1.0 / dt;
    remaining_ = t - dt;
    return true;
}

}  // namespace restta
