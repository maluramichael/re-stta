// Exe-Tabellen des Front Ends (Kopf und Bedeutung in frontend_table.h; architektur.md 15).
//
// Stand: Nvidia (StarshipTroopers.exe, Basis 0x400000). Geprüft Zeile für Zeile gegen die Exe in
// tests/ui/test_frontend_table.cpp (test::ExeImage).
//
// Knopfnamen 0x58bb28: 203 Einträge zu 8 Byte, +0 Zeiger auf den Steuernamen, +4 Kennung (int32); Ende bei Name 0
// (0x58c180). Gelesen von name_table_lookup_4051e0 (über b2d_ini_load_404e50 und child_nodes_create_405230, die die
// Kennung nach Knoten +0x10 schreiben). Die Kennungen folgen nicht überall der Tabellenreihenfolge (OP_32COLUP 0xb9 vor
// OP_32TEXTUP 0xb7; 0x18 und 0x19 fehlen, das sind die Eingabefelder der Zugseite 0x5266f0).
//
// Rahmenliste 0x58b948: 40 Einträge zu 12 Byte, +0 Zeiger auf den Rahmennamen (list_4_find_by_name_539ed0), +4 a,
// +8 b (list_set_obj_14_4057a0, list_set_obj_18_4057d0). Gelesen von names_lists_create_403610.
//
// Seit Welle 6: Felder +0x90 und +0x94 der Leveltabelle 0x596478 (25 Einträge zu 0xc8 Byte, Schlüssel +0x04), gelesen
// von ui_draw_slot_panel_5213a0 und entries_apply_5215c0 über die Kopie +0xd90 aus entry_2b_message_520b60.
#include "ui/frontend/frontend_table.h"

#include "core/files.h"

#include <array>

