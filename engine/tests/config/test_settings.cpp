// Tests für config/settings.h (restta.ini) und config/legacy_registry.h (Altwerte, nur lesen).
// Alle Schreibtests arbeiten in test::temp_dir, nie im Spielordner aus RESTTA_DATA.
#include "test.h"

#include "config/legacy_registry.h"
#include "config/settings.h"
#include "core/files.h"
#include "platform/platform.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace restta;
using config::GameOptions;
using config::LegacyValues;
using config::Settings;

namespace {

// Attrappe der Registry: zählt die Lesezugriffe.
class FakeSource final : public config::LegacySource {
public:
    LegacyValues values;
    int calls = 0;
    LegacyValues read() override {
        ++calls;
        return values;
    }
};

bool has_code(const Diagnostics& d, std::string_view code) {
    for (const Diagnostic& x : d)
        if (x.code == code) return true;
    return false;
}

bool has_text(const Diagnostics& d, std::string_view part) {
    for (const Diagnostic& x : d)
        if (x.text.find(part) != std::string::npos) return true;
    return false;
}

bool same(const Settings& a, const Settings& b) {
    return a.options.to_blob() == b.options.to_blob() && a.language == b.language &&
           a.display.width == b.display.width && a.display.height == b.display.height &&
           a.display.fullscreen == b.display.fullscreen && a.display.vsync == b.display.vsync &&
           a.display.max_fps == b.display.max_fps && a.display.mode == b.display.mode &&
           a.display.fullscreen_mode == b.display.fullscreen_mode &&
           a.display.integer_scale == b.display.integer_scale && a.display.borders == b.display.borders &&
           a.display.mouse_capture == b.display.mouse_capture && a.display.max_scale == b.display.max_scale &&
           a.skip_intro == b.skip_intro && a.cd_dir == b.cd_dir && a.attack_move == b.attack_move;
}

Settings sample() {
    Settings s;
    s.options.detail_10 = 1;
    s.options.level_18 = 0;
    s.options.sound_quality = 2;
    s.options.value_28 = 0.75f;
    s.options.volume_effects = 0.1f;
    s.options.volume_music = 1.0f / 3.0f;  // braucht 9 Stellen
    s.options.volume_speech = 0.0f;
    s.options.unknown_38 = 4000000000u;
    s.options.unknown_14 = -2;
    s.language = "ger";
    s.display = {1024, 768, true, false, 120};
    s.display.mode = config::ScreenMode::Fullscreen;  // der alte Schlüssel Fullscreen folgt Mode
    s.display.fullscreen_mode = config::ScreenMode::Fullscreen;
    s.display.integer_scale = false;
    s.display.borders = config::BorderStyle::Black;
    s.display.mouse_capture = false;
    s.display.max_scale = 2.5f;
    s.skip_intro = false;
    s.attack_move = true;
    s.cd_dir = " D:/CD Ersatz/Troopers ";  // Leerzeichen am Rand bleiben erhalten
    return s;
}

}  // namespace

TEST("config: Einstellungen überleben Schreiben und Lesen") {
    const std::string dir = test::temp_dir("config_rund");
    files::FileSystem fs(dir);
    const Settings a = sample();
    REQUIRE(config::save_settings(fs, a));
    const files::FileSystem fs2(dir);  // frische Dateischicht wie bei einem Neustart
    Diagnostics diag;
    auto b = config::load_settings(fs2, &diag);
    REQUIRE(b.ok());
    CHECK(same(a, *b));
    CHECK(diag.empty());
    for (const Diagnostic& d : diag) std::printf("    %s: %s\n", d.code.c_str(), d.text.c_str());
    // Vorgaben ebenso.
    REQUIRE(config::save_settings(fs, Settings{}));
    const files::FileSystem fs3(dir);
    auto c = config::load_settings(fs3);
    REQUIRE(c.ok());
    CHECK(same(*c, Settings{}));
}

