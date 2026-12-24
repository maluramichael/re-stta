// Effekttabelle 0x597c78, Einträge 0 bis 396: Front End, Einsätze und Sprecherprofile (Aufbau, Quelle und Prüfung in
// audio/sound_tables.cpp).
#include "audio/sound_effect_parts.h"

namespace restta::audio {

const std::array<EffectDef, kMissionEffectCount> mission_effects = {{
    {"SOUND/Effects/FrontEnd/C1M1abriefing.wav", 0x2000, 0x0},                // 0
    {"SOUND/Effects/FrontEnd/C1M1adebriefing.wav", 0x2000, 0x0},              // 1
    {"SOUND/Effects/FrontEnd/C1M1bbriefing.wav", 0x2000, 0x0},                // 2
    {"SOUND/Effects/FrontEnd/C1M1bdebriefing.wav", 0x2000, 0x0},              // 3
    {"SOUND/Effects/FrontEnd/C1M1cbriefing.wav", 0x2000, 0x0},                // 4
    {"SOUND/Effects/FrontEnd/C1M1cdebriefing.wav", 0x2000, 0x0},              // 5
    {"SOUND/Effects/FrontEnd/C1M1dbriefing.wav", 0x2000, 0x0},                // 6
    {"SOUND/Effects/FrontEnd/C1M1ddebriefing.wav", 0x2000, 0x0},              // 7
    {"SOUND/Effects/FrontEnd/C1M2Briefing.wav", 0x2000, 0x0},                 // 8
    {"SOUND/Effects/FrontEnd/C1M2Briefing.wav", 0x2000, 0x0},                 // 9
    {"SOUND/Effects/FrontEnd/C1M2Briefing.wav", 0x2000, 0x0},                 // 10
    {"SOUND/Effects/FrontEnd/C1M2DeBriefing.wav", 0x2000, 0x0},               // 11
    {"SOUND/Effects/FrontEnd/C1M3Briefing.wav", 0x2000, 0x0},                 // 12
    {"SOUND/Effects/FrontEnd/C1M3DeBriefing.wav", 0x2000, 0x0},               // 13
    {"SOUND/Effects/FrontEnd/C1M4Briefing.wav", 0x2000, 0x0},                 // 14
    {"SOUND/Effects/FrontEnd/C1M4DeBriefing.wav", 0x2000, 0x0},               // 15
    {"SOUND/Effects/FrontEnd/C1M5Briefing.wav", 0x2000, 0x0},                 // 16
    {"SOUND/Effects/FrontEnd/C1M5DeBriefing.wav", 0x2000, 0x0},               // 17
    {"SOUND/Effects/FrontEnd/C1M6Briefing.wav", 0x2000, 0x0},                 // 18
    {"SOUND/Effects/FrontEnd/C1M6DeBriefing.wav", 0x2000, 0x0},               // 19
    {"SOUND/Effects/FrontEnd/C1M7Briefing.wav", 0x2000, 0x0},                 // 20
    {"SOUND/Effects/FrontEnd/C1M7DeBriefing.wav", 0x2000, 0x0},               // 21
    {"SOUND/Effects/FrontEnd/C2M1Briefing.wav", 0x2000, 0x0},                 // 22
    {"SOUND/Effects/FrontEnd/C2M1DeBriefing.wav", 0x2000, 0x0},               // 23
    {"SOUND/Effects/FrontEnd/C2M2Briefing.wav", 0x2000, 0x0},                 // 24
    {"SOUND/Effects/FrontEnd/C2M2DeBriefing.wav", 0x2000, 0x0},               // 25
    {"SOUND/Effects/FrontEnd/C2M3Briefing.wav", 0x2000, 0x0},                 // 26
    {"SOUND/Effects/FrontEnd/C2M3DeBriefing.wav", 0x2000, 0x0},               // 27
    {"SOUND/Effects/FrontEnd/C2M4Briefing.wav", 0x2000, 0x0},                 // 28
    {"SOUND/Effects/FrontEnd/C2M4DeBriefing.wav", 0x2000, 0x0},               // 29
    {"SOUND/Effects/FrontEnd/C2M5Briefing.wav", 0x2000, 0x0},                 // 30
    {"SOUND/Effects/FrontEnd/C2M5DeBriefing.wav", 0x2000, 0x0},               // 31
    {"SOUND/Effects/FrontEnd/C2M6Briefing.wav", 0x2000, 0x0},                 // 32
    {"SOUND/Effects/FrontEnd/C2M6DeBrief.wav", 0x2000, 0x0},                  // 33
    {"SOUND/Effects/FrontEnd/C2M7Breifing.wav", 0x2000, 0x0},                 // 34
    {"SOUND/Effects/FrontEnd/C2M7DeBriefing.wav", 0x2000, 0x0},               // 35
    {"SOUND/Effects/FrontEnd/C3M1 Briefing.wav", 0x2000, 0x0},                // 36
    {"SOUND/Effects/FrontEnd/C3M1 DeBriefing.wav", 0x2000, 0x0},              // 37
    {"SOUND/Effects/FrontEnd/C3M2 Briefing.wav", 0x2000, 0x0},                // 38
    {"SOUND/Effects/FrontEnd/C3M2 DeBriefing.wav", 0x2000, 0x0},              // 39
    {"SOUND/Effects/FrontEnd/C3M3 Briefing.wav", 0x2000, 0x0},                // 40
    {"SOUND/Effects/FrontEnd/C3M3 DeBriefing.wav", 0x2000, 0x0},              // 41
    {"SOUND/Effects/FrontEnd/C3M4 Briefing.wav", 0x2000, 0x0},                // 42
    {"SOUND/Effects/FrontEnd/C3M4 DeBriefing.wav", 0x2000, 0x0},              // 43
    {"SOUND/Effects/FrontEnd/C3M5 Briefing.wav", 0x2000, 0x0},                // 44
    {"SOUND/Effects/FrontEnd/C3M5 DeBriefing.wav", 0x2000, 0x0},              // 45
    {"SOUND/Effects/FrontEnd/C3M6 Briefing.wav", 0x2000, 0x0},                // 46
    {"SOUND/Effects/FrontEnd/C3M6 DeBriefing.wav", 0x2000, 0x0},              // 47
    {"SOUND/Effects/FrontEnd/C3M7 Briefing.wav", 0x2000, 0x0},                // 48
    {"SOUND/Effects/FrontEnd/C3M7 DeBriefing.wav", 0x2000, 0x0},              // 49
    {"SOUND/Effects/FrontEnd/endgame.wav", 0x2000, 0x0},                      // 50
    {"SOUND/Effects/FrontEnd/endgame.wav", 0x2000, 0x0},                      // 51
    {"Sound/Effects/FrontEnd/Click 1.wav", 0x2000, 0x8},                      // 52
    {"Sound/Effects/FrontEnd/Click 2.wav", 0x2000, 0x8},                      // 53
    {"Sound/Effects/FrontEnd/Bleep6.wav", 0x2000, 0x4},                       // 54
    {"Sound/Effects/FrontEnd/Beep2.wav", 0x2000, 0x8},                        // 55
    {"Sound/Effects/FrontEnd/Beep7.wav", 0x2000, 0x8},                        // 56
    {"Sound/Effects/FrontEnd/Bleep4.wav", 0x2000, 0x8},                       // 57
    {"Sound/Effects/FrontEnd/Bleep2.wav", 0x2000, 0x8},                       // 58
    {"Sound/Effects/FrontEnd/Beep6.wav", 0x2000, 0xc},                        // 59
    {"Sound/Effects/FrontEnd/Invalid click2.wav", 0x2000, 0x8},               // 60
    {"Sound/Effects/FrontEnd/medal.wav", 0x2000, 0x8},                        // 61
    {"Sound/Profiles/generic male/event03b.wav", 0x2000, 0x8},                // 62
    {"Sound/Effects/Weapons/firecs1.wav", 0x2000, 0x8},                       // 63
    {"Sound/Effects/Troopers/medheal.wav", 0x2000, 0x8},                      // 64
    {"Sound/Missions/c1m1/C1m1as1.wav", 0x2000, 0x4000020},                   // 65
    {"Sound/Missions/c1m1/C1m1as2.wav", 0x2000, 0x4000020},                   // 66
    {"Sound/Missions/c1m1/C1m1as3.wav", 0x2000, 0x4000020},                   // 67
    {"Sound/Missions/c1m1/C1m1as4.wav", 0x2000, 0x4000020},                   // 68
    {"Sound/Missions/c1m1/C1m1as5.wav", 0x2000, 0x4000020},                   // 69
    {"Sound/Missions/c1m1/C1m1as6.wav", 0x2000, 0x4000020},                   // 70
    {"Sound/Missions/c1m1/C1m1as7.wav", 0x2000, 0x4000020},                   // 71
    {"Sound/Missions/c1m1/C1m1as8.wav", 0x2000, 0x4000020},                   // 72
    {"Sound/Missions/c1m1/C1m1as9.wav", 0x2000, 0x4000020},                   // 73
    {"Sound/Missions/c1m1/C1m1as10.wav", 0x2000, 0x4000020},                  // 74
    {"Sound/Missions/c1m1/C1m1as11.wav", 0x2000, 0x4000020},                  // 75
    {"Sound/Missions/c1m1/C1m1as12.wav", 0x2000, 0x4000020},                  // 76
    {"Sound/Missions/c1m1/C1m1as13.wav", 0x2000, 0x4000020},                  // 77
    {"Sound/Missions/c1m1/C1m1as14.wav", 0x2000, 0x4000020},                  // 78
    {"Sound/Missions/c1m1/C1m1bs1.wav", 0x2000, 0x8000020},                   // 79
    {"Sound/Missions/c1m1/C1m1bs2.wav", 0x2000, 0x8000020},                   // 80
    {"Sound/Missions/c1m1/C1m1bs3.wav", 0x2000, 0x8000020},                   // 81
    {"Sound/Missions/c1m1/C1m1bs4.wav", 0x2000, 0x8000020},                   // 82
    {"Sound/Missions/c1m1/C1m1bs5.wav", 0x2000, 0x8000020},                   // 83
    {"Sound/Missions/c1m1/C1m1bs6.wav", 0x2000, 0x8000020},                   // 84
    {"Sound/Missions/c1m1/C1m1bs7.wav", 0x2000, 0x8000020},                   // 85
    {"Sound/Missions/c1m1/C1m1bs8.wav", 0x2000, 0x8000020},                   // 86
    {"Sound/Missions/c1m1/C1m1bs9.wav", 0x2000, 0x8000020},                   // 87
    {"Sound/Missions/c1m1/C1m1bs10.wav", 0x2000, 0x8000020},                  // 88
    {"Sound/Missions/c1m1/C1m1bs11.wav", 0x2000, 0x8000020},                  // 89
    {"Sound/Missions/c1m1/C1m1bs12.wav", 0x2000, 0x8000020},                  // 90
    {"Sound/Missions/c1m1/C1m1bs13.wav", 0x2000, 0x8000020},                  // 91
    {"Sound/Missions/c1m1/C1m1cs1.wav", 0x2000, 0x10000020},                  // 92
    {"Sound/Missions/c1m1/C1m1cs2.wav", 0x2000, 0x10000020},                  // 93
    {"Sound/Missions/c1m1/C1m1cs3.wav", 0x2000, 0x10000020},                  // 94
    {"Sound/Missions/c1m1/C1m1cs4.wav", 0x2000, 0x10000020},                  // 95
    {"Sound/Missions/c1m1/C1m1cs5.wav", 0x2000, 0x10000020},                  // 96
    {"Sound/Missions/c1m1/C1m1cs6.wav", 0x2000, 0x10000020},                  // 97
    {"Sound/Missions/c1m1/C1m1cs7.wav", 0x2000, 0x10000020},                  // 98
    {"Sound/Missions/c1m1/C1m1cs8.wav", 0x2000, 0x10000020},                  // 99
    {"Sound/Missions/c1m1/C1m1cs9.wav", 0x2000, 0x10000020},                  // 100
    {"Sound/Missions/c1m1/C1m1cs10.wav", 0x2000, 0x10000020},                 // 101
    {"Sound/Missions/c1m1/C1m1cs11.wav", 0x2000, 0x10000020},                 // 102
    {"Sound/Missions/c1m1/C1m1ds1.wav", 0x2000, 0x20000020},                  // 103
    {"Sound/Missions/c1m1/C1m1ds2.wav", 0x2000, 0x20000020},                  // 104
    {"Sound/Missions/c1m1/C1m1ds3.wav", 0x2000, 0x20000020},                  // 105
    {"Sound/Missions/c1m1/C1m1ds4.wav", 0x2000, 0x20000020},                  // 106
    {"Sound/Missions/c1m1/C1m1ds5.wav", 0x2000, 0x20000020},                  // 107
    {"Sound/Missions/c1m1/C1m1ds6.wav", 0x2000, 0x20000020},                  // 108
    {"Sound/Missions/c1m1/C1m1ds7.wav", 0x2000, 0x20000020},                  // 109
    {"Sound/Missions/c1m1/C1m1ds8.wav", 0x2000, 0x20000020},                  // 110
    {"Sound/Missions/c1m1/C1m1ds9.wav", 0x2000, 0x20000020},                  // 111
    {"Sound/Missions/c1m1/C1m1ds10.wav", 0x2000, 0x20000020},                 // 112
    {"Sound/Missions/c1m1/C1m1ds11.wav", 0x2000, 0x20000020},                 // 113
    {"Sound/Missions/c1m1/C1m1ds12.wav", 0x2000, 0x20000020},                 // 114
    {"Sound/Missions/c1m1/C1m1ds13.wav", 0x2000, 0x20000020},                 // 115
    {"Sound/Missions/c1m1/C1m1ds14.wav", 0x2000, 0x20000020},                 // 116
    {"Sound/Missions/c1m1/C1m1ds15.wav", 0x2000, 0x20000020},                 // 117
    {"Sound/Missions/c1m1/C1m1ds16.wav", 0x2000, 0x20000020},                 // 118
    {"Sound/Missions/c1m1/C1m1ds17.wav", 0x2000, 0x20000020},                 // 119
    {"Sound/Missions/c1m2/C1M2 ss1.wav", 0x2000, 0x60},                       // 120
    {"Sound/Missions/c1m2/C1M2 ss4.wav", 0x2000, 0x60},                       // 121
    {"Sound/Missions/c1m2/C1M2 ss6.wav", 0x2000, 0x60},                       // 122
    {"Sound/Missions/c1m2/C1M2 ss7a.wav", 0x2000, 0x60},                      // 123
    {"Sound/Missions/c1m2/C1M2 ss7b.wav", 0x2000, 0x60},                      // 124
    {"Sound/Missions/c1m2/C1M2drop.wav", 0x2000, 0x60},                       // 125
    {"Sound/Missions/c1m2/C1M2 ss8.wav", 0x2000, 0x60},                       // 126
    {"Sound/Effects/SS Sounds/C1m2 ss4 music.wav", 0x2000, 0x40},             // 127
    {"Sound/Missions/c1m3/C1m3 ss1a.wav", 0x2000, 0xa0},                      // 128
    {"Sound/Missions/c1m3/C1m3 ss1b.wav", 0x2000, 0xa0},                      // 129
    {"Sound/Missions/c1m3/C1m3 ss2.wav", 0x2000, 0xa0},                       // 130
    {"Sound/Missions/c1m3/C1m3 ss3.wav", 0x2000, 0xa0},                       // 131
    {"Sound/Missions/c1m3/C1m3 ss4.wav", 0x2000, 0xa0},                       // 132
    {"Sound/Missions/c1m3/C1m3 ss5M.wav", 0x1000, 0xa0},                      // 133
    {"Sound/Missions/c1m3/C1m3 ss5F.wav", 0x1000, 0xa0},                      // 134
    {"Sound/Missions/c1m3/C1m3opening.wav", 0x1002, 0x3f80080},               // 135
    {"Sound/Missions/c1m4/C1m4s1.wav", 0x2000, 0x120},                        // 136
    {"Sound/Missions/c1m4/C1m4s2.wav", 0x2000, 0x120},                        // 137
    {"Sound/Missions/c1m4/C1m4s3.wav", 0x2000, 0x120},                        // 138
    {"Sound/Missions/c1m4/C1m4s3.wav", 0x2000, 0x120},                        // 139
    {"Sound/Missions/c1m4/C1m4s6.wav", 0x2000, 0x120},                        // 140
    {"Sound/Missions/c1m4/C1m4s6.wav", 0x2000, 0x120},                        // 141
    {"Sound/Effects/Structures/aracpenopr.wav", 0x1002, 0x100},               // 142
    {"Sound/Missions/c1m5/C1m5s1.wav", 0x2000, 0x220},                        // 143
    {"Sound/Missions/c1m5/C1m5s2.wav", 0x2000, 0x220},                        // 144
    {"Sound/Missions/c1m5/C1m5s4.wav", 0x2000, 0x220},                        // 145
    {"Sound/Missions/c1m5/C1m5s4a.wav", 0x2000, 0x220},                       // 146
    {"Sound/Missions/c1m5/C1m5s6.wav", 0x2000, 0x220},                        // 147
    {"Sound/Effects/SS Sounds/C1M5 flare.wav", 0x1000, 0x200},                // 148
    {"Sound/Effects/STRUCTURES/watconopr.wav", 0x1002, 0x200},                // 149
    {"Sound/Missions/c1m6/C1m6s1.wav", 0x2000, 0x420},                        // 150
    {"Sound/Missions/c1m6/C1m6s4.wav", 0x2000, 0x420},                        // 151
    {"Sound/Missions/c1m6/C1m6s5.wav", 0x2000, 0x420},                        // 152
    {"Sound/Missions/c1m6/C1m6s6.wav", 0x2000, 0x420},                        // 153
    {"Sound/Missions/c1m6/C1m6s7.wav", 0x2000, 0x420},                        // 154
    {"Sound/Missions/c1m6/C1m6s8.wav", 0x2000, 0x420},                        // 155
    {"Sound/Missions/c1m6/C1m6s9.wav", 0x2000, 0x420},                        // 156
    {"Sound/Missions/c1m6/C1m6s10.wav", 0x2000, 0x420},                       // 157
    {"Sound/Effects/SS Sounds/C1M6 Droppod bangs.wav", 0x1002, 0x400},        // 158
    {"Sound/Effects/SS Sounds/C1m6 ss2 Music.wav", 0x2000, 0x400},            // 159
    {"Sound/Missions/c1m7/C1m7s1.wav", 0x2000, 0x820},                        // 160
    {"Sound/Missions/c1m7/C1m7s2.wav", 0x2000, 0x820},                        // 161
    {"Sound/Missions/c1m7/C1m7s4.wav", 0x2000, 0x820},                        // 162
    {"Sound/Missions/c1m7/C1m7s6.wav", 0x2000, 0x820},                        // 163
    {"Sound/Missions/c1m7/C1m7s7.wav", 0x2000, 0x820},                        // 164
    {"Sound/Missions/c1m7/C1m7s7b.wav", 0x2000, 0x820},                       // 165
    {"Sound/Missions/c1m7/C1m7s8.wav", 0x2000, 0x820},                        // 166
    {"Sound/Missions/c1m7/C1m7s9.wav", 0x2000, 0x820},                        // 167
    {"Sound/Effects/SS Sounds/C1M7crash.wav", 0x2000, 0x800},                 // 168
    {"Sound/Effects/SS Sounds/C1m7tunnel.wav", 0x2000, 0x800},                // 169
    {"Sound/Missions/c2m1/C2m1s1.wav", 0x2000, 0x1020},                       // 170
    {"Sound/Missions/c2m1/C2m1s2.wav", 0x2000, 0x1020},                       // 171
    {"Sound/Missions/c2m1/C2m1s3.wav", 0x2000, 0x1020},                       // 172
    {"Sound/Missions/c2m1/C2m1s3b.wav", 0x2000, 0x1020},                      // 173
    {"Sound/Missions/c2m1/C2m1s3c.wav", 0x2000, 0x1020},                      // 174
    {"Sound/Missions/c2m1/C2m1s4.wav", 0x2000, 0x1020},                       // 175
    {"Sound/Missions/c2m1/C2m1s4b.wav", 0x2000, 0x1020},                      // 176
    {"Sound/Effects/Structures/pgateop.wav", 0x1000, 0x1000},                 // 177
    {"Sound/Effects/Structures/pgatecl.wav", 0x1000, 0x1000},                 // 178
    {"Sound/Effects/Structures/bigsplash1.wav", 0x1000, 0x1000},              // 179
    {"Sound/Effects/Structures/bigsplash2.wav", 0x1000, 0x1000},              // 180
    {"Sound/Missions/c2m2/C2m2s1.wav", 0x2000, 0x2020},                       // 181
    {"Sound/Missions/c2m2/C2m2s1b.wav", 0x2000, 0x2020},                      // 182
    {"Sound/Missions/c2m2/C2m2s1c.wav", 0x2000, 0x2020},                      // 183
    {"Sound/Missions/c2m2/C2m2s1d.wav", 0x2000, 0x2020},                      // 184
    {"Sound/Missions/c2m2/C2m2s1e.wav", 0x2000, 0x2020},                      // 185
    {"Sound/Missions/c2m2/C2m2s2.wav", 0x2000, 0x2020},                       // 186
    {"Sound/Missions/c2m2/C2m2s3.wav", 0x2000, 0x2020},                       // 187
    {"Sound/Missions/c2m2/C2m2s4.wav", 0x2000, 0x2020},                       // 188
    {"Sound/Missions/c2m2/C2m2s5.wav", 0x2000, 0x2020},                       // 189
    {"Sound/Missions/c2m2/C2m2s6.wav", 0x2000, 0x2020},                       // 190
    {"Sound/Missions/c2m2/C2m2s7.wav", 0x2000, 0x2020},                       // 191
    {"Sound/Missions/c2m2/C2m2s8.wav", 0x2000, 0x2020},                       // 192
    {"Sound/Missions/c2m2/C2m2s9.wav", 0x2000, 0x2020},                       // 193
    {"Sound/Effects/Structures/oildopr.wav", 0x1002, 0x2000},                 // 194
    {"Sound/Effects/Structures/bigfire.wav", 0x1002, 0x2000},                 // 195
    {"Sound/Missions/c2m3/C2m3s1a.wav", 0x2000, 0x4020},                      // 196
    {"Sound/Missions/c2m3/C2m3s1b.wav", 0x2000, 0x4020},                      // 197
    {"Sound/Missions/c2m3/C2m3s1c.wav", 0x2000, 0x4020},                      // 198
    {"Sound/Missions/c2m3/C2m3s2.wav", 0x2000, 0x4020},                       // 199
    {"Sound/Missions/c2m3/C2m3s3.wav", 0x2000, 0x4020},                       // 200
    {"Sound/Missions/c2m3/C2m3s4.wav", 0x2000, 0x4020},                       // 201
    {"Sound/Missions/c2m3/C2m3s5.wav", 0x2000, 0x4020},                       // 202
    {"Sound/Missions/c2m3/C2m3s6.wav", 0x2000, 0x4020},                       // 203
    {"Sound/Missions/c2m3/C2m3s7.wav", 0x2000, 0x4020},                       // 204
    {"Sound/Missions/c2m3/C2m3s8.wav", 0x2000, 0x4020},                       // 205
    {"Sound/Missions/c2m3/C2m3s9.wav", 0x2000, 0x4020},                       // 206
    {"Sound/Effects/Troopers/1bnlnd.wav", 0x2000, 0x4},                       // 207
    {"Sound/Effects/Structures/hpowsopr.wav", 0x1002, 0x120c000},             // 208
    {"Sound/Effects/Structures/hpowsoff.wav", 0x1000, 0x220c000},             // 209
    {"Sound/Effects/Structures/cldepon.wav", 0x1000, 0x4000},                 // 210
    {"Sound/Effects/Structures/cldepopr.wav", 0x1002, 0x4000},                // 211
    {"Sound/Effects/Structures/fungcnon.wav", 0x1000, 0x4000},                // 212
    {"Sound/Effects/Structures/fungcnopr.wav", 0x1002, 0x4000},               // 213
    {"Sound/Effects/Structures/powsttin.wav", 0x1000, 0x4000},                // 214
    {"Sound/Effects/Structures/powsttopr.wav", 0x1002, 0x4000},               // 215
    {"Sound/Profiles/generic/event12.wav", 0x1000, 0x4000},                   // 216
    {"Sound/Effects/SS SOUNDS/auto destruct 5 minutes.wav", 0x1000, 0x4000},  // 217
    {"Sound/Effects/SS SOUNDS/auto destruct 60 secs.wav", 0x1000, 0x4000},    // 218
    {"Sound/Missions/c2m4/C2m4s1.wav", 0x2000, 0x8020},                       // 219
    {"Sound/Missions/c2m4/C2m4s2.wav", 0x2000, 0x8020},                       // 220
    {"Sound/Missions/c2m4/C2m4s3.wav", 0x2000, 0x8020},                       // 221
    {"Sound/Missions/c2m4/C2m4s4.wav", 0x2000, 0x8020},                       // 222
    {"Sound/Missions/c2m4/C2m4s5.wav", 0x2000, 0x8020},                       // 223
    {"Sound/Missions/c2m4/C2m4s6a.wav", 0x2000, 0x8020},                      // 224
    {"Sound/Missions/c2m4/C2m4s6b.wav", 0x2000, 0x8020},                      // 225
    {"Sound/Missions/c2m4/C2m4s8.wav", 0x2000, 0x8020},                       // 226
    {"Sound/Missions/c2m4/C2m4s8b.wav", 0x2000, 0x8020},                      // 227
    {"Sound/Missions/c2m4/C2m4s9.wav", 0x2000, 0x8020},                       // 228
    {"Sound/Missions/c2m4/C2m4s9b.wav", 0x2000, 0x8020},                      // 229
    {"sound/profiles/generic characters/MM event05.wav", 0x2000, 0x8020},     // 230
    {"sound/profiles/generic characters/MM event06.wav", 0x2000, 0x8020},     // 231
    {"sound/profiles/generic characters/MM event05.wav", 0x2000, 0x8020},     // 232
    {"sound/profiles/generic characters/MM event06.wav", 0x2000, 0x8020},     // 233
    {"sound/profiles/generic characters/MM event07.wav", 0x2000, 0x8020},     // 234
    {"sound/profiles/generic characters/MM event08.wav", 0x2000, 0x8020},     // 235
    {"sound/profiles/generic characters/MM event09.wav", 0x2000, 0x8020},     // 236
    {"sound/profiles/generic characters/MM event10.wav", 0x2000, 0x8020},     // 237
    {"sound/profiles/generic characters/MM event11.wav", 0x2000, 0x8020},     // 238
    {"sound/profiles/generic characters/MM event12.wav", 0x2000, 0x8020},     // 239
    {"Sound/Effects/Structures/hygenon.wav", 0x1000, 0x8000},                 // 240
    {"Sound/Effects/Structures/hygenopr.wav", 0x1002, 0x8000},                // 241
    {"Sound/Effects/Troopers/powshlon.wav", 0x1000, 0x8000},                  // 242
    {"Sound/Effects/Troopers/powshlop.wav", 0x1002, 0x8000},                  // 243
    {"Sound/Effects/Troopers/powshlof.wav", 0x1000, 0x8000},                  // 244
    {"Sound/Effects/Structures/comsstopr.wav", 0x1000, 0x8000},               // 245
    {"Sound/Effects/Structures/comsstopr.wav", 0x1002, 0x8000},               // 246
    {"Sound/Missions/c2m5/C2m5s1.wav", 0x2000, 0x10020},                      // 247
    {"Sound/Missions/c2m5/C2m5s3.wav", 0x2000, 0x10020},                      // 248
    {"Sound/Missions/c2m5/C2m5s4.wav", 0x2000, 0x10020},                      // 249
    {"Sound/Missions/c2m5/C2m5s4b.wav", 0x2000, 0x10020},                     // 250
    {"Sound/Missions/c2m5/C2m5s4c.wav", 0x2000, 0x10020},                     // 251
    {"Sound/Missions/c2m5/C2m5s5.wav", 0x2000, 0x10020},                      // 252
    {"Sound/Missions/c2m5/C2m5s6.wav", 0x2000, 0x10020},                      // 253
    {"Sound/Missions/c2m5/C2m5s7.wav", 0x2000, 0x10020},                      // 254
    {"Sound/Missions/c2m5/C2m5s8.wav", 0x2000, 0x10020},                      // 255
    {"Sound/Missions/c2m5/C2m5s9.wav", 0x2000, 0x10020},                      // 256
    {"Sound/Missions/c2m5/C2m5s10.wav", 0x2000, 0x10020},                     // 257
    {"Sound/Effects/Structures/bridgexpld.wav", 0x1000, 0x10000},             // 258
    {"Sound/Profiles/generic/event12.wav", 0x1000, 0x10000},                  // 259
    {"Sound/Profiles/generic/event13.wav", 0x1000, 0x10000},                  // 260
    {"Sound/Missions/c2m3/C2m3s8.wav", 0x2000, 0x10000},                      // 261
    {"Sound/Missions/c2m6/C2m6s1.wav", 0x2000, 0x20020},                      // 262
    {"Sound/Missions/c2m6/C2m6s2.wav", 0x2000, 0x20020},                      // 263
    {"Sound/Missions/c2m6/C2m6s2b.wav", 0x2000, 0x20020},                     // 264
    {"Sound/Missions/c2m6/C2m6s2c.wav", 0x2000, 0x20020},                     // 265
    {"Sound/Missions/c2m6/C2m6s2d.wav", 0x2000, 0x20020},                     // 266
    {"Sound/Missions/c2m6/C2m6s3.wav", 0x2000, 0x20020},                      // 267
    {"Sound/Missions/c2m6/C2m6s3b.wav", 0x2000, 0x20020},                     // 268
    {"Sound/Missions/c2m6/C2m6s3c.wav", 0x2000, 0x20020},                     // 269
    {"Sound/Missions/c2m6/C2m6s4a.wav", 0x2000, 0x20020},                     // 270
    {"Sound/Missions/c2m6/C2m6s4b.wav", 0x2000, 0x20020},                     // 271
    {"Sound/Missions/c2m6/C2m6s5.wav", 0x2000, 0x20020},                      // 272
    {"Sound/Missions/c2m6/C2m6s5b.wav", 0x2000, 0x20020},                     // 273
    {"Sound/Missions/c2m6/C2m6s5c.wav", 0x2000, 0x20020},                     // 274
    {"Sound/Missions/c2m6/C2m6s5d.wav", 0x2000, 0x20020},                     // 275
    {"Sound/Missions/c2m6/C2m6s5e.wav", 0x2000, 0x20020},                     // 276
    {"Sound/Effects/Environments/volrumb.wav", 0x2000, 0x20000},              // 277
    {"Sound/Effects/Environments/volerpt.wav", 0x2000, 0x20000},              // 278
    {"Sound/Effects/Environments/equake.wav", 0x2000, 0x20000},               // 279
    {"Sound/Effects/Environments/rockimpct.wav", 0x1000, 0x20000},            // 280
    {"Sound/Effects/Structures/thermalloop.wav", 0x1002, 0x20000},            // 281
    {"Sound/Missions/c2m7/C2m7s1.wav", 0x2000, 0x40020},                      // 282
    {"Sound/Missions/c2m7/C2m7s1b.wav", 0x2000, 0x40020},                     // 283
    {"Sound/Missions/c2m7/C2m7s1c.wav", 0x2000, 0x40020},                     // 284
    {"Sound/Missions/c2m7/C2m7s1d.wav", 0x2000, 0x40020},                     // 285
    {"Sound/Missions/c2m7/C2m7s1e.wav", 0x2000, 0x40020},                     // 286
    {"Sound/Missions/c2m7/C2m7s1f.wav", 0x2000, 0x40020},                     // 287
    {"Sound/Missions/c2m7/C2m7s2.wav", 0x2000, 0x40020},                      // 288
    {"Sound/Missions/c2m7/C2m7s2b.wav", 0x2000, 0x40020},                     // 289
    {"Sound/Missions/c2m7/C2m7s2c.wav", 0x2000, 0x40020},                     // 290
    {"Sound/Missions/c2m7/C2m7s2d.wav", 0x2000, 0x40020},                     // 291
    {"Sound/Missions/c2m7/C2m7s2e.wav", 0x2000, 0x40020},                     // 292
    {"Sound/Missions/c2m7/C2m7s2e2.wav", 0x2000, 0x40020},                    // 293
    {"Sound/Missions/c2m7/C2m7s2f.wav", 0x2000, 0x40020},                     // 294
    {"Sound/Missions/c2m7/C2m7s2g.wav", 0x2000, 0x40020},                     // 295
    {"Sound/Missions/c2m7/C2m7s2h.wav", 0x2000, 0x40020},                     // 296
    {"Sound/Missions/c2m7/C2m7s3.wav", 0x2000, 0x40020},                      // 297
    {"Sound/Missions/c2m7/C2m7s4.wav", 0x2000, 0x40020},                      // 298
    {"Sound/Missions/c2m7/C2m7s7.wav", 0x2000, 0x40020},                      // 299
    {"Sound/Missions/c2m7/C2m7s7b.wav", 0x2000, 0x40020},                     // 300
    {"Sound/Missions/c2m7/C2m7s7c.wav", 0x2000, 0x40020},                     // 301
    {"Sound/Missions/c2m7/C2m7s7d.wav", 0x2000, 0x40020},                     // 302
    {"Sound/Missions/c2m7/C2m7s7e.wav", 0x2000, 0x40020},                     // 303
    {"Sound/Missions/c2m7/C2m7s8.wav", 0x2000, 0x40020},                      // 304
    {"Sound/Missions/c2m7/C2m7s8b.wav", 0x2000, 0x40020},                     // 305
    {"Sound/Missions/c2m7/C2m7s8c.wav", 0x2000, 0x40020},                     // 306
    {"Sound/Missions/c2m7/C2m7s8d.wav", 0x2000, 0x40020},                     // 307
    {"Sound/Missions/c2m7/C2m7s9.wav", 0x2000, 0x40020},                      // 308
    {"Sound/Missions/c2m7/C2m7s10.wav", 0x2000, 0x40020},                     // 309
    {"Sound/Missions/c2m7/C2m7s11a.wav", 0x2000, 0x40020},                    // 310
    {"Sound/Missions/c2m7/C2m7s11b.wav", 0x2000, 0x40020},                    // 311
    {"Sound/Missions/c2m7/C2m7s12a.wav", 0x2000, 0x40020},                    // 312
    {"Sound/Missions/c2m7/C2m7s12b.wav", 0x2000, 0x40020},                    // 313
    {"Sound/Missions/c2m7/C2m7s13.wav", 0x2000, 0x40020},                     // 314
    {"Sound/Missions/c2m7/C2m7bridge.wav", 0x1000, 0x40000},                  // 315
    {"Sound/Effects/Structures/aracpenopr.wav", 0x1002, 0x40000},             // 316
    {"Sound/Effects/Structures/aracpen.wav", 0x1000, 0x40000},                // 317
    {"Sound/Effects/Structures/klaxon.wav", 0x1002, 0x40000},                 // 318
    {"Sound/Missions/c3m1/C3m1s1.wav", 0x2000, 0x80020},                      // 319
    {"Sound/Missions/c3m1/C3m1s2.wav", 0x2000, 0x80020},                      // 320
    {"Sound/Missions/c3m1/C3m1s2b.wav", 0x2000, 0x80020},                     // 321
    {"Sound/Missions/c3m1/C3m1s3.wav", 0x2000, 0x80020},                      // 322
    {"Sound/Missions/c3m1/C3m1s4.wav", 0x2000, 0x80020},                      // 323
    {"Sound/Missions/c3m2/C3m2s1.wav", 0x2000, 0x100020},                     // 324
    {"Sound/Missions/c3m2/C3m2s2.wav", 0x2000, 0x100020},                     // 325
    {"Sound/Effects/Structures/teleon.wav", 0x1000, 0x100000},                // 326
    {"Sound/Effects/Structures/teleoff.wav", 0x1000, 0x100000},               // 327
    {"Sound/Effects/Structures/teleportloop.wav", 0x1002, 0x100000},          // 328
    {"Sound/Effects/Structures/templeloop.wav", 0x1002, 0x100000},            // 329
    {"Sound/Effects/Structures/templegong1.wav", 0x1000, 0x100000},           // 330
    {"Sound/Effects/Structures/templegong2.wav", 0x1000, 0x100000},           // 331
    {"Sound/Effects/Structures/templegong3.wav", 0x1000, 0x100000},           // 332
    {"Sound/Effects/Structures/moving sound1.wav", 0x1002, 0x100000},         // 333
    {"Sound/Effects/Structures/moving sound2.wav", 0x1002, 0x100000},         // 334
    {"Sound/Effects/Structures/moving sound3.wav", 0x1002, 0x100000},         // 335
    {"Sound/Effects/Structures/moving sound4.wav", 0x1002, 0x100000},         // 336
    {"Sound/Effects/Structures/moving sound5.wav", 0x1002, 0x100000},         // 337
    {"Sound/Effects/Structures/central temple.wav", 0x1002, 0x100000},        // 338
    {"Sound/Missions/c3m3/C3m3s1.wav", 0x2000, 0x200020},                     // 339
    {"Sound/Missions/c3m3/C3m3s2.wav", 0x2000, 0x200020},                     // 340
    {"Sound/Missions/c3m3/C3m3s3.wav", 0x2000, 0x200020},                     // 341
    {"Sound/Missions/c3m3/C3m3s4.wav", 0x2000, 0x200020},                     // 342
    {"Sound/Missions/c3m3/C3m3s5.wav", 0x2000, 0x200020},                     // 343
    {"Sound/Missions/c3m3/C3m3s6.wav", 0x2000, 0x200020},                     // 344
    {"Sound/Missions/c3m3/C3m3s7.wav", 0x2000, 0x200020},                     // 345
    {"Sound/Missions/c3m3/C3m3s7b.wav", 0x2000, 0x200020},                    // 346
    {"Sound/Missions/c3m3/C3m3s8.wav", 0x2000, 0x200020},                     // 347
    {"Sound/Missions/c3m3/C3m3s8b.wav", 0x2000, 0x200020},                    // 348
    {"Sound/Missions/c3m3/C3m3s8c.wav", 0x2000, 0x200020},                    // 349
    {"Sound/Missions/c3m3/C3m3s9.wav", 0x2000, 0x200020},                     // 350
    {"Sound/Missions/c3m3/C3m3s10a.wav", 0x2000, 0x200020},                   // 351
    {"Sound/Missions/c3m3/C3m3s10b.wav", 0x2000, 0x200020},                   // 352
    {"Sound/Missions/c3m3/C3m3s10c.wav", 0x2000, 0x200020},                   // 353
    {"Sound/Missions/c3m3/C3m3s10d.wav", 0x2000, 0x200020},                   // 354
    {"Sound/Missions/c3m3/C3m3s10e.wav", 0x2000, 0x200020},                   // 355
    {"Sound/Missions/c3m3/C3m3s11.wav", 0x2000, 0x200020},                    // 356
    {"Sound/Missions/c3m3/C3m3s12.wav", 0x2000, 0x200020},                    // 357
    {"Sound/Missions/c3m3/C3m3s13.wav", 0x2000, 0x200020},                    // 358
    {"Sound/Effects/SS Sounds/C3M3 eggfall.wav", 0x1000, 0x200000},           // 359
    {"Sound/Effects/Structures/hpowsopr.wav", 0x1002, 0x200000},              // 360
    {"Sound/Missions/c3m4/C3m4s1.wav", 0x2000, 0x400020},                     // 361
    {"Sound/Missions/c3m4/C3m4s2.wav", 0x2000, 0x400020},                     // 362
    {"Sound/Missions/c3m4/C3m4s3.wav", 0x2000, 0x400020},                     // 363
    {"Sound/Missions/c3m4/C3m4s4.wav", 0x2000, 0x400020},                     // 364
    {"Sound/Missions/c3m4/C3m4s5.wav", 0x2000, 0x400020},                     // 365
    {"Sound/Missions/c3m5/C3m5s1.wav", 0x2000, 0x800020},                     // 366
    {"Sound/Missions/c3m5/C3m5s2.wav", 0x2000, 0x800020},                     // 367
    {"Sound/Missions/c3m5/C3m5s3.wav", 0x2000, 0x800020},                     // 368
    {"Sound/Missions/c3m5/C3m5s3b.wav", 0x2000, 0x800020},                    // 369
    {"Sound/Missions/c3m5/C3m5s4.wav", 0x2000, 0x800020},                     // 370
    {"Sound/Missions/c3m5/C3m5s5.wav", 0x2000, 0x800020},                     // 371
    {"Sound/Missions/c3m5/C3m5s6.wav", 0x2000, 0x800020},                     // 372
    {"Sound/Missions/c3m5/C3m5s7.wav", 0x2000, 0x800020},                     // 373
    {"Sound/Missions/c3m6/C3m6ss1.wav", 0x2000, 0x1000020},                   // 374
    {"Sound/Missions/c3m6/C3m6ss4.wav", 0x2000, 0x1000020},                   // 375
    {"Sound/Missions/c3m6/C3m6ss5.wav", 0x2000, 0x1000020},                   // 376
    {"Sound/Missions/c3m7/C3m7s1.wav", 0x2000, 0x2000020},                    // 377
    {"Sound/Missions/c3m7/C3m7s2.wav", 0x2000, 0x2000020},                    // 378
    {"Sound/Missions/c3m7/C3m7s4.wav", 0x2000, 0x2000020},                    // 379
    {"Sound/Profiles/generic/fem tacfighter.wav", 0x2000, 0x4},               // 380
    {"Sound/Profiles/generic male/event02b.wav", 0x1000, 0x4},                // 381
    {"Sound/Profiles/generic male/event02a.wav", 0x1000, 0x4},                // 382
    {"Sound/Profiles/generic male/event01a.wav", 0x1000, 0x4},                // 383
    {"Sound/Profiles/generic male/event01b.wav", 0x1000, 0x4},                // 384
    {"Sound/Profiles/generic male/event03b.wav", 0x1000, 0x4},                // 385
    {"Sound/Profiles/generic male/event03a.wav", 0x1000, 0x4},                // 386
    {"Sound/Profiles/generic male/event04a.wav", 0x1000, 0x4},                // 387
    {"Sound/Profiles/generic male/event04b.wav", 0x1000, 0x4},                // 388
    {"Sound/Profiles/generic female/event02b.wav", 0x1000, 0x4},              // 389
    {"Sound/Profiles/generic female/event02a.wav", 0x1000, 0x4},              // 390
    {"Sound/Profiles/generic female/event01a.wav", 0x1000, 0x4},              // 391
    {"Sound/Profiles/generic female/event01b.wav", 0x1000, 0x4},              // 392
    {"Sound/Profiles/generic female/event03b.wav", 0x1000, 0x4},              // 393
    {"Sound/Profiles/generic female/event03a.wav", 0x1000, 0x4},              // 394
    {"Sound/Profiles/generic female/event04a.wav", 0x1000, 0x4},              // 395
    {"Sound/Profiles/generic female/event04b.wav", 0x1000, 0x4},              // 396
}};

}  // namespace restta::audio
