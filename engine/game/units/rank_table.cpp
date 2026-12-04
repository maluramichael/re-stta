// Exe-Tabellen der Stufen und Ränge (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Werte vermutet gleich).
//
// Stufentabelle: Start 0x56ccb8, 50 Einträge zu 16 Byte (bis 0x56cfd7), je 4 int32:
//   +0x0 Stufe, +0x4 Erfahrungsschwelle, +0x8 unbekannt (12..50), +0xc Rang.
//   Gelesen von table_56cca8_by_threshold_4ae580 (Schwelle, Zeiger ab 0x56ccbc), table_56cca8_field_c_4ae5b0,
//   table_56ccb8_by_key_4ae5d0 (Rang, Zeiger ab 0x56ccc4), table_level_reset_4ae7b0, promote_apply_levels_4ae720,
//   row_check_4b1050 (Stufe über den Zeiger Soldat +0x58).
// Höchstzahl je Rang: Start 0x56cfd8, 9 int32 (bis 0x56cffb). Gelesen von slots_count_lt_limit_4ae650.
#include "game/units/rank_table.h"

namespace restta::game::units {

namespace {

constexpr std::array<LevelEntry, kLevelCount> kLevels = {{
    {1, 0, 12, 0},          // 0  0x56ccb8
    {2, 100, 14, 0},        // 1
    {3, 200, 16, 0},        // 2
    {4, 300, 18, 0},        // 3
    {5, 400, 20, 0},        // 4
    {6, 500, 22, 0},        // 5
    {7, 800, 24, 1},        // 6
    {8, 1200, 26, 1},       // 7
    {9, 1500, 28, 1},       // 8
    {10, 1800, 30, 2},      // 9
    {11, 2100, 32, 2},      // 10
    {12, 2400, 34, 2},      // 11
    {13, 2700, 36, 2},      // 12
    {14, 3000, 38, 2},      // 13
    {15, 3500, 40, 3},      // 14
    {16, 4000, 42, 3},      // 15
    {17, 4500, 44, 3},      // 16
    {18, 5000, 46, 3},      // 17
    {19, 5500, 48, 3},      // 18
    {20, 6000, 50, 4},      // 19
    {21, 6500, 50, 4},      // 20
    {22, 7000, 50, 4},      // 21
    {23, 7500, 50, 4},      // 22
    {24, 8000, 50, 4},      // 23
    {25, 8500, 50, 4},      // 24
    {26, 9000, 50, 4},      // 25
    {27, 9500, 50, 5},      // 26
    {28, 10000, 50, 5},     // 27
    {29, 10500, 50, 5},     // 28
    {30, 11000, 50, 5},     // 29
    {31, 11500, 50, 5},     // 30
    {32, 12000, 50, 5},     // 31
    {33, 12500, 50, 6},     // 32
    {34, 13000, 50, 6},     // 33
    {35, 13500, 50, 6},     // 34
    {36, 14000, 50, 6},     // 35
    {37, 14500, 50, 6},     // 36
    {38, 15000, 50, 6},     // 37
    {39, 15500, 50, 7},     // 38
    {40, 16000, 50, 7},     // 39
    {41, 17000, 50, 7},     // 40
    {42, 19000, 50, 7},     // 41
    {43, 23000, 50, 7},     // 42
    {44, 31000, 50, 7},     // 43
    {45, 47000, 50, 8},     // 44
    {46, 79000, 50, 8},     // 45
    {47, 143000, 50, 8},    // 46
    {48, 271000, 50, 8},    // 47
    {49, 527000, 50, 8},    // 48
    {50, 1039000, 50, 8},   // 49 0x56cfc8
}};

// Rang 7 und 8 haben 0 Plätze; ob das "nie" bedeutet, ist offen (objekte-einheiten.md 2.7).
constexpr std::array<int32_t, kRankCount> kRankLimits = {57, 6, 3, 3, 1, 1, 1, 0, 0};  // 0x56cfd8

}  // namespace

const std::array<LevelEntry, kLevelCount>& level_table() { return kLevels; }

const std::array<int32_t, kRankCount>& rank_limits() { return kRankLimits; }

int32_t rank_limit(int rank) {
    if (rank < 0 || rank >= kRankCount) return 0;
    return kRankLimits[static_cast<size_t>(rank)];
}

const LevelEntry& level_for_experience(int32_t xp) {
    int idx = 0;  // Zahl der Einträge mit Schwelle <= xp
    while (idx < kLevelCount && !(xp < kLevels[static_cast<size_t>(idx)].xp_threshold)) ++idx;
    return kLevels[static_cast<size_t>(idx > 0 ? idx - 1 : 0)];
}

const LevelEntry& first_level_of_rank(int rank) {
    if (rank < 0) rank = 0;
    if (rank >= kRankCount) rank = kRankCount - 1;
    for (const LevelEntry& e : kLevels)
        if (e.rank == rank) return e;
    return kLevels[0];  // nicht erreichbar: jeder Rang 0..8 kommt vor
}

}  // namespace restta::game::units
