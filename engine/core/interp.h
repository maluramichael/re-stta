// Zwischenbilder (Entscheidung 30.11., docs/engine/architektur.md 4): Die Logik tickt fest mit 30 Hz,
// gezeichnet wird so oft wie der Bildschirm. Was sich sichtbar bewegt (Kamera, Einheiten, Effekte), hält den Zustand
// vor und nach dem letzten Tick; der Renderer zeichnet dazwischen mit alpha = FixedClock::alpha.
//
// Regel: Der Besitzer ruft store(tick, wert) in dem Tick, in dem er den Wert bestimmt (auch mehrmals, der letzte
// gilt). Beim ersten store eines Ticks wird der bisherige Wert zum Wert "vorher". Ein Sprung (Laden, Kameraschnitt,
// Teleport) geht über reset() und wird nicht überblendet. Wurde der Wert im letzten Tick nicht gespeichert (Welt
// pausiert, Objekt ruht), zeichnet at() den aktuellen Wert ohne Überblendung.
#pragma once

#include "core/math.h"

#include <cstdint>

namespace restta {

// Was die Schleife je gezeichnetem Bild an Zeichner übergibt (app/loop.h, add_draw).
struct DrawTime {
    uint64_t tick = 0;   // Nummer des zuletzt ausgeführten Ticks (1 = erster Tick), 0 = noch keiner
    float alpha = 1.0f;  // Anteil 0..1 der Zeit vom letzten Tick zum nächsten fälligen
    uint64_t frame = 0;  // Nummer des Bildes (ab 1)
    double seconds = 0;  // echte Zeit seit dem vorigen Bild (Mess-Uhr), nur für Anzeige und Statistik
};

// Überblendung je Typ; eigene Typen (z.B. input::CameraPose) definieren interpolate() in ihrem Namensraum.
inline float interpolate(float a, float b, float t) {
    return a + (b - a) * t;
}
inline vec2 interpolate(const vec2& a, const vec2& b, float t) {
    return a + (b - a) * t;
}
inline vec3 interpolate(const vec3& a, const vec3& b, float t) {
    return a + (b - a) * t;
}
inline vec4 interpolate(const vec4& a, const vec4& b, float t) {
    return a + (b - a) * t;
}

// Winkel im Bogenmaß auf dem kürzeren Weg (über ±pi hinweg).
inline float interpolate_angle(float a, float b, float t) {
    constexpr float kTwoPi = 6.28318530717958647692f;
    float d = b - a;
    while (d > kTwoPi / 2) d -= kTwoPi;
    while (d < -kTwoPi / 2) d += kTwoPi;
    return a + d * t;
}

template <typename T>
class Interpolated {
public:
    Interpolated() = default;
    explicit Interpolated(const T& v) : prev_(v), curr_(v) {}

    // Sprung ohne Überblendung.
    void reset(const T& v) {
        prev_ = v;
        curr_ = v;
    }
    // Wert am Ende von Tick tick.
    void store(uint64_t tick, const T& v) {
        if (tick != tick_) {
            prev_ = curr_;
            tick_ = tick;
        }
        curr_ = v;
    }

    const T& current() const { return curr_; }
    const T& previous() const { return prev_; }
    uint64_t tick() const { return tick_; }

    // Wert zum Zeichnen.
    T at(const DrawTime& t) const {
        if (tick_ != t.tick) return curr_;
        return interpolate(prev_, curr_, t.alpha);
    }

private:
    T prev_{};
    T curr_{};
    uint64_t tick_ = 0;
};

}  // namespace restta
