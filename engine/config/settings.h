// Einstellungen der Engine: eigene Datei restta.ini im Spielordner (Entscheidung 13.4, docs/engine/architektur.md 6).
//
// Inhalt: Spieloptionen (GameOptions mit Feldnamen), Sprache (CurrentLocale des Originals), Anzeige, SkipIntro,
// CD-Ersatz-Ordner. Gelesen mit data::Ini, geschrieben als eigenes INI-Format über files::FileSystem::write_all
// (CRLF, Abschnitte [Game], [Display], [Options], Kommentarkopf mit ';').
//
// Ablauf beim Start (load_or_create_settings): Ist restta.ini da, gilt nur sie; fehlende Schlüssel und kaputte Werte
// bekommen Vorgaben und je eine Diagnose. Fehlt sie, werden einmal die Altwerte des Originals gelesen (LegacySource,
// in der Engine die Registry, config/legacy_registry.h), mit Vorgaben ergänzt und sofort als restta.ini geschrieben.
// Danach liest die Engine die Registry nie wieder. Startschalter (app/command_line.h) überschreiben Einstellungen nur
// für einen Lauf und gehören nicht hierher.
//
// Ort der Datei (Entscheidung 13.6, vom Orchestrator gesetzt; Umsetzung w4-zusammenbau): choose_settings_location
// wählt ihn je Lauf, load_or_create_settings_at liest bzw. legt die Datei dort an. Reihenfolge:
//   1. Startschalter --settings DATEI: genau diese Datei (Ordner wird angelegt), sonst nichts geprüft.
//   2. restta.ini im Spielordner vorhanden: dort (auch wenn der Ordner nicht beschreibbar ist; lesen geht).
//   3. Spielordner beschreibbar: dort anlegen.
//   4. restta.ini im Benutzerordner (platform::user_config_dir(), Ordner wird angelegt).
//   5. Kein Benutzerordner bekannt: Spielordner (das Schreiben scheitert dann mit Diagnose settings.write).
//
// Unbekannte Schlüssel und Abschnitte bleiben beim Schreiben erhalten (Handbuch 10, seit Welle 9): save_settings liest
// die vorhandene Datei und hängt ihre Zeilen, die setting_keys() nicht kennt, wieder an. Eigene Kommentare nicht.
//
// Fehlerbedingung von parse_settings: Error nur, wenn keiner der drei Abschnitte vorkommt (dann ist es keine
// restta.ini); alles andere ist eine Diagnose mit Vorgabe. Zeile über data::Ini::line_of (seit Welle 4): kaputte
// und unbekannte Schlüssel tragen ihre Zeile, fehlende Zeile 0; Abschnitt und Schlüssel stehen immer im Text.
#pragma once

#include "config/legacy_registry.h"
#include "config/options.h"
#include "core/files.h"
#include "core/result.h"

