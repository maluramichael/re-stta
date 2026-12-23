// Tests für ui/text.h (FontSet): Breite, Ausrichtung, Schatten, Skalierung, Umbruch und Blocksatz wie fn_538a30,
// Farbcodes, Zeilenhöhe und Abschneiden unten (0x538c40), mit erfundenen Glyphen über set_font und RecordingCanvas.
// Datentest: Fonts_eng und Fonts_ger über eine Attrappe für TextureLookup, fre fällt auf eng zurück,
// ohne Fonts_<ext> gilt fonts/font.b2d.
#include "../test.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "assets/b2d.h"
#include "assets/font.h"
#include "assets/image.h"
#include "core/files.h"
#include "platform/platform.h"
#include "ui/canvas.h"
#include "ui/text.h"

using namespace restta;
using namespace restta::ui;

namespace {

constexpr TextureId kTex = 7;
constexpr Argb kWhite = 0xffffffff;

void glyph(assets::Font& f, char c, int w, int h) {
    assets::Glyph& g = f.glyphs[static_cast<uint8_t>(c)];
    g.present = true;
    g.w = w;
    g.h = h;
    g.u = static_cast<float>(static_cast<uint8_t>(c)) / 256.0f;
    g.v = 0.5f;
    g.du = 0.01f;
    g.dv = 0.02f;
    g.texture_uid = 0;
}

// Erfundene Schrift: A 6x8, B 5x7, Leerzeichen 3x8 (mit Bild wie in Fonts_eng), x ohne Bild (Vorschub 4),
// '^' und Ziffern 4x8. Größte Höhe 8.
assets::Font test_font() {
    assets::Font f;
    glyph(f, 'A', 6, 8);
    glyph(f, 'B', 5, 7);
    glyph(f, ' ', 3, 8);
    glyph(f, 'x', 4, 8);
    f.glyphs[static_cast<uint8_t>('x')].present = false;  // ohne Bild
    glyph(f, '^', 4, 8);
    for (char c = '0'; c <= '9'; ++c) glyph(f, c, 4, 8);
    f.max_w = 6;
    f.max_h = 8;
    return f;
}

struct Fixture {
    FontSet fonts;
    RecordingCanvas canvas;
    Fixture() {
        const assets::Font f = test_font();
        for (int i = 0; i < kFontCount; ++i) fonts.set_font(static_cast<FontId>(i), f, kTex);
    }
    std::vector<DrawCall> quads() const { return canvas.quads(); }
};

TextStyle style(TextAlign a = TextAlign::Left) {
    TextStyle s;
    s.align = a;
    s.colour = kWhite;
    return s;
}

bool rect_eq(const RectF& r, const RectF& want) {
    return r.x0 == want.x0 && r.y0 == want.y0 && r.x1 == want.x1 && r.y1 == want.y1;
}

std::vector<std::string> lines(const FontSet& f, std::string_view text, float max_w) {
    std::vector<std::string> out;
    for (const std::string_view l : f.wrap(FontId::FrontEnd, text, max_w)) out.emplace_back(l);
    return out;
}

// Texturkennung je Pfad: ein neuer Pfad bekommt die nächste Nummer ab 1.
TextureLookup counting_lookup(std::map<std::string, TextureId>& ids) {
    return [&ids](std::string_view path) {
        auto it = ids.find(std::string(path));
        if (it == ids.end()) it = ids.emplace(std::string(path), static_cast<TextureId>(ids.size() + 1)).first;
        return it->second;
    };
}

}  // namespace

TEST("ui: Text Breite ist die Summe der Vorschübe (0x5384b0)") {
    const Fixture t;
    CHECK(t.fonts.loaded());
    CHECK_EQ(t.fonts.width(FontId::FrontEnd, "AB"), 11);
    CHECK_EQ(t.fonts.width(FontId::FrontEnd, "Ax"), 10);                        // ohne Bild trotzdem Vorschub
    CHECK_EQ(t.fonts.width(FontId::FrontEnd, std::string_view("A\0B", 3)), 6);  // ORIGINAL: Nullbyte beendet
    CHECK_EQ(t.fonts.line_height(FontId::FrontEnd), 8);                         // größte Glyphenhöhe (0x5383e0 Wort 0)
    CHECK(t.fonts.glyph_texture(FontId::Verdana20, 'A') == kTex);
    CHECK(t.fonts.glyph_texture(FontId::Verdana20, 'x') == kNoTexture);
    // Absicht: Index außerhalb der vier Schriften.
    CHECK(t.fonts.glyph_texture(static_cast<FontId>(9), 'A') == kNoTexture);  // NOLINT(clang-analyzer-optin.core.*)
}

