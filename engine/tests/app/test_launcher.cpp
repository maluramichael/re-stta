// Logik des Launchers (app/launcher_model.h, Handbuch 11): je Einstellung und Startschalter ein Bedienelement,
// Rundweg der Einstellungen, Argumentliste, Schalter des Launchers, restta.ini.
#include "test.h"

#include "app/launcher_model.h"
#include "core/files.h"
#include "data/ini.h"

#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>

#include <shellapi.h>
#endif

using restta::app::LauncherControl;
using restta::app::LauncherControlKind;
using restta::app::LauncherModel;
using restta::app::SwitchArg;
using restta::config::LauncherTab;
using restta::config::SettingKey;
using restta::config::SettingKind;
using restta::config::Settings;

namespace {

// Hintergrundmodus (Parameter background) als benannter Wert.
constexpr bool kBackground = true;
constexpr bool kForeground = false;

struct NoLegacy final : restta::config::LegacySource {
    int calls = 0;
    restta::config::LegacyValues values;
    restta::config::LegacyValues read() override {
        ++calls;
        return values;
    }
};

// Ein gültiger Wert, der nicht die Vorgabe ist.
std::string other_value(const SettingKey& k) {
    switch (k.kind) {
        case SettingKind::Bool:
            return k.def == "1" ? "0" : "1";
        case SettingKind::Int:
            return k.def == "700" ? "800" : (k.min > 1 ? "800" : "3");
        case SettingKind::Float:
            return k.def == "0.5" ? "0.25" : "0.5";
        case SettingKind::Choice: {
            const std::string c(k.choices);
            const size_t a = c.find('|');
            const std::string first = c.substr(0, a);
            const std::string second = c.substr(a + 1, c.find('|', a + 1) - a - 1);
            return first == k.def ? second : first;
        }
        case SettingKind::Text:
            return "D:/cd folder ";
    }
    return {};
}

}  // namespace

TEST("app: Launcher hat je Einstellung und je Startschalter genau ein Bedienelement") {
    const LauncherModel model;
    std::set<std::string> ids;
    for (const LauncherControl& c : model.controls()) {
        CHECK((c.setting == nullptr) != (c.option == nullptr));
        CHECK(ids.insert(c.id()).second);
        CHECK(!c.label.empty());
        CHECK(!c.hint().empty());
        if (c.kind == LauncherControlKind::Choice) CHECK(!c.choices.empty());
    }
    for (const SettingKey& k : restta::config::setting_keys()) {
        const LauncherControl* c = model.find(std::string(k.section) + "/" + std::string(k.key));
        REQUIRE(c != nullptr);
        CHECK(c->setting == &k);
        CHECK(c->tab == k.tab);
        CHECK_EQ(c->value, std::string(k.def));
    }
    for (const restta::app::SwitchInfo& s : restta::app::switch_table()) {
        const LauncherControl* c = model.find(s.name);
        REQUIRE(c != nullptr);
        CHECK(c->option == &s);
        CHECK(c->tab == s.tab);
        if (s.arg == SwitchArg::None) CHECK(c->kind == LauncherControlKind::Check);
    }
    CHECK_EQ(model.controls().size(), restta::config::setting_keys().size() + restta::app::switch_table().size());

    // Stichproben aus dem Auftrag: SkipIntro als Haken, die Schalter des Speed-Modus unter Developer.
    CHECK(model.find("Game/SkipIntro")->kind == LauncherControlKind::Check);
    for (const char* n : {"--speed", "--headless", "--shot-tick", "--record", "--replay", "--platoon", "--mission",
                          "--seed", "--script", "--dev", "--background"})
        CHECK(model.find(n) && model.find(n)->tab == LauncherTab::Developer);
    CHECK(model.find("--dev")->label.find("never in acceptance runs") != std::string_view::npos);
    // Alter Schlüssel nur zur Anzeige.
    CHECK(model.find("Display/Fullscreen")->read_only);
}

