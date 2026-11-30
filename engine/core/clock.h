// Feste Taktung: zählt, wie viele Schritte fester Länge seit dem letzten Aufruf fällig sind. Die Zeit kommt von
// außen (platform::now_seconds oder in Tests ausgedachte Werte), die Klasse selbst ruft keine Uhr.
//
// Beleg Schrittlänge: engine_init 0x533910 setzt 0x5bc304/0x5bc308/0x5bc30c/0x5bca4c = 0x3d088889 (= 1/30 s, vermutlich
// Frame-Schritt, docs/start-und-schleife.md). Ob das Original wirklich fest tickt oder mit gemessener Zeit rechnet,
// ist offen; die Engine tickt fest mit 30 Hz, bis das belegt ist.
#pragma once

#include <cstdint>

namespace restta {

class FixedClock {
public:
    // step: Schrittlänge in Sekunden. max_steps: höchstens so viele Schritte je advance(); liegt die Uhr weiter zurück
    // (Ladepause, Debugger), wird der Rest verworfen statt aufgeholt.
    explicit FixedClock(double step = 1.0 / 30.0, int max_steps = 5) : step_(step), max_steps_(max_steps) {}

    void reset(double now) {
        next_ = now;
        started_ = true;
    }

    // Zahl der jetzt fälligen Schritte (0..max_steps). Der erste Aufruf ohne reset() startet die Uhr und liefert 1.
    int advance(double now) {
        if (!started_) reset(now);
        int n = 0;
        while (now >= next_ && n < max_steps_) {
            next_ += step_;
            ++n;
        }
        if (now >= next_) {
            dropped_ += static_cast<uint64_t>((now - next_) / step_) + 1;
            next_ = now + step_;  // Rückstand verwerfen, nächster Schritt einen Schritt nach jetzt
        }
        steps_ += static_cast<uint64_t>(n);
        return n;
    }

    // Anteil der Zeit bis zum nächsten Schritt, 0..1 (für Zwischenbilder).
    double alpha(double now) const {
        const double a = 1.0 - (next_ - now) / step_;
        return a < 0.0 ? 0.0 : (a > 1.0 ? 1.0 : a);
    }
    // Sekunden bis zum nächsten fälligen Schritt (0, wenn schon fällig).
    double wait_seconds(double now) const { return next_ > now ? next_ - now : 0.0; }

    double step() const { return step_; }
    uint64_t steps() const { return steps_; }        // bisher gelieferte Schritte
    uint64_t dropped() const { return dropped_; }    // verworfene Schritte

private:
    double step_;
    int max_steps_;
    double next_ = 0.0;
    bool started_ = false;
    uint64_t steps_ = 0;
    uint64_t dropped_ = 0;
};

}  // namespace restta
