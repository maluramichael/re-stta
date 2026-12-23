// Zeichenparameter der Bildschirme des Front Ends (Lage, Gesicht, Aussehen einer Zeile) und die gedrehte Zeile der
// Seitentitel. FrontEndScreen (frontend_screen.h) zeichnet damit.
#pragma once

#include "assets/b2d.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <cstdint>
#include <string_view>

namespace restta::ui::frontend {

// Punkt in logischen Pixeln (640x480).
struct PointF {
    float x = 0;
    float y = 0;
};

// Gesicht der Gesichtertabelle 0x592488 mit der Fassung (beleuchtet nach game::units::face_lit).
struct Portrait {
    int face = 0;
    bool lit = false;
};

// Schatten unter einer Zeile (0x5387f0 bzw. 0x538780: erst der Schatten versetzt, dann der Text).
enum class Shadow : uint8_t { Off, On };

// Aussehen einer Zeile: Schrift, Ausrichtung, Farbe, Schatten (string_draw_5386a0 und Verwandte).
struct LineStyle {
    FontId font = FontId::TextBlocks;
    TextAlign align = TextAlign::Left;
    Argb colour = kUiTextColour;
    Shadow shadow = Shadow::Off;
};

// Bild, über dem eine Zeile mittig steht, und der Ursprung seines Rahmens.
struct BitmapPlace {
    const assets::B2dBitmap* bitmap = nullptr;
    PointF origin;
};

// Gedrehte Zeile für draw_text_rotated: Schrift, Startpunkt (zugleich Drehpunkt), Winkel, Farbe.
struct RotatedLine {
    FontId font = FontId::BigItalic;
    PointF at;
    float angle = 0;
    Argb colour = 0xffffffff;
};

// Eine Zeile gedreht wie glyphs_draw_538550 mit Drehwinkel 0x5bcb18 != 0: Glyphe am Stift (Stift ab 0, y ab 0),
// um (x, y) um angle gedreht (quad_rotated_draw_53aa40; Canvas::quad_rotated mit Drehpunkt (x, y)). Braucht die
// Glyphen, die nur FontSet hat (TextRenderer kennt keine Drehung); mit einer anderen Umsetzung zeichnet die Funktion
// nichts und liefert false. Kein Beobachter-Eintrag (FontSet meldet nur draw und draw_block).
bool draw_text_rotated(const TextRenderer& text, Canvas& canvas, std::string_view s, const RotatedLine& line);

}  // namespace restta::ui::frontend
