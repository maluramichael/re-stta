// Schrifttabelle aus einem B2D-Rahmen: je Byte (cp1252) eine Glyphe, Vorschub = Breite, größte Breite und Höhe.
// Nur Daten und Breite; Umbruch, Ausrichtung und Zeichnen kommen in ui/text.h (docs/engine/architektur.md 12).
//
// Belege: font_frames_copy_5383e0 (0x5383e0) baut je Schrift eine Tabelle von 0x3408 Byte (+0 größte Höhe, +4 größte
// Breite, ab +8 256 Kopien des Bildknotens mit Kennung c); string_sum_table_1c_5384b0 (0x5384b0) summiert die
// Breiten; glyphs_draw_538550 (0x538550) zeichnet ein Zeichen nur mit Kennung != 0 und Texturkennung (+0x10, +0x38)
// und rückt immer um die Breite vor; fonts_load_402dc0 (0x402dc0) lädt die vier Rahmen aus Fonts/Fonts_<ext>.b2d.
// docs/engine/grafik-assets.md 2.6, docs/engine/oberflaeche.md 2.4.
#pragma once

#include "assets/b2d.h"
#include "core/result.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace restta::assets {

struct Glyph {
    bool present = false;  // wird gezeichnet: Kennung != 0 und Textur vorhanden (0x538550)
    int w = 0, h = 0;      // w ist der Vorschub, auch ohne Bild
    float u = 0, v = 0, du = 0, dv = 0;
    int texture_uid = -1;  // UId im B2D-Dokument (B2dDocument::find_texture)
    // Lage im Rahmen (Editorwert). Beim Zeichnen ungenutzt: 0x53a900 liest vom Bild nur Größe und UV, die Lage
    // kommt vom Stift.
    int frame_x = 0, frame_y = 0;
};

struct Font {
    int max_w = 0, max_h = 0;         // +4 und +0 der Tabelle (0x5383e0)
    std::array<Glyph, 256> glyphs{};  // Index = Kennung des Bildes = Zeichencode

    int advance(uint8_t c) const { return glyphs[c].w; }
    // Summe der Vorschübe (0x5384b0). ORIGINAL: das Original läuft über einen C-String, ein Nullbyte beendet den
    // Text (Test in test_font.cpp).
    int text_width(std::string_view s) const;
};

// Rahmen frame aus doc (Name ohne Groß-/Kleinschreibung). Fehler, wenn er fehlt (Original: bt_fatal mit
// "Unable to find frame [%s] in font file [%s]!", 0x5acfcc).
// Nur Bilder mit Kennung 0..255 (Vergleich ohne Vorzeichen in 0x5383e0); max_w/max_h über alle diese Bilder.
// ORIGINAL: bei doppelter Kennung gewinnt das erste Bild der Datei (Liste umgekehrt zur Datei, 0x539e90, und
// 0x5383e0 überschreibt beim Durchlauf; Test in test_font.cpp).
Result<Font> build_font(const B2dDocument& doc, std::string_view frame);

// Rahmen der vier Schriften in der Reihenfolge von font_get_402d70 (Strings 0x5608e4, 0x5608d8, 0x5608c8, 0x5608bc).
inline constexpr std::array<std::string_view, 4> kFontFrames = {"FrontEnd", "text blocks", "BigItalicFont",
                                                                "Verdana20PT"};
// "Fonts/Fonts_<ext>.b2d" (Format 0x5608f0), ext z.B. "eng" oder "ger".
std::string font_file_path(std::string_view language_ext);
// Schrift der CD mit denselben vier Rahmen. Eine 1.0-Installation hat keine Fonts_<ext>.b2d, die bringen erst
// Patch 1.1 und der Nvidia-Patch mit (#5625).
inline constexpr std::string_view kCdFontPath = "fonts/font.b2d";

}  // namespace restta::assets