TEST("ui: Text links je Glyphe ein Viereck am Stift, y obere Kante (0x538550, 0x53a900)") {
    Fixture t;
    const float w = t.fonts.draw(t.canvas, "ABx A", 10, 20, style());
    CHECK_EQ(w, 24.0f);
    const auto q = t.quads();
    REQUIRE(q.size() == 4);  // x ohne Bild
    CHECK(rect_eq(q[0].dst, {10, 20, 16, 28}));
    CHECK(rect_eq(q[1].dst, {16, 20, 21, 27}));  // B ist 7 hoch: oben bündig
    CHECK(rect_eq(q[2].dst, {25, 20, 28, 28}));  // Leerzeichen nach dem Vorschub von x
    CHECK(rect_eq(q[3].dst, {28, 20, 34, 28}));
    CHECK(q[0].texture == kTex && q[0].colour == kWhite);
    const float u = static_cast<float>('A') / 256.0f;
    CHECK(rect_eq(q[0].uv, {u, 0.5f, u + 0.01f, 0.52f}));
    // Nullbyte beendet auch das Zeichnen.
    Fixture n;
    n.fonts.draw(n.canvas, std::string_view("A\0B", 3), 0, 0, style());
    CHECK_EQ(n.quads().size(), size_t(1));
}

TEST("ui: Text mittig und rechts (0x5386e0, 0x538730)") {
    Fixture c;
    c.fonts.draw(c.canvas, "AB", 100, 0, style(TextAlign::Center));
    CHECK_EQ(c.quads()[0].dst.x0, 94.5f);  // x - 11 * 0.5
    Fixture r;
    r.fonts.draw(r.canvas, "AB", 100, 0, style(TextAlign::Right));
    CHECK_EQ(r.quads()[0].dst.x0, 89.0f);  // x - 11
    CHECK_EQ(r.quads()[1].dst.x1, 100.0f);
}

// Architektur 16 (Befund w4-canvas): Schatten bei (x - 1, y + 1) hinter dem Text; die Glyphenvierecke des Texts
// verdecken ihn (0x538780, Tiefentest), sichtbar bleibt nur, was außerhalb liegt.
TEST("ui: Text Schatten bei (x - 1, y + 1) hinter dem Text, von den Glyphen verdeckt (0x538780)") {
    Fixture t;
    TextStyle s = style();
    s.shadow = true;
    s.colour = 0xffcfe1ff;
    s.shadow_offset = 7.0f;  // wird nicht gelesen (1.5 war im Original das z)
    t.fonts.draw(t.canvas, "AB", 10, 20, s);
    const auto q = t.quads();
    REQUIRE(q.size() == 5);
    // Erst der Text: A 6x8, B 5x7.
    CHECK(q[0].colour == 0xffcfe1ff && rect_eq(q[0].dst, {10, 20, 16, 28}));
    CHECK(q[1].colour == 0xffcfe1ff && rect_eq(q[1].dst, {16, 20, 21, 27}));
    // Dann die sichtbaren Teile des Schattens: unter A, links von A, unter B (B ist eine Zeile kürzer als A).
    for (size_t i = 2; i < 5; ++i) CHECK(q[i].colour == 0xff000000);
    CHECK(rect_eq(q[2].dst, {9, 28, 15, 29}));
    CHECK(rect_eq(q[3].dst, {9, 21, 10, 28}));
    CHECK(rect_eq(q[4].dst, {16, 27, 20, 28}));
    // UV anteilig: unterste Zeile von A (Zeile 7 von 8), volle Breite.
    const float u = static_cast<float>('A') / 256.0f;
    CHECK_NEAR(q[2].uv.x0, u, 1e-6f);
    CHECK_NEAR(q[2].uv.x1, u + 0.01f, 1e-6f);
    CHECK_NEAR(q[2].uv.y0, 0.5f + 0.02f * 7.0f / 8.0f, 1e-6f);
    CHECK_NEAR(q[2].uv.y1, 0.52f, 1e-6f);
    // Ohne Schatten nur der Text.
    Fixture n;
    n.fonts.draw(n.canvas, "AB", 10, 20, style());
    CHECK_EQ(n.quads().size(), size_t(2));
}

