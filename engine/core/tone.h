// Einfacher Sinuston für Ton-Tests (restta --tone). Kein Spielinhalt.
#pragma once

#include <cmath>
#include <cstdint>

namespace restta {

class SineTone {
public:
    SineTone(double frequency, double rate, double amplitude = 0.2)
        : step_(2.0 * 3.14159265358979323846 * frequency / rate), amplitude_(amplitude) {}

    // Schreibt frames Frames mit channels Kanälen (alle Kanäle gleich) und rückt die Phase weiter.
    void render(int16_t* out, int frames, int channels) {
        for (int i = 0; i < frames; ++i) {
            const auto v = static_cast<int16_t>(std::lround(std::sin(phase_) * amplitude_ * 32767.0));
            for (int c = 0; c < channels; ++c) *out++ = v;
            phase_ += step_;
            if (phase_ > 2.0 * 3.14159265358979323846) phase_ -= 2.0 * 3.14159265358979323846;
        }
    }

private:
    double phase_ = 0.0;
    double step_;
    double amplitude_;
};

}  // namespace restta
