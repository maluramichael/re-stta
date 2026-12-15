#pragma once
#include <cstdint>

namespace re {

// Frame-Dauer und FPS-Periode aus zwei timeGetTime-Werten in ms (#4020).
// ABWEICHUNG: Das Original zieht zwei float-Sekundenwerte seit Systemstart voneinander ab. Ein float hat 24 Bit
// Mantisse, bei 28,6 Tagen Laufzeit (2,475,292 s) ist ein Schritt 0,25 s: die Dauer ist fast immer 0 (dann 0.001)
// und alle 250 ms 0.25, die Welt ruckelt. Hier wird erst in ms (uint32, Umlauf unkritisch) subtrahiert und dann die
// kleine Differenz in Sekunden gewandelt. Das Produkt läuft wie im Original über double.
inline float ms_to_seconds(uint32_t ms) {
    return static_cast<float>(static_cast<double>(ms) * static_cast<double>(0.001f));
}

// Dauer des Frames in Sekunden, außerhalb 0.001 bis 1 gilt 0.001 (erster Aufruf, Pausen).
inline float frame_seconds(uint32_t prev_ms, uint32_t now_ms) {
    const float s = ms_to_seconds(now_ms - prev_ms);
    return (s < 0.001f || s > 1.0f) ? 0.001f : s;
}

}  // namespace re
