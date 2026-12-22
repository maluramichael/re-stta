// Spielcursor: Abbildung Fensterpunkt auf Spielkoordinaten und Tooltip-Verzögerung (docs/engine/eingabe.md 3.3,
// 3.4, 4.3). Die Tabelle der 31 Cursorbilder (0x565e98), Animation und Zeichnen gehören nach ui/cursor.h
// (architektur.md 12).
#pragma once

#include "input/input_frame.h"

namespace restta::input {

// Fensterpunkt (Fensterinhalt in Pixeln) auf den Cursorbereich; das Spielbild füllt den ganzen Fensterinhalt
// client_w x client_h. Ergebnis immer in [area.x, area.x + area.w - 1] bzw. y, auch für Punkte außerhalb des
// Fensters. Größen unter 1 gelten als 1 (keine Division durch 0). Gleiche Rechnung wie der Mausfix des Nachbaus
// (re::cursor_to_game, src/re/game/cursor.h): ganzzahlig, abgeschnitten, durch die Mitte des Fensterpixels (cx + 0,5).
// OpenGL tastet das Bild an derselben Stelle ab, der Klick trifft also auch bei Faktor 1,5 den gezeigten Pixel
// (RST-5601).
Point window_to_game(int cx, int cy, int client_w, int client_h, const Rect& area);

// Wie oben, das Spielbild liegt aber im Rechteck view des Fensters (Briefkasten: Ränder links/rechts oder
// oben/unten). Punkte auf den Rändern landen am Rand des Bereichs.
Point window_to_game(int cx, int cy, const Rect& view, const Rect& area);

// Tooltip-Verzögerung der Cursor-Wurzel (fn_479580 0x479580, Nachricht 8, Zweig L_4797ca; Maus bei Nachricht 7,
// Zweig L_479717). Je Takt erst on_mouse (Eingabe, Schritt 3 der Schleife), dann tick (Zeitgeber, Schritt 4).
class HoverTimer {
public:
    static constexpr double kDelay = 0.15;       // 0x55c5c0
    static constexpr float kFadePerSecond = 10;  // 0x55c3ec

    // Merkt Cursor x, y und Tasten. tick vergleicht die letzten beiden Aufrufe (0x5b1ce4/0x5b1ce8/0x5b1ce0 gegen
    // 0x5b1cd8/0x5b1cdc/0x5b1cec).
    void on_mouse(const MouseFrame& m);
    // Unverändert: Wartezeit += dt; über 0.15 s wird der Tooltip sichtbar mit Deckkraft 0, in jedem weiteren Takt
    // steigt sie um dt * 10 bis 1. Verändert: Wartezeit 0, unsichtbar (L_47988b).
    void tick(double dt);
    void reset();

    bool visible() const { return visible_; }
    float alpha() const { return visible_ ? alpha_ : 0.0f; }  // Deckkraft 0x5b1eac
    double hover_seconds() const { return hover_; }           // Wartezeit 0x5b1c48

private:
    int prev_x_ = 0, prev_y_ = 0, cur_x_ = 0, cur_y_ = 0;
    uint8_t prev_buttons_ = 0, cur_buttons_ = 0;
    double hover_ = 0;
    float alpha_ = 0;
    bool visible_ = false;
};

}  // namespace restta::input
