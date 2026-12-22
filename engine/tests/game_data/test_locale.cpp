// Tests für game_data/locale.h: Sprachen, Locale-Tabelle wie 0x4017e0, Doppelpunkt-Teilung wie 0x51e040, Text-Fix.
#include "test.h"

#include "core/files.h"
#include "game_data/locale.h"

#include <algorithm>
#include <cstdio>
#include <string>

using namespace restta;
using namespace restta::game_data;

namespace {

bool has_code(const Diagnostics& d, std::string_view code) {
    return std::any_of(d.begin(), d.end(), [&](const Diagnostic& x) { return x.code == code; });
}

const Diagnostic* find_code(const Diagnostics& d, std::string_view code) {
    for (const auto& x : d) {
        if (x.code == code) return &x;
    }
    return nullptr;
}

}  // namespace

TEST("game_data: Sprachen wie g_locale_table 0x5ac3d0") {
    CHECK_EQ(language_ext(Language::English), std::string_view("eng"));
    CHECK_EQ(language_ext(Language::German), std::string_view("ger"));
    CHECK_EQ(language_ext(Language::Spanish), std::string_view("spa"));
    CHECK_EQ(language_ext(Language::French), std::string_view("fre"));
    CHECK(language_from_ext("GER") == Language::German);
    CHECK(language_from_ext("Fre") == Language::French);
    CHECK(!language_from_ext("ita").has_value());
    CHECK(!language_from_ext("").has_value());
    CHECK_EQ(locale_path(Language::English), std::string("Locale/LocaleData.eng"));
}

TEST("game_data: Locale liest line0 bis line1103 nach Schlüssel") {
    Diagnostics d;
    auto t = parse_locale("[localestrings]\r\nline0=Null\r\nline2 = \"Zwei\" \r\nline1103=Letzte\r\n", &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->line(0), std::string_view("Null"));
    CHECK_EQ(t->line(1), std::string_view(""));
    CHECK_EQ(t->line(2), std::string_view("Zwei"));  // INI-Regeln: getrimmt, Anführungszeichen weg
    CHECK_EQ(t->line(1103), std::string_view("Letzte"));
    CHECK_EQ(t->filled_lines(), 3);
    const Diagnostic* m = find_code(d, "locale.missing");
    REQUIRE(m != nullptr);
    CHECK(m->text.find("1101 von 1104") != std::string::npos);
    CHECK(m->text.find("line1") != std::string::npos);
    CHECK(!has_code(d, "locale.ignored"));
    CHECK(!has_code(d, "locale.empty"));
}

TEST("game_data: Locale Bereich und line(base, offset) wie 0x401740") {
    auto t = parse_locale("[LocaleStrings]\nline10=A\nline12=B\n");
    REQUIRE(t.ok());
    CHECK_EQ(t->line(10, 1), std::string_view("B"));  // 10 + 1 + 1
    CHECK_EQ(t->line(9, 0), std::string_view("A"));
    // ABWEICHUNG: außerhalb leer statt ohne Prüfung.
    CHECK_EQ(t->line(-1), std::string_view(""));
    CHECK_EQ(t->line(LocaleTable::kLineCount), std::string_view(""));
    CHECK_EQ(t->line(1102, 5), std::string_view(""));
}

TEST("game_data: Locale meldet ungelesene Schlüssel mit Zeile") {
    Diagnostics d;
    auto t = parse_locale(
        "; Kopf\r\n[LocaleStrings]\r\nline0=a\r\nline1104=zu weit\r\nline05=null davor\r\nfoo=bar\r\n", &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->line(5), std::string_view(""));
    int ignored = 0;
    for (const auto& x : d) {
        if (x.code != "locale.ignored") continue;
        ++ignored;
        if (x.text.rfind("line1104", 0) == 0) CHECK_EQ(x.line, 4);
        if (x.text.rfind("line05", 0) == 0) CHECK_EQ(x.line, 5);
        if (x.text.rfind("foo", 0) == 0) CHECK_EQ(x.line, 6);
    }
    CHECK_EQ(ignored, 3);
}