TEST("config: restta.ini mit CRLF, Abschnitten und Kommentarkopf") {
    const std::string t = config::format_settings(Settings{});
    CHECK_EQ(t.rfind(';', 0), size_t{0});
    CHECK(t.find("\r\n[Game]\r\n") != std::string::npos);
    CHECK(t.find("\r\n[Display]\r\n") != std::string::npos);
    CHECK(t.find("\r\n[Options]\r\n") != std::string::npos);
    CHECK(t.find("\r\nmusic_volume=30\r\n") != std::string::npos);  // 0.3f, in the file 0 to 100
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\n') CHECK(i > 0 && t[i - 1] == '\r');
        if (t[i] == '\r') CHECK(i + 1 < t.size() && t[i + 1] == '\n');
    }
    CHECK_EQ(std::string_view(config::kSettingsFile), std::string_view("restta.ini"));
}

TEST("config: erster Start liest die Altwerte genau einmal und legt restta.ini an") {
    const std::string dir = test::temp_dir("config_erststart");
    FakeSource legacy;
    GameOptions o;
    o.volume_music = 0.5f;
    o.sound_quality = 0;
    const auto blob = o.to_blob();
    legacy.values.options = std::vector<uint8_t>(blob.begin(), blob.end());
    legacy.values.current_locale = "GER";  // _strcmpi wie locale_find_by_ext 0x401960
    legacy.values.width = 800;
    legacy.values.height = 600;
    legacy.values.full_screen = 1;
    legacy.values.bpp = 16;

    files::FileSystem fs(dir);
    REQUIRE(!fs.exists(config::kSettingsFile));
    Diagnostics diag;
    const Settings s = config::load_or_create_settings(fs, legacy, &diag);
    CHECK_EQ(legacy.calls, 1);
    CHECK(diag.empty());
    CHECK(s.options.to_blob() == blob);
    CHECK_EQ(s.language, std::string("ger"));
    CHECK_EQ(s.display.width, 800);
    CHECK_EQ(s.display.height, 600);
    CHECK(s.display.fullscreen);
    CHECK(s.display.mode == config::ScreenMode::Fullscreen);  // "Full Screen" des Originals
    CHECK(s.display.vsync);                                   // nicht in der Registry: Vorgabe
    CHECK_EQ(s.display.max_fps, 250);
    const files::FileSystem check(dir);
    REQUIRE(check.exists(config::kSettingsFile));

    // Zweiter Start: nur restta.ini, die Registry bleibt unberührt, auch wenn sie inzwischen anderes sagt.
    legacy.values.width = 1600;
    legacy.values.current_locale = "eng";
    files::FileSystem fs2(dir);
    Diagnostics diag2;
    const Settings s2 = config::load_or_create_settings(fs2, legacy, &diag2);
    CHECK_EQ(legacy.calls, 1);
    CHECK(diag2.empty());
    CHECK(same(s, s2));
}

TEST("config: erster Start ohne Altwerte schreibt Vorgaben") {
    const std::string dir = test::temp_dir("config_leer");
    FakeSource legacy;
    files::FileSystem fs(dir);
    Diagnostics diag;
    const Settings s = config::load_or_create_settings(fs, legacy, &diag);
    CHECK_EQ(legacy.calls, 1);
    CHECK(same(s, Settings{}));
    CHECK(has_code(diag, "legacy.none"));
    const files::FileSystem fs2(dir);
    auto r = config::load_settings(fs2);
    REQUIRE(r.ok());
    CHECK(same(*r, Settings{}));
}

TEST("config: kaputte Altwerte ergeben Vorgaben mit Diagnose") {
    const std::string dir = test::temp_dir("config_altwerte_kaputt");
    FakeSource legacy;
    auto blob = GameOptions{}.to_blob();
    blob[3] = 0;  // Kennung kaputt
    blob[0x10] = 9;
    legacy.values.options = std::vector<uint8_t>(blob.begin(), blob.end());
    legacy.values.current_locale = "xyz";
    legacy.values.width = 320;  // kleiner als das Front End
    legacy.values.height = 0xffffffffu;
    files::FileSystem fs(dir);
    Diagnostics diag;
    const Settings s = config::load_or_create_settings(fs, legacy, &diag);
    CHECK(same(s, Settings{}));
    CHECK(has_code(diag, "options.guid"));
    CHECK(has_code(diag, "legacy.locale"));
    CHECK(has_text(diag, "Width"));
    CHECK(has_text(diag, "Height"));
}

