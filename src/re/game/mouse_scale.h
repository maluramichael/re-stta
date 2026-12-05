// ABWEICHUNG (#3316): Rohbewegung der Maus skalieren. Das Original dreht die Kamera um 0.01 rad je DirectInput-
// Zählimpuls (0x617/0x618, docs/engine/eingabe.md 3.10) und schwenkt am Bildrand ebenfalls mit der Rohbewegung, also
// abhängig von der Auflösung der Maus. Heutige Mäuse liefern bei gleicher Handbewegung ein Vielfaches der Impulse
// einer Maus von 2000 (rund 400 DPI). Der Faktor bringt das zurück, Rest über Frames hinweg, damit kleine Bewegungen
// nicht verloren gehen. Reine Rechenlogik, darum als Header für tests/tests.cpp.
#pragma once
#include <cmath>

namespace re::mouse {

constexpr int kDefaultSpeedPercent = 25;  // 400 DPI damals zu 1600 DPI heute; Registry HKCU\Software\re-stta\MouseSpeed

struct Scaler {
    float factor = kDefaultSpeedPercent / 100.0f;
    float rest = 0.0f;
    int apply(int d) {
        const float v = static_cast<float>(d) * factor + rest;
        const float whole = std::trunc(v);
        rest = v - whole;
        return static_cast<int>(whole);
    }
};

}  // namespace re::mouse