#include <re/perf.h>

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace restta::config {

// Einzige Stelle des Dateinamens. Liegt in der ersten Wurzel der Dateischicht (Spielordner).
inline constexpr const char* kSettingsFile = "restta.ini";

// Seit der Vorbereitung von Welle 9 (Handbuch 5 bis 8, Entscheidung 13.44): Werte der Anzeige. Schlüssel in restta.ini
// [Display] siehe setting_keys() (config/setting_keys.h).
enum class ScreenMode : uint8_t { Window, Borderless, Fullscreen };  // Mode = window|borderless|fullscreen
enum class BorderStyle : uint8_t { Blur, Black };                    // Borders = blur|black

struct DisplaySettings {
    // Vorgaben: Front End des Originals 640x480 im Fenster (game_init 0x401e70, wie platform::WindowConfig);
    // vsync an und höchstens 250 Bilder ohne vsync (Entscheidung 13.2, Vorgaben von app::LoopConfig).
    int width = 640;
    int height = 480;
    // Alter Schlüssel Fullscreen = 0|1 (bis Welle 8): wird gelesen, wenn Mode fehlt oder ungültig ist (1 ergibt
    // mode = Fullscreen), und beim Schreiben aus mode gesetzt. Es gilt mode.
    bool fullscreen = false;
    bool vsync = true;
    int max_fps = 250;                     // 0 = frei
    ScreenMode mode = ScreenMode::Window;  // Mode (Handbuch 7; Vollbild-Vorgabe beim Umschalten: randlos)
    ScreenMode fullscreen_mode = ScreenMode::Borderless;  // FullscreenMode: Ziel von Alt+Enter (borderless|fullscreen)
    bool integer_scale = true;                            // IntegerScale = 0|1 (Handbuch 5, re::fit ohne Beschnitt)
    BorderStyle borders = BorderStyle::Blur;              // Borders (Handbuch 6)
    bool mouse_capture = true;                            // MouseCapture = 0|1 (Handbuch 8, nur im laufenden Einsatz)
    float max_scale = 0.0f;                               // MaxScale: Obergrenze des Faktors der Oberfläche, 0 = keine
    // performance_display, performance_corner (anvil re/perf.h, same names and values in all our games)
    re::perf::Level performance = re::perf::kDefaultLevel;
    re::perf::Corner performance_corner = re::perf::kDefaultCorner;
};

// Grenzen für Anzeige-Werte. Unter 640x480 passt das Front End nicht (src/setup/setup.c bietet ebenfalls nur Modi ab
// 640x480 an).
inline constexpr int kMinWidth = 640, kMinHeight = 480, kMaxSide = 16384, kMaxFps = 10000;
inline constexpr float kMaxScaleLimit = 16.0f;  // MaxScale

// Werte wie in restta.ini und bei --mode bzw. --borders (ohne Groß-/Kleinschreibung); nullopt bei Unbekanntem.
std::optional<ScreenMode> parse_screen_mode(std::string_view v);    // window, borderless, fullscreen
std::optional<BorderStyle> parse_border_style(std::string_view v);  // blur, black
const char* screen_mode_name(ScreenMode m);
const char* border_style_name(BorderStyle b);

struct Settings {
    GameOptions options;
    std::string language = "eng";  // Dateiendung der Locale: eng, ger, fre, spa
    DisplaySettings display;
    // Intro-Filme überspringen (Handbuch 11, 06.12.2026), Vorgabe an. Aus: die Filme der Videotabelle laufen
    // wie im Original, bis ein Bild-Dekoder da ist nur mit Ton (video/movie_player.h).
    bool skip_intro = true;
    // Taste des internen Menüs (Handbuch 37): ein Name aus der Auswahl von MenuKey in setting_keys(), Vorgabe F10.
    std::string menu_key = "F10";
    // Teleporter for testers: the internal menu gets a tab into every level (app/teleport.h). Only the launcher sets
    // it.
    bool cheats = false;
    std::string cd_dir;  // CD-Ersatz-Ordner (nativer Pfad), leer = keiner
    // Ctrl + click on the ground is an attack-move (soldiers fight on the way). The original has no such order.
    bool attack_move = false;
};

// Sprachkennung wie locale_find_by_ext 0x401960 (_strcmpi gegen eng, ger, fre, spa): Treffer in Kleinbuchstaben,
// sonst nullopt (das Original nimmt dann Index 0 = eng).
std::optional<std::string> normalize_language(std::string_view ext);
// Taste des internen Menüs: Treffer aus der Auswahl von MenuKey in der Schreibung der Tabelle (ohne Groß- und
// Kleinschreibung), sonst nullopt.
std::optional<std::string> normalize_menu_key(std::string_view name);

Result<Settings> parse_settings(std::string_view text, Diagnostics* diag = nullptr);
// Ganze Datei als Text mit CRLF.
std::string format_settings(const Settings& s);
// Dasselbe mit den Schlüsseln und Abschnitten aus existing, die setting_keys() nicht kennt (Zeilen unverändert).
std::string format_settings(const Settings& s, std::string_view existing);

// Liest kSettingsFile über die Dateischicht. Error, wenn die Datei fehlt oder parse_settings scheitert.
Result<Settings> load_settings(const files::FileSystem& fs, Diagnostics* diag = nullptr);
// Schreibt kSettingsFile in die erste Wurzel; false, wenn das nicht ging. Unbekannte Schlüssel bleiben (siehe oben).
bool save_settings(files::FileSystem& fs, const Settings& s);

// Startablauf (siehe oben). Scheitert nie: Im schlimmsten Fall gelten die Vorgaben, die Gründe stehen in diag.
// Ob die Datei vorhanden ist, entscheidet den Weg, nicht ob sie lesbar ist: Eine kaputte restta.ini ergibt Vorgaben
// mit Diagnose, die Registry bleibt dann unberührt und die Datei wird nicht überschrieben.
Settings load_or_create_settings(files::FileSystem& fs, LegacySource& legacy, Diagnostics* diag = nullptr);

// Dasselbe mit anderem Dateinamen in der ersten Wurzel (Startschalter --settings mit eigenem Namen).
Result<Settings> load_settings(const files::FileSystem& fs, std::string_view file, Diagnostics* diag = nullptr);
bool save_settings(files::FileSystem& fs, std::string_view file, const Settings& s);
Settings load_or_create_settings(files::FileSystem& fs, std::string_view file, LegacySource& legacy,
                                 Diagnostics* diag = nullptr);

// Ort der Datei (Entscheidung 13.6)

enum class SettingsPlace : uint8_t {
    CommandLine,  // --settings DATEI
    GameDir,      // Spielordner (Entscheidung 13.4)
    UserDir,      // Benutzerordner, weil der Spielordner nicht beschreibbar ist (13.6)
};
const char* settings_place_name(SettingsPlace p);  // für das Log

struct SettingsLocation {
    std::string dir;   // nativer Ordner mit Trenner am Ende ("./" für eine Datei ohne Ordner)
    std::string file;  // Dateiname, ohne --settings kSettingsFile
    SettingsPlace place = SettingsPlace::GameDir;
    std::string path() const { return dir + file; }
};

// Prüfer, ob in einen Ordner geschrieben werden darf. In der Engine dir_writable, in Tests eine Attrappe (die Wahl
// des Orts hängt so nicht an echten Schreibrechten).
using WritableCheck = std::function<bool(const std::string& dir)>;

// Wahl nach der Reihenfolge oben. game_dir und user_dir sind native Ordner (Trenner am Ende optional), user_dir leer,
// wenn das System keinen nennt; override_path ist der Wert von --settings (leer = nicht angegeben). writable wird
// höchstens einmal und nur für game_dir gerufen, nie mit --settings und nie, wenn restta.ini dort schon liegt.
SettingsLocation choose_settings_location(const std::string& game_dir, const std::string& user_dir,
                                          std::string_view override_path, const WritableCheck& writable);

// Echte Prüfung: legt im Ordner eine kleine Probedatei an und löscht sie wieder. false, wenn der Ordner fehlt oder
// das Anlegen scheitert.
bool dir_writable(const std::string& dir);
// Name der Probedatei von dir_writable.
inline constexpr const char* kWriteProbeFile = "restta_write_probe.tmp";

// load_or_create_settings an loc: legt loc.dir an, falls er fehlt (eine Ebene, wie platform::make_dir), und liest
// bzw. schreibt loc.file nur dort, nie im Spielordner (außer loc zeigt dorthin).
Settings load_or_create_settings_at(const SettingsLocation& loc, LegacySource& legacy, Diagnostics* diag = nullptr);

}  // namespace restta::config
