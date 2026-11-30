// Menü ohne Strecken (#3248, Michael): Bild der Größe src_w x src_h so groß wie möglich und mittig auf einen Bildschirm
// screen_w x screen_h, Seitenverhältnis bleibt, Rest schwarz. Reine Rechnung, getestet in tests/tests.cpp.
#pragma once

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

// In der DLL (d3d_04.cpp): true, wenn der Display-Kontext ctx im Vollbild einen kleineren Modus mit anderem
// Seitenverhältnis als der Desktop verlangt; dann Bildschirmgröße des Desktops nach screen_w/screen_h.
bool letterbox_screen(void* ctx, int* screen_w, int* screen_h);

}  // namespace d3d
