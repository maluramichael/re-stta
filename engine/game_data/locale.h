// Locale-Tabelle Locale/LocaleData.<ext> mit Text-Fix (docs/engine/dateien-formate.md 2.4, 3.2; docs/locale.md).
//
// Belege (Nvidia-Stand, Basis 0x400000):
// - Sprachtabelle g_locale_table 0x5ac3d0: 4 Einträge zu 16 Byte (ext, name, line_count, lines), Reihenfolge
//   "eng" 0x5ac440, "ger" 0x5ac434, "spa" 0x5ac428, "fre" 0x5ac41c; line_count 0x450 = 1104 bei allen vier.
// - locale_find_by_ext 0x401960: Endung per _strcmpi, ohne Treffer Index 0 (Englisch).
// - locale_load 0x4017e0: Pfad "Locale/LocaleData.%s" 0x560358, Datei nur per fopen("rt") auf Vorhandensein geprüft,
//   dann ini_read_section(pfad, "LocaleStrings" 0x560310, locale_store_line 0x4018a0, ..., max = -1). Mit max = -1
//   endet der Leser 0x403820 nie an leeren Werten; locale_store_line kopiert jeden Wert (fehlende Schlüssel als "")
//   und hört nach line_count Zeilen auf. Ergebnis: Zeile n = Wert von "line<n>" für n = 0..1103, fehlende leer, jeder
//   Wert auf 999 Zeichen gekürzt (Puffer 1000 in 0x403820).
// - Fehlt die Datei: bt_fatal "[LOCALE]: Can't open locale file!!" in locale_set_language 0x401760.
// - locale_get_string 0x401730 ohne Bereichsprüfung, locale_get_string_offset 0x401740 = Zeile a + 1 + b.
// - locale_split_colon_51e040: Text bis zum ersten ':' als Name, danach Beschreibung (siehe split_colon).
//
// Text-Fix (ABWEICHUNG, docs/locale.md): Die englische Datei endet bei line1001, die Exe fragt bis 1103 ab. Fehlende
// Zeilen ab 1002 ergänzt stta-re-locale.txt im Spielordner (Format "line<n>=Text", erzeugt von
// tools/gen_locale_extra.py aus den Literalen der Exes 1.0/1.1, 74 Zeilen line1004 bis line1077). Vorhandener Text in
// LocaleData hat Vorrang. Lines still empty after that get our own wording (game_data/locale_own.h): neither the setup
// nor a plain copy of the game data has the overlay file, and without it the options menu and the platoon setup were
// unlabelled (RST-5734).
//
// Kodierung: Bytes bleiben cp1252 (architektur.md 7).
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game_data {

// Reihenfolge wie g_locale_table 0x5ac3d0 (Index im Original).
enum class Language : int { English = 0, German = 1, Spanish = 2, French = 3 };
inline constexpr int kLanguageCount = 4;

// "eng", "ger", "spa", "fre" (0x5ac440, 0x5ac434, 0x5ac428, 0x5ac41c).
std::string_view language_ext(Language l);
// Ohne Groß-/Kleinschreibung. nullopt ohne Treffer; das Original nimmt dann Englisch (0x401960), das entscheidet
// der Aufrufer.
std::optional<Language> language_from_ext(std::string_view ext);
// "Locale/LocaleData.<ext>" wie 0x560358.
std::string locale_path(Language l);

// Datei des Text-Fixes im Spielordner (Name aus docs/locale.md, src/re/game/locale.cpp).
inline constexpr std::string_view kLocaleOverlayFile = "stta-re-locale.txt";
// Erste Zeile, die der Text-Fix ergänzen darf (englische Datei endet bei line1001).
inline constexpr int kLocaleOverlayFirstLine = 1002;

// Name und Beschreibung eines Textes am ersten ':' (locale_split_colon_51e040).
struct ColonSplit {
    std::string_view name;         // Text vor dem ersten ':'; ohne ':' leer (Original: Länge 0)
    std::string_view description;  // Text nach dem ersten ':' (mit führendem Leerraum); ohne ':' leer
    bool missing_colon = false;    // Text nicht leer und ohne ':': Original meldet 0x58ae7c ("Bug [%s] ...")
};
// ABWEICHUNG: Ohne ':' liefert das Original als Beschreibung einen Nullzeiger, hier einen leeren Text.
ColonSplit split_colon(std::string_view text);

class LocaleTable {
public:
    static constexpr int kLineCount = 1104;  // line_count bei 0x5ac3d8 (0x450)

    LocaleTable() : lines_(kLineCount) {}

    // ABWEICHUNG: außerhalb 0..kLineCount-1 leer (Original 0x401730 ohne Bereichsprüfung).
    std::string_view line(int n) const;
    // = line(base + 1 + offset) wie locale_get_string_offset 0x401740.
    std::string_view line(int base, int offset) const { return line(base + 1 + offset); }
    // split_colon auf Zeile n. 0x51e040 bekommt eine Typkennung id und teilt line(0, id), also Zeile id + 1.
    ColonSplit split_colon(int n) const { return game_data::split_colon(line(n)); }

    // Text-Fix: ergänzt leere Zeilen ab first_line aus overlay_text ("line<n>=Text" je Zeile, \r\n oder \n; der Text
    // nach '=' bleibt roh). Vorhandener Text hat Vorrang. Rückgabe: Zahl der ergänzten Zeilen.
    // Diagnosen: overlay.syntax (Zeile ohne "line<n>="), overlay.range (n außerhalb first_line..kLineCount-1).
    int apply_overlay(std::string_view overlay_text, int first_line = kLocaleOverlayFirstLine,
                      Diagnostics* diag = nullptr);

    // Fills the lines 1004 to 1077 that are still empty with our own wording (locale_own.h). Returns how many.
    int fill_own_texts();

    // Zeilen mit Text (nicht leer).
    int filled_lines() const;
    // Zeilen, die apply_overlay ergänzt hat (Summe über alle Aufrufe).
    int overlay_lines() const { return overlay_lines_; }

    // Zeile direkt setzen (Parser, Tests); außerhalb des Bereichs ohne Wirkung.
    void set_line(int n, std::string text);

private:
    std::vector<std::string> lines_;
    int overlay_lines_ = 0;
};

// Abschnitt LocaleStrings einer LocaleData-Datei lesen, genau kLineCount Zeilen wie 0x4017e0.
// Fehler: Abschnitt LocaleStrings fehlt (kein einziger Datensatz).
// ABWEICHUNG: Das Original lädt eine solche Datei als 1104 leere Zeilen; hier ist sie unbrauchbar.
// Diagnosen: locale.missing (Schlüssel line<n> unter 1104 fehlen, eine Meldung mit Zahl und erster Lücke),
// locale.empty (alle Zeilen leer, z.B. localedata.ger/.fre/.spa der englischen Fassung), locale.ignored (Schlüssel,
// die das Original nie liest: line<n> ab 1104 oder andere Namen), locale.long (Wert über 999 Zeichen gekürzt).
Result<LocaleTable> parse_locale(std::string_view text, Diagnostics* diag = nullptr);

// Liest locale_path(l) über fs und ergänzt danach den Text-Fix aus kLocaleOverlayFile, falls er im Spielordner liegt,
// then fill_own_texts for what is still empty.
// Fehler: Datei fehlt (Original: bt_fatal "[LOCALE]: Can't open locale file!!", 0x401760) oder parse_locale scheitert.
Result<LocaleTable> load_locale(const files::FileSystem& fs, Language l, Diagnostics* diag = nullptr);

namespace detail {

// Zeile (1-basiert, \r\n zählt einmal) des ersten Schlüssels key im ersten Abschnitt section, nach den Regeln von
// data::Ini; 0 ohne Treffer. Nur für Diagnosen der Parser in game_data.
int ini_key_line(std::string_view text, std::string_view section, std::string_view key);

// Schlüssel "line<n>" (wie snprintf "line%d" in 0x403820): n >= 0, sonst -1.
int line_key_index(std::string_view key);

}  // namespace detail

}  // namespace restta::game_data