TEST("config: unbekannte Sprache des Originals ergibt eng (ORIGINAL)") {
    // locale_find_by_ext 0x401960 liefert ohne Treffer Index 0 = eng.
    LegacyValues v;
    v.current_locale = "deu";
    Diagnostics diag;
    // apply_legacy lässt die Sprache stehen; ausgehend von den Vorgaben ist das eng.
    Settings fresh;
    config::apply_legacy(fresh, v, &diag);
    CHECK_EQ(fresh.language, std::string("eng"));
    CHECK(has_code(diag, "legacy.locale"));
    CHECK(config::normalize_language("Spa").value_or("") == "spa");
    CHECK(!config::normalize_language("").has_value());
    CHECK(!config::normalize_language("en").has_value());
}

namespace {

struct DiagCounts {
    int bad = 0, missing = 0, unknown = 0;
};

// Zählt die Diagnosen zur kaputten restta.ini und prüft ihre Zeilen.
DiagCounts count_broken_ini_diag(const Diagnostics& diag) {
    DiagCounts c;
    for (const Diagnostic& x : diag) {
        c.bad += x.code == "settings.bad_value";
        c.missing += x.code == "settings.missing";
        c.unknown += x.code == "settings.unknown_key";
        // Seit Welle 4 mit Zeile (data::Ini::line_of): kaputte und unbekannte Schlüssel haben eine, fehlende nicht.
        if (x.code == "settings.missing")
            CHECK_EQ(x.line, 0);
        else
            CHECK(x.line > 0);
    }
    // Zeilen genau: Language steht in Zeile 3, Colour in 5, Width in 7, unknown_38 in 16.
    for (const Diagnostic& x : diag) {
        if (x.text.find("[Game] Language") != std::string::npos) CHECK_EQ(x.line, 3);
        if (x.text.find("[Game] Colour") != std::string::npos) CHECK_EQ(x.line, 5);
        if (x.text.find("[Display] width") != std::string::npos) CHECK_EQ(x.line, 7);
        if (x.text.find("[Options] unknown_38") != std::string::npos) CHECK_EQ(x.line, 16);
    }
    return c;
}

}  // namespace

TEST("config: kaputte Werte in restta.ini ergeben Vorgaben mit Diagnose") {
    const char* text =
        "; Test\r\n"
        "[Game]\r\n"
        "language=klingon\r\n"
        "skip_intro=vielleicht\r\n"
        "Colour=blau\r\n"
        "[Display]\r\n"
        "width=12abc\r\n"
        "height=100\r\n"
        "Fullscreen=1\r\n"
        "max_fps=-5\r\n"
        "[Options]\r\n"
        "detail=1\r\n"
        "particle_quality=x\r\n"
        "music_volume=nan\r\n"
        "voice_volume=50\r\n"
        "unknown_38=-1\r\n";
    Diagnostics diag;
    auto r = config::parse_settings(text, &diag);
    REQUIRE(r.ok());
    const Settings& s = *r;
    const Settings d;
    CHECK_EQ(s.language, d.language);
    CHECK_EQ(s.skip_intro, d.skip_intro);
    CHECK(d.skip_intro);  // Vorgabe: Intro-Filme überspringen
    CHECK_EQ(s.display.width, d.display.width);
    CHECK_EQ(s.display.height, d.display.height);
    CHECK(s.display.fullscreen);                              // gültig gelesen
    CHECK(s.display.mode == config::ScreenMode::Fullscreen);  // ohne Mode gilt der alte Schlüssel
    CHECK_EQ(s.display.max_fps, d.display.max_fps);
    CHECK_EQ(s.options.detail_10, 1);
    CHECK_EQ(s.options.level_18, d.options.level_18);
    CHECK_EQ(s.options.volume_music, d.options.volume_music);
    CHECK_EQ(s.options.volume_speech, 0.5f);
    CHECK_EQ(s.options.unknown_38, d.options.unknown_38);
    // Kaputt: language, skip_intro, width, height, max_fps, particle_quality, music_volume, unknown_38.
    const DiagCounts c = count_broken_ini_diag(diag);
    CHECK_EQ(c.bad, 8);
    // Fehlend: menu_key, cheats, attack_move, cd_dir, window, fullscreen_mode, integer_scale, borders, max_scale,
    // vsync, mouse_capture, performance_display, performance_corner, terrain_quality, surface_quality, sound_quality,
    // hardware_sound, value_28, sfx_volume.
    CHECK_EQ(c.missing, 19);
    CHECK_EQ(c.unknown, 1);
    CHECK(has_text(diag, "[Game] Colour"));
    CHECK(has_text(diag, "[Display] width"));
}

