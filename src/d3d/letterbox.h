// Menü ohne Strecken (#3248): Bild der Größe src_w x src_h so groß wie möglich und mittig auf einen Bildschirm
// screen_w x screen_h, Seitenverhältnis bleibt, Rest schwarz. Reine Rechnung, getestet in tests/tests.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace d3d {

struct Box {
    int x, y, w, h;
};

inline Box letterbox(int screen_w, int screen_h, int src_w, int src_h) {
    if (screen_w <= 0 || screen_h <= 0 || src_w <= 0 || src_h <= 0) return {0, 0, screen_w, screen_h};
    // Volle Höhe, wenn der Bildschirm breiter ist als die Quelle, sonst volle Breite (64 Bit gegen Überlauf).
    if (static_cast<long long>(screen_w) * src_h >= static_cast<long long>(screen_h) * src_w) {
        const int w = static_cast<int>(static_cast<long long>(screen_h) * src_w / src_h);
        return {(screen_w - w) / 2, 0, w, screen_h};
    }
    const int h = static_cast<int>(static_cast<long long>(screen_w) * src_h / src_w);
    return {0, (screen_h - h) / 2, screen_w, h};
}

// Fenster und randlos (#3311, #3312, Regeln aus dem re-playbook HANDBUCH.md Abschnitt 5): Bild src_w x src_h mit einem
// Faktor für beide Achsen mittig in screen_w x screen_h. Ganzzahlig, wenn der Faktor mindestens 1 ist: auf den
// nächsten ganzen Faktor runden, solange das Bild dabei höchstens 10 % über den Schirm ragt (dann fallen nur Ränder
// weg, das Rechteck darf größer als der Schirm sein), sonst abrunden; würde Abrunden das Bild um mehr als ein Viertel
// verkleinern, gebrochen wie letterbox. Unter Faktor 1 gebrochen verkleinert.
inline Box fit(int screen_w, int screen_h, int src_w, int src_h) {
    if (screen_w <= 0 || screen_h <= 0 || src_w <= 0 || src_h <= 0) return {0, 0, screen_w, screen_h};
    const double s = std::min(static_cast<double>(screen_w) / src_w, static_cast<double>(screen_h) / src_h);
    if (s >= 1.0) {
        const double down = std::floor(s), up = std::floor(s + 0.5);
        const bool fits = src_w * up <= screen_w * 1.1 && src_h * up <= screen_h * 1.1;
        const double k = (up > down && fits) ? up : down;
        if (k >= 0.75 * s) {
            const int w = static_cast<int>(src_w * k), h = static_cast<int>(src_h * k);
            return {(screen_w - w) / 2, (screen_h - h) / 2, w, h};
        }
    }
    return letterbox(screen_w, screen_h, src_w, src_h);
}

// Randflächen um das Bildrechteck view in einem Client w x h: oben, unten (volle Breite), links, rechts (Bildhöhe);
// leere Flächen haben Breite oder Höhe 0. Ein Bild, das über den Client ragt, hat keine Ränder auf der Seite.
struct Rect {
    int left, top, right, bottom;
    bool empty() const { return right <= left || bottom <= top; }
};
inline void bars(int w, int h, const Box& view, Rect out[4]) {
    const int l = view.x > 0 ? view.x : 0, t = view.y > 0 ? view.y : 0;
    const int r = view.x + view.w < w ? view.x + view.w : w, b = view.y + view.h < h ? view.y + view.h : h;
    out[0] = {0, 0, w, t};
    out[1] = {0, b, w, h};
    out[2] = {0, t, l, b};
    out[3] = {r, t, w, b};
}

// UI-Skalierung (#4022): Faktor, mit dem der Rückpuffer größer angelegt wird als der Spielmodus mode_w x mode_h, damit
// die Welt in voller Fensterauflösung rastert und nur das Bild (HUD wie Welt, beides ist hier Bildschirmgröße des
// Spiels) mal Faktor wächst. Ganzzahl der Client-Größe durch den Modus, ab 2 und höchstens 4, sonst 1.
inline int super_factor_for(int client_w, int client_h, int mode_w, int mode_h) {
    if (client_w <= 0 || client_h <= 0 || mode_w <= 0 || mode_h <= 0) return 1;
    const int f = std::min(client_w / mode_w, client_h / mode_h);
    return f < 2 ? 1 : std::min(f, 4);
}

// In der DLL (d3d_04.cpp): aktueller Überabtastfaktor (1 im Vollbild, mit Rand und im Menü ohne Fenster) und die
// zusätzlichen Fenstermodi Fenster / 2 bis 4 in der Modusliste von ctx.
int super_factor();
void add_scaled_modes(void* ctx);

// In der DLL (d3d_04.cpp): true, wenn der Display-Kontext ctx im Vollbild einen kleineren Modus mit anderem
// Seitenverhältnis als der Desktop verlangt; dann Bildschirmgröße des Desktops nach screen_w/screen_h.
bool letterbox_screen(void* ctx, int* screen_w, int* screen_h);

}  // namespace d3d
