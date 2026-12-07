// Exe-Tabellen der Stufen und Ränge (Entscheidung 13.1, docs/engine/architektur.md 15;
// docs/engine/objekte-einheiten.md 2.7, 3.5). Einträge in rank_table.cpp mit Quellenadresse, Datentest in
// tests/game/test_unit_tables.cpp.
//
// Rangnamen sind Spieltexte und stehen nicht hier: Sie kommen zur Laufzeit aus Locale/LocaleData.<sprache>.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace restta::game::units {

inline constexpr int kLevelCount = 50;  // Stufen 1..50
inline constexpr int kRankCount = 9;    // Ränge 0..8

// Stufentabelle 0x56ccb8, 16 Byte je Eintrag.
struct LevelEntry {
    int32_t level = 0;         // +0x0: Stufe 1..50
    int32_t xp_threshold = 0;  // +0x4: Erfahrung, ab der die Stufe gilt
    int32_t unknown_08 = 0;    // +0x8: 12..50, Bedeutung offen (objekte-einheiten.md Frage 5)
    int32_t rank = 0;          // +0xc: Rang 0..8
};

const std::array<LevelEntry, kLevelCount>& level_table();

// Höchstzahl Soldaten je Rang im Platoon (0x56cfd8, 9 int32; slots_count_lt_limit_4ae650).
const std::array<int32_t, kRankCount>& rank_limits();
// ABWEICHUNG: Rang außerhalb 0..8 ergibt 0 (das Original liest dahinter weiter, 0x56cfd8 + Rang * 4).
int32_t rank_limit(int rank);

// Letzter Eintrag mit Schwelle <= xp (table_56cca8_by_threshold_4ae580: sucht den ersten Eintrag mit Schwelle > xp,
// vorzeichenbehaftet verglichen, und liefert den davor).
// ABWEICHUNG: xp unter der ersten Schwelle (negativ) ergibt Stufe 1; das Original liefert dann den Speicher vor der
// Tabelle (0x56cca8).
const LevelEntry& level_for_experience(int32_t xp);

// Erster Eintrag mit diesem Rang (table_56ccb8_by_key_4ae5d0).
// ABWEICHUNG: Rang außerhalb 0..8 wird auf 0..8 geklemmt; das Original liefert ohne Treffer den Speicher hinter der
// Tabelle (0x56cfd8, die Höchstzahlen).
const LevelEntry& first_level_of_rank(int rank);

// Locale-Zeile des Rangnamens: line424 (Rang 0) bis line432 (Rang 8).
// Vermutet: Die neun Zeilen line424 bis line432 der LocaleData.eng sind die Rangnamen in Rangreihenfolge (vom
// niedrigsten zum höchsten, line422/423 und line433 leer); die Stelle im Code, die sie liest, ist nicht gefunden.
inline constexpr int kRankLocaleFirstLine = 424;
constexpr int rank_locale_line(int rank) {
    return kRankLocaleFirstLine + rank;
}

}  // namespace restta::game::units