TEST("ui: Text Skalierung von Größe und Vorschub") {
    Fixture t;
    TextStyle s = style();
    s.scale = 2.0f;
    CHECK_EQ(t.fonts.draw(t.canvas, "AB", 0, 0, s), 22.0f);
    const auto q = t.quads();
    REQUIRE(q.size() == 2);
    CHECK(rect_eq(q[0].dst, {0, 0, 12, 16}));
    CHECK(rect_eq(q[1].dst, {12, 0, 22, 14}));
    Fixture c;
    s.align = TextAlign::Center;
    c.fonts.draw(c.canvas, "AB", 50, 0, s);
    CHECK_EQ(c.quads()[0].dst.x0, 39.0f);  // 50 - 22 / 2
}

TEST("ui: Text Umbruch wie fn_538a30 und text_first_word_5389b0") {
    const Fixture t;
    // AA = 12, Leerzeichen 3: dritte Zeile von "AA AA AA" passt nicht in 30 (6 + 12 + 24 = 42).
    CHECK(lines(t.fonts, "AA AA AA", 30) == (std::vector<std::string>{"AA AA", "AA"}));
    CHECK(lines(t.fonts, "AA AA AA", 42) == (std::vector<std::string>{"AA AA AA"}));
    // Leerzeichen am Anfang und mehrfache Leerzeichen zählen nicht (ein Abstand je Wort).
    CHECK(lines(t.fonts, "   AA    AA", 27) == (std::vector<std::string>{"AA    AA"}));
    CHECK(lines(t.fonts, "AA AA\n   AA", 100) == (std::vector<std::string>{"AA AA", "AA"}));
    // Zeilenumbruch: beginnt immer eine neue Zeile, zwei hintereinander ergeben eine leere Zeile, am Ende keine.
    CHECK(lines(t.fonts, "AA\nAA", 100) == (std::vector<std::string>{"AA", "AA"}));
    CHECK(lines(t.fonts, "AA\n\nAA", 100) == (std::vector<std::string>{"AA", "", "AA"}));
    CHECK(lines(t.fonts, "AA\n", 100) == (std::vector<std::string>{"AA"}));
    CHECK(lines(t.fonts, "", 100).empty());
    CHECK(lines(t.fonts, "    ", 100).empty());
    // ORIGINAL: genau volle Zeile vor '\n': die Prüfung beim '\n' zählt den Abstand nach dem letzten Wort mit
    // (6 + 0 + 24 > 27), die Zeile endet durch Überlauf und das '\n' ergibt eine leere Zeile.
    CHECK(lines(t.fonts, "AA AA\nB", 27) == (std::vector<std::string>{"AA AA", "", "B"}));
    // ABWEICHUNG: ein Wort breiter als die Zeile steht allein (Original: Rest des Texts entfällt).
    CHECK(lines(t.fonts, "AAAAAA AA", 20) == (std::vector<std::string>{"AAAAAA", "AA"}));
    CHECK(lines(t.fonts, "AA AAAAAA AA", 20) == (std::vector<std::string>{"AA", "AAAAAA", "AA"}));
}

TEST("ui: Text draw_block Zeilenhöhe und Zeilenabstand") {
    Fixture t;
    TextStyle s = style();
    s.line_spacing = 2.0f;
    const float h = t.fonts.draw_block(t.canvas, "AA\nBB\nAA", RectF::xywh(5, 10, 100, 100), s);
    CHECK_EQ(h, 28.0f);  // 3 * 8 + 2 * 2
    const auto q = t.quads();
    REQUIRE(q.size() == 6);
    CHECK_EQ(q[0].dst.y0, 10.0f);
    CHECK_EQ(q[2].dst.y0, 20.0f);  // 8 + 2
    CHECK_EQ(q[4].dst.y0, 30.0f);
    CHECK_EQ(q[0].dst.x0, 5.0f);
}