TEST("config: Anzeige-Schlüssel der Welle 9 und der alte Schlüssel Fullscreen") {
    const auto parse = [](const std::string& display, Diagnostics* diag = nullptr) {
        auto r = config::parse_settings("[Display]\r\n" + display, diag);
        REQUIRE(r.ok());
        return r->display;
    };
    config::DisplaySettings d = parse(
        "window=Borderless\r\nfullscreen_mode=FULLSCREEN\r\ninteger_scale=0\r\n"
        "borders=black\r\nmax_scale=3\r\nmouse_capture=0\r\n");
    CHECK(d.mode == config::ScreenMode::Borderless);
    CHECK(!d.fullscreen);
    CHECK(d.fullscreen_mode == config::ScreenMode::Fullscreen);
    CHECK(!d.integer_scale);
    CHECK(d.borders == config::BorderStyle::Black);
    CHECK_EQ(d.max_scale, 3.0f);
    CHECK(!d.mouse_capture);

    // window geht vor dem alten Schlüssel; ohne window bzw. mit ungültigem window gilt er.
    CHECK(parse("window=windowed\r\nFullscreen=1\r\n").mode == config::ScreenMode::Window);
    CHECK(parse("Fullscreen=1\r\n").mode == config::ScreenMode::Fullscreen);
    CHECK(parse("Fullscreen=0\r\n").mode == config::ScreenMode::Window);
    CHECK(parse("window=maximized\r\nFullscreen=1\r\n").mode == config::ScreenMode::Fullscreen);
    CHECK(parse("window=fullscreen\r\n").fullscreen);

    // Ungültig: Vorgabe mit Diagnose. Alt+Enter ins Fenster wäre kein Umschalten.
    Diagnostics diag;
    d = parse(
        "window=full\r\nfullscreen_mode=window\r\ninteger_scale=2\r\nborders=red\r\nmax_scale=99\r\n"
        "mouse_capture=maybe\r\n",
        &diag);
    const config::DisplaySettings def;
    CHECK(d.mode == def.mode);
    CHECK(d.fullscreen_mode == def.fullscreen_mode);
    CHECK(d.integer_scale);
    CHECK(d.borders == def.borders);
    CHECK_EQ(d.max_scale, 0.0f);
    CHECK(d.mouse_capture);
    int bad = 0;
    for (const Diagnostic& x : diag) bad += x.code == "settings.bad_value";
    CHECK_EQ(bad, 6);
    for (const char* key : {"window", "fullscreen_mode", "integer_scale", "borders", "max_scale", "mouse_capture"})
        CHECK(has_text(diag, std::string("[Display] ") + key + " "));
    CHECK(!has_text(diag, "[Display] Fullscreen "));  // der alte Schlüssel darf fehlen

    CHECK(config::parse_screen_mode("WINDOW") == config::ScreenMode::Window);
    CHECK(!config::parse_screen_mode("").has_value());
    CHECK(config::parse_border_style("Blur") == config::BorderStyle::Blur);
    CHECK_EQ(std::string_view(config::screen_mode_name(config::ScreenMode::Borderless)),
             std::string_view("borderless"));
    CHECK_EQ(std::string_view(config::border_style_name(config::BorderStyle::Black)), std::string_view("black"));
}

