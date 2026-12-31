// Alle Schlüssel von restta.ini als Tabelle (seit der Vorbereitung von Welle 9, Entscheidung 13.44, eingefroren).
//
// Eine Liste für Launcher (Handbuch 11: jede Einstellung hat ein Bedienelement), Doku und Tests. Lesen und Schreiben
// bleibt in config/settings.cpp (parse_settings, format_settings); ein Test prüft, dass format_settings jeden
// Schlüssel dieser Tabelle schreibt und parse_settings jeden kennt (tests/config/test_setting_keys.cpp, nach der
// Umsetzung der neuen Anzeige-Schlüssel durch w9-anzeige). Neue Schlüssel kommen hier und in settings.cpp im selben
// Schritt dazu, das Bedienelement im Launcher ebenfalls (Handbuch 11).
//
// Die Beschriftungen sind englisch (Launcher und README), die Kommentare deutsch.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::config {

enum class SettingKind : uint8_t {
    Bool,    // 0|1
    Int,     // ganze Zahl in [min, max]
    Float,   // Kommazahl in [min, max]
    Choice,  // ein Wort aus choices (durch '|' getrennt)
    Text,    // freier Text (Pfad, Sprache)
};

// Reiter des Launchers (Handbuch 11; Mods: Handbuch 36, engine/launcher/restta_launcher.cpp).
enum class LauncherTab : uint8_t { Game, Graphics, Controls, Developer, Mods };

struct SettingKey {
    std::string_view section;  // Game, Display, Options
    std::string_view key;      // Schlüssel wie in der Datei (snake_case; gemeinsame aus re/settings_keys.h)
    SettingKind kind = SettingKind::Bool;
    std::string_view def;      // Vorgabe als Text, wie format_settings sie schreibt
    double min = 0, max = 0;   // Int und Float
    std::string_view choices;  // Choice: "windowed|borderless|fullscreen"
    LauncherTab tab = LauncherTab::Game;
    std::string_view label;  // Beschriftung im Launcher (englisch)
    // The name releases up to 0.4.1 wrote, "" if the key is new or kept its name. The engine reads it when the file
    // has none under `key`, the launcher takes it as Control::formerly.
    std::string_view formerly;
};

// Alle Schlüssel in der Reihenfolge der Datei.
std::span<const SettingKey> setting_keys();
// Eintrag zu Abschnitt und Schlüssel oder früherem Namen (ohne Groß-/Kleinschreibung), nullptr ohne.
const SettingKey* find_setting_key(std::string_view section, std::string_view key);

}  // namespace restta::config