TEST("ui: Text draw_block schneidet unten ab (ORIGINAL echt kleiner, 0x538c40)") {
    Fixture a;
    a.fonts.draw_block(a.canvas, "AA\nAA\nAA", RectF::xywh(0, 0, 100, 16), style());
    CHECK_EQ(a.quads().size(), size_t(2));  // zweite Zeile endet genau bei 16: nicht gezeichnet
    Fixture b;
    const float h = b.fonts.draw_block(b.canvas, "AA\nAA\nAA", RectF::xywh(0, 0, 100, 17), style());
    CHECK_EQ(b.quads().size(), size_t(4));
    CHECK_EQ(h, 24.0f);  // Höhe aller Zeilen, auch der nicht gezeichneten
    Fixture c;
    c.fonts.draw_block(c.canvas, "AA", RectF::xywh(0, 0, 100, 8), style());
    CHECK(c.quads().empty());
}

TEST("ui: Text draw_block Blocksatz bei Überlauf (ORIGINAL 0x538950)") {
    Fixture t;
    t.fonts.draw_block(t.canvas, "AA AA AA AA", RectF::xywh(0, 0, 30, 100), style());
    const auto q = t.quads();
    REQUIRE(q.size() == 8);
    // Zeile 1 lief über: Abstand (30 - 24) / (2 - 1) = 6, zweites Wort bei 12 + 6.
    CHECK_EQ(q[2].dst.x0, 18.0f);
    CHECK_EQ(q[3].dst.x1, 30.0f);
    // Letzte Zeile: Abstand = Leerzeichen 3.
    CHECK_EQ(q[6].dst.x0, 15.0f);
    CHECK_EQ(q[4].dst.y0, 8.0f);
    // Mittig und rechts: natürlicher Abstand, je Zeile ausgerichtet (Breite 12 + 3 + 12 = 27).
    Fixture c;
    c.fonts.draw_block(c.canvas, "AA AA", RectF::xywh(0, 0, 100, 50), style(TextAlign::Center));
    CHECK_EQ(c.quads()[0].dst.x0, 36.5f);
    CHECK_EQ(c.quads()[2].dst.x0, 51.5f);
    Fixture r;
    r.fonts.draw_block(r.canvas, "AA AA", RectF::xywh(0, 0, 100, 50), style(TextAlign::Right));
    CHECK_EQ(r.quads()[0].dst.x0, 73.0f);
    CHECK_EQ(r.quads()[3].dst.x1, 100.0f);
}

TEST("ui: Text Farbcodes in mehrzeiligem Text (Tabelle 0x5acee4)") {
    Fixture t;
    TextStyle s = style();
    s.colour = 0xff123456;
    t.fonts.draw_block(t.canvas, "^1 AA ^0 B ^9 A ^7 ^x A", RectF::xywh(0, 0, 200, 50), s);
    const auto q = t.quads();
    REQUIRE(q.size() == 5);  // kein '^' gezeichnet
    CHECK(q[0].colour == 0xffff0000 && q[1].colour == 0xffff0000);
    CHECK(q[2].colour == 0xff123456);  // ^0 = Grundfarbe des Aufrufs
    CHECK(q[3].colour == 0xfffae550);
    CHECK(q[4].colour == 0xfffae59e);  // ^x unbekannt: Farbe bleibt (^7)
    // Farbcodes zählen keinen Abstand: AA 0..12, B ab 15, A ab 23.
    CHECK_EQ(q[2].dst.x0, 15.0f);
    CHECK_EQ(q[3].dst.x0, 23.0f);
    // Einfache Zeile deutet '^' nicht (0x538550).
    Fixture one;
    one.fonts.draw(one.canvas, "^1", 0, 0, style());
    CHECK_EQ(one.quads().size(), size_t(2));
}