TEST("config: unbekannte Schlüssel und Abschnitte bleiben beim Schreiben erhalten (Handbuch 10)") {
    const std::string dir = test::temp_dir("config_unbekannt");
    const std::string text =
        "; eigener Kommentar\r\n"
        "[Game]\r\n"
        "language=ger\r\n"
        "Nickname = \"  Rico  \"\r\n"
        "[display]\n"
        "width=800\n"
        "Gamma=1.2\n"
        "Gamma=2.0\n"
        "[Mods]\r\n"
        "; Kommentar im fremden Abschnitt\r\n"
        "hd=1\r\n"
        "[Options]\r\n"
        "detail_10=1\r\n"
        "future=yes\r\n";
    {
        files::FileSystem fs(dir);
        REQUIRE(fs.write_text(config::kSettingsFile, text));
    }
    files::FileSystem fs(dir);
    auto s = config::load_settings(fs);
    REQUIRE(s.ok());
    CHECK_EQ(s->display.width, 800);
    s->display.mode = config::ScreenMode::Borderless;  // wie Alt+Enter
    REQUIRE(config::save_settings(fs, *s));
    REQUIRE(config::save_settings(fs, *s));  // zweimal: nichts doppelt

    const files::FileSystem again(dir);
    const std::string out = again.read_text(config::kSettingsFile).value_or("");
    const auto count = [&out](std::string_view part) {
        int n = 0;
        for (size_t at = out.find(part); at != std::string::npos; at = out.find(part, at + 1)) ++n;
        return n;
    };
    CHECK_EQ(count("Nickname = \"  Rico  \"\r\n"), 1);
    CHECK_EQ(count("Gamma=1.2\r\n"), 1);  // der erste Treffer gilt wie beim Lesen
    CHECK_EQ(count("Gamma=2.0"), 0);
    CHECK_EQ(count("[Mods]\r\nhd=1\r\n"), 1);
    CHECK_EQ(count("future=yes\r\n"), 1);
    CHECK_EQ(count("detail_10="), 0);  // renamed, not unknown
    CHECK_EQ(count("[Display]"), 1);
    CHECK_EQ(count("\r\nwindow=borderless\r\n"), 1);
    // Die unbekannten Schlüssel stehen wieder in ihrem Abschnitt.
    CHECK(out.find("Nickname") < out.find("[Display]"));
    CHECK(out.find("Gamma") > out.find("[Display]"));
    CHECK(out.find("Gamma") < out.find("[Options]"));
    auto r = config::load_settings(again);
    REQUIRE(r.ok());
    CHECK(same(*r, *s));
    // Ohne alte Datei dasselbe wie format_settings.
    CHECK_EQ(config::format_settings(*s, ""), config::format_settings(*s));
}

TEST("config: Groß-/Kleinschreibung und Anführungszeichen in restta.ini") {
    const char* text =
        "[game]\n"
        "LANGUAGE = Fre\n"
        "CD_Dir = \"  C:/cd  \"\n";
    Diagnostics diag;
    auto r = config::parse_settings(text, &diag);
    REQUIRE(r.ok());
    CHECK_EQ(r->language, std::string("fre"));
    CHECK_EQ(r->cd_dir, std::string("  C:/cd  "));
    CHECK(!has_code(diag, "settings.bad_value"));
}

TEST("config: Datei ohne eigene Abschnitte ist ein Fehler") {
    Diagnostics diag;
    CHECK(!config::parse_settings("", &diag).ok());
    CHECK(!config::parse_settings("[Fremd]\r\nx=1\r\n", &diag).ok());
    CHECK(!config::parse_settings(std::string_view("\x00\x01\x02garbage", 10), &diag).ok());
}

TEST("config: vorhandene kaputte restta.ini liest keine Altwerte und bleibt stehen") {
    const std::string dir = test::temp_dir("config_kaputt");
    const std::string garbage = "kein ini\r\n";
    {
        files::FileSystem fs(dir);
        REQUIRE(fs.write_text(config::kSettingsFile, garbage));
    }
    FakeSource legacy;
    legacy.values.current_locale = "ger";
    files::FileSystem fs(dir);
    Diagnostics diag;
    const Settings s = config::load_or_create_settings(fs, legacy, &diag);
    CHECK_EQ(legacy.calls, 0);
    CHECK(same(s, Settings{}));
    CHECK(has_code(diag, "settings.unusable"));
    const files::FileSystem check(dir);
    CHECK(check.read_text(config::kSettingsFile).value_or("") == garbage);

    // Leere Datei ebenso: vorhanden heißt keine Registry.
    const std::string dir2 = test::temp_dir("config_leer_datei");
    files::FileSystem fs2(dir2);
    REQUIRE(fs2.write_text(config::kSettingsFile, ""));
    files::FileSystem fs3(dir2);
    Diagnostics diag2;
    config::load_or_create_settings(fs3, legacy, &diag2);
    CHECK_EQ(legacy.calls, 0);
    CHECK(has_code(diag2, "settings.unusable"));
}

