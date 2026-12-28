// INI mit der Semantik von GetPrivateProfileStringA/IntA. Einziger INI-Leser der Engine (Entscheidung
// docs/engine/architektur.md: ersetzt data/ini.h, assets/profile_ini.h und ui/profile_ini.h der Spezifikationen).
//
// Nutzer: B2D (.b2d), Locale (localedata.*), Missionstexte (missiontext.*), interface.txt, sounddef.txt,
// Spielstand (.plt, mit Binärrest), eigene Einstellungsdatei.
// Belege und Regeln: docs/engine/dateien-formate.md 2.3, docs/engine/grafik-assets.md (fn_53a030, Puffer 0x400),
// docs/engine/oberflaeche.md 2.2; ini_read_section 0x403820.
//
// Regeln: Abschnitte und Schlüssel ohne Groß-/Kleinschreibung (ASCII), erster Treffer gilt, Wert getrimmt,
// umschließende Anführungszeichen nur entfernt, wenn der Wert mit '"' beginnt UND endet, Zeilen mit ';' am Anfang
// und Zeilen ohne '=' zählen nicht als Schlüssel, Bytes bleiben Latin-1/cp1252.
//
// Umsetzung: Paket w2-ini (ini.cpp). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::data {

class Ini {
public:
    Ini();
    ~Ini();
    Ini(Ini&&) noexcept;
    Ini& operator=(Ini&&) noexcept;
    Ini(const Ini&) = delete;
    Ini& operator=(const Ini&) = delete;

    // Kopiert den Text. Toleriert Binärrest am Ende (Spielstand) und alle Zeilenenden (\r\n, \n, \r).
    static Ini parse(std::string_view text);

    bool has_section(std::string_view section) const;
    // Rohwert nach den Regeln oben, ohne Längengrenze; nullopt, wenn Abschnitt oder Schlüssel fehlt.
    std::optional<std::string_view> get(std::string_view section, std::string_view key) const;
    // Wie GetPrivateProfileStringA: fehlender Schlüssel -> def; Ergebnis auf max_len - 1 Zeichen gekürzt
    // (Puffer des Aufrufers, z.B. 0x400 bei B2D).
    std::string get_string(std::string_view section, std::string_view key, std::string_view def = {},
                           size_t max_len = 0x400) const;
    // Wie GetPrivateProfileIntA: führende Ziffern mit Vorzeichen, sonst def.
    int32_t get_int(std::string_view section, std::string_view key, int32_t def) const;

    // Zeile (1-basiert, CR LF zählt als ein Zeilenende, CR und LF allein ebenso) des Schlüssels, den get()
    // findet; 0, wenn get() nullopt liefert. Nur für Diagnosen mit Zeilennummer (seit Vorbereitung Welle 4; gleiche
    // Zählung wie game_data::detail::ini_key_line).
    int line_of(std::string_view section, std::string_view key) const;

    // Abschnittsnamen und Schlüssel eines Abschnitts in Dateireihenfolge (für Prüfungen und Differenztests).
    std::vector<std::string_view> sections() const;
    std::vector<std::string_view> keys(std::string_view section) const;
    // The values to keys(), in the same order.
    std::vector<std::string_view> values(std::string_view section) const;

    // line0, line1, ... wie ini_read_section 0x403820: fn(index, wert) bis fn false liefert oder der Schlüssel fehlt.
    // stop_after_missing > 0: erst nach so vielen fehlenden Schlüsseln in Folge aufhören (Original: mehr als 10).
    void for_each_line(std::string_view section, std::string_view prefix,
                       const std::function<bool(int, std::string_view)>& fn, int stop_after_missing = 0) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::data