TEST("ui: Text Schatten und Skalierung im Block") {
    Fixture t;
    TextStyle s = style();
    s.shadow = true;
    s.scale = 2.0f;
    t.fonts.draw_block(t.canvas, "AA AA", RectF::xywh(0, 0, 60, 100), s);
    const auto q = t.quads();
    // Vier Glyphen 12x16, dann sechs sichtbare Schattenteile (Versatz unskaliert -1, +1).
    REQUIRE(q.size() == 10);
    CHECK(q[0].colour == kWhite && q[3].colour == kWhite);
    CHECK(rect_eq(q[0].dst, {0, 0, 12, 16}));
    CHECK_EQ(q[2].dst.x0, 30.0f);  // 24 + Leerzeichen 3 * 2
    for (size_t i = 4; i < 10; ++i) CHECK(q[i].colour == 0xff000000);
    CHECK(rect_eq(q[4].dst, {-1, 16, 11, 17}));  // unter dem ersten A
    CHECK(rect_eq(q[5].dst, {-1, 1, 0, 16}));    // links davon
    CHECK(rect_eq(q[6].dst, {11, 16, 23, 17}));  // unter dem zweiten A (der Rest liegt unter den Glyphen)
    CHECK(rect_eq(q[8].dst, {29, 1, 30, 16}));   // in der Lücke vor dem zweiten Wort
}

TEST("ui: Text FontSet laden (Fonts_eng, Fonts_ger, fre fällt auf eng zurück)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::map<std::string, TextureId> ids;
    const TextureLookup lookup = counting_lookup(ids);
    for (const char* lang : {"eng", "ger"}) {
        FontSet f;
        Diagnostics d;
        const Status st = f.load(fs, lang, lookup, &d);
        REQUIRE(st.ok());
        CHECK(f.loaded());
        for (int i = 0; i < kFontCount; ++i) {
            const FontId id = static_cast<FontId>(i);
            CHECK(f.font(id).glyphs['A'].w > 0);
            CHECK(f.width(id, "A") > 0);
            CHECK(f.glyph_texture(id, 'A') != kNoTexture);
            CHECK(f.line_height(id) > 0);
        }
        for (const Diagnostic& x : d) CHECK(x.code != "font.fallback");
    }
    CHECK(!ids.empty());
    for (const auto& entry : ids) {
        const std::string& path = entry.first;
        CHECK(path.size() > 4 && path.substr(path.size() - 4) == ".ppm");
    }
    // "text blocks" (Willkommenszeile des Hauptmenüs): größte Höhe 9 in Fonts_eng.
    FontSet eng;
    REQUIRE(eng.load(fs, "eng", lookup).ok());
    CHECK_EQ(eng.line_height(FontId::TextBlocks), 9);
    FontSet fre;
    Diagnostics d;
    REQUIRE(fre.load(fs, "fre", lookup, &d).ok());
    bool fallback = false;
    for (const Diagnostic& x : d) fallback = fallback || x.code == "font.fallback";
    CHECK(fallback);
    CHECK_EQ(fre.width(FontId::BigItalic, "AB"), eng.width(FontId::BigItalic, "AB"));
    // Ohne Rückruf: keine Texturen, nichts gezeichnet, Breiten bleiben.
    FontSet bare;
    REQUIRE(bare.load(fs, "eng", TextureLookup{}).ok());
    CHECK(bare.glyph_texture(FontId::FrontEnd, 'A') == kNoTexture);
    RecordingCanvas c;
    bare.draw(c, "AB", 0, 0, TextStyle{});
    CHECK(c.quads().empty());
    CHECK(bare.width(FontId::FrontEnd, "AB") > 0);
}