TEST("config: restta.ini nicht schreibbar ergibt Diagnose, Werte bleiben") {
    const std::string dir = test::temp_dir("config_schreibfehler");
    {
        files::FileSystem fs(dir);
        REQUIRE(fs.write_text("sperre", "x"));  // Datei statt Ordner: darunter lässt sich nichts anlegen
    }
    files::FileSystem fs(dir + "sperre/");
    FakeSource legacy;
    legacy.values.current_locale = "spa";
    Diagnostics diag;
    const Settings s = config::load_or_create_settings(fs, legacy, &diag);
    CHECK_EQ(legacy.calls, 1);
    CHECK_EQ(s.language, std::string("spa"));
    CHECK(has_code(diag, "settings.write"));
}

// Ort der Datei (Entscheidung 13.6)
// Die Wahl hängt an einem eingespeisten Prüfer statt an echten Schreibrechten; Benutzer- und Spielordner sind
// Ordner in test::temp_dir, nie das echte Benutzerprofil.

TEST("config: restta.ini im beschreibbaren Spielordner") {
    const std::string game = test::temp_dir("config_ort_spiel");
    const std::string user = test::temp_dir("config_ort_benutzer") + "restta/";
    int asked = 0;
    const config::SettingsLocation loc = config::choose_settings_location(game, user, "", [&](const std::string& dir) {
        ++asked;
        CHECK_EQ(dir, game);
        return true;
    });
    CHECK_EQ(asked, 1);
    CHECK(loc.place == config::SettingsPlace::GameDir);
    CHECK_EQ(loc.dir, game);
    CHECK_EQ(loc.file, std::string(config::kSettingsFile));

    FakeSource legacy;
    legacy.values.current_locale = "ger";
    Diagnostics diag;
    const Settings s = config::load_or_create_settings_at(loc, legacy, &diag);
    CHECK_EQ(s.language, std::string("ger"));
    CHECK(files::FileSystem(game).exists(config::kSettingsFile));
    CHECK(platform::path_kind(user) == platform::PathKind::None);  // Benutzerordner unberührt
}

TEST("config: nicht beschreibbarer Spielordner: restta.ini im Benutzerordner") {
    const std::string game = test::temp_dir("config_ort_nur_lesen");
    const std::string user = test::temp_dir("config_ort_profil") + "restta";  // ohne Trenner, wird angelegt
    const config::SettingsLocation loc =
        config::choose_settings_location(game, user, "", [](const std::string&) { return false; });
    CHECK(loc.place == config::SettingsPlace::UserDir);
    CHECK_EQ(loc.dir, user + platform::kPathSep);
    CHECK_EQ(loc.path(), user + platform::kPathSep + config::kSettingsFile);

    FakeSource legacy;
    legacy.values.width = 800;
    legacy.values.height = 600;
    Diagnostics diag;
    const Settings s = config::load_or_create_settings_at(loc, legacy, &diag);
    CHECK_EQ(legacy.calls, 1);
    CHECK(!has_code(diag, "settings.write"));
    CHECK_EQ(s.display.width, 800);
    CHECK(platform::path_kind(user) == platform::PathKind::Dir);  // Ordner angelegt
    CHECK(files::FileSystem(user).exists(config::kSettingsFile));
    CHECK(!files::FileSystem(game).exists(config::kSettingsFile));  // Spielordner unberührt

    // Zweiter Start: wieder der Benutzerordner, die Registry bleibt unberührt.
    const config::SettingsLocation again =
        config::choose_settings_location(game, user, "", [](const std::string&) { return false; });
    CHECK(again.place == config::SettingsPlace::UserDir);
    const Settings s2 = config::load_or_create_settings_at(again, legacy, &diag);
    CHECK_EQ(legacy.calls, 1);
    CHECK(same(s, s2));
}

TEST("config: vorhandene restta.ini im Spielordner gilt auch ohne Schreibrecht") {
    const std::string game = test::temp_dir("config_ort_vorhanden");
    {
        files::FileSystem fs(game);
        Settings s;
        s.language = "spa";
        REQUIRE(config::save_settings(fs, s));
    }
    bool asked = false;
    const config::SettingsLocation loc =
        config::choose_settings_location(game, test::temp_dir("config_ort_unbenutzt"), "", [&](const std::string&) {
            asked = true;
            return false;
        });
    CHECK(!asked);  // Datei da: kein Prüfen nötig
    CHECK(loc.place == config::SettingsPlace::GameDir);
    FakeSource legacy;
    const Settings s = config::load_or_create_settings_at(loc, legacy, nullptr);
    CHECK_EQ(s.language, std::string("spa"));
    CHECK_EQ(legacy.calls, 0);
}