TEST("game_data: Locale kürzt Werte auf 999 Zeichen (Puffer 1000 in 0x403820)") {
    Diagnostics d;
    const std::string text = "[LocaleStrings]\nline0=" + std::string(1200, 'x') + "\nline1=kurz\n";
    auto t = parse_locale(text, &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->line(0).size(), size_t{999});
    CHECK_EQ(t->line(1), std::string_view("kurz"));
    const Diagnostic* l = find_code(d, "locale.long");
    REQUIRE(l != nullptr);
    CHECK_EQ(l->line, 2);
}

TEST("game_data: Locale Fehlerbedingungen") {
    CHECK(!parse_locale("").ok());
    CHECK(!parse_locale("[Andere]\nline0=x\n").ok());
    Diagnostics d;
    auto t = parse_locale("[LocaleStrings]\nline0=\nline1=\n", &d);  // leerer Rumpf wie localedata.ger
    REQUIRE(t.ok());
    CHECK_EQ(t->filled_lines(), 0);
    CHECK(has_code(d, "locale.empty"));
}

TEST("game_data: Doppelpunkt-Teilung wie 0x51e040") {
    ColonSplit s = split_colon("Warrior Bug: Ein Insekt");
    CHECK_EQ(s.name, std::string_view("Warrior Bug"));
    CHECK_EQ(s.description, std::string_view(" Ein Insekt"));  // ab dem Zeichen hinter ':', Leerraum bleibt
    CHECK(!s.missing_colon);
    s = split_colon("a:b:c");
    CHECK_EQ(s.name, std::string_view("a"));
    CHECK_EQ(s.description, std::string_view("b:c"));
    s = split_colon(":x");
    CHECK_EQ(s.name, std::string_view(""));
    CHECK_EQ(s.description, std::string_view("x"));
    CHECK(!s.missing_colon);
    s = split_colon("ohne");
    CHECK(s.missing_colon);  // Original: Meldung 0x58ae7c
    CHECK(s.name.empty());
    CHECK(s.description.empty());
    s = split_colon("");
    CHECK(!s.missing_colon);  // leerer Text: keine Meldung
    auto t = parse_locale("[LocaleStrings]\nline3=Name:Text\n");
    REQUIRE(t.ok());
    CHECK_EQ(t->split_colon(3).name, std::string_view("Name"));
    CHECK_EQ(t->split_colon(3).description, std::string_view("Text"));
}

TEST("game_data: Text-Fix ergänzt nur leere Zeilen ab 1002") {
    auto t = parse_locale("[LocaleStrings]\nline1001=alt\nline1002=vorhanden\n");
    REQUIRE(t.ok());
    Diagnostics d;
    const int n = t->apply_overlay(
        "line1001=zu klein\r\nline1002=neu\r\nline1003=  roh mit Leerraum \r\n\r\nline1104=zu weit\r\nunsinn\r\n"
        "line1005=\r\nline1006=a=b\r\n",
        kLocaleOverlayFirstLine, &d);
    CHECK_EQ(n, 2);
    CHECK_EQ(t->overlay_lines(), 2);
    CHECK_EQ(t->line(1001), std::string_view("alt"));
    CHECK_EQ(t->line(1002), std::string_view("vorhanden"));  // vorhandener Text hat Vorrang
    CHECK_EQ(t->line(1003), std::string_view("  roh mit Leerraum "));
    CHECK_EQ(t->line(1005), std::string_view(""));
    CHECK_EQ(t->line(1006), std::string_view("a=b"));
    int range = 0;
    for (const auto& x : d) {
        if (x.code == "overlay.range") ++range;
    }
    CHECK_EQ(range, 2);
    const Diagnostic* s = find_code(d, "overlay.syntax");
    REQUIRE(s != nullptr);
    CHECK_EQ(s->line, 6);
    // Zweiter Lauf ändert nichts mehr.
    CHECK_EQ(t->apply_overlay("line1003=anders\n"), 0);
    CHECK_EQ(t->overlay_lines(), 2);
}

