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
    int64_t x = static_cast<int64_t>(cx) * w / client_w;
    int64_t y = static_cast<int64_t>(cy) * h / client_h;
    x = std::clamp<int64_t>(x, 0, w - 1);
    y = std::clamp<int64_t>(y, 0, h - 1);
    return {min_x + static_cast<int>(x), min_y + static_cast<int>(y)};
}

}  // namespace re