TEST("ui: Text FontSet ohne Fonts_<ext> lädt fonts/font.b2d der CD (#5625)") {
    const std::string dir = test::temp_dir("text_cdfont");
    restta::platform::make_dir(dir + "/fonts");  // std::filesystem gibt es unter XP nicht (tools/xp_check.py)
    {
        std::ofstream out(dir + "/fonts/font.b2d", std::ios::binary);
        int i = 0;
        for (const std::string_view frame : assets::kFontFrames)
            out << "[F" << i++ << "]\nD=\"" << frame << "\" 16 16\nB0=\"A\" 0 65 0 0 6 8 0 0 0 0 0 0\n";
    }
    const files::FileSystem fs(dir);
    for (const char* lang : {"eng", "fre"}) {
        FontSet f;
        Diagnostics d;
        REQUIRE(f.load(fs, lang, TextureLookup{}, &d).ok());
        CHECK_EQ(f.file(), std::string("fonts/font.b2d"));
        CHECK_EQ(f.width(FontId::Verdana20, "A"), 6);
        CHECK(std::any_of(d.begin(), d.end(), [](const Diagnostic& x) { return x.code == "font.fallback"; }));
    }
}

TEST("ui: Text FontSet ohne Schriftdatei scheitert") {
    const std::string dir = test::temp_dir("text_nofont");
    const files::FileSystem fs(dir);
    FontSet f;
    CHECK(!f.load(fs, "eng", TextureLookup{}).ok());
    CHECK(!f.load(fs, "fre", TextureLookup{}).ok());
    CHECK(!f.loaded());
}

TEST("ui: Text Beobachter meldet jeden Aufruf und jede gezeichnete Zeile (Debug-Schnittstelle)") {
    Fixture t;
    struct Seen {
        std::string text;
        float x, y, w;
        bool block;
        Argb colour;
    };
    std::vector<Seen> seen;
    t.fonts.set_observer(
        [&](const DrawnText& d) { seen.push_back({std::string(d.text), d.x, d.y, d.width, d.block, d.colour}); });
    TextStyle s = style(TextAlign::Center);
    s.shadow = true;  // Schatten wird nicht gemeldet
    t.fonts.draw(t.canvas, "AB", 100, 10, s);
    // Zwei Zeilen im Block, die dritte liegt unter der Fläche und fehlt; Farbcode nicht im Text.
    t.fonts.draw_block(t.canvas, "^1 AA A\nB\nAA", RectF::xywh(0, 20, 100, 17), style());
    REQUIRE(seen.size() == 3);
    CHECK_EQ(seen[0].text, std::string("AB"));
    CHECK_EQ(seen[0].x, 100.0f - 11.0f * 0.5f);  // linke Kante nach der Ausrichtung
    CHECK_EQ(seen[0].w, 11.0f);
    CHECK(!seen[0].block);
    CHECK_EQ(seen[1].text, std::string("AA A"));
    CHECK_EQ(seen[1].y, 20.0f);
    CHECK_EQ(seen[1].w, 12.0f + 3.0f + 6.0f);
    CHECK(seen[1].block);
    CHECK_EQ(seen[1].colour, Argb{0xffff0000});  // Farbcode ^1 vor dem ersten Wort
    CHECK_EQ(seen[2].text, std::string("B"));
    CHECK_EQ(seen[2].y, 28.0f);
    // Leerer Beobachter: nichts gemeldet.
    t.fonts.set_observer({});
    t.fonts.draw(t.canvas, "A", 0, 0, style());
    CHECK_EQ(seen.size(), size_t{3});
}
namespace {

// Erwartung an die Box ',' einer Schrift.
struct CommaWant {
    FontId font;
    int w, h;
    float u, v;
    bool dot_low;  // deckende Texel nur in der unteren Hälfte der Box
};

// Deckende Texel einer Box in der oberen und unteren Hälfte.
struct OpaqueHalves {
    int low = 0;
    int high = 0;
};

// Deckende Texel der Box in font.ppm (Zeilen der Datei, v = 0 oben).
OpaqueHalves opaque_halves(const assets::Image& img, const assets::Glyph& g) {
    const int x0 = static_cast<int>(std::lround(g.u * static_cast<float>(img.width)));
    const int y0 = static_cast<int>(std::lround(g.v * static_cast<float>(img.height)));
    OpaqueHalves out;
    for (int r = 0; r < g.h; ++r)
        for (int x = x0; x < x0 + g.w; ++x) {
            const size_t i =
                (static_cast<size_t>(y0 + r) * static_cast<size_t>(img.width) + static_cast<size_t>(x)) * 4;
            if (img.pixels[i + 3] <= 128) continue;
            (2 * r >= g.h ? out.low : out.high) += 1;
        }
    return out;
}

// Gezeichnet: ein Viereck an (10, 20), Größe und UV der Box, oben bündig; dazu die deckenden Texel der Box.
void check_comma(const FontSet& fonts, const files::FileSystem& fs, const assets::B2dDocument& doc,
                 const CommaWant& w) {
    const assets::Glyph& g = fonts.font(w.font).glyphs[static_cast<uint8_t>(',')];
    REQUIRE(g.present);
    CHECK_EQ(g.w, w.w);
    CHECK_EQ(g.h, w.h);
    CHECK_NEAR(g.u, w.u, 1e-6f);
    CHECK_NEAR(g.v, w.v, 1e-6f);
    RecordingCanvas c;
    TextStyle s = style();
    s.font = w.font;
    fonts.draw(c, ",", 10, 20, s);
    const auto q = c.quads();
    REQUIRE(q.size() == 1);
    CHECK(rect_eq(q[0].dst, {10, 20, 10.0f + static_cast<float>(w.w), 20.0f + static_cast<float>(w.h)}));
    CHECK(rect_eq(q[0].uv, {g.u, g.v, g.u + g.du, g.v + g.dv}));
    CHECK_EQ(q[0].texture, fonts.glyph_texture(w.font, ','));

    const assets::B2dTexture* t = doc.find_texture(g.texture_uid);
    REQUIRE(t != nullptr);
    const auto bytes = fs.read_all(doc.texture_path(*t));
    REQUIRE(bytes.has_value());
    const auto img = assets::decode_ppm(*bytes);
    REQUIRE(img.ok());
    REQUIRE(img->channels() == 4);
    const OpaqueHalves halves = opaque_halves(*img, g);
    CHECK(halves.low + halves.high > 0);
    if (w.dot_low) {
        CHECK_EQ(halves.high, 0);
    } else {
        CHECK_EQ(halves.low, 0);
    }
}

}  // namespace