TEST("app: Launcher, Einstellungen in die Bedienelemente und zurück") {
    // Vorgaben bleiben Vorgaben.
    LauncherModel model;
    model.load(Settings{});
    std::vector<std::string> errors;
    CHECK(!restta::app::settings_differ(model.apply(Settings{}, &errors), Settings{}));
    CHECK(errors.empty());

    // Jeder Schlüssel mit einem anderen Wert: Element -> Settings -> neues Element.
    for (const SettingKey& k : restta::config::setting_keys()) {
        if (model.find(std::string(k.section) + "/" + std::string(k.key))->read_only) continue;
        const std::string id = std::string(k.section) + "/" + std::string(k.key);
        LauncherModel edit;
        edit.load(Settings{});
        REQUIRE(edit.set(id, other_value(k)));
        errors.clear();
        const Settings s = edit.apply(Settings{}, &errors);
        CHECK(errors.empty());
        CHECK(restta::app::settings_differ(s, Settings{}));
        LauncherModel back;
        back.load(s);
        CHECK_EQ(back.find(id)->value, other_value(k));
    }

    // Felder mit eigenen Werten überleben den Weg unverändert.
    Settings mine;
    mine.language = "ger";
    mine.skip_intro = false;
    mine.cd_dir = " D:/mein CD ";
    mine.display.width = 1920;
    mine.display.height = 1080;
    mine.display.mode = restta::config::ScreenMode::Fullscreen;
    mine.display.fullscreen = true;  // alter Schlüssel, folgt mode
    mine.display.fullscreen_mode = restta::config::ScreenMode::Fullscreen;
    mine.display.integer_scale = false;
    mine.display.borders = restta::config::BorderStyle::Black;
    mine.display.mouse_capture = false;
    mine.display.max_scale = 2.5f;
    mine.display.vsync = false;
    mine.display.max_fps = 144;
    mine.options.volume_music = 0.125f;
    mine.options.unknown_38 = 4000000000u;
    mine.options.detail_10 = -5;
    LauncherModel loaded;
    loaded.load(mine);
    errors.clear();
    const Settings again = loaded.apply(mine, &errors);
    CHECK(errors.empty());
    CHECK(!restta::app::settings_differ(again, mine));
    CHECK_EQ(again.cd_dir, mine.cd_dir);
    CHECK(again.display.fullscreen);
    CHECK(again.display.mode == restta::config::ScreenMode::Fullscreen);
    CHECK_NEAR(again.display.max_scale, 2.5, 1e-6);
}

TEST("app: Launcher lehnt ungültige Werte ab und behält die alten") {
    Settings base;
    base.display.width = 1280;
    LauncherModel model;
    model.load(base);
    model.set("Display/Width", "100");
    model.set("Display/MaxFps", "viele");
    model.set("Game/Language", "xx");
    model.set("Options/volume_effects", "2");
    std::vector<std::string> errors;
    const Settings s = model.apply(base, &errors);
    CHECK_EQ(errors.size(), 4u);
    CHECK_EQ(s.display.width, 1280);
    CHECK_EQ(s.display.max_fps, base.display.max_fps);
    CHECK_EQ(s.language, std::string("eng"));
    CHECK_NEAR(s.options.volume_effects, 1.0, 1e-6);
    CHECK(!model.set("Display/Fullscreen", "1"));  // nur Anzeige
    CHECK(!model.set("Display/Gibtsnicht", "1"));
}

TEST("app: Launcher baut die Argumentliste aus den Schaltern") {
    LauncherModel model;
    CHECK(model.arguments().empty());

    // Jeder Schalter mit seinem Beispielwert aus der Tabelle erscheint mit diesem Wert, in Tabellenreihenfolge.
    std::vector<std::string> want;
    for (const restta::app::SwitchInfo& s : restta::app::switch_table()) {
        REQUIRE(model.set(s.name, s.arg == SwitchArg::None ? "1" : s.example));
        want.emplace_back(s.name);
        if (s.arg != SwitchArg::None) want.emplace_back(s.example);
    }
    std::vector<std::string> errors;
    const std::vector<std::string> got = model.arguments(&errors);
    CHECK(errors.empty());
    CHECK_EQ(got.size(), want.size());
    CHECK(got == want);

    // Vorbelegung aus genau dieser Liste ergibt sie wieder.
    LauncherModel filled;
    CHECK(filled.prefill(got).empty());
    CHECK(filled.arguments() == got);
}

