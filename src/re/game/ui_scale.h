// UI-Skalierung im Einsatz (#4022), reine Rechnung (getestet in tests/tests.cpp): welche Faktoren ein Fenster
// zulässt und welcher beim Klick auf den Esc-Menüeintrag als nächster kommt.
#pragma once

namespace re {

// Faktor f ist gültig, wenn der Spielmodus Client / f mindestens 640 x 480 bleibt.
inline bool ui_scale_valid(int f, int client_w, int client_h) {
    return f >= 1 && f <= 4 && client_w / f >= 640 && client_h / f >= 480;
}

// Faktor des laufenden Spielmodus: Client-Breite durch Modusbreite, gerundet, mindestens 1.
inline int ui_scale_current_factor(int client_w, int mode_w) {
    if (mode_w < 1) return 1;
    const int f = (client_w + mode_w / 2) / mode_w;
    return f < 1 ? 1 : f;
}

// Nächster gültiger Faktor nach cur (1 = Fenster, 2 bis 4), danach wieder 1.
inline int ui_scale_next(int cur, int client_w, int client_h) {
    for (int f = cur + 1; f <= 4; ++f)
        if (ui_scale_valid(f, client_w, client_h)) return f;
    return 1;
}

}  // namespace re