// Befund Welle 6 (Kommas als Apostroph, Abnahme 3.12.): FontSet zeichnet die Box ',' genau wie glyphs_draw_538550
// (Größe und UV aus dem Bild, oben bündig am Stift). Die Box ',' der Schrift FrontEnd ([F0] B4, 3x7 ab Texel 68,12)
// hält in font.ppm aber nur die beiden oberen Zeilen deckend; die Box von "text blocks" ([F1] B83, 3x8 ab Texel
// 67,7) zeigt dieselben Texel in ihren unteren Zeilen. Das Original zeichnet Übersicht (fn_5298f0) und Besprechung
// (draw_list_rects_51d550) mit Schrift 1 (global_5b1910_get); die Engine nahm dort Schrift 0. Behoben in
// ui/frontend/campaign.cpp, nicht hier.
TEST("ui: Text Komma: Box und Lage wie 0x538550, Punkt der Box in Schrift 1 unten, in Schrift 0 oben") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::map<std::string, TextureId> ids;
    const TextureLookup lookup = counting_lookup(ids);
    FontSet fonts;
    REQUIRE(fonts.load(fs, "eng", lookup).ok());
    const auto doc = assets::load_b2d(fs, assets::font_file_path("eng"));
    REQUIRE(doc.ok());

    const CommaWant want[] = {{FontId::FrontEnd, 3, 7, 0.265625f, 0.046875f, false},
                              {FontId::TextBlocks, 3, 8, 0.261719f, 0.027344f, true}};
    for (const CommaWant& w : want) check_comma(fonts, fs, *doc, w);
    // Der Punkt sitzt in beiden Schriften unten (die Box ist richtig angelegt, nur das Komma von Schrift 0 nicht).
    const assets::Glyph& dot = fonts.font(FontId::FrontEnd).glyphs[static_cast<uint8_t>('.')];
    CHECK_EQ(dot.h, 7);
    CHECK_NEAR(dot.v, 0.050781f, 1e-6f);
}
