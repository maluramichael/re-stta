// Logik des Launchers restta-launcher (engine/launcher, Handbuch 11, Entscheidung 13.47), ohne Fenster und ohne
// Betriebssystem, damit sie Tests hat.
//
// Bedienelemente: je Zeile von config::setting_keys() eines (Wert steht in restta.ini) und je Zeile von
// app::switch_table() eines (Startschalter, gilt nur für den nächsten Start). Neue Einstellungen und Schalter haben
// damit ihr Bedienelement, sobald sie in der Tabelle stehen.
//
// Einstellungen laufen über config::format_settings und config::parse_settings, also über denselben Code wie die
// Engine; der Launcher kennt die Felder von config::Settings nicht selbst. Ein Schlüssel, den settings.cpp nicht
// schreibt, zeigte die Vorgabe seiner Tabellenzeile (tests/config/test_setting_keys.cpp verlangt alle).
//
// Werte als Text: Haken "0"/"1"; Feld beliebig; Auswahl eines der Wörter aus choices, bei Startschaltern leer =
// Schalter nicht gesetzt. Felder von Startschaltern: leer = nicht gesetzt.
#pragma once

#include "app/command_line.h"
#include "config/setting_keys.h"
#include "config/settings.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::app {

enum class LauncherControlKind : uint8_t { Check, Field, Choice };

struct LauncherControl {
    const config::SettingKey* setting = nullptr;  // genau eines von setting und option ist gesetzt
    const SwitchInfo* option = nullptr;           // Startschalter
    LauncherControlKind kind = LauncherControlKind::Check;
    config::LauncherTab tab = config::LauncherTab::Game;
    std::string_view label;
    std::string_view choices;  // Choice: durch '|' getrennt
    bool read_only = false;    // nur Anzeige (alter Schlüssel Fullscreen)
    std::string value;

    // "Display/Width" bzw. "--speed".
    std::string id() const;
    // Erklärung für die Kurzhilfe (englisch): Ort in restta.ini bzw. Form auf der Kommandozeile.
    std::string hint() const;
};

class LauncherModel {
public:
    // Alle Bedienelemente, Einstellungen mit den Vorgaben, Schalter nicht gesetzt: erst die Einstellungen in der
    // Reihenfolge der Datei, dann die Schalter in der Reihenfolge der Schaltertabelle.
    LauncherModel();

    std::span<const LauncherControl> controls() const { return controls_; }
    const LauncherControl* find(std::string_view id) const;
    // Wert setzen; false bei unbekannter Kennung oder schreibgeschütztem Element. Geprüft wird erst beim Benutzen.
    bool set(std::string_view id, std::string_view value);

    // Werte der Einstellungs-Elemente aus s (Schalter bleiben).
    void load(const config::Settings& s);
    // Einstellungen aus den Elementen. Ein ungültiger Wert behält den von base und ergibt eine Meldung (englisch).
    config::Settings apply(const config::Settings& base, std::vector<std::string>* errors = nullptr) const;

    // Argumente für restta.exe (ohne Programmnamen) aus den gesetzten Schaltern, Reihenfolge der Schaltertabelle.
    // Felder mit Liste (--click, --key, --shot, --shot-tick) dürfen mehrere Werte mit ';' oder Leerraum enthalten und
    // ergeben den Schalter je Wert. Ungültige Werte ergeben eine Meldung und fehlen in der Liste.
    std::vector<std::string> arguments(std::vector<std::string>* errors = nullptr) const;
    // Startschalter von der Kommandozeile des Launchers in die Elemente übernehmen. Rückgabe: was nicht passte.
    std::vector<std::string> prefill(std::span<const std::string> args);

private:
    LauncherControl* find_mutable(std::string_view id);

    std::vector<LauncherControl> controls_;
};

// Argumente zu einer Zeile nach den Regeln, mit denen die Windows-CRT (__argv) und CommandLineToArgvW sie wieder
// zerlegen.
std::string join_windows_command_line(std::span<const std::string> args);

// "Game", "Graphics", "Controls", "Developer".
std::string_view launcher_tab_name(config::LauncherTab tab);
// Name ohne Groß-/Kleinschreibung oder Nummer "0" bis "3".
std::optional<config::LauncherTab> launcher_tab_from_name(std::string_view name);

// ---------------------------------------------------------------- Schalter des Launchers selbst (Handbuch 11, 18)

struct LauncherOptions {
    bool background = false;                    // -background: Fenster hinten ohne Fokus; auch durch -shot und -quit
    bool quit = false;                          // -quit: nach -shot, -save und -play beenden
    bool play = false;                          // -play: sofort wie der Knopf Play
    bool save = false;                          // -save: sofort wie der Knopf Save
    std::string shot;                           // -shot PNG: Bild des Dialogs
    std::optional<config::LauncherTab> select;  // -select REITER
    std::vector<std::pair<std::string, std::string>> set;  // -set KENNUNG=WERT: Bedienelement setzen
    std::vector<std::string> engine_args;                  // alles Übrige: Startschalter der Engine als Vorbelegung
    std::vector<std::string> errors;
};

// Argumente ohne Programmnamen.
LauncherOptions parse_launcher_arguments(std::span<const std::string> args);

// ---------------------------------------------------------------- restta.ini

// Wo der Launcher liest und schreibt: dieselbe Wahl wie die Engine (config::choose_settings_location). Im
// Hintergrundmodus ohne --settings nirgends (Handbuch 18, app/background.h): nullopt.
std::optional<config::SettingsLocation> launcher_settings_location(const std::string& game_dir,
                                                                   const std::string& user_dir,
                                                                   std::string_view settings_override, bool background,
                                                                   const config::WritableCheck& writable);

struct LauncherSettings {
    config::Settings settings;
    bool from_file = false;          // die Datei war da und ist gelesen
    bool broken = false;             // die Datei ist da, aber keine restta.ini (dann Vorgaben)
    std::vector<std::string> notes;  // Diagnosen für das Log
};

// Liest nur, schreibt nie. Fehlt die Datei, gelten wie beim ersten Start der Engine die Altwerte aus legacy über den
// Vorgaben (config::apply_legacy); angelegt wird sie erst beim Speichern. Ohne Ort (nullopt) nur die Vorgaben.
LauncherSettings load_launcher_settings(const std::optional<config::SettingsLocation>& location,
                                        config::LegacySource& legacy);
// Schreibt über config::save_settings; der Ordner wird angelegt.
bool save_launcher_settings(const config::SettingsLocation& location, const config::Settings& settings);
// Ergäben a und b verschiedene Dateien?
bool settings_differ(const config::Settings& a, const config::Settings& b);

}  // namespace restta::app