TEST("config: ohne Benutzerordner bleibt der Spielordner") {
    const std::string game = test::temp_dir("config_ort_kein_profil");
    const config::SettingsLocation loc =
        config::choose_settings_location(game, "", "", [](const std::string&) { return false; });
    CHECK(loc.place == config::SettingsPlace::GameDir);
    CHECK_EQ(loc.dir, game);
}

TEST("config: --settings legt den Ort fest, ohne den Spielordner zu prüfen") {
    const std::string game = test::temp_dir("config_ort_schalter_spiel");
    const std::string other = test::temp_dir("config_ort_schalter");
    bool asked = false;
    const auto never = [&](const std::string&) {
        asked = true;
        return true;
    };
    // Eigener Name in einem Ordner, der erst angelegt wird.
    const std::string path = other + "neu/eigene.ini";
    const config::SettingsLocation loc = config::choose_settings_location(game, "", path, never);
    CHECK(!asked);
    CHECK(loc.place == config::SettingsPlace::CommandLine);
    CHECK_EQ(loc.dir, other + "neu/");
    CHECK_EQ(loc.file, std::string("eigene.ini"));
    CHECK_EQ(loc.path(), path);
    FakeSource legacy;
    legacy.values.current_locale = "fre";
    Diagnostics diag;
    const Settings s = config::load_or_create_settings_at(loc, legacy, &diag);
    CHECK_EQ(s.language, std::string("fre"));
    CHECK(!has_code(diag, "settings.write"));
    const files::FileSystem check(other + "neu/");
    CHECK(check.exists("eigene.ini"));
    CHECK(!check.exists(config::kSettingsFile));
    CHECK(!files::FileSystem(game).exists(config::kSettingsFile));
    // Und wieder lesen: keine Registry.
    const Settings s2 = config::load_or_create_settings_at(loc, legacy, &diag);
    CHECK_EQ(legacy.calls, 1);
    CHECK(same(s, s2));

    // Nur ein Ordner (Trenner am Ende): restta.ini darin. Ohne Ordner: Arbeitsverzeichnis.
    const config::SettingsLocation d = config::choose_settings_location(game, "", other + "x/", never);
    CHECK_EQ(d.dir, other + "x/");
    CHECK_EQ(d.file, std::string(config::kSettingsFile));
    const config::SettingsLocation n = config::choose_settings_location(game, "", "nur.ini", never);
    CHECK_EQ(n.dir, std::string("./"));
    CHECK_EQ(n.file, std::string("nur.ini"));
    CHECK(!asked);
}

TEST("config: Schreibprüfung legt die Probedatei an und räumt sie weg") {
    const std::string dir = test::temp_dir("config_probe");
    CHECK(config::dir_writable(dir));
    CHECK(!files::FileSystem(dir).exists(config::kWriteProbeFile));
    files::FileSystem fs(dir);
    std::vector<platform::DirEntry> entries;
    REQUIRE(platform::list_dir(dir, entries));
    CHECK(entries.empty());
    CHECK(!config::dir_writable(dir + "fehlt/"));
    REQUIRE(fs.write_text("datei", "x"));
    CHECK(!config::dir_writable(dir + "datei/"));  // eine Datei ist kein Ordner
}

