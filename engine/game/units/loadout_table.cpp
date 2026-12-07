// Exe-Tabellen der Ausrüstung (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich).
//
// Tragfähigkeit: Start 0x56d288, 6 Einträge zu 24 Byte (bis 0x56d317), je 6 int32:
//   +0x00 Höchstzahl Plätze, +0x04..+0x10 Plätze für das höchste gemeinsame Tragepunktbit 0..3,
//   +0x14 zweite Waffe gleich der ersten (1) oder leer.
//   Gelesen von table_row_for_object_4b0ff0 (Zeilenwahl), row_check_4b1050, row_slot_set_4b1180,
//   row_value_by_type_bit_4b1100.
// Aufrüstungen: Start 0x56d318, 14 Einträge zu 12 Byte (bis 0x56d3bf), je 3 int32:
//   +0x00 Grundtyp, +0x04 aufgerüsteter Typ, +0x08 Kosten in UP.
//   Gelesen von find_entry_56d318_4b17a0, table_entry_match_4b1830, value_248_by_entry_4b1750,
//   entry_56d318_matches_4b17e0, slots88_revalidate_4b1560.
#include "game/units/loadout_table.h"

namespace restta::game::units {

namespace {

constexpr std::array<CarryRow, kCarryRowCount> kCarryRows = {{
    {1, {1, 1, 0, 0}, 0},  // 0x56d288 Plain
    {2, {1, 1, 2, 0}, 0},  // 0x56d2a0 Harness
    {2, {0, 0, 0, 2}, 1},  // 0x56d2b8 Anzug Class 0
    {2, {1, 0, 1, 0}, 0},  // 0x56d2d0 Anzug Class 1
    {2, {1, 2, 1, 0}, 0},  // 0x56d2e8 Anzug Class 2
    {2, {1, 1, 1, 1}, 0},  // 0x56d300 Spezialist
}};

constexpr std::array<UpgradeEntry, kUpgradeCount> kUpgrades = {{
    {156, 157, 55},  // 0x56d318
    {158, 159, 47},  // 0x56d324
    {160, 161, 46},  // 0x56d330
    {165, 166, 63},  // 0x56d33c
    {167, 168, 42},  // 0x56d348
    {170, 171, 58},  // 0x56d354
    {172, 173, 99},  // 0x56d360
    {176, 177, 75},  // 0x56d36c
    {178, 179, 45},  // 0x56d378
    {188, 189, 50},  // 0x56d384
    {190, 191, 38},  // 0x56d390
    {204, 205, 35},  // 0x56d39c
    {206, 207, 32},  // 0x56d3a8
    {208, 209, 35},  // 0x56d3b4
}};

}  // namespace

const std::array<CarryRow, kCarryRowCount>& carry_rows() {
    return kCarryRows;
}

const CarryRow& carry_row(CarryRowId id) {
    return kCarryRows[static_cast<size_t>(id)];
}

const std::array<UpgradeEntry, kUpgradeCount>& upgrade_table() {
    return kUpgrades;
}

const UpgradeEntry* find_upgrade(TypeId t) {
    for (const UpgradeEntry& e : kUpgrades)
        if (e.base == t || e.upgraded == t) return &e;
    return nullptr;
}

}  // namespace restta::game::units