TEST("app: Launcher, Listen, Auswahl und falsche Werte der Schalter") {
    LauncherModel model;
    model.set("--click", "389,445,150; 10,20,30");
    model.set("--shot", "60,90");
    model.set("--speed", " 0 ");
    model.set("sound", "0");
    model.set("--mode", "Borderless");
    model.set("--data", "D:/Games/mit Leerzeichen/");
    std::vector<std::string> errors;
    const std::vector<std::string> want = {"sound",   "0",
                                           "--data",  "D:/Games/mit Leerzeichen/",
                                           "--click", "389,445,150",
                                           "--click", "10,20,30",
                                           "--shot",  "60,90",
                                           "--mode",  "borderless",
                                           "--speed", "0"};
    CHECK(model.arguments(&errors) == want);
    CHECK(errors.empty());

    LauncherModel bad;
    bad.set("--speed", "-1");
    bad.set("--frames", "viel");
    bad.set("--borders", "pink");
    bad.set("sounddevice", "-1");  // Original-Schalter nehmen jede Zahl wie sscanf
    CHECK(bad.arguments(&errors) == (std::vector<std::string>{"sounddevice", "-1"}));
    CHECK_EQ(errors.size(), 3u);

    // Vorbelegung: optionale Zahlen, zweiter Name von -skipintro, Unbekanntes und fehlende Werte.
    LauncherModel filled;
    const std::vector<std::string> args = {"--sweep", "nomovies", "--skipintro", "sounddevice", "--click",
                                           "1,2,3",   "--click",  "4,5,6",       "--quatsch",   "--seed"};
    const std::vector<std::string> rest = filled.prefill(args);
    CHECK(rest == (std::vector<std::string>{"--quatsch", "--seed"}));
    CHECK_EQ(filled.find("--sweep")->value, std::string("300"));
    CHECK_EQ(filled.find("nomovies")->value, std::string("1"));
    CHECK_EQ(filled.find("-skipintro")->value, std::string("1"));
    CHECK_EQ(filled.find("sounddevice")->value, std::string("0"));
    CHECK_EQ(filled.find("--click")->value, std::string("1,2,3; 4,5,6"));
}

TEST("app: Launcher, eigene Schalter und Reiter") {
    const std::vector<std::string> args = {"-select", "graphics",          "-shot",    "l.png", "-quit",
                                           "-set",    "Display/Width=800", "--frames", "30"};
    const auto o = restta::app::parse_launcher_arguments(args);
    CHECK(o.errors.empty());
    CHECK(o.background);  // -shot und -quit sind Testläufe
    CHECK(o.quit);
    CHECK(!o.play);
    CHECK(!o.save);
    CHECK_EQ(o.shot, std::string("l.png"));
    CHECK(o.select == LauncherTab::Graphics);
    REQUIRE(o.set.size() == 1);
    CHECK_EQ(o.set[0].first, std::string("Display/Width"));
    CHECK_EQ(o.set[0].second, std::string("800"));
    CHECK(o.engine_args == (std::vector<std::string>{"--frames", "30"}));

    const std::vector<std::string> play = {"-play", "-save", "--background"};
    const auto p = restta::app::parse_launcher_arguments(play);
    CHECK(p.play);
    CHECK(p.save);
    CHECK(!p.background);  // --background gehört der Engine
    CHECK(p.engine_args == (std::vector<std::string>{"--background"}));

    const std::vector<std::string> wrong = {"-select", "editor", "-set", "ohne", "-shot"};
    CHECK_EQ(restta::app::parse_launcher_arguments(wrong).errors.size(), 3u);

    CHECK(restta::app::launcher_tab_from_name("developer") == LauncherTab::Developer);
    CHECK(restta::app::launcher_tab_from_name("2") == LauncherTab::Controls);
    CHECK(restta::app::launcher_tab_from_name("mods") == LauncherTab::Mods);
    CHECK(!restta::app::launcher_tab_from_name("5").has_value());
}

TEST("app: Launcher setzt die Kommandozeile so zusammen, dass Windows sie wieder zerlegt") {
    const std::vector<std::string> args = {"restta.exe", "--data",     "D:\\Games\\mit Leer\\",
                                           "--settings", "a\"b.ini",   "x\\\"y",
                                           "",           "C:\\ohne\\", "tab\there",
                                           "--seed",     "1"};
    const std::string line = restta::app::join_windows_command_line(args);
    CHECK(line.find("--seed 1") != std::string::npos);  // ohne Not keine Anführungszeichen
#ifdef _WIN32
    const std::wstring wide(line.begin(), line.end());
    int n = 0;
    wchar_t** parts = CommandLineToArgvW(wide.c_str(), &n);
    REQUIRE(parts != nullptr);
    CHECK_EQ(n, static_cast<int>(args.size()));
    for (int i = 0; i < n && i < static_cast<int>(args.size()); ++i) {
        const std::wstring w = parts[i];
        std::string narrow;
        for (const wchar_t c : w) narrow += static_cast<char>(c);
        CHECK_EQ(narrow, args[static_cast<size_t>(i)]);
    }
    LocalFree(reinterpret_cast<HLOCAL>(parts));
#endif
}

