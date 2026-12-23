// Schrift-Layout und Zeichnen über Canvas (docs/engine/oberflaeche.md 3.7, 4.3 Skizze font.h, Arbeitspaket U4;
// architektur.md 7 und 12: Glyphendaten in assets/font.h, Umbruch, Ausrichtung und Zeichnen hier).
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-canvas (ui/text.cpp). Zwei Teile:
// - TextRenderer: abstrakte Schnittstelle, gegen die Bildschirme, Mauszeiger und Werkzeuge Text messen und zeichnen.
//   Pakete, die Text zeichnen, aber FontSet nicht linken (Front End, Mauszeiger), testen gegen eine eigene Attrappe.
// - FontSet: die vier Schriften aus Fonts/Fonts_<ext>.b2d (fonts_load_402dc0, font_get_402d70), setzt TextRenderer um.
//
// Belege (Nvidia-Stand, Basis 0x400000, Nachbau text_53.cpp):
//   glyphs_draw_538550           je Byte die Glyphe am Stift, Vorschub = Breite, nur Glyphen mit Bild
//   string_sum_table_1c_5384b0   Breite = Summe der Vorschübe (assets::Font::text_width)
//   string_draw_minus_width_538730, string_draw_minus_scaled_width_5386e0   rechts bzw. mittig ausrichten
//   string_draw_with_shadow_538780   Schatten (Optionsmenü: Größe 1.5, Farbe 0xffcfe1ff)
//   text_lines_draw_538950, text_lines_draw_spaced_5388d0, text_draw_until_width_538c40,
//   text_lines_draw_limited_538cd0, text_first_word_5389b0   mehrzeilig und Umbruch (Regel belegt w4-canvas)
// Texte bleiben cp1252-Bytes (architektur.md 7). Farbcodes wie "^0" in Missionstexten deutet die Schrift; ob und wie
// das Original sie auswertet, belegt w4-canvas am Code und hält es in text.cpp fest.
#pragma once

#include "assets/font.h"
#include "core/files.h"
#include "core/result.h"
#include "ui/canvas.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>
#include <vector>

namespace restta::ui {

// Reihenfolge wie font_get_402d70 und assets::kFontFrames ("FrontEnd", "text blocks", "BigItalicFont",
// "Verdana20PT").
enum class FontId : uint8_t { FrontEnd = 0, TextBlocks = 1, BigItalic = 2, Verdana20 = 3 };
inline constexpr int kFontCount = 4;

// Ausrichtung zur x-Angabe: Left = linke Kante, Center = Mitte, Right = rechte Kante der Zeile.
enum class TextAlign : uint8_t { Left, Center, Right };

// The light blue of the texts of the original (fn_4a90f0, 0x52bf70 and many more).
constexpr Argb kUiTextColour = 0xffcfe1ff;

struct TextStyle {
    FontId font = FontId::FrontEnd;
    Argb colour = 0xffffffff;  // Farbe des Zeichenaufrufs (multipliziert mit der Glyphentextur)
    TextAlign align = TextAlign::Left;
    float scale = 1.0f;   // Glyphengröße und Vorschub mal scale (0x5386e0 nutzt eine skalierte Breite)
    bool shadow = false;  // erst der Schatten versetzt, dann der Text (0x538780)
    Argb shadow_colour = 0xff000000;
    float shadow_offset = 1.5f;  // Versatz nach rechts unten in logischen Pixeln
    float line_spacing = 0.0f;   // zusätzlicher Abstand zwischen Zeilen (text_lines_draw_spaced_5388d0)
};

// Texturkennung zu einem Spielpfad (in der Engine gfx::TextureRegistry::get_id, im Test eine Attrappe).
using TextureLookup = std::function<TextureId(std::string_view game_path)>;

// Ergänzung (Debug-Schnittstelle, 3.12.): ein gezeichneter Text für einen Beobachter (FontSet::set_observer; Befehl
// texts in app/debug_console.h). Gemeldet wird an der Zeichenschicht, nicht an den Widgets, damit jeder Text erfasst
// ist, der über FontSet läuft (Front End, Ladebildschirm, Tooltip, später HUD). Der Schatten wird nicht gemeldet.
struct DrawnText {
    std::string_view
        text;            // cp1252; bei draw_block eine gezeichnete Zeile, Wörter mit einem Leerzeichen, ohne Farbcodes
    float x = 0, y = 0;  // linke obere Ecke nach der Ausrichtung (logische Pixel des Canvas)
    float width = 0, height = 0;  // gezeichnete Breite, Zeilenhöhe (beides mit scale)
    FontId font = FontId::FrontEnd;
    TextAlign align = TextAlign::Left;
    Argb colour = 0xffffffff;  // Farbe des Aufrufs; bei draw_block die des ersten Worts nach Farbcodes
    float scale = 1.0f;
    bool block = false;  // aus draw_block
};
using TextObserver = std::function<void(const DrawnText&)>;

class TextRenderer {
public:
    virtual ~TextRenderer() = default;