TEST("game_data: load_locale mit und ohne Text-Fix") {
    const std::string dir = test::temp_dir("game_data_locale");
    files::FileSystem fs(dir);
    CHECK(!load_locale(fs, Language::English).ok());  // Datei fehlt
    REQUIRE(fs.write_text("locale/localedata.ger", "[LocaleStrings]\r\nline0=Hallo\r\n"));
    auto t = load_locale(fs, Language::German);
    REQUIRE(t.ok());
    CHECK_EQ(t->line(0), std::string_view("Hallo"));
    CHECK_EQ(t->overlay_lines(), 0);
    // Without the overlay file every line the CD file lacks has our own text (RST-5734).
    CHECK(t->line(1003).empty());
    for (int n = 1004; n <= 1077; ++n) CHECK(!t->line(n).empty());
    CHECK(t->line(1078).empty());
    REQUIRE(fs.write_text("stta-re-locale.txt", "line1004=Fix\r\nline5=falsch\r\n"));
    Diagnostics d;
    t = load_locale(fs, Language::German, &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->line(1004), std::string_view("Fix"));  // the file wins over our own text
    CHECK(!t->line(1005).empty());
    CHECK_EQ(t->overlay_lines(), 1);
    REQUIRE(fs.write_text("locale/localedata.ger", "[LocaleStrings]\r\nline1005=CD\r\n"));
    t = load_locale(fs, Language::German);
    REQUIRE(t.ok());
    CHECK_EQ(t->line(1005), std::string_view("CD"));  // text of the game data wins over both
    const Diagnostic* r = find_code(d, "overlay.range");
    REQUIRE(r != nullptr);
    CHECK(r->text.rfind("stta-re-locale.txt: ", 0) == 0);
}

TEST("game_data: localedata.eng der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto text = fs.read_text(locale_path(Language::English));
    REQUIRE(text.has_value());
    Diagnostics d;
    auto t = parse_locale(*text, &d);
    REQUIRE(t.ok());
    // 1002 Schlüssel line0 bis line1001 (dateien-formate.md 2.4), die Tabelle hat trotzdem 1104 Zeilen.
    CHECK(!t->line(1001).empty());
    for (int n = 1002; n < LocaleTable::kLineCount; ++n) CHECK(t->line(n).empty());
    const Diagnostic* m = find_code(d, "locale.missing");
    REQUIRE(m != nullptr);
    CHECK(m->text.find("102 von 1104") != std::string::npos);
    CHECK(!has_code(d, "locale.ignored"));
    CHECK(!has_code(d, "locale.long"));
    std::printf("    localedata.eng: %d von %d Zeilen mit Text\n", t->filled_lines(), LocaleTable::kLineCount);
}

TEST("game_data: Text-Fix der Installation ergänzt 74 Zeilen") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    if (!fs.exists(kLocaleOverlayFile)) {
        SKIP("stta-re-locale.txt fehlt im Spielordner (erzeugt von tools/gen_locale_extra.py, docs/locale.md)");
    }
    Diagnostics d;
    auto t = load_locale(fs, Language::English, &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->overlay_lines(), 74);
    CHECK(!has_code(d, "overlay.syntax"));
    CHECK(!has_code(d, "overlay.range"));
    // line1004 bis line1077 (docs/locale.md), 1002 und 1003 bleiben leer.
    CHECK(t->line(1002).empty());
    CHECK(t->line(1003).empty());
    CHECK(!t->line(1004).empty());
    CHECK(!t->line(1077).empty());
    CHECK(t->line(1078).empty());
}

TEST("game_data: localedata.ger/.spa/.fre der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const Language l : {Language::German, Language::Spanish, Language::French}) {
        const auto text = fs.read_text(locale_path(l));
        if (!text) {
            std::printf("    %s fehlt\n", locale_path(l).c_str());
            continue;
        }
        Diagnostics d;
        auto t = parse_locale(*text, &d);
        REQUIRE(t.ok());
        if (t->filled_lines() == 0) {
            // Erwartete Lücke der englischen Fassung: leere Rümpfe (dateien-formate.md 2.4).
            CHECK(has_code(d, "locale.empty"));
            std::printf("    erwartete Lücke: %s leer (englische Fassung)\n", locale_path(l).c_str());
        } else {
            std::printf("    %s: %d Zeilen mit Text\n", locale_path(l).c_str(), t->filled_lines());
        }
    }
}
