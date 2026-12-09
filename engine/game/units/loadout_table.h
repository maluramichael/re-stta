// Exe-Tabellen der Ausrüstung: Tragfähigkeit und Aufrüstungen (Entscheidung 13.1, docs/engine/architektur.md 15;
// docs/engine/objekte-einheiten.md 2.7, 3.4). Die Einträge stehen in loadout_table.cpp mit Quellenadresse; der
// Datentest tests/game/test_unit_tables.cpp vergleicht jeden Eintrag mit der Exe der Installation.
//
// Nur Zahlen und Typindizes, keine Texte.
#pragma once

#include "game/units/unit_types.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace restta::game::units {

// Tragfähigkeit 0x56d288 bis 0x56d317: 6 Zeilen zu 6 int (24 Byte).
inline constexpr int kCarryRowCount = 6;
inline constexpr int kHardpointBits = 4;  // Tragepunktbits 0..3 (Typkatalog 0x58e9f0 +0x0c, Werte bis 12)

struct CarryRow {
    int32_t max_slots = 0;                        // [0]: Höchstzahl Plätze je Gegenstand (row_check_4b1050: mehr ist 2)
    std::array<int32_t, kHardpointBits> slots{};  // [1..4]: Plätze je höchstem gemeinsamem Tragepunktbit 0..3
    int32_t second_weapon_same = 0;               // [5]: 1 = bei zwei Plätzen wird Waffe 1 gleich Waffe 0 (0x4b1180)
};

// Zeilen in Tabellenreihenfolge, gewählt von table_row_for_object_4b0ff0.
enum class CarryRowId : int {
    Plain = 0,       // 0x56d288: ohne Anzug, ohne Spezialist, ohne Kampfgeschirr
    Harness = 1,     // 0x56d2a0: mit Kampfgeschirr (Typ 203 in einem der vier Ausrüstungsplätze)
    SuitClass0 = 2,  // 0x56d2b8 + Class * 24: Anzug, Class aus der Attributzeile des Anzugs (Spalte 9)
    SuitClass1 = 3,
    SuitClass2 = 4,
    Specialist = 5,  // 0x56d300
};

const std::array<CarryRow, kCarryRowCount>& carry_rows();
const CarryRow& carry_row(CarryRowId id);

// Erlaubte Anzüge je Rang: 0x56cffc, 9 Zeilen zu 0x48 Byte (18 int32 je Rang 0..8, endet bei -1; Zeile 7 und 8 sind
// Nullen, also ohne Treffer). Gelesen von slot_rule_check_4b0f30 (Zeile = Rang des Soldaten, +0x54). Danach 4 Byte Null
// bis zur Tragfähigkeit 0x56d288.
inline constexpr int kSuitRankCount = 9;
inline constexpr int kSuitRowLength = 18;
using SuitRow = std::array<int32_t, kSuitRowLength>;

const std::array<SuitRow, kSuitRankCount>& suit_rows();
// Zeile des Rangs; Ränge außerhalb 0..8 liefern die leere Zeile (das Original liest dort in die Nachbartabelle).
const SuitRow& suit_row(int rank);

// Aufrüstungen 0x56d318: 14 Einträge zu 12 Byte (Grundtyp, aufgerüsteter Typ, Kosten in UP).
inline constexpr int kUpgradeCount = 14;

struct UpgradeEntry {
    TypeId base = kNoType;      // +0: Grundtyp
    TypeId upgraded = kNoType;  // +4: aufgerüsteter Typ
    int32_t cost = 0;           // +8: Kosten in Aufrüstpunkten (Spielstand UP=, pl+0x158)
};

const std::array<UpgradeEntry, kUpgradeCount>& upgrade_table();

// Eintrag, dessen Grundtyp oder aufgerüsteter Typ t ist (find_entry_56d318_4b17a0, erster Treffer), sonst nullptr.
const UpgradeEntry* find_upgrade(TypeId t);

}  // namespace restta::game::units