TEST("app: Launcher liest restta.ini ohne zu schreiben und speichert über den Code der Engine") {
    const std::string dir = test::temp_dir("launcher_ini");
    const auto yes = [](const std::string&) { return true; };

    // Hintergrundmodus ohne --settings: weder lesen noch schreiben (Handbuch 18).
    CHECK(!restta::app::launcher_settings_location(dir, "", "", kBackground, yes).has_value());
    const auto background = restta::app::launcher_settings_location(dir, "", dir + "sub/x.ini", kBackground, yes);
    REQUIRE(background.has_value());
    CHECK_EQ(background->file, std::string("x.ini"));
    const auto location = restta::app::launcher_settings_location(dir, "", "", kForeground, yes);
    REQUIRE(location.has_value());
    CHECK_EQ(location->file, std::string(restta::config::kSettingsFile));

    // Fehlt die Datei, gelten Altwerte über den Vorgaben, angelegt wird nichts.
    NoLegacy legacy;
    legacy.values.current_locale = "ger";
    auto first = restta::app::load_launcher_settings(location, legacy);
    CHECK(!first.from_file);
    CHECK(!first.broken);
    CHECK_EQ(legacy.calls, 1);
    CHECK_EQ(first.settings.language, std::string("ger"));
    CHECK(!restta::files::FileSystem(dir).exists("restta.ini"));
    CHECK(!restta::app::load_launcher_settings(std::nullopt, legacy).from_file);
    CHECK_EQ(legacy.calls, 1);

    // Speichern und wieder lesen; die Altwerte sind dann ohne Bedeutung.
    first.settings.display.width = 1024;
    first.settings.skip_intro = false;
    REQUIRE(restta::app::save_launcher_settings(*location, first.settings));
    const auto second = restta::app::load_launcher_settings(location, legacy);
    CHECK(second.from_file);
    CHECK_EQ(legacy.calls, 1);
    CHECK_EQ(second.settings.display.width, 1024);
    CHECK(!second.settings.skip_intro);
    CHECK(!restta::app::settings_differ(first.settings, second.settings));

    // Weil über config::save_settings geschrieben wird, bleiben Schlüssel, die niemand kennt, stehen (Handbuch 10).
    restta::files::FileSystem own(dir);
    REQUIRE(own.write_text("restta.ini", *own.read_text("restta.ini") + "[Mine]\r\nKeep=7\r\n"));
    REQUIRE(restta::app::save_launcher_settings(*location, second.settings));
    CHECK(own.read_text("restta.ini")->find("Keep=7") != std::string::npos);

    // --settings in einem Ordner, den es noch nicht gibt.
    REQUIRE(restta::app::save_launcher_settings(*background, Settings{}));
    CHECK(restta::files::FileSystem(dir).exists("sub/x.ini"));

    // Eine Datei ohne Abschnitte ist keine restta.ini.
    restta::files::FileSystem fs(dir);
    REQUIRE(fs.write_text("restta.ini", "hallo\r\n"));
    const auto broken = restta::app::load_launcher_settings(location, legacy);
    CHECK(broken.broken);
    CHECK(!broken.from_file);
    CHECK(!broken.notes.empty());
    CHECK_EQ(*fs.read_text("restta.ini"), std::string("hallo\r\n"));
}

