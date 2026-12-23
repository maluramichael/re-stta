// Leveltabelle der Exe (0x596478, 25 Einträge zu 200 Byte) und Levelnamen der Trainingsauswahl
// (docs/engine/ki-missionen.md 2.9, 3.6, Arbeitspaket P6; Exe-Tabellen nach architektur.md 15).
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-level (mission/level_table.cpp mit den Daten und
// tests/mission/test_level_table.cpp gegen die Exe). Die Suchfunktionen sind inline und arbeiten auf einer übergebenen
// Tabelle, damit Nutzer (Front End) sie mit Attrappen testen können, ohne level_table.cpp zu linken.
//
// Reihenfolge ist die Kampagne: Training C1M1A, C1M1D, C1M1B, C1M1C, dann C1M2 bis C1M7, C2M1 bis C2M7, C3M1 bis
// C3M7, ENDGAME (ki-missionen.md 2.9). Felder +0x18 bis +0xa8 (Farben, Licht, Nebel, Himmel, Texturen) gehören der
// Welt und kommen mit ihr dazu (additiv, Welle 5).
#pragma once

#include "core/files.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::mission {

inline constexpr int kLevelCount = 25;
inline constexpr int kTrainingLevelCount = 4;  // Knöpfe TR_1 bis TR_4 (Kennungen 0x93 bis 0x96)

struct LevelEntry {
    int32_t script_class = 0;  // +0x00 Klasse des Missionsskripts (5..29, jede genau einmal)
    std::string_view name;     // +0x04 "C1M1A" ..., zugleich Ordner unter missions/ (index_by_name_59647c_4f0380)
    // +0x08 Titel der Levelauswahl ist Spieltext und steht nicht im Repo (architektur.md 15). Hier die Zeile der
    // Locale-Tabelle, falls der Titel dort belegt ist, sonst -1.
    int title_line = -1;
    int32_t campaign = 0;            // +0x0c Kampagne 0, 1, 2
    std::string_view suffix;         // +0x10 Zusatz ("_d1", "_a1"; Bedeutung vermutet, Welt)
    std::string_view world;          // +0x14 Gelände- bzw. Weltname ("training", "klendathu" ...)
    int32_t bughole_workers = 0;     // +0xac Vorgabe num_workers je Wanzenloch (bughole_init_43cba0 -> +0x124)
    int32_t bughole_centrebugs = 0;  // +0xb0 Vorgabe centrebugs + 1 (-> +0x1f4)
    int32_t unknown_b4 = 0;          // +0xb4 Vorgabe für Loch +0x138, Bedeutung offen
    int32_t timer_b8_ms = 0;         // +0xb8 Zeit in ms (-> +0x1e8), Bedeutung vermutet
    int32_t timer_bc_ms = 0;         // +0xbc Zeit in ms (-> +0x1ec), Bedeutung vermutet
    int32_t total_bugs = 0;          // +0xc0 Vorgabe totalbugs (-1 = unbegrenzt, vermutet)
    // +0xc4 Bedeutung offen; nicht überall 100 (Trainings 0, 0, 0, 20; C1M6 80; C2M1 60; Befund w4-level).
    int32_t unknown_c4 = 0;
    // Ergänzung der Vorbereitung von Welle 6 (Befund w5-kamera): Felder der Ansicht des Einsatzes.
    uint32_t level_colour = 0;     // +0x24 ARGB; Nebelfarbe = world::mission_fog_colour(level_colour)
    float view_distance = 500.0f;  // +0x58 Sichtweite in m; ferne Ebene je Bild sqrt(Augpunkt z² + Sichtweite²)
    int32_t medevacs = 0;          // +0x98 medevac boats per mission (0x493700, game/medevac.h)
    int32_t air_strikes = 0;       // +0x9c Luftschläge je Einsatz (Zähler 0x5b8370, counter_below_field_9c_4f22a0)
    bool lamps = false;            // +0x5c bit 0x80: dark level, the soldiers carry search lights (game/lamps.h)
};

// Die 25 Einträge in Tabellenreihenfolge (Paket w4-level).
std::span<const LevelEntry> level_table();
// Levelnamen der Trainingsknöpfe TR_1 bis TR_4 in Knopfreihenfolge. Quelle: Tabelle, die entry_22_message_52abf0 mit
// 0x58bf4c + Kennung * 4 liest (oberflaeche.md 3.2); genaue Adresse und Zuordnung belegt w4-level.
std::span<const std::string_view> training_levels();

// Index des Levels mit diesem Namen wie index_by_name_59647c_4f0380 (ohne Groß-/Kleinschreibung, vermutet _stricmp;
// w4-level belegt die Vergleichsregel); -1 ohne Treffer.
inline int level_index(std::span<const LevelEntry> table, std::string_view name) {
    for (size_t i = 0; i < table.size(); ++i)
        if (files::iequals(table[i].name, name)) return static_cast<int>(i);
    return -1;
}
inline const LevelEntry* level_by_name(std::span<const LevelEntry> table, std::string_view name) {
    const int i = level_index(table, name);
    return i < 0 ? nullptr : &table[static_cast<size_t>(i)];
}
// Nächster Level der Kampagne wie copy_next_name_d8_4b1700 (Index + 1). ABWEICHUNG: nach dem letzten Eintrag
// nullptr; das Original prüft nicht und liest hinter der Tabelle (ki-missionen.md 3.6).
inline const LevelEntry* next_level(std::span<const LevelEntry> table, const LevelEntry& level) {
    for (size_t i = 0; i + 1 < table.size(); ++i)
        if (&table[i] == &level) return &table[i + 1];
    return nullptr;
}

}  // namespace restta::mission