#ifdef _WIN32
namespace {

// Unabhängige Gegenprobe zu RegistrySource: dieselbe Suche wie bts_open/bts_read in src/setup/setup.c, direkt über
// die W-API, nur lesend (KEY_READ). BTS_PREFS des Setups nennt den Treiber fest.
// Zielpuffer einer Abfrage; got erhält die gelesene Größe (darf nullptr sein).
struct RegBuffer {
    void* out;
    DWORD size;
    DWORD* got;
};

bool bts_read(const wchar_t* sub, const wchar_t* name, const RegBuffer& buf) {
    for (int i = 0; i < 2; ++i) {
        wchar_t path[300];
        BOOL wow = FALSE;
        HKEY k = nullptr;
        if (i == 0) {
            IsWow64Process(GetCurrentProcess(), &wow);
            wsprintfW(path, L"Software\\Classes\\VirtualStore\\MACHINE\\SOFTWARE\\%sBTS\\%s",
                      wow ? L"WOW6432Node\\" : L"", sub);
        } else {
            wsprintfW(path, L"SOFTWARE\\BTS\\%s", sub);
        }
        if (RegOpenKeyExW(i ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, path, 0, KEY_READ, &k) != ERROR_SUCCESS) continue;
        DWORD s = buf.size;
        const bool ok = RegQueryValueExW(k, name, nullptr, nullptr, static_cast<BYTE*>(buf.out), &s) == ERROR_SUCCESS;
        RegCloseKey(k);
        if (ok) {
            if (buf.got) *buf.got = s;
            return true;
        }
    }
    return false;
}

constexpr const wchar_t* kPrefs = L"SPPD\\v1.00.000\\Display\\{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}\\Preferences";

void compare_dword(const wchar_t* name, const std::optional<uint32_t>& got, const char* label) {
    DWORD v = 0, n = 0;
    const bool have = bts_read(kPrefs, name, {&v, sizeof v, &n});
    CHECK_EQ(got.has_value(), have);
    if (have && got) CHECK_EQ(*got, static_cast<uint32_t>(v));
    if (got) std::printf("    %s = %u\n", label, *got);
}

}  // namespace

TEST("config: Registry des Originals wie bts_read (nur lesen)") {
    const LegacyValues v = config::RegistrySource{}.read();
    if (v.empty()) SKIP("keine Registry-Werte des Originals auf diesem Rechner");

    uint8_t blob[256] = {};
    DWORD n = 0;
    const bool have_options = bts_read(L"Stuff", L"Options", {blob, sizeof blob, &n});
    CHECK_EQ(v.options.has_value(), have_options);
    if (have_options && v.options) {
        CHECK_EQ(v.options->size(), static_cast<size_t>(n));
        CHECK(std::equal(v.options->begin(), v.options->end(), blob));
    }
    if (v.options) {
        Diagnostics diag;
        const GameOptions o = config::options_or_defaults(*v.options, &diag);
        CHECK(diag.empty());
        std::printf(
            "    Options: %zu Byte, detail_10=%d unknown_14=%d level_18=%d flag_1c=%d sound_quality=%d "
            "hardware_sound=%d value_28=%g volume=%g/%g/%g unknown_38=%u\n",
            v.options->size(), o.detail_10, o.unknown_14, o.level_18, o.flag_1c, o.sound_quality, o.hardware_sound,
            static_cast<double>(o.value_28), static_cast<double>(o.volume_effects), static_cast<double>(o.volume_music),
            static_cast<double>(o.volume_speech), o.unknown_38);
    }

    wchar_t loc[64] = {};
    const bool have_loc = bts_read(L"Locale", L"CurrentLocale", {loc, sizeof loc - sizeof(wchar_t), nullptr});
    CHECK_EQ(v.current_locale.has_value(), have_loc);
    if (have_loc && v.current_locale) {
        std::string narrow;
        for (const wchar_t* p = loc; *p; ++p) narrow += static_cast<char>(*p);
        CHECK_EQ(*v.current_locale, narrow);
    }
    if (v.current_locale) std::printf("    CurrentLocale = %s\n", v.current_locale->c_str());
    if (v.display_driver) std::printf("    Driver = %s\n", v.display_driver->c_str());

    // Das Setup liest die Anzeige-Werte unter dem fest genannten Treiber; RegistrySource unter General\Driver.
    // Gleich sind sie nur, wenn Driver fehlt oder dieser Treiber ist.
    if (!v.display_driver || *v.display_driver == config::kDefaultDisplayDriver) {
        compare_dword(L"Width", v.width, "Width");
        compare_dword(L"Height", v.height, "Height");
        compare_dword(L"BPP", v.bpp, "BPP");
        compare_dword(L"Full Screen", v.full_screen, "Full Screen");
    }
}
#else
TEST("config: ohne Windows keine Registry") {
    CHECK(config::RegistrySource{}.read().empty());
}
#endif
