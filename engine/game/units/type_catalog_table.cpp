// Typkatalog der Exe (Entscheidung 13.1, docs/engine/architektur.md 15; docs/engine/objekte-einheiten.md 2.7).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich; objekte-einheiten.md 7, Frage 2).
//
// Start 0x58e9f0, 214 Einträge zu 32 Byte (bis 0x5904af). Direkt dahinter liegen die Texte: der Name von Eintrag 213
// beginnt bei 0x5904b0 = 0x58e9f0 + 214 * 32. Die Zahl 214 (0xd6) steht auch als Schleifengrenze in
// unit_type_index_by_name_49b890. Je Eintrag acht 32-Bit-Wörter:
//   +0x00 Zeiger auf den Typnamen "ST_UNIT_TYPE_..." (Schlüssel in .plt, interface.txt, placement.txt)
//   +0x04 Klassenkennung, Index in die Klassentabelle 0x869f3c (table_entry_set_537960); fn_4b0980 kopiert sie in
//         Attributsatz +0x98 (objekte-einheiten.md 3.1)
//   +0x08 Zeiger auf das Modellkürzel (pow_path_by_unit_type_49b850, pow_path_numbered_49b7f0). Kein Eintrag hat einen
//         Nullzeiger; 139 Einträge zeigen auf die leere Zeichenkette 0x5b188c in .data, hier "".
//   +0x0c Tragepunktbits 0..3 (unit_type_flags_and_49b780; Namen h1 bis h4 über bit_table_entry_49b7d0)
//   +0x10 Vorgabewaffe, Typindex oder -1: unit_apply_type_rows_4b0420 trägt sie als Waffe 0 ein (row_slot_set_4b1180)
//   +0x14 zweite Vorgabewaffe, Typindex oder -1: 0x4b0420 prüft nur auf -1 und trägt dann noch einmal +0x10 ein
//         (Fehler des Originals, ohne Wirkung: in allen 214 Einträgen -1, Datentest)
//   +0x18 Vorgabetechnik 0, +0x1c Vorgabetechnik 1: unit_type_set_fields90_94_4b0490 kopiert sie nach Soldat
//         +0x90/+0x94 (Typindex oder -1)
// Gelesen über unit_type_entry 0x49b770 (Eintrag i = 0x58e9f0 + i * 32). Kategorien nach Index stehen in
// type_catalog.h. Nur Bezeichner, Modellkürzel und Zahlen, keine Texte für den Spieler.
#include "game/units/type_catalog.h"

#include <array>