    // Breite in logischen Pixeln ohne Skalierung (Summe der Vorschübe, 0x5384b0).
    virtual int width(FontId font, std::string_view text) const = 0;
    // Zeilenhöhe ohne line_spacing (Regel belegt w4-canvas, vermutet die größte Glyphenhöhe des Rahmens).
    virtual int line_height(FontId font) const = 0;
    // Zerlegt text in Zeilen, die in max_width passen (Regel wie das Original, belegt w4-canvas). Die Teile zeigen in
    // text; Zeilenumbrüche im Text beginnen immer eine neue Zeile.
    virtual std::vector<std::string_view> wrap(FontId font, std::string_view text, float max_width) const = 0;
    // Eine Zeile ab (x, y), y ist die obere Kante. Rückgabe: gezeichnete Breite (mit scale).
    virtual float draw(Canvas& canvas, std::string_view text, float x, float y, const TextStyle& style) const = 0;
    // Mehrzeilig mit Umbruch auf box.width(), ab der oberen Kante von box; was unter box liegt, wird nicht gezeichnet.
    // Bei Center und Right gilt die Ausrichtung je Zeile innerhalb von box. Rückgabe: Höhe aller Zeilen.
    virtual float draw_block(Canvas& canvas, std::string_view text, const RectF& box, const TextStyle& style) const = 0;

protected:
    TextRenderer() = default;
    TextRenderer(const TextRenderer&) = default;
    TextRenderer& operator=(const TextRenderer&) = default;
    TextRenderer(TextRenderer&&) = default;
    TextRenderer& operator=(TextRenderer&&) = default;
};

// Die vier Schriften des Spiels.
class FontSet final : public TextRenderer {
public:
    FontSet();
    ~FontSet() override;
    FontSet(const FontSet&) = delete;
    FontSet& operator=(const FontSet&) = delete;
    FontSet(FontSet&&) = delete;
    FontSet& operator=(FontSet&&) = delete;

    // Lädt assets::font_file_path(language_ext) über fs und baut die vier Rahmen aus assets::kFontFrames; die
    // Texturen der Glyphen meldet textures an (B2D-Texturpfad über B2dDocument::texture_path).
    // ABWEICHUNG (oberflaeche.md 7 Frage 1): Gibt es die Datei der Sprache nicht (fre, spa), wird "eng" geladen, ohne
    // diese die der CD (assets::kCdFontPath), jeweils mit Diagnose. Error: keine der Dateien da oder ein Rahmen fehlt
    // (Original bt_fatal 0x5acfcc).
    Status load(const files::FileSystem& fs, std::string_view language_ext, const TextureLookup& textures,
                Diagnostics* diag = nullptr);
    // Schrift direkt setzen, für Tests und Werkzeuge: alle Glyphen nutzen die Textur texture.
    void set_font(FontId id, const assets::Font& font, TextureId texture);
    bool loaded() const;
    const std::string& file() const;  // von load gelesene Datei, sonst leer

    const assets::Font& font(FontId id) const;
    TextureId glyph_texture(FontId id, uint8_t c) const;  // kNoTexture ohne Bild

    // Ergänzung (Debug-Schnittstelle, 3.12.): Beobachter jedes gezeichneten Texts (draw je Aufruf, draw_block je
    // gezeichneter Zeile). Leer (Vorgabe): keine Meldung, keine Kosten außer einer Prüfung je Aufruf. Bleibt über
    // load hinweg gesetzt (die Wurzel lädt die Schriften beim Wechsel der Anzeige neu).
    void set_observer(TextObserver observer);

    int width(FontId font, std::string_view text) const override;
    int line_height(FontId font) const override;
    std::vector<std::string_view> wrap(FontId font, std::string_view text, float max_width) const override;
    float draw(Canvas& canvas, std::string_view text, float x, float y, const TextStyle& style) const override;
    float draw_block(Canvas& canvas, std::string_view text, const RectF& box, const TextStyle& style) const override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::ui
