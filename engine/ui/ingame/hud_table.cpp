// Exe-Tabellen des HUD (ui/ingame/hud_table.h; architektur.md 15).
//
// Stand: Nvidia (29.10.2001), Basis 0x400000. Gelesen von fn_4a73d0 0x4a73d0 (Nachricht 1, Aufruf von
// names_lists_create_403610 mit 0x56bd58, 0x56be60 und 0x16) und von den Formationszweigen L_4a8030 und L_4a882b.
//
// Rahmenliste 0x56bd58: 22 Einträge zu 12 Byte, +0x00 Zeiger auf den Rahmennamen in hud/hud.b2d, +0x04 a, +0x08 b.
// Knopfnamen 0x56be60: 59 Einträge zu 8 Byte, +0x00 Zeiger auf den Steuernamen der PB-Zeile, +0x04 Kennung; Ende mit
// Zeiger 0 bei 0x56c038.
// Formationsvorlagen 0x56bd38: 8 Zeiger auf die Abschnittsnamen von formations.txt.
#include "ui/ingame/hud_table.h"

#include <array>

namespace restta::ui::ingame {

namespace {

constexpr std::array<HudFrameEntry, kHudFrameCount> kFrames{{
    {"StrikeTeam", 0, 1},       //  0
    {"StrikeTeamEnd", 0, 0},    //  1
    {"StrikeTeamEnd2", 0, 0},   //  2
    {"Command", 0, 0},          //  3
    {"InfoBar", 0, 0},          //  4
    {"UnitInfo", 0, 0},         //  5
    {"white32", 0, 0},          //  6
    {"health_small", 0, 0},     //  7
    {"ammo_bar", 0, 0},         //  8
    {"health_dial", 0, 0},      //  9
    {"commands_std", 0, 0},     // 10
    {"commands_unique", 0, 0},  // 11
    {"formation", 0, 0},        // 12
    {"formation_panel", 0, 0},  // 13
    {"agression_icon", 0, 0},   // 14
    {"compass", 0, 0},          // 15
    {"IconSwapFrame", 0, 0},    // 16
    {"psi_bar", 0, 0},          // 17
    {"GreyOutFrame", 0, 0},     // 18
    {"Incoming", 0, 0},         // 19
    {"artillery", 0, 0},        // 20
    {"retreival", 0, 0},        // 21
}};

constexpr std::array<NameId, kHudButtonCount> kNames{{
    {"slot_1", 0},      {"slot_2", 1},      {"slot_3", 2},      {"slot_4", 3},      {"slot_5", 4},
    {"slot_6", 5},      {"slot_7", 6},      {"slot_8", 7},      {"slot_9", 8},      {"slot_10", 9},
    {"slot_11", 10},    {"slot_12", 11},    {"slot_13", 12},    {"slot_14", 13},    {"slot_15", 14},
    {"slot_16", 15},    {"slot_17", 16},    {"slot_18", 17},    {"slot_19", 18},    {"slot_20", 19},
    {"slot_21", 20},    {"group_1", 21},    {"group_2", 22},    {"group_3", 23},    {"f", 24},
    {"command_1", 25},  {"command_2", 26},  {"command_3", 27},  {"command_4", 28},  {"command_5", 29},
    {"command_6", 30},  {"command_7", 31},  {"command_8", 32},  {"command_9", 33},  {"command_10", 34},
    {"command_11", 35}, {"command_12", 36}, {"command_13", 37}, {"command_14", 38}, {"command_15", 39},
    {"command_16", 40}, {"command_17", 41}, {"weapon_1", 42},   {"weapon_2", 43},   {"tech_1", 44},
    {"tech_2", 45},     {"agg_1", 46},      {"agg_2", 47},      {"agg_3", 48},      {"agg_4", 49},
    {"form_1", 50},     {"form_2", 51},     {"form_3", 52},     {"form_4", 53},     {"form_5", 54},
    {"form_6", 55},     {"form_7", 56},     {"form_8", 57},     {"is", 58},
}};

constexpr std::array<std::string_view, kFormCount> kTemplates{{
    "TPL_ArrowHead",
    "TPL_SingleFile",
    "TPL_ExtendedLine",
    "TPL_Spearhead",
    "TPL_TwinFile",
    "TPL_Circle",
    "TPL_SemiCircle",
    "TPL_Scatter",
}};

}  // namespace

std::span<const HudFrameEntry> hud_frames() {
    return kFrames;
}
std::span<const NameId> hud_button_names() {
    return kNames;
}
std::span<const std::string_view> formation_templates() {
    return kTemplates;
}

}  // namespace restta::ui::ingame