namespace restta::game::units {

namespace {

constexpr std::array<TypeEntry, kTypeCount> kTypes = {{
    {"ST_UNIT_TYPE_AMMO_ENERGY_CELL_0", 180, "", 0x0, -1, -1, -1, -1},                     // 0
    {"ST_UNIT_TYPE_AMMO_FUEL", 180, "", 0x0, -1, -1, -1, -1},                              // 1
    {"ST_UNIT_TYPE_AMMO_GRENADE_0", 180, "", 0x0, -1, -1, -1, -1},                         // 2
    {"ST_UNIT_TYPE_AMMO_MINE_0", 180, "", 0x0, -1, -1, -1, -1},                            // 3
    {"ST_UNIT_TYPE_AMMO_MISSILE_0", 180, "", 0x0, -1, -1, -1, -1},                         // 4
    {"ST_UNIT_TYPE_AMMO_NUKE_0", 180, "", 0x0, -1, -1, -1, -1},                            // 5
    {"ST_UNIT_TYPE_AMMO_SCATTER_SHOT_0", 180, "", 0x0, -1, -1, -1, -1},                    // 6
    {"ST_UNIT_TYPE_AMMO_STANDARD_BULLET", 180, "", 0x0, -1, -1, -1, -1},                   // 7
    {"ST_UNIT_TYPE_AMMO_PLASMA_PACK", 180, "", 0x0, -1, -1, -1, -1},                       // 8
    {"ST_UNIT_TYPE_AMMO_SHOTGUN_SHELL", 180, "", 0x0, -1, -1, -1, -1},                     // 9
    {"ST_UNIT_TYPE_AMMO_REVOLVER_BULLET", 180, "", 0x0, -1, -1, -1, -1},                   // 10
    {"ST_UNIT_TYPE_AMMO_SPECIAL", 180, "", 0x0, -1, -1, -1, -1},                           // 11
    {"ST_UNIT_TYPE_AMMO_MICRO_ROCKET_PACK", 180, "", 0x0, -1, -1, -1, -1},                 // 12
    {"ST_UNIT_TYPE_BUG_BRAIN", 140, "", 0x0, -1, -1, -1, -1},                              // 13
    {"ST_UNIT_TYPE_BUG_HOLLAND", 140, "", 0x0, -1, -1, -1, -1},                            // 14
    {"ST_UNIT_TYPE_BUG_CHAMELEON", 141, "", 0x0, -1, -1, -1, -1},                          // 15
    {"ST_UNIT_TYPE_BUG_CHARIOT", 142, "", 0x0, -1, -1, -1, -1},                            // 16
    {"ST_UNIT_TYPE_BUG_CHERRYBOMBER", 143, "", 0x0, -1, -1, -1, -1},                       // 17
    {"ST_UNIT_TYPE_BUG_CONSORT", 144, "", 0x0, -1, -1, -1, -1},                            // 18
    {"ST_UNIT_TYPE_BUG_HOPPER", 145, "", 0x0, -1, -1, -1, -1},                             // 19
    {"ST_UNIT_TYPE_BUG_LARVAL", 153, "", 0x0, -1, -1, -1, -1},                             // 20
    {"ST_UNIT_TYPE_BUG_PLASMA", 152, "", 0x0, -1, -1, -1, -1},                             // 21
    {"ST_UNIT_TYPE_BUG_RHINO", 148, "", 0x0, -1, -1, -1, -1},                              // 22
    {"ST_UNIT_TYPE_BUG_ROYALWARRIOR", 149, "", 0x0, -1, -1, -1, -1},                       // 23
    {"ST_UNIT_TYPE_BUG_SPITBUG", 150, "", 0x0, -1, -1, -1, -1},                            // 24
    {"ST_UNIT_TYPE_BUG_TANKER", 151, "", 0x0, -1, -1, -1, -1},                             // 25
    {"ST_UNIT_TYPE_BUG_WARRIOR", 146, "", 0x0, -1, -1, -1, -1},                            // 26
    {"ST_UNIT_TYPE_BUG_WORKER", 147, "", 0x0, -1, -1, -1, -1},                             // 27
    {"ST_UNIT_TYPE_BUG_PSYCHO_WORKER", 147, "", 0x0, -1, -1, -1, -1},                      // 28
    {"ST_UNIT_TYPE_PE_AMMO_DUMP", 190, "", 0x0, -1, -1, -1, -1},                           // 29
    {"ST_UNIT_TYPE_PE_SNOW_MOUND", 235, "", 0x0, -1, -1, -1, -1},                          // 30
    {"ST_UNIT_TYPE_PE_BARREL", 235, "", 0x0, -1, -1, -1, -1},                              // 31
    {"ST_UNIT_TYPE_PE_BRIDGE", 0, "", 0x0, -1, -1, -1, -1},                                // 32
    {"ST_UNIT_TYPE_PE_EGG_CLUSTER", 235, "", 0x0, -1, -1, -1, -1},                         // 33
    {"ST_UNIT_TYPE_PE_BUGHOLE", 181, "", 0x0, -1, -1, -1, -1},                             // 34
    {"ST_UNIT_TYPE_PE_DOME", 226, "", 0x0, -1, -1, -1, -1},                                // 35
    {"ST_UNIT_TYPE_PE_DROPCAPSULE", 193, "", 0x0, -1, -1, -1, -1},                         // 36
    {"ST_UNIT_TYPE_PE_DROPSHIP", 182, "", 0x0, -1, -1, -1, -1},                            // 37
    {"ST_UNIT_TYPE_PE_DROPSEQUENCE", 183, "", 0x0, -1, -1, -1, -1},                        // 38
    {"ST_UNIT_TYPE_PE_DS10SHIP", 184, "", 0x0, -1, -1, -1, -1},                            // 39
    {"ST_UNIT_TYPE_PE_CAPTURESHIP", 186, "", 0x0, -1, -1, -1, -1},                         // 40
    {"ST_UNIT_TYPE_PE_MEDEVACBOAT", 187, "", 0x0, -1, -1, -1, -1},                         // 41
    {"ST_UNIT_TYPE_PE_POPTARGET_BLUE", 247, "", 0x0, -1, -1, -1, -1},                      // 42
    {"ST_UNIT_TYPE_PE_POPTARGET_GREEN", 247, "", 0x0, -1, -1, -1, -1},                     // 43
    {"ST_UNIT_TYPE_PE_POPTARGET_RED", 247, "", 0x0, -1, -1, -1, -1},                       // 44
    {"ST_UNIT_TYPE_PE_POWERGATE", 193, "", 0x0, -1, -1, -1, -1},                           // 45
    {"ST_UNIT_TYPE_PE_GATE", 0, "", 0x0, -1, -1, -1, -1},                                  // 46
    {"ST_UNIT_TYPE_PE_GUNTOWER", 0, "", 0x0, -1, -1, -1, -1},                              // 47
    {"ST_UNIT_TYPE_PE_LAVA", 0, "", 0x0, -1, -1, -1, -1},                                  // 48
    {"ST_UNIT_TYPE_PE_LIGHTENTITY", 0, "", 0x0, -1, -1, -1, -1},                           // 49
    {"ST_UNIT_TYPE_PE_QUEENBUG", 0, "", 0x0, -1, -1, -1, -1},                              // 50
    {"ST_UNIT_TYPE_PE_ROCK", 188, "", 0x0, -1, -1, -1, -1},                                // 51
    {"ST_UNIT_TYPE_PE_GIB_PLASMA", 188, "", 0x0, -1, -1, -1, -1},                          // 52
    {"ST_UNIT_TYPE_PE_GIB_TANKER", 188, "", 0x0, -1, -1, -1, -1},                          // 53
    {"ST_UNIT_TYPE_PE_STATIONARY_VEHICLE", 188, "", 0x0, -1, -1, -1, -1},                  // 54
    {"ST_UNIT_TYPE_PE_CONSTRUCTION_VEHICLE", 188, "", 0x0, -1, -1, -1, -1},                // 55
    {"ST_UNIT_TYPE_PE_FARM_VEHICLE", 188, "", 0x0, -1, -1, -1, -1},                        // 56
    {"ST_UNIT_TYPE_PE_DRUM", 188, "", 0x0, -1, -1, -1, -1},                                // 57
    {"ST_UNIT_TYPE_PE_DRUM_GROUP", 188, "", 0x0, -1, -1, -1, -1},                          // 58
    {"ST_UNIT_TYPE_PE_FUNG", 188, "", 0x0, -1, -1, -1, -1},                                // 59
    {"ST_UNIT_TYPE_PE_SOLARCOLLECTOR", 0, "", 0x0, -1, -1, -1, -1},                        // 60
    {"ST_UNIT_TYPE_PE_THREESTATUES", 189, "", 0x0, -1, -1, -1, -1},                        // 61
    {"ST_UNIT_TYPE_PE_SWITCH", 0, "", 0x0, -1, -1, -1, -1},                                // 62
    {"ST_UNIT_TYPE_PE_TELEPORTER", 194, "", 0x0, -1, -1, -1, -1},                          // 63
    {"ST_UNIT_TYPE_PE_WATER", 0, "", 0x0, -1, -1, -1, -1},                                 // 64
    {"ST_UNIT_TYPE_PE_FORTWALL", 191, "", 0x0, -1, -1, -1, -1},                            // 65
    {"ST_UNIT_TYPE_PE_BRIDGE1_C2M1", 235, "", 0x0, -1, -1, -1, -1},                        // 66
    {"ST_UNIT_TYPE_PE_BRIDGE2_C2M1", 235, "", 0x0, -1, -1, -1, -1},                        // 67
    {"ST_UNIT_TYPE_PE_BRIDGE_C2M7", 235, "", 0x0, -1, -1, -1, -1},                         // 68
    {"ST_UNIT_TYPE_PE_ROCKWALL_C1M7", 235, "", 0x0, -1, -1, -1, -1},                       // 69
    {"ST_UNIT_TYPE_PE_HAND_C3M3", 235, "", 0x0, -1, -1, -1, -1},                           // 70
    {"ST_UNIT_TYPE_PE_GEOTHERMAL_GENERATOR", 235, "", 0x0, -1, -1, -1, -1},                // 71
    {"ST_UNIT_TYPE_PROJECTILE_BOMB_0", 174, "", 0x0, -1, -1, -1, -1},                      // 72
    {"ST_UNIT_TYPE_PROJECTILE_BOMB_1", 174, "", 0x0, -1, -1, -1, -1},                      // 73
    {"ST_UNIT_TYPE_PROJECTILE_BOMB_2", 174, "", 0x0, -1, -1, -1, -1},                      // 74
    {"ST_UNIT_TYPE_PROJECTILE_BOMB_3", 174, "", 0x0, -1, -1, -1, -1},                      // 75
    {"ST_UNIT_TYPE_PROJECTILE_BUGPLASMA", 173, "", 0x0, -1, -1, -1, -1},                   // 76
    {"ST_UNIT_TYPE_PROJECTILE_BUGSPARK", 174, "", 0x0, -1, -1, -1, -1},                    // 77
    {"ST_UNIT_TYPE_PROJECTILE_BUGSPIT", 178, "", 0x0, -1, -1, -1, -1},                     // 78
    {"ST_UNIT_TYPE_PROJECTILE_FLAME_MANAGER", 179, "", 0x0, -1, -1, -1, -1},               // 79
    {"ST_UNIT_TYPE_PROJECTILE_GRENADE_0", 176, "", 0x0, -1, -1, -1, -1},                   // 80
    {"ST_UNIT_TYPE_PROJECTILE_GRENADE_1", 176, "", 0x0, -1, -1, -1, -1},                   // 81
    {"ST_UNIT_TYPE_PROJECTILE_MINE_0", 221, "", 0x0, -1, -1, -1, -1},                      // 82
    {"ST_UNIT_TYPE_PROJECTILE_MISSILE_0", 174, "", 0x0, -1, -1, -1, -1},                   // 83
    {"ST_UNIT_TYPE_PROJECTILE_MISSILE_1", 174, "", 0x0, -1, -1, -1, -1},                   // 84
    {"ST_UNIT_TYPE_PROJECTILE_MISSILE_2", 174, "", 0x0, -1, -1, -1, -1},                   // 85
    {"ST_UNIT_TYPE_PROJECTILE_NUKE_0", 175, "", 0x0, -1, -1, -1, -1},                      // 86
    {"ST_UNIT_TYPE_PROJECTILE_NUKE_1", 175, "", 0x0, -1, -1, -1, -1},                      // 87
    {"ST_UNIT_TYPE_PROJECTILE_NUKE_2", 175, "", 0x0, -1, -1, -1, -1},                      // 88
    {"ST_UNIT_TYPE_PROJECTILE_CAPTURE_0", 217, "", 0x0, -1, -1, -1, -1},                   // 89
    {"ST_UNIT_TYPE_PROJECTILE_CAPTURE_1", 217, "", 0x0, -1, -1, -1, -1},                   // 90
    {"ST_UNIT_TYPE_PROJECTILE_BIGROCK", 192, "", 0x0, -1, -1, -1, -1},                     // 91
    {"ST_UNIT_TYPE_SUIT_COMMAND_0", 203, "tcom1", 0x8, 176, -1, -1, -1},                   // 92
    {"ST_UNIT_TYPE_SUIT_COMMAND_0_FEM", 203, "tcom1", 0x8, 176, -1, -1, -1},               // 93
    {"ST_UNIT_TYPE_SUIT_COMMAND_1", 203, "tcom2", 0x5, 188, -1, -1, -1},                   // 94
    {"ST_UNIT_TYPE_SUIT_COMMAND_1_FEM", 203, "tcom2", 0x5, 188, -1, -1, -1},               // 95
    {"ST_UNIT_TYPE_SUIT_COMMAND_2", 203, "tcom3", 0x7, 188, -1, -1, -1},                   // 96
    {"ST_UNIT_TYPE_SUIT_COMMAND_2_FEM", 203, "tcom3", 0x7, 188, -1, -1, -1},               // 97
    {"ST_UNIT_TYPE_SUIT_MARAUDER_0", 202, "tmar1", 0x8, 156, -1, -1, -1},                  // 98
    {"ST_UNIT_TYPE_SUIT_MARAUDER_0_FEM", 202, "tmar1", 0x8, 156, -1, -1, -1},              // 99
    {"ST_UNIT_TYPE_SUIT_MARAUDER_1", 202, "tmar2", 0x5, 190, -1, -1, -1},                  // 100
    {"ST_UNIT_TYPE_SUIT_MARAUDER_1_FEM", 202, "tmar2", 0x5, 190, -1, -1, -1},              // 101
    {"ST_UNIT_TYPE_SUIT_MARAUDER_2", 202, "tmar3", 0x7, 190, -1, -1, -1},                  // 102
    {"ST_UNIT_TYPE_SUIT_MARAUDER_2_FEM", 202, "tmar3", 0x7, 190, -1, -1, -1},              // 103
    {"ST_UNIT_TYPE_SUIT_SCOUT_0", 204, "tsco1", 0x8, 156, -1, -1, -1},                     // 104
    {"ST_UNIT_TYPE_SUIT_SCOUT_0_FEM", 204, "tsco1", 0x8, 156, -1, -1, -1},                 // 105
    {"ST_UNIT_TYPE_SUIT_SCOUT_1", 204, "tsco2", 0x5, 165, -1, -1, -1},                     // 106
    {"ST_UNIT_TYPE_SUIT_SCOUT_1_FEM", 204, "tsco2", 0x5, 165, -1, -1, -1},                 // 107
    {"ST_UNIT_TYPE_SUIT_SCOUT_2", 204, "tsco3", 0x7, 167, -1, -1, -1},                     // 108
    {"ST_UNIT_TYPE_SUIT_SCOUT_2_FEM", 204, "tsco3", 0x7, 167, -1, -1, -1},                 // 109
    {"ST_UNIT_TYPE_TERRAN_CIVILIAN", 229, "tcivil1", 0x1, -1, -1, -1, -1},                 // 110
    {"ST_UNIT_TYPE_TERRAN_CIVILIAN_FEM", 229, "tcivil1", 0x1, -1, -1, -1, -1},             // 111
    {"ST_UNIT_TYPE_TERRAN_CIVILIAN2", 229, "tcivil2", 0x1, -1, -1, -1, -1},                // 112
    {"ST_UNIT_TYPE_TERRAN_CIVILIAN2_FEM", 229, "tcivil2", 0x1, -1, -1, -1, -1},            // 113
    {"ST_UNIT_TYPE_TERRAN_CIVILIAN3", 229, "tcivil3", 0x1, -1, -1, -1, -1},                // 114
    {"ST_UNIT_TYPE_TERRAN_CIVILIAN3_FEM", 229, "tcivil3", 0x1, -1, -1, -1, -1},            // 115
    {"ST_UNIT_TYPE_TERRAN_COMBATENG", 213, "tengin", 0x1, -1, -1, 208, -1},                // 116
    {"ST_UNIT_TYPE_TERRAN_COMBATENG_FEM", 213, "tengin", 0x1, -1, -1, 208, -1},            // 117
    {"ST_UNIT_TYPE_TERRAN_COMMS", 200, "", 0x1, -1, -1, -1, -1},                           // 118
    {"ST_UNIT_TYPE_TERRAN_COMMS_FEM", 200, "", 0x1, -1, -1, -1, -1},                       // 119
    {"ST_UNIT_TYPE_TERRAN_MEDIC", 200, "tmedic", 0x7, 167, -1, 208, 208},                  // 120
    {"ST_UNIT_TYPE_TERRAN_MEDIC_FEM", 200, "tmedic", 0x7, 167, -1, 208, 208},              // 121
    {"ST_UNIT_TYPE_TERRAN_MI_0", 200, "tcap", 0x7, 190, -1, -1, -1},                       // 122
    {"ST_UNIT_TYPE_TERRAN_MI_0_FEM", 200, "tcap", 0x7, 167, -1, -1, -1},                   // 123
    {"ST_UNIT_TYPE_TERRAN_MIST", 201, "tmist", 0x1, 192, -1, -1, -1},                      // 124
    {"ST_UNIT_TYPE_TERRAN_MIST_FEM", 201, "tmist", 0x1, 192, -1, -1, -1},                  // 125
    {"ST_UNIT_TYPE_TERRAN_PSYCHIC", 205, "tpsyker", 0x1, 167, -1, 208, -1},                // 126
    {"ST_UNIT_TYPE_TERRAN_PSYCHIC_FEM", 205, "tpsyker", 0x1, 167, -1, 208, -1},            // 127
    {"ST_UNIT_TYPE_TERRAN_MI_BISHOP", 200, "tbishop2", 0x5, 178, -1, -1, -1},              // 128
    {"ST_UNIT_TYPE_TERRAN_MI_SGT_PEATREE", 231, "", 0x1, -1, -1, -1, -1},                  // 129
    {"ST_UNIT_TYPE_TERRAN_MI_COL_SCHMIDT", 230, "", 0x1, -1, -1, -1, -1},                  // 130
    {"ST_UNIT_TYPE_TERRAN_MI_C2M5_VOLUNTEER", 232, "", 0x1, -1, -1, -1, -1},               // 131
    {"ST_UNIT_TYPE_TERRAN_MI_COL_CHENG", 205, "tpsyker", 0x1, 168, -1, -1, -1},            // 132
    {"ST_UNIT_TYPE_TERRAN_MI_MAJOR_MUNROE", 229, "tmunro", 0x1, -1, -1, -1, -1},           // 133
    {"ST_UNIT_TYPE_TERRAN_MI_ENSIGN_DESILVA", 200, "tensigndesil", 0x1, 190, -1, -1, -1},  // 134
    {"ST_UNIT_TYPE_TERRAN_ZOMBIE_ACTIVE", 200, "tzombiea", 0x5, 190, -1, -1, -1},          // 135
    {"ST_UNIT_TYPE_TERRAN_ZOMBIE_ACTIVE_FEM", 200, "tzombiea", 0x5, 167, -1, -1, -1},      // 136
    {"ST_UNIT_TYPE_TERRAN_ZOMBIE", 200, "tzombie", 0x5, -1, -1, -1, -1},                   // 137
    {"ST_UNIT_TYPE_TERRAN_ZOMBIE_FEM", 200, "tzombie", 0x5, -1, -1, -1, -1},               // 138
    {"ST_UNIT_TYPE_TERRAN_CAMERAMAN", 229, "tcamera", 0x0, -1, -1, -1, -1},                // 139
    {"ST_UNIT_TYPE_TERRAN_SCIENTIST", 229, "tscien", 0x0, -1, -1, -1, -1},                 // 140
    {"ST_UNIT_TYPE_TERRAN_SCIENTIST_FEM", 229, "tscien", 0x0, -1, -1, -1, -1},             // 141
    {"ST_UNIT_TYPE_TERRAN_CHILD", 229, "tchild1", 0x0, -1, -1, -1, -1},                    // 142
    {"ST_UNIT_TYPE_WEAPON_AIRSTRIKE", 238, "", 0x0, -1, -1, -1, -1},                       // 143
    {"ST_UNIT_TYPE_WEAPON_BUG_CLAW_CHAMELEON", 166, "", 0x0, -1, -1, -1, -1},              // 144
    {"ST_UNIT_TYPE_WEAPON_BUG_CLAW_HOPPER", 166, "", 0x0, -1, -1, -1, -1},                 // 145
    {"ST_UNIT_TYPE_WEAPON_BUG_CLAW_RHINO", 166, "", 0x0, -1, -1, -1, -1},                  // 146
    {"ST_UNIT_TYPE_WEAPON_BUG_CLAW_ROYALWARRIOR", 166, "", 0x0, -1, -1, -1, -1},           // 147
    {"ST_UNIT_TYPE_WEAPON_BUG_CLAW_WARRIOR", 166, "", 0x0, -1, -1, -1, -1},                // 148
    {"ST_UNIT_TYPE_WEAPON_BUG_POUNCE_ROYALWARRIOR", 0, "", 0x0, -1, -1, -1, -1},           // 149
    {"ST_UNIT_TYPE_WEAPON_BUG_RHINOCHARGE", 167, "", 0x0, -1, -1, -1, -1},                 // 150
    {"ST_UNIT_TYPE_WEAPON_BUGEXPLODE", 168, "", 0x0, -1, -1, -1, -1},                      // 151
    {"ST_UNIT_TYPE_WEAPON_BUGFART", 169, "", 0x0, -1, -1, -1, -1},                         // 152
    {"ST_UNIT_TYPE_WEAPON_BUGPLASMA", 172, "", 0x0, -1, -1, -1, -1},                       // 153
    {"ST_UNIT_TYPE_WEAPON_BUGSPARK", 170, "", 0x0, -1, -1, -1, -1},                        // 154
    {"ST_UNIT_TYPE_WEAPON_BUGSPIT_0", 171, "", 0x0, -1, -1, -1, -1},                       // 155
    {"ST_UNIT_TYPE_WEAPON_CHAINCANNON_0", 158, "wcc", 0xc, -1, -1, -1, -1},                // 156
    {"ST_UNIT_TYPE_WEAPON_CHAINCANNON_1", 158, "wcc", 0xc, -1, -1, -1, -1},                // 157
    {"ST_UNIT_TYPE_WEAPON_FLAME_0", 162, "wf", 0x1, -1, -1, -1, -1},                       // 158
    {"ST_UNIT_TYPE_WEAPON_FLAME_1", 162, "wf", 0xc, -1, -1, -1, -1},                       // 159
    {"ST_UNIT_TYPE_WEAPON_GRENADE_0", 155, "wgg", 0x1, -1, -1, -1, -1},                    // 160
    {"ST_UNIT_TYPE_WEAPON_GRENADE_1", 155, "wgg", 0x1, -1, -1, -1, -1},                    // 161
    {"ST_UNIT_TYPE_WEAPON_GUNTOWER", 0, "", 0x0, -1, -1, -1, -1},                          // 162
    {"ST_UNIT_TYPE_WEAPON_LARVALSPIT_0", 165, "", 0x0, -1, -1, -1, -1},                    // 163
    {"ST_UNIT_TYPE_WEAPON_LARVALSPIT_1", 165, "", 0x0, -1, -1, -1, -1},                    // 164
    {"ST_UNIT_TYPE_WEAPON_LIGHTCANNON_0", 157, "wlc", 0x4, -1, -1, -1, -1},                // 165
    {"ST_UNIT_TYPE_WEAPON_LIGHTCANNON_1", 157, "wlc", 0xc, -1, -1, -1, -1},                // 166
    {"ST_UNIT_TYPE_WEAPON_LIGHTRIFLE_0", 156, "wlr", 0x1, -1, -1, -1, -1},                 // 167
    {"ST_UNIT_TYPE_WEAPON_LIGHTRIFLE_1", 156, "wlr", 0x1, -1, -1, -1, -1},                 // 168
    {"ST_UNIT_TYPE_WEAPON_MINE", 220, "", 0x0, -1, -1, -1, -1},                            // 169
    {"ST_UNIT_TYPE_WEAPON_MISSILE_0", 154, "wm", 0xa, -1, -1, -1, -1},                     // 170
    {"ST_UNIT_TYPE_WEAPON_MISSILE_1", 154, "wm", 0xa, -1, -1, -1, -1},                     // 171
    {"ST_UNIT_TYPE_WEAPON_NUKEMISSILE_0", 154, "wnm", 0x2, -1, -1, -1, -1},                // 172
    {"ST_UNIT_TYPE_WEAPON_NUKEMISSILE_1", 154, "wnm", 0x2, -1, -1, -1, -1},                // 173
    {"ST_UNIT_TYPE_WEAPON_PHEROMONE_0", 0, "", 0x0, -1, -1, -1, -1},                       // 174
    {"ST_UNIT_TYPE_WEAPON_PHEROMONE_1", 0, "", 0x0, -1, -1, -1, -1},                       // 175
    {"ST_UNIT_TYPE_WEAPON_PLASMACANNON_0", 159, "wpc", 0x8, -1, -1, -1, -1},               // 176
    {"ST_UNIT_TYPE_WEAPON_PLASMACANNON_1", 159, "wpc", 0x8, -1, -1, -1, -1},               // 177
    {"ST_UNIT_TYPE_WEAPON_PLASMAGUN_0", 218, "wp", 0x1, -1, -1, -1, -1},                   // 178
    {"ST_UNIT_TYPE_WEAPON_PLASMAGUN_1", 218, "wp", 0x1, -1, -1, -1, -1},                   // 179
    {"ST_UNIT_TYPE_WEAPON_PSYCHIC_CONTROL_ARACHNID", 0, "", 0x0, -1, -1, -1, -1},          // 180
    {"ST_UNIT_TYPE_WEAPON_PSYCHIC_CONTROL_TERRAN", 0, "", 0x0, -1, -1, -1, -1},            // 181
    {"ST_UNIT_TYPE_WEAPON_PSYCHIC_PSYCHOKINESIS", 219, "", 0x0, -1, -1, -1, -1},           // 182
    {"ST_UNIT_TYPE_WEAPON_PSYCHIC_SIGHT_0", 0, "", 0x0, -1, -1, -1, -1},                   // 183
    {"ST_UNIT_TYPE_WEAPON_PSYCHIC_SIGHT_1", 0, "", 0x0, -1, -1, -1, -1},                   // 184
    {"ST_UNIT_TYPE_WEAPON_REVOLVER", 161, "wrevolver", 0x1, -1, -1, -1, -1},               // 185
    {"ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0", 216, "wsc", 0x1, -1, -1, -1, -1},            // 186
    {"ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_1", 216, "wsc", 0xc, -1, -1, -1, -1},            // 187
    {"ST_UNIT_TYPE_WEAPON_SHOTGUN_0", 237, "ws", 0x1, -1, -1, -1, -1},                     // 188
    {"ST_UNIT_TYPE_WEAPON_SHOTGUN_1", 237, "ws", 0x1, -1, -1, -1, -1},                     // 189
    {"ST_UNIT_TYPE_WEAPON_SMARTRIFLE_0", 160, "wsr", 0x1, -1, -1, -1, -1},                 // 190
    {"ST_UNIT_TYPE_WEAPON_SMARTRIFLE_1", 160, "wsr", 0x1, -1, -1, -1, -1},                 // 191
    {"ST_UNIT_TYPE_WEAPON_SNIPER", 236, "wsniper", 0x1, -1, -1, -1, -1},                   // 192
    {"ST_UNIT_TYPE_WEAPON_TANKERFLAME", 164, "", 0x0, -1, -1, -1, -1},                     // 193
    {"ST_UNIT_TYPE_WEAPON_CLASS1DOUBLE", 212, "", 0x0, -1, -1, -1, -1},                    // 194
    {"ST_UNIT_TYPE_TECH_NERVEGAS", 227, "", 0x0, -1, -1, -1, -1},                          // 195
    {"ST_UNIT_TYPE_TECH_NOVABOMB", 228, "", 0x0, -1, -1, -1, -1},                          // 196
    {"ST_UNIT_TYPE_WEAPON_MICROROCKETS", 234, "", 0x0, -1, -1, -1, -1},                    // 197
    {"ST_UNIT_TYPE_WEAPON_TWIN50", 240, "", 0x0, -1, -1, -1, -1},                          // 198
    {"ST_UNIT_TYPE_WEAPON_TWIN80", 240, "", 0x0, -1, -1, -1, -1},                          // 199
    {"ST_UNIT_TYPE_WEAPON_ENGSHOCK", 163, "", 0x0, -1, -1, -1, -1},                        // 200
    {"ST_UNIT_TYPE_VEHICLE_TRANSPORT", 215, "", 0x0, -1, -1, -1, -1},                      // 201
    {"ST_UNIT_TYPE_SCOUT_CAM", 245, "", 0x0, -1, -1, -1, -1},                              // 202
    {"ST_UNIT_TYPE_TECH_COMBAT_HARNESS", 246, "", 0x0, -1, -1, -1, -1},                    // 203
    {"ST_UNIT_TYPE_TECH_TARGETING_SYSTEM_1", 0, "", 0x0, -1, -1, -1, -1},                  // 204
    {"ST_UNIT_TYPE_TECH_TARGETING_SYSTEM_2", 0, "", 0x0, -1, -1, -1, -1},                  // 205
    {"ST_UNIT_TYPE_TECH_FIELD_BINOCULARS_1", 0, "", 0x0, -1, -1, -1, -1},                  // 206
    {"ST_UNIT_TYPE_TECH_FIELD_BINOCULARS_2", 0, "", 0x0, -1, -1, -1, -1},                  // 207
    {"ST_UNIT_TYPE_TECH_COMBAT_BOOSTER_1", 0, "", 0x0, -1, -1, -1, -1},                    // 208
    {"ST_UNIT_TYPE_TECH_COMBAT_BOOSTER_2", 0, "", 0x0, -1, -1, -1, -1},                    // 209
    {"ST_UNIT_TYPE_AMMO_SNIPER_BULLET", 180, "", 0x0, -1, -1, -1, -1},                     // 210
    {"ST_UNIT_TYPE_TERRAN_MI_CHAPLIN", 200, "tcap", 0x7, 190, -1, -1, -1},                 // 211
    {"ST_UNIT_TYPE_TERRAN_MI_NIXEN", 200, "tcap", 0x7, 190, -1, -1, -1},                   // 212
    {"ST_UNIT_TYPE_TERRAN_MI_OWEN", 200, "tcap", 0x7, 190, -1, -1, -1},                    // 213
}};

}  // namespace

std::span<const TypeEntry> type_table() {
    return kTypes;
}

}  // namespace restta::game::units