TEST("app: Launcher, Schaufenster hat Haken und Felder unter Developer (Handbuch 11 und 31)") {
    LauncherModel model;
    for (const char* n : {"-showcase", "-showcase-window", "-showcase-speed", "-showcase-sound", "-showcase-hold"}) {
        const LauncherControl* c = model.find(n);
        REQUIRE(c != nullptr);
        CHECK(c->tab == LauncherTab::Developer);
        CHECK(!c->label.empty());
    }
    CHECK(model.find("-showcase")->kind == LauncherControlKind::Check);
    CHECK(model.find("-showcase-sound")->kind == LauncherControlKind::Check);
    CHECK(model.find("-showcase-hold")->kind == LauncherControlKind::Check);
    CHECK(model.find("-showcase-speed")->kind == LauncherControlKind::Choice);
    CHECK(model.find("-showcase-speed")->choices.find("max") != std::string_view::npos);

    // Die Argumente sind genau die, die tools/showcase.ps1 schickt (mit einfachem Strich).
    model.set("-showcase", "1");
    model.set("-showcase-window", "100,50,960,540");
    model.set("-showcase-speed", "max");
    model.set("-showcase-hold", "1");
    std::vector<std::string> errors;
    const std::vector<std::string> got = model.arguments(&errors);
    CHECK(errors.empty());
    CHECK(got == (std::vector<std::string>{"-showcase", "-showcase-window", "100,50,960,540", "-showcase-speed", "max",
                                           "-showcase-hold"}));

    // Vorbelegung auch aus der Schreibweise mit doppeltem Strich (Eintrag "dash" in showcase.json).
    LauncherModel filled;
    const std::vector<std::string> args = {"--showcase", "--showcase-window", "0,0,640,480", "--showcase-speed",
                                           "8",          "--showcase-sound"};
    CHECK(filled.prefill(args).empty());
    CHECK_EQ(filled.find("-showcase")->value, std::string("1"));
    CHECK_EQ(filled.find("-showcase-window")->value, std::string("0,0,640,480"));
    CHECK_EQ(filled.find("-showcase-speed")->value, std::string("8"));
    CHECK_EQ(filled.find("-showcase-sound")->value, std::string("1"));
    // Ein Launcher-Aufruf mit -showcase reicht die Schalter an die Engine weiter (kein eigener Schalter des Launchers).
    const auto o = restta::app::parse_launcher_arguments(std::vector<std::string>{"-showcase", "-showcase-speed", "4"});
    CHECK(o.errors.empty());
    CHECK(o.engine_args == (std::vector<std::string>{"-showcase", "-showcase-speed", "4"}));
}

TEST("app: Launcher, -autopilot-from and -autopilot-to have fields under Developer") {
    for (const char* name : {"-autopilot-from", "-autopilot-to"}) {
        LauncherModel model;
        const LauncherControl* c = model.find(name);
        REQUIRE(c != nullptr);
        CHECK(c->tab == LauncherTab::Developer);
        CHECK(c->kind == LauncherControlKind::Field);
        CHECK(model.arguments().empty());
        model.set(name, "04_c1m4");
        CHECK(model.arguments() == (std::vector<std::string>{name, "04_c1m4"}));
        LauncherModel filled;
        const std::vector<std::string> args = {"-" + std::string(name), "04"};  // two dashes
        CHECK(filled.prefill(args).empty());
        CHECK_EQ(filled.find(name)->value, std::string("04"));
    }
}

TEST("app: Launcher, Autopilot-Saat hat ein Feld unter Developer (Handbuch 11 und 30)") {
    LauncherModel model;
    const LauncherControl* c = model.find("-autopilot-seed");
    REQUIRE(c != nullptr);
    CHECK(c->tab == LauncherTab::Developer);
    CHECK(c->kind == LauncherControlKind::Field);
    CHECK(!c->label.empty());
    CHECK(!c->hint().empty());
    CHECK(c->value.empty());  // nicht gesetzt
    CHECK(model.arguments().empty());

    // Das Argument ist genau das, was die Engine und tools/autopilot.ps1 lesen (mit einfachem Strich).
    model.set("-autopilot-seed", "12");
    std::vector<std::string> errors;
    CHECK(model.arguments(&errors) == (std::vector<std::string>{"-autopilot-seed", "12"}));
    CHECK(errors.empty());
    // Die größte Saat geht wie bei --seed, größere und Texte nicht.
    model.set("-autopilot-seed", "4294967295");
    CHECK_EQ(model.arguments(&errors).size(), size_t{2});
    CHECK(errors.empty());
    for (const char* bad : {"4294967296", "-1", "abc"}) {
        model.set("-autopilot-seed", bad);
        errors.clear();
        CHECK(model.arguments(&errors).empty());
        CHECK_EQ(errors.size(), size_t{1});
    }

    // Vorbelegung auch aus der Schreibweise mit doppeltem Strich.
    LauncherModel filled;
    const std::vector<std::string> args = {"--autopilot-seed", "3"};
    CHECK(filled.prefill(args).empty());
    CHECK_EQ(filled.find("-autopilot-seed")->value, std::string("3"));
    LauncherModel single;
    const std::vector<std::string> args1 = {"-autopilot-seed", "4"};
    CHECK(single.prefill(args1).empty());
    CHECK_EQ(single.find("-autopilot-seed")->value, std::string("4"));
    // Ein Launcher-Aufruf mit -autopilot-seed reicht ihn an die Engine weiter.
    const auto o = restta::app::parse_launcher_arguments(std::vector<std::string>{"-autopilot-seed", "2"});
    CHECK(o.errors.empty());
    CHECK(o.engine_args == (std::vector<std::string>{"-autopilot-seed", "2"}));
}
