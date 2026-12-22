// Windows-Cursor (Client-Koordinaten) auf den Cursorbereich des Spiels abbilden. Reine Rechnung, getestet in
// tests/tests.cpp. Ergebnis liegt immer in [min, min + size - 1].
#pragma once
#include <algorithm>
#include <cstdint>

namespace re {

struct GamePoint {
    int x, y;
};

inline GamePoint cursor_to_game(int cx, int cy, int client_w, int client_h, int min_x, int min_y, int w, int h) {
    client_w = std::max(client_w, 1);
    client_h = std::max(client_h, 1);
    w = std::max(w, 1);
    h = std::max(h, 1);
    // Through the pixel centre: (cx + 0.5) * w / client_w, doubled to stay in integers (RST-5601).
    int64_t x = (2 * static_cast<int64_t>(cx) + 1) * w / (2 * static_cast<int64_t>(client_w));
    int64_t y = (2 * static_cast<int64_t>(cy) + 1) * h / (2 * static_cast<int64_t>(client_h));
    x = std::clamp<int64_t>(x, 0, w - 1);
    y = std::clamp<int64_t>(y, 0, h - 1);
    return {min_x + static_cast<int>(x), min_y + static_cast<int>(y)};
}

// Bildrechteck im echten Vollbild (#3788): dgVoodoo (ScalingMode stretched_ar) zeigt den Spielmodus gw x gh mit
// gleichem Seitenverhältnis mittig auf dem Monitor mon_w x mon_h, der Windows-Cursor bleibt in Bildschirmkoordinaten.
// Ohne Skalierung (Modus gleich Monitor) ist das Rechteck der ganze Monitor.
struct ImageBox {
    int x, y, w, h;
};

inline ImageBox aspect_fit(int mon_w, int mon_h, int gw, int gh) {
    mon_w = std::max(mon_w, 1);
    mon_h = std::max(mon_h, 1);
    gw = std::max(gw, 1);
    gh = std::max(gh, 1);
    // Breiter als das Spiel: Höhe füllt, Ränder links und rechts; sonst umgekehrt.
    if (static_cast<int64_t>(mon_w) * gh >= static_cast<int64_t>(mon_h) * gw) {
        const int w = static_cast<int>(static_cast<int64_t>(mon_h) * gw / gh);
        return {(mon_w - w) / 2, 0, std::max(w, 1), mon_h};
    }
    const int h = static_cast<int>(static_cast<int64_t>(mon_w) * gh / gw);
    return {0, (mon_h - h) / 2, mon_w, std::max(h, 1)};
}

}  // namespace re