namespace restta::ui::frontend {
namespace {

constexpr std::array<NameId, kButtonNameCount> kButtonNames = {{
    {"ContinueGame", 0x00},          // 0
    {"NewGame", 0x01},               // 1
    {"LoadGame", 0x02},              // 2
    {"GameOptions", 0x03},           // 3
    {"ExitGame", 0x04},              // 4
    {"Training", 0x05},              // 5
    {"MissionBriefing", 0x06},       // 6
    {"UnitDescription", 0x07},       // 7
    {"UnitEquip", 0x08},             // 8
    {"LaunchTeam", 0x09},            // 9
    {"ExitCampaign", 0x0a},          // 10
    {"MissionMap", 0x0b},            // 11
    {"Xenograph", 0x0c},             // 12
    {"XenographBugUp", 0x0d},        // 13
    {"XenographBugDown", 0x0e},      // 14
    {"XenographTextUp", 0x0f},       // 15
    {"XenographTextDown", 0x10},     // 16
    {"ExitDebrief", 0x11},           // 17
    {"NP_PlatoonLeft", 0x12},        // 18
    {"NP_PlatoonRight", 0x13},       // 19
    {"NP_NameLeft", 0x14},           // 20
    {"NP_NameRight", 0x15},          // 21
    {"NP_OK", 0x16},                 // 22
    {"NP_Cancel", 0x17},             // 23
    {"c4", 0x1a},                    // 24
    {"c5", 0x1b},                    // 25
    {"c6", 0x1c},                    // 26
    {"BriefUp", 0x1d},               // 27
    {"BriefDown", 0x1e},             // 28
    {"DebriefUp", 0x1f},             // 29
    {"DebriefDown", 0x20},           // 30
    {"UG0", 0x21},                   // 31
    {"UG1", 0x22},                   // 32
    {"UG2", 0x23},                   // 33
    {"UG3", 0x24},                   // 34
    {"UG4", 0x25},                   // 35
    {"UG5", 0x26},                   // 36
    {"UG6", 0x27},                   // 37
    {"UG7", 0x28},                   // 38
    {"UG8", 0x29},                   // 39
    {"UG9", 0x2a},                   // 40
    {"UG10", 0x2b},                  // 41
    {"UG11", 0x2c},                  // 42
    {"UG12", 0x2d},                  // 43
    {"UG13", 0x2e},                  // 44
    {"STToggleIconDisplay", 0x2f},   // 45
    {"STSquad1", 0x30},              // 46
    {"STSquad2", 0x31},              // 47
    {"STSquad3", 0x32},              // 48
    {"AutoSelect", 0x33},            // 49
    {"s19up", 0x34},                 // 50
    {"s20up", 0x35},                 // 51
    {"s21up", 0x36},                 // 52
    {"s19down", 0x37},               // 53
    {"s20down", 0x38},               // 54
    {"s21down", 0x39},               // 55
    {"s1", 0x3a},                    // 56
    {"s2", 0x3b},                    // 57
    {"s3", 0x3c},                    // 58
    {"s4", 0x3d},                    // 59
    {"s5", 0x3e},                    // 60
    {"s6", 0x3f},                    // 61
    {"s7", 0x40},                    // 62
    {"s8", 0x41},                    // 63
    {"s9", 0x42},                    // 64
    {"s10", 0x43},                   // 65
    {"s11", 0x44},                   // 66
    {"s12", 0x45},                   // 67
    {"s13", 0x46},                   // 68
    {"s14", 0x47},                   // 69
    {"s15", 0x48},                   // 70
    {"s16", 0x49},                   // 71
    {"s17", 0x4a},                   // 72
    {"s18", 0x4b},                   // 73
    {"s19", 0x4c},                   // 74
    {"s20", 0x4d},                   // 75
    {"s21", 0x4e},                   // 76
    {"PSSquad1", 0x4f},              // 77
    {"PSSquad2", 0x50},              // 78
    {"PSSquad3", 0x51},              // 79
    {"PSSquad4", 0x52},              // 80
    {"PSSquad5", 0x53},              // 81
    {"PSSquad6", 0x54},              // 82
    {"p1", 0x55},                    // 83
    {"p2", 0x56},                    // 84
    {"p3", 0x57},                    // 85
    {"p4", 0x58},                    // 86
    {"p5", 0x59},                    // 87
    {"p6", 0x5a},                    // 88
    {"p7", 0x5b},                    // 89
    {"p8", 0x5c},                    // 90
    {"p9", 0x5d},                    // 91
    {"p10", 0x5e},                   // 92
    {"p11", 0x5f},                   // 93
    {"p12", 0x60},                   // 94
    {"p13", 0x61},                   // 95
    {"p14", 0x62},                   // 96
    {"p15", 0x63},                   // 97
    {"p16", 0x64},                   // 98
    {"p17", 0x65},                   // 99
    {"p18", 0x66},                   // 100
    {"p19", 0x67},                   // 101
    {"p20", 0x68},                   // 102
    {"p21", 0x69},                   // 103
    {"p22", 0x6a},                   // 104
    {"p23", 0x6b},                   // 105
    {"p24", 0x6c},                   // 106
    {"p25", 0x6d},                   // 107
    {"p26", 0x6e},                   // 108
    {"p27", 0x6f},                   // 109
    {"p28", 0x70},                   // 110
    {"p29", 0x71},                   // 111
    {"p30", 0x72},                   // 112
    {"p31", 0x73},                   // 113
    {"p32", 0x74},                   // 114
    {"p33", 0x75},                   // 115
    {"p34", 0x76},                   // 116
    {"p35", 0x77},                   // 117
    {"p36", 0x78},                   // 118
    {"MedalLeft", 0x79},             // 119
    {"MedalRight", 0x7a},            // 120
    {"UEWeaponUp", 0x7b},            // 121
    {"UEWeaponDown", 0x7c},          // 122
    {"UETechUp", 0x7d},              // 123
    {"UETechDown", 0x7e},            // 124
    {"SetDefaultWeapons", 0x7f},     // 125
    {"SetDefaultTech", 0x80},        // 126
    {"eqs1", 0x81},                  // 127
    {"eqs2", 0x82},                  // 128
    {"eqs3", 0x83},                  // 129
    {"eqs4", 0x84},                  // 130
    {"eqs5", 0x85},                  // 131
    {"eqs6", 0x86},                  // 132
    {"eqs7", 0x87},                  // 133
    {"eqw1", 0x88},                  // 134
    {"eqw2", 0x89},                  // 135
    {"eqw3", 0x8a},                  // 136
    {"eqt1", 0x8b},                  // 137
    {"eqt2", 0x8c},                  // 138
    {"eqt3", 0x8d},                  // 139
    {"eqi1", 0x8e},                  // 140
    {"eqi2", 0x8f},                  // 141
    {"eqi3", 0x90},                  // 142
    {"eqi4", 0x91},                  // 143
    {"TR_CANCEL", 0x92},             // 144
    {"TR_1", 0x93},                  // 145
    {"TR_2", 0x94},                  // 146
    {"TR_3", 0x95},                  // 147
    {"TR_4", 0x96},                  // 148
    {"UG_12", 0x97},                 // 149
    {"UG_23", 0x98},                 // 150
    {"LS_0", 0x99},                  // 151
    {"LS_1", 0x9a},                  // 152
    {"LS_2", 0x9b},                  // 153
    {"LS_3", 0x9c},                  // 154
    {"LS_4", 0x9d},                  // 155
    {"LS_5", 0x9e},                  // 156
    {"LS_6", 0x9f},                  // 157
    {"LS_7", 0xa0},                  // 158
    {"LS_8", 0xa1},                  // 159
    {"LS_9", 0xa2},                  // 160
    {"LS_10", 0xa3},                 // 161
    {"LS_LOAD_OK", 0xa4},            // 162
    {"LS_LOAD_CANCEL", 0xa5},        // 163
    {"LS_SAVE_OK", 0xa6},            // 164
    {"LS_SAVE_CANCEL", 0xa7},        // 165
    {"OP_M0", 0xa8},                 // 166
    {"OP_M1", 0xa9},                 // 167
    {"OP_M2", 0xaa},                 // 168
    {"OP_M3", 0xab},                 // 169
    {"OP_M4", 0xac},                 // 170
    {"OP_M5", 0xad},                 // 171
    {"OP_M6", 0xae},                 // 172
    {"OP_M7", 0xaf},                 // 173
    {"OP_M8", 0xb0},                 // 174
    {"OP_M9", 0xb1},                 // 175
    {"OP_M10", 0xb2},                // 176
    {"OP_MUP", 0xb3},                // 177
    {"OP_MDOWN", 0xb4},              // 178
    {"OP_TEXTQUALUP", 0xb5},         // 179
    {"OP_TEXTQUALDOWN", 0xb6},       // 180
    {"OP_32COLUP", 0xb9},            // 181
    {"OP_32COLDOWN", 0xba},          // 182
    {"OP_32TEXTUP", 0xb7},           // 183
    {"OP_32TEXTDOWN", 0xb8},         // 184
    {"OP_TERUP", 0xbb},              // 185
    {"OP_TERDOWN", 0xbc},            // 186
    {"OP_PARTUP", 0xbd},             // 187
    {"OP_PARTDOWN", 0xbe},           // 188
    {"OP_SURUP", 0xbf},              // 189
    {"OP_SURDOWN", 0xc0},            // 190
    {"OP_SOUNDHARDWAREUP", 0xc1},    // 191
    {"OP_SOUNDHARDWAREDOWN", 0xc2},  // 192
    {"OP_SOUNDQUALUP", 0xc3},        // 193
    {"OP_SOUNDQUALDOWN", 0xc4},      // 194
    {"OP_SOUNDSFXUP", 0xc5},         // 195
    {"OP_SOUNDSFXDOWN", 0xc6},       // 196
    {"OP_SOUNDMUSICUP", 0xc7},       // 197
    {"OP_SOUNDMUSICDOWN", 0xc8},     // 198
    {"OP_SOUNDSPEECHUP", 0xc9},      // 199
    {"OP_SOUNDSPEECHDOWN", 0xca},    // 200
    {"OP_OK", 0xcb},                 // 201
    {"OP_CANCEL", 0xcc},             // 202
}};

constexpr std::array<FrameListEntry, kFrameListCount> kFrameList = {{
    {"FederalNetwork", 0, 0},                     // 0
    {"SelectOption", 0, 0},                       // 1
    {"Options", 0, 0},                            // 2
    {"LoadSaveCapaign", 0, 0},                    // 3
    {"CampaignGame", 0, 0},                       // 4
    {"TerranSpacePanel", 0, 0},                   // 5
    {"StarshipTroopersBackground", 0, 0},         // 6
    {"NewPlatoon", 0, 0},                         // 7
    {"MissionMap", 0, 0},                         // 8
    {"Xenograph", 0, 0},                          // 9
    {"BugIcon", 0, 0},                            // 10
    {"UnitDescription", 0, 0},                    // 11
    {"PlatoonManagerControlPanel", 0, 0},         // 12
    {"PlatoonManagerControlPanelDebrief", 0, 0},  // 13
    {"PlatoonManagerDialogue", 0, 0},             // 14
    {"LoadingMissionFailed", 0, 0},               // 15
    {"LoadingDead", 0, 0},                        // 16
    {"StrikeTeam", 0, 3},                         // 17
    {"PlatoonSetup", 1, 3},                       // 18
    {"MissionBrief", 0, 0},                       // 19
    {"MissionDebrief", 0, 0},                     // 20
    {"WeaponLock", 0, 0},                         // 21
    {"UnitEquip", 0, 0},                          // 22
    {"UnitEquipFront", 0, 0},                     // 23
    {"UnitEquipSuit", 0, 0},                      // 24
    {"UnitEquipWeapon", 2, 0},                    // 25
    {"UnitEquipTech", 3, 0},                      // 26
    {"UnitEquipWeaponInventory", 4, 4},           // 27
    {"UnitEquipTechInventory", 5, 8},             // 28
    {"MissionResults", 0, 0},                     // 29
    {"DBOverlays", 0, 0},                         // 30
    {"Upgrades", 0, 0},                           // 31
    {"TrainingSelect", 0, 0},                     // 32
    {"TrainingSelectIcons", 0, 0},                // 33
    {"suitupgrade1_2", 0, 0},                     // 34
    {"suitupgrade2_3", 0, 0},                     // 35
    {"StrikeTeam_b", 0, 0},                       // 36
    {"PlatoonSetup_b", 0, 0},                     // 37
    {"UnitEquipFront_l", 0, 0},                   // 38
    {"UnitEquipFront_r", 0, 0},                   // 39
}};

// Leveltabelle 0x596478, Felder +0x04, +0x90, +0x94 (Aufbau in frontend_table.h), Eintrag i bei 0x596478 + i * 0xc8.
constexpr std::array<LevelTeamLimit, kLevelTeamLimitCount> kLevelTeamLimits = {{
    {"C1M1A", 1, 0},     // 0  0x596478
    {"C1M1D", 12, 0},    // 1  0x596540
    {"C1M1B", 12, 0},    // 2  0x596608
    {"C1M1C", 12, 0},    // 3  0x5966d0
    {"C1M2", 12, 0},     // 4  0x596798
    {"C1M3", 12, 0},     // 5  0x596860
    {"C1M4", 12, 1},     // 6  0x596928
    {"C1M5", 12, 1},     // 7  0x5969f0
    {"C1M6", 12, 2},     // 8  0x596ab8
    {"C1M7", 12, 2},     // 9  0x596b80
    {"C2M1", 12, 2},     // 10 0x596c48
    {"C2M2", 12, 2},     // 11 0x596d10
    {"C2M3", 12, 2},     // 12 0x596dd8
    {"C2M4", 12, 2},     // 13 0x596ea0
    {"C2M5", 12, 2},     // 14 0x596f68
    {"C2M6", 12, 2},     // 15 0x597030
    {"C2M7", 17, 2},     // 16 0x5970f8
    {"C3M1", 17, 2},     // 17 0x5971c0
    {"C3M2", 18, 2},     // 18 0x597288
    {"C3M3", 18, 2},     // 19 0x597350
    {"C3M4", 18, 2},     // 20 0x597418
    {"C3M5", 18, 2},     // 21 0x5974e0
    {"C3M6", 18, 3},     // 22 0x5975a8
    {"C3M7", 18, 3},     // 23 0x597670
    {"ENDGAME", 18, 3},  // 24 0x597738
}};

}  // namespace

std::span<const LevelTeamLimit> level_team_limits() {
    return kLevelTeamLimits;
}

const LevelTeamLimit* level_team_limit(std::string_view level) {
    for (const LevelTeamLimit& l : kLevelTeamLimits)
        if (files::iequals(l.level, level)) return &l;
    return nullptr;
}

game::SquadSize squad_size(std::string_view level, const game::PlatoonRules* rules, game::SquadSize unknown) {
    const LevelTeamLimit* lim = level_team_limit(level);
    const game::SquadSize own = lim ? game::SquadSize{lim->max_units, lim->leader_94} : unknown;
    return rules ? rules->raised(level, own) : own;
}

std::span<const NameId> button_names() {
    return kButtonNames;
}

std::span<const FrameListEntry> frame_list() {
    return kFrameList;
}

int button_id(std::string_view name) {
    for (const NameId& n : kButtonNames)
        if (files::iequals(n.name, name)) return n.id;
    return -1;
}

}  // namespace restta::ui::frontend
