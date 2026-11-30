// Einstellungen der Engine: eigene Datei restta.ini im Spielordner (Entscheidung 13.4, docs/engine/architektur.md 6).
//
// Inhalt: Spieloptionen (GameOptions mit Feldnamen), Sprache (CurrentLocale des Originals), Anzeige, nomovies,
// CD-Ersatz-Ordner. Gelesen mit data::Ini, geschrieben als eigenes INI-Format über files::FileSystem::write_all
// (CRLF, Abschnitte [Game], [Display], [Options], Kommentarkopf mit ';').
//
// Ablauf beim Start (load_or_create_settings): Ist restta.ini da, gilt nur sie; fehlende Schlüssel und kaputte Werte
// bekommen Vorgaben und je eine Diagnose. Fehlt sie, werden einmal die Altwerte des Originals gelesen (LegacySource,
// in der Engine die Registry, config/legacy_registry.h), mit Vorgaben ergänzt und sofort als restta.ini geschrieben.
// Danach liest die Engine die Registry nie wieder. Startschalter (app/command_line.h) überschreiben Einstellungen nur
// für einen Lauf und gehören nicht hierher.
//
// Fehlerbedingung von parse_settings: Error nur, wenn keiner der drei Abschnitte vorkommt (dann ist es keine
// restta.ini); alles andere ist eine Diagnose mit Vorgabe. Zeilennummern kennt data::Ini nicht, darum steht in jeder
// Diagnose line = 0 und Abschnitt und Schlüssel im Text.
#pragma once

#include "config/legacy_registry.h"
#include "config/options.h"
#include "core/files.h"
#include "core/result.h"

#include <optional>
#include <string>
#include <string_view>

namespace restta::config {

// Einzige Stelle des Dateinamens. Liegt in der ersten Wurzel der Dateischicht (Spielordner).
inline constexpr const char* kSettingsFile = "restta.ini";

struct DisplaySettings {
    // Vorgaben: Front End des Originals 640x480 im Fenster (game_init 0x401e70, wie platform::WindowConfig);
    // vsync an und höchstens 250 Bilder ohne vsync (Entscheidung 13.2, Vorgaben von app::LoopConfig).
    int width = 640;
    int height = 480;
    bool fullscreen = false;
    bool vsync = true;
    int max_fps = 250;  // 0 = frei
};

// Grenzen für Anzeige-Werte. Unter 640x480 passt das Front End nicht (src/setup/setup.c bietet ebenfalls nur Modi ab
// 640x480 an).
inline constexpr int kMinWidth = 640, kMinHeight = 480, kMaxSide = 16384, kMaxFps = 10000;

struct Settings {
    GameOptions options;
    std::string language = "eng";  // Dateiendung der Locale: eng, ger, fre, spa
    DisplaySettings display;
    bool no_movies = false;  // Startschalter nomovies dauerhaft; bis Meilenstein 7 werden Videos ohnehin übersprungen
    std::string cd_dir;      // CD-Ersatz-Ordner (nativer Pfad), leer = keiner
};

// Sprachkennung wie locale_find_by_ext 0x401960 (_strcmpi gegen eng, ger, fre, spa): Treffer in Kleinbuchstaben,
// sonst nullopt (das Original nimmt dann Index 0 = eng).
std::optional<std::string> normalize_language(std::string_view ext);

Result<Settings> parse_settings(std::string_view text, Diagnostics* diag = nullptr);
// Ganze Datei als Text mit CRLF.
std::string format_settings(const Settings& s);

// Liest kSettingsFile über die Dateischicht. Error, wenn die Datei fehlt oder parse_settings scheitert.
Result<Settings> load_settings(const files::FileSystem& fs, Diagnostics* diag = nullptr);
// Schreibt kSettingsFile in die erste Wurzel; false, wenn das nicht ging.
bool save_settings(files::FileSystem& fs, const Settings& s);

// Startablauf (siehe oben). Scheitert nie: Im schlimmsten Fall gelten die Vorgaben, die Gründe stehen in diag.
// Ob die Datei vorhanden ist, entscheidet den Weg, nicht ob sie lesbar ist: Eine kaputte restta.ini ergibt Vorgaben
// mit Diagnose, die Registry bleibt dann unberührt und die Datei wird nicht überschrieben.
Settings load_or_create_settings(files::FileSystem& fs, LegacySource& legacy, Diagnostics* diag = nullptr);

}  // namespace restta::config
