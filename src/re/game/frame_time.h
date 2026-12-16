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

// Zeitstempel der Eingabegeräte und Zeitzustände (frame_start_seconds, #4021): Sekunden seit dem ersten Frame dieses
// Laufs plus kStampOffsetSeconds, nicht seit Systemstart. ABWEICHUNG: Das Original liefert float-Sekunden seit
// Systemstart, die ab 36 h Laufzeit des Rechners auf 15,6 ms und ab 28,6 Tagen auf 0,25 s einrasten (Mausgeschwindigkeit
// 1 / (t - vorher) wird unendlich, Ablaufzeiten springen). Der Versatz hält die Eigenschaft des Originals, dass ein
// Zeitstempel 0 (nie gesetzt) lange zurückliegt: Er liegt eine Stunde vor dem ersten Frame; bei diesem Wert ist ein
// float-Schritt 0,24 ms.
constexpr double kStampOffsetSeconds = 3600.0;

inline float stamp_seconds(uint32_t now_ms, uint32_t base_ms) {
    const uint32_t since = now_ms - base_ms;  // uint32: Umlauf von timeGetTime nach 49,7 Tagen unkritisch
    return static_cast<float>(kStampOffsetSeconds + static_cast<double>(since) * static_cast<double>(0.001f));
}

}  // namespace re
