// Tests zu assets/font.h: Glyphentabelle aus einem Rahmen (0x5383e0), Breite (0x5384b0), Fehler bei fehlendem
// Rahmen. Testrahmen erfunden; mit RESTTA_DATA die vier Schriften aus Fonts_eng.b2d und Fonts_ger.b2d.
#include "test.h"

#include "assets/b2d.h"
#include "assets/font.h"
#include "core/files.h"

#include <string>
#include <string_view>

using namespace restta;
using namespace restta::assets;

namespace {

constexpr std::string_view kFontText =
    "[T0]\nF=x.ppm\nUId=4\n"
    "[F0]\nD=\"Kleine Schrift\" 64 16\n"
    // "A" doppelt: das erste Bild der Datei gewinnt, das zweite zählt aber für die Maxima.
    "B0=\"65\" 4 65 0 0 5 9 0 0 0.10 0.20 0.30 0.40\n"
    "B1=\"65\" 4 65 0 0 12 14 0 0 0.50 0.60 0.70 0.80\n"
    "B2=\"66\" 4 66 6 0 6 9 0 0 0.11 0.21 0.31 0.41\n"
    // Leerzeichen ohne Textur: wird nicht gezeichnet, rückt aber vor.
    "B3=\"32\" -1 32 0 0 4 9 0 0 0 0 0 0\n"
    // Unbekannte UId: ebenfalls ohne Bild.
    "B4=\"67\" 8 67 0 0 7 9 0 0 0 0 0 0\n"
    // Kennung 0 wird nie gezeichnet (0x538550 prüft +0x10).
    "B5=\"0\" 4 0 0 0 3 9 0 0 0 0 0 0\n"
    // Außerhalb 0..255 (ohne Vorzeichen verglichen): nicht in der Tabelle, nicht in den Maxima.
    "B6=\"x\" 4 256 0 0 99 99 0 0 0 0 0 0\n"
    "B7=\"y\" 4 -1 0 0 98 98 0 0 0 0 0 0\n";

}  // namespace

TEST("assets: Schrift aus einem Rahmen") {
    auto doc = parse_b2d(kFontText);
    REQUIRE(doc.ok());
    auto r = build_font(*doc, "kleine schrift");  // Rahmensuche ohne Groß-/Kleinschreibung
    REQUIRE(r.ok());
    const Font& f = *r;
    CHECK_EQ(f.max_w, 12);
    CHECK_EQ(f.max_h, 14);

    const Glyph& a = f.glyphs['A'];
    CHECK(a.present);
    CHECK_EQ(a.w, 5);  // ORIGINAL: erstes Bild der Datei
    CHECK_EQ(a.h, 9);
    CHECK_EQ(a.u, 0.10f);
    CHECK_EQ(a.dv, 0.40f);
    CHECK_EQ(a.texture_uid, 4);
    CHECK_EQ(f.glyphs['B'].frame_x, 6);

    CHECK(!f.glyphs[' '].present);
    CHECK_EQ(f.advance(' '), 4);
    CHECK(!f.glyphs['C'].present);
    CHECK_EQ(f.advance('C'), 7);
    CHECK(!f.glyphs[0].present);
    CHECK_EQ(f.advance(0), 3);
    CHECK(!f.glyphs['D'].present);
    CHECK_EQ(f.advance('D'), 0);
    CHECK(!f.glyphs[255].present);
}

TEST("assets: Schrift Textbreite") {
    auto doc = parse_b2d(kFontText);
    REQUIRE(doc.ok());
    auto r = build_font(*doc, "Kleine Schrift");
    REQUIRE(r.ok());
    CHECK_EQ(r->text_width(""), 0);
    CHECK_EQ(r->text_width("AB"), 11);
    CHECK_EQ(r->text_width("A B"), 15);
    CHECK_EQ(r->text_width("ACD"), 12);  // ohne Bild trotzdem Vorschub, fehlendes Zeichen 0
    // ORIGINAL: 0x5384b0 läuft über einen C-String, das Nullbyte beendet den Text.
    CHECK_EQ(r->text_width(std::string_view("A\0B", 3)), 5);
}

TEST("assets: Schrift Fehler bei fehlendem Rahmen") {
    auto doc = parse_b2d(kFontText);
    REQUIRE(doc.ok());
    auto r = build_font(*doc, "Gibt es nicht");
    CHECK(!r.ok());
    CHECK(r.error().find("Gibt es nicht") != std::string::npos);
    CHECK_EQ(font_file_path("eng"), std::string("Fonts/Fonts_eng.b2d"));
    CHECK_EQ(kFontFrames[1], std::string_view("text blocks"));
}

TEST("assets: Schrift alle vier Rahmen eng und ger") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const char* ext : {"eng", "ger"}) {
        Diagnostics d;
        auto doc = load_b2d(fs, font_file_path(ext), &d);
        REQUIRE(doc.ok());
        CHECK(d.empty());
        for (const std::string_view name : kFontFrames) {
            auto r = build_font(*doc, name);
            if (!r.ok()) {
                test::fail(__FILE__, __LINE__, std::string(ext) + ": " + r.error());
                continue;
            }
            CHECK(r->max_w > 0);
            CHECK(r->max_h > 0);
            CHECK(r->glyphs['A'].present);
            CHECK(r->advance('A') > 0);
            CHECK(r->text_width("Starship") > 0);
        }
    }
}
