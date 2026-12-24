// Prüfzähler der Werkzeuge unter engine/tools und Farbrechnung für Pixelprüfungen (unabhängig vom Renderer, double).
// Jede Prüfung kommt mit "ok    " bzw. "Fehler" vor dem Text ins Log.
#pragma once

#include "core/log.h"
#include "render/types.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace restta::tools {

inline log::Level level_of(bool pass) {
    return pass ? log::Level::Info : log::Level::Error;
}

inline const char* verdict(bool pass) {
    return pass ? "ok    " : "Fehler";
}

// Prüfungen mit printf-Text, jede ins Log.
struct Checker {
    int ok = 0;
    int failed = 0;
    void check(bool pass, const char* fmt, ...) {
        char buf[512];
        va_list ap{};
        va_start(ap, fmt);
        std::vsnprintf(buf, sizeof buf, fmt, ap);
        va_end(ap);
        if (pass)
            ++ok;
        else
            ++failed;
        log::write(level_of(pass), "%s %s", verdict(pass), buf);
    }
};

// Text und Pixel einer Farbprüfung.
struct Spot {
    const char* what = "";
    int x = 0;
    int y = 0;
};

inline constexpr int kColourTolerance = 3;  // je Kanal, Rundung beim Mischen

// Prüfungen mit Farbvergleich (nur RGB). verbose: jede Prüfung ins Log, sonst nur Fehler.
struct PixelChecker {
    int ok = 0;
    int failed = 0;
    bool verbose = true;

    void plain(bool pass, const char* what) {
        count(pass);
        if (verbose || !pass) log::write(level_of(pass), "%s %s", verdict(pass), what);
    }
    void fail(const char* what) {
        ++failed;
        log::write(log::Level::Error, "Fehler %s", what);
    }
    void colour(const Spot& at, render::Argb got, render::Argb want, int tolerance = kColourTolerance) {
        const bool pass = within(got, want, tolerance);
        count(pass);
        if (verbose || !pass) {
            log::write(level_of(pass), "%s %s bei (%d,%d): %u,%u,%u erwartet %u,%u,%u", verdict(pass), at.what, at.x,
                       at.y, unsigned(render::argb_r(got)), unsigned(render::argb_g(got)),
                       unsigned(render::argb_b(got)), unsigned(render::argb_r(want)), unsigned(render::argb_g(want)),
                       unsigned(render::argb_b(want)));
        }
    }

private:
    static bool within(render::Argb got, render::Argb want, int tolerance) {
        const int dr = std::abs(int(render::argb_r(got)) - int(render::argb_r(want)));
        const int dg = std::abs(int(render::argb_g(got)) - int(render::argb_g(want)));
        const int db = std::abs(int(render::argb_b(got)) - int(render::argb_b(want)));
        return dr <= tolerance && dg <= tolerance && db <= tolerance;
    }
    void count(bool pass) {
        if (pass)
            ++ok;
        else
            ++failed;
    }
};

// Helligkeit eines RGB-Pixels (Gewichte 299, 587, 114 je 1000).
inline uint32_t luminance(const uint8_t* rgb) {
    return (rgb[0] * 299u + rgb[1] * 587u + rgb[2] * 114u) / 1000u;
}

// Kanal i (0 rot, 1 grün, 2 blau, sonst Alpha).
inline int channel(render::Argb c, int i) {
    switch (i) {
        case 0:
            return render::argb_r(c);
        case 1:
            return render::argb_g(c);
        case 2:
            return render::argb_b(c);
        default:
            return render::argb_a(c);
    }
}

// Deckende Farbe aus Kanälen in double, gerundet und auf 0..255 begrenzt.
inline render::Argb make_rgb(double r, double g, double b) {
    const auto q = [](double v) { return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0, 255.0))); };
    return render::argb(255, q(r), q(g), q(b));
}

// Kanalweise a · b / 255 (MODULATE bzw. DESTCOLOR / ZERO).
inline render::Argb modulate(render::Argb a, render::Argb b) {
    return make_rgb(channel(a, 0) * channel(b, 0) / 255.0, channel(a, 1) * channel(b, 1) / 255.0,
                    channel(a, 2) * channel(b, 2) / 255.0);
}

// Nebel je Ecke: f = 255 Farbe c, 0 Nebelfarbe.
inline render::Argb fogged(render::Argb c, render::Argb fog, double f) {
    const double t = f / 255.0;
    return make_rgb(channel(fog, 0) + (channel(c, 0) - channel(fog, 0)) * t,
                    channel(fog, 1) + (channel(c, 1) - channel(fog, 1)) * t,
                    channel(fog, 2) + (channel(c, 2) - channel(fog, 2)) * t);
}

}  // namespace restta::tools
