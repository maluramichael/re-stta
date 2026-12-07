// Tontabellen der Exe (audio/sound_tables.h).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000, PE-Zeitstempel 0x3bdd24e3), Abschnitt .data.
// Erzeugt mit einem Skript, das die Tabellen über die Abschnittstabelle ausliest (nicht im Repo); Prüfung jeder Zeile
// in tests/audio/test_sound_tables.cpp gegen die Exe der Installation.
//
// Effekttabelle 0x597c78 bis 0x59e1f8: 812 Einträge zu 0x20 Byte.
//   +0x00 char* Pfad, +0x04 u32 Modus, +0x08 u32 Ladegruppen-Maske, +0x0c bis +0x1c in der Exe 0 (Spalten der
//   sounddef.txt, zur Laufzeit von sound_init_4f3ab0 0x4f3ab0 gefüllt; stehen in audio/sound_def.h).
//   Gelesen von sound_effect_path_4f4170 0x4f4170 (Pfad), sound_effect_load_4f42d0 0x4f42d0 (Modus),
//   sound_table_597c80_by_mask_4f4550 0x4f4550 und sample_free_by_mask_4f4590 0x4f4590 (Maske; Schleife von 0x597c80
//   bis unter 0x59e200 in Schritten von 0x20, also 812 Einträge).
//   Modi: 0x2000 (331x), 0x1000 (433x), 0x1002 (44x), 0x2002 (4x). Maske: Bits 2 bis 29, Briefings 0.
// Musiktabelle 0x59e218 bis 0x59e5f8: 31 Einträge zu 0x20 Byte, Eintrag 30 ganz 0.
//   +0x00 char* Pfad, +0x04 u32 Modus, +0x08 u32 Stromart (Bits 0..1), +0x0c Priorität und +0x10 Grundlautstärke
//   in der Exe 0 (0x4f3ab0 setzt beide für die Einträge 0 bis 29 auf 255). Gelesen von music_path_4f4260 0x4f4260 und
//   sound_stream_open_4f50f0 0x4f50f0.
// Sprachgruppen 0x5a3398: zehn Zeiger (u32) auf Tabellen zu 68 Einträgen à 0x20 Byte, Aufbau wie die Effekttabelle;
//   +0x08 bis +0x1c in der Exe 0. Gelesen von sound_path_from_table_4f41e0 0x4f41e0 und voice_samples_load_4f45d0
//   0x4f45d0. Die Tabellen liegen lückenlos hintereinander ab 0x59e5f8 (Gruppen 0, 1, 3 bis 9); Gruppe 2 zeigt auf
//   0x5bb818 im BSS (keine Daten in der Datei, zur Laufzeit gefüllt, offen). Hier nur die Einträge mit Pfad.
//
// Pfade in der Schreibweise der Exe; die Dateischicht sucht ohne Groß-/Kleinschreibung.
#include "audio/sound_tables.h"

#include "audio/sound_def.h"

#include <array>
#include <cctype>
#include <cstddef>

namespace restta::audio {

static_assert(kEffectCount == kSoundDefCount, "Effekttabelle und sounddef.txt haben gleich viele Einträge");

namespace {

constexpr std::array<EffectDef, kEffectCount> kEffects = {{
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
    {"Sound/Effects/Troopers/1bnlnd.wav", 0x1000, 0x3fff000},                 // 397
    {"Sound/Effects/Troopers/1bnlnch.wav", 0x1000, 0x3fff000},                // 398
    {"Sound/Effects/Weapons/missloop.wav", 0x1002, 0x3fff000},                // 399
    {"Sound/Effects/Weapons/missloop.wav", 0x1002, 0x3fff000},                // 400
    {"Sound/Effects/Troopers/engrep.wav", 0x1000, 0x4},                       // 401
    {"Sound/Effects/Troopers/engdisab.wav", 0x1000, 0x4},                     // 402
    {"Sound/Effects/Troopers/medheal.wav", 0x1000, 0x4},                      // 403
    {"Sound/Effects/Troopers/mistclku.wav", 0x1000, 0x4},                     // 404
    {"Sound/Effects/Troopers/mistclkd.wav", 0x1000, 0x4},                     // 405
    {"Sound/Effects/Troopers/powshlon.wav", 0x1000, 0x3fff000},               // 406
    {"Sound/Effects/Troopers/powshlof.wav", 0x1000, 0x3fff000},               // 407
    {"Sound/Effects/Troopers/powshlop.wav", 0x1002, 0x3fff000},               // 408
    {"Sound/Effects/Troopers/talsensa.wav", 0x1000, 0x3f80000},               // 409
    {"Sound/Effects/Troopers/talpsishd.wav", 0x1000, 0x3f80000},              // 410
    {"Sound/Effects/Troopers/talforfld.wav", 0x1000, 0x3f80000},              // 411
    {"Sound/Effects/Troopers/talconene.wav", 0x1000, 0x3f80000},              // 412
    {"Sound/Effects/Troopers/psiloop.wav", 0x1000, 0x3f80000},                // 413
    {"Sound/Effects/Troopers/inscoutprobe.wav", 0x1002, 0x3fff000},           // 414
    {"Sound/Effects/Troopers/cwalkrok1.wav", 0x1000, 0x4},                    // 415
    {"Sound/Effects/Troopers/cwalkrok2.wav", 0x1000, 0x4},                    // 416
    {"Sound/Effects/Troopers/cstlhrok1.wav", 0x1000, 0x4},                    // 417
    {"Sound/Effects/Troopers/cstlhrok2.wav", 0x1000, 0x4},                    // 418
    {"Sound/Effects/Troopers/cwalksan1.wav", 0x1000, 0x4},                    // 419
    {"Sound/Effects/Troopers/cwalksan2.wav", 0x1000, 0x4},                    // 420
    {"Sound/Effects/Troopers/cstlhsan1.wav", 0x1000, 0x4},                    // 421
    {"Sound/Effects/Troopers/cstlhsan2.wav", 0x1000, 0x4},                    // 422
    {"Sound/Effects/Troopers/cwalkcon1.wav", 0x1000, 0x4},                    // 423
    {"Sound/Effects/Troopers/cwalkcon2.wav", 0x1000, 0x4},                    // 424
    {"Sound/Effects/Troopers/cstlhcon1.wav", 0x1000, 0x4},                    // 425
    {"Sound/Effects/Troopers/cstlhcon2.wav", 0x1000, 0x4},                    // 426
    {"Sound/Effects/Troopers/cwalkmet1.wav", 0x1000, 0x4},                    // 427
    {"Sound/Effects/Troopers/cwalkmet2.wav", 0x1000, 0x4},                    // 428
    {"Sound/Effects/Troopers/cstlhmet1.wav", 0x1000, 0x4},                    // 429
    {"Sound/Effects/Troopers/cstlhmet2.wav", 0x1000, 0x4},                    // 430
    {"Sound/Effects/Troopers/cwalksnw1.wav", 0x1000, 0x111000},               // 431
    {"Sound/Effects/Troopers/cwalksnw2.wav", 0x1000, 0x111000},               // 432
    {"Sound/Effects/Troopers/cstlhsnw1.wav", 0x1000, 0x111000},               // 433
    {"Sound/Effects/Troopers/cstlhsnw2.wav", 0x1000, 0x111000},               // 434
    {"Sound/Effects/Troopers/cwalkgras1.wav", 0x1000, 0x4},                   // 435
    {"Sound/Effects/Troopers/cwalkgras2.wav", 0x1000, 0x4},                   // 436
    {"Sound/Effects/Troopers/cstlhgras1.wav", 0x1000, 0x4},                   // 437
    {"Sound/Effects/Troopers/cstlhgras2.wav", 0x1000, 0x4},                   // 438
    {"Sound/Effects/Troopers/1walkrok2.wav", 0x1000, 0x4},                    // 439
    {"Sound/Effects/Troopers/1walkrok1.wav", 0x1000, 0x4},                    // 440
    {"Sound/Effects/Troopers/1walksan1.wav", 0x1000, 0x4},                    // 441
    {"Sound/Effects/Troopers/1walksan2.wav", 0x1000, 0x4},                    // 442
    {"Sound/Effects/Troopers/1walkcon1.wav", 0x1000, 0x4},                    // 443
    {"Sound/Effects/Troopers/1walkcon2.wav", 0x1000, 0x4},                    // 444
    {"Sound/Effects/Troopers/1walkmet1.wav", 0x1000, 0x4},                    // 445
    {"Sound/Effects/Troopers/1walkmet2.wav", 0x1000, 0x4},                    // 446
    {"Sound/Effects/Troopers/1walksnw1.wav", 0x1000, 0x111000},               // 447
    {"Sound/Effects/Troopers/1walksnw2.wav", 0x1000, 0x111000},               // 448
    {"Sound/Effects/Troopers/1walkice1.wav", 0x1000, 0x111000},               // 449
    {"Sound/Effects/Troopers/1walkice2.wav", 0x1000, 0x111000},               // 450
    {"Sound/Effects/Troopers/1walkfun1.wav", 0x1000, 0x4},                    // 451
    {"Sound/Effects/Troopers/1walkfun2.wav", 0x1000, 0x4},                    // 452
    {"Sound/Effects/Troopers/2walkrok2.wav", 0x1000, 0x3fff000},              // 453
    {"Sound/Effects/Troopers/2walkrok1.wav", 0x1000, 0x3fff000},              // 454
    {"Sound/Effects/Troopers/2walkmet1.wav", 0x1000, 0x3fff000},              // 455
    {"Sound/Effects/Troopers/2walkmet2.wav", 0x1000, 0x3fff000},              // 456
    {"Sound/Effects/Troopers/2walksnw1.wav", 0x1000, 0x111000},               // 457
    {"Sound/Effects/Troopers/2walksnw2.wav", 0x1000, 0x111000},               // 458
    {"Sound/Effects/Troopers/2walkice1.wav", 0x1000, 0x111000},               // 459
    {"Sound/Effects/Troopers/2walkice2.wav", 0x1000, 0x111000},               // 460
    {"Sound/Effects/Troopers/2walkfun1.wav", 0x1000, 0x3fff000},              // 461
    {"Sound/Effects/Troopers/2walkfun2.wav", 0x1000, 0x3fff000},              // 462
    {"Sound/Effects/Troopers/3walkrok2.wav", 0x1000, 0x4},                    // 463
    {"Sound/Effects/Troopers/3walkrok1.wav", 0x1000, 0x4},                    // 464
    {"Sound/Effects/Troopers/3stlhrok2.wav", 0x1000, 0x4},                    // 465
    {"Sound/Effects/Troopers/3stlhrok1.wav", 0x1000, 0x4},                    // 466
    {"Sound/Effects/Troopers/3walksan1.wav", 0x1000, 0x4},                    // 467
    {"Sound/Effects/Troopers/3walksan2.wav", 0x1000, 0x4},                    // 468
    {"Sound/Effects/Troopers/3stlhsan1.wav", 0x1000, 0x4},                    // 469
    {"Sound/Effects/Troopers/3stlhsan2.wav", 0x1000, 0x4},                    // 470
    {"Sound/Effects/Troopers/3walkcon1.wav", 0x1000, 0x4},                    // 471
    {"Sound/Effects/Troopers/3walkcon2.wav", 0x1000, 0x4},                    // 472
    {"Sound/Effects/Troopers/3stlhcon1.wav", 0x1000, 0x4},                    // 473
    {"Sound/Effects/Troopers/3stlhcon2.wav", 0x1000, 0x4},                    // 474
    {"Sound/Effects/Troopers/3walkmet1.wav", 0x1000, 0x4},                    // 475
    {"Sound/Effects/Troopers/3walkmet2.wav", 0x1000, 0x4},                    // 476
    {"Sound/Effects/Troopers/3stlhmet1.wav", 0x1000, 0x4},                    // 477
    {"Sound/Effects/Troopers/3stlhmet2.wav", 0x1000, 0x4},                    // 478
    {"Sound/Effects/Troopers/3walksnw1.wav", 0x1000, 0x111000},               // 479
    {"Sound/Effects/Troopers/3walksnw2.wav", 0x1000, 0x111000},               // 480
    {"Sound/Effects/Troopers/3stlhsnw1.wav", 0x1000, 0x111000},               // 481
    {"Sound/Effects/Troopers/3stlhsnw2.wav", 0x1000, 0x111000},               // 482
    {"Sound/Effects/Troopers/3walkice1.wav", 0x1000, 0x111000},               // 483
    {"Sound/Effects/Troopers/3walkice2.wav", 0x1000, 0x111000},               // 484
    {"Sound/Effects/Troopers/3stlhice1.wav", 0x1000, 0x111000},               // 485
    {"Sound/Effects/Troopers/3stlhice2.wav", 0x1000, 0x111000},               // 486
    {"Sound/Effects/Troopers/3walkfun1.wav", 0x1000, 0x4},                    // 487
    {"Sound/Effects/Troopers/3walkfun2.wav", 0x1000, 0x4},                    // 488
    {"Sound/Effects/Troopers/3stlhfun1.wav", 0x1000, 0x4},                    // 489
    {"Sound/Effects/Troopers/3stlhfun2.wav", 0x1000, 0x4},                    // 490
    {"Sound/Effects/Bugs/bodstrk1.wav", 0x1000, 0x4},                         // 491
    {"Sound/Effects/Bugs/bodstrk2.wav", 0x1000, 0x4},                         // 492
    {"Sound/Effects/Bugs/bodstrk3.wav", 0x1000, 0x4},                         // 493
    {"Sound/Effects/Bugs/bodstrk4.wav", 0x1000, 0x4},                         // 494
    {"Sound/Effects/Bugs/bodstrk5.wav", 0x1000, 0x4},                         // 495
    {"Sound/Effects/Bugs/bodstrk6.wav", 0x1000, 0x4},                         // 496
    {"Sound/Effects/Bugs/bodstrk7.wav", 0x1000, 0x4},                         // 497
    {"Sound/Effects/Bugs/bodstrk8.wav", 0x1000, 0x4},                         // 498
    {"Sound/Effects/Bugs/bodstrk9.wav", 0x1000, 0x4},                         // 499
    {"Sound/Effects/Bugs/bodstrk10.wav", 0x1000, 0x4},                        // 500
    {"Sound/Effects/Bugs/bodstrk11.wav", 0x1000, 0x4},                        // 501
    {"Sound/Effects/Bugs/bodstrk12.wav", 0x1000, 0x4},                        // 502
    {"Sound/Effects/Bugs/bodstrk13.wav", 0x1000, 0x4},                        // 503
    {"Sound/Effects/Bugs/bodstrk14.wav", 0x1000, 0x4},                        // 504
    {"Sound/Effects/Bugs/bodstrk15.wav", 0x1000, 0x4},                        // 505
    {"Sound/Effects/Bugs/bodstrk16.wav", 0x1000, 0x4},                        // 506
    {"Sound/Effects/Bugs/bodstrk17.wav", 0x1000, 0x4},                        // 507
    {"Sound/Effects/Bugs/bodstrk18.wav", 0x1000, 0x4},                        // 508
    {"Sound/Effects/Bugs/bodstrk19.wav", 0x1000, 0x4},                        // 509
    {"Sound/Effects/Bugs/bodstrk20.wav", 0x1000, 0x4},                        // 510
    {"Sound/Effects/Bugs/bodstrk21.wav", 0x1000, 0x4},                        // 511
    {"Sound/Effects/Bugs/bodstrk22.wav", 0x1000, 0x4},                        // 512
    {"Sound/Effects/Bugs/bodstrk23.wav", 0x1000, 0x4},                        // 513
    {"Sound/Effects/Bugs/bodstrk24.wav", 0x1000, 0x4},                        // 514
    {"Sound/Effects/Bugs/bodstrk25.wav", 0x1000, 0x4},                        // 515
    {"Sound/Effects/Bugs/bodstrk26.wav", 0x1000, 0x4},                        // 516
    {"Sound/Effects/Bugs/metstrk1.wav", 0x1000, 0x4},                         // 517
    {"Sound/Effects/Bugs/metstrk2.wav", 0x1000, 0x4},                         // 518
    {"Sound/Effects/Bugs/metstrk3.wav", 0x1000, 0x4},                         // 519
    {"Sound/Effects/Bugs/metstrk4.wav", 0x1000, 0x4},                         // 520
    {"Sound/Effects/Bugs/metstrk5.wav", 0x1000, 0x4},                         // 521
    {"Sound/Effects/Bugs/metstrk6.wav", 0x1000, 0x4},                         // 522
    {"Sound/Effects/Bugs/metstrk7.wav", 0x1000, 0x4},                         // 523
    {"Sound/Effects/Bugs/metstrk8.wav", 0x1000, 0x4},                         // 524
    {"Sound/Effects/Bugs/metstrk9.wav", 0x1000, 0x4},                         // 525
    {"Sound/Effects/Bugs/metstrk10.wav", 0x1000, 0x4},                        // 526
    {"Sound/Effects/Bugs/metstrk11.wav", 0x1000, 0x4},                        // 527
    {"Sound/Effects/Bugs/metstrk12.wav", 0x1000, 0x4},                        // 528
    {"Sound/Effects/Bugs/metstrk13.wav", 0x1000, 0x4},                        // 529
    {"Sound/Effects/Bugs/metstrk14.wav", 0x1000, 0x4},                        // 530
    {"Sound/Effects/Bugs/metstrk15.wav", 0x1000, 0x4},                        // 531
    {"Sound/Effects/Bugs/metstrk16.wav", 0x1000, 0x4},                        // 532
    {"Sound/Effects/Bugs/metstrk17.wav", 0x1000, 0x4},                        // 533
    {"Sound/Effects/Bugs/metstrk18.wav", 0x1000, 0x4},                        // 534
    {"Sound/Effects/Bugs/metstrk19.wav", 0x1000, 0x4},                        // 535
    {"Sound/Effects/Bugs/metstrk20.wav", 0x1000, 0x4},                        // 536
    {"Sound/Effects/Bugs/bugopen.wav", 0x1000, 0x4},                          // 537
    {"Sound/Effects/Bugs/bughcolap.wav", 0x1000, 0x4},                        // 538
    {"Sound/Effects/Bugs/warrbite1.wav", 0x1000, 0x4},                        // 539
    {"Sound/Effects/Bugs/warrbite2.wav", 0x1000, 0x4},                        // 540
    {"Sound/Effects/Bugs/warrbite3.wav", 0x1000, 0x4},                        // 541
    {"Sound/Effects/Bugs/warrbite4.wav", 0x1000, 0x4},                        // 542
    {"Sound/Effects/Bugs/warrchrp1.wav", 0x1000, 0x4},                        // 543
    {"Sound/Effects/Bugs/warrchrp2.wav", 0x1000, 0x4},                        // 544
    {"Sound/Effects/Bugs/warrchrp3.wav", 0x1000, 0x4},                        // 545
    {"Sound/Effects/Bugs/warrchrp4.wav", 0x1000, 0x4},                        // 546
    {"Sound/Effects/Bugs/warrchrp5.wav", 0x1000, 0x4},                        // 547
    {"Sound/Effects/Bugs/warrsght1.wav", 0x1000, 0x4},                        // 548
    {"Sound/Effects/Bugs/warrsght2.wav", 0x1000, 0x4},                        // 549
    {"Sound/Effects/Bugs/warrsght3.wav", 0x1000, 0x4},                        // 550
    {"Sound/Effects/Bugs/warrdie1.wav", 0x1000, 0x4},                         // 551
    {"Sound/Effects/Bugs/warrdie2.wav", 0x1000, 0x4},                         // 552
    {"Sound/Effects/Bugs/warrdie3.wav", 0x1000, 0x4},                         // 553
    {"Sound/Effects/Bugs/warrdie4.wav", 0x1000, 0x4},                         // 554
    {"Sound/Effects/Bugs/warrdie5.wav", 0x1000, 0x4},                         // 555
    {"Sound/Effects/Bugs/warridle1.wav", 0x1000, 0x4},                        // 556
    {"Sound/Effects/Bugs/warridle2.wav", 0x1000, 0x4},                        // 557
    {"Sound/Effects/Bugs/warridle3.wav", 0x1000, 0x4},                        // 558
    {"Sound/Effects/Bugs/warrwoun1.wav", 0x1000, 0x4},                        // 559
    {"Sound/Effects/Bugs/warrwoun2.wav", 0x1000, 0x4},                        // 560
    {"Sound/Effects/Bugs/workdie1.wav", 0x1000, 0x4},                         // 561
    {"Sound/Effects/Bugs/workdie2.wav", 0x1000, 0x4},                         // 562
    {"Sound/Effects/Bugs/workdie3.wav", 0x1000, 0x4},                         // 563
    {"Sound/Effects/Bugs/workidle1.wav", 0x1000, 0x4},                        // 564
    {"Sound/Effects/Bugs/worksght1.wav", 0x1000, 0x4},                        // 565
    {"Sound/Effects/Bugs/worksght2.wav", 0x1000, 0x4},                        // 566
    {"Sound/Effects/Bugs/workwoun1.wav", 0x1000, 0x4},                        // 567
    {"Sound/Effects/Bugs/workwoun2.wav", 0x1000, 0x4},                        // 568
    {"Sound/Effects/Bugs/plaschrp1.wav", 0x1000, 0x4},                        // 569
    {"Sound/Effects/Bugs/plaschrp2.wav", 0x1000, 0x4},                        // 570
    {"Sound/Effects/Bugs/plasfire1.wav", 0x1000, 0x4},                        // 571
    {"Sound/Effects/Bugs/plasfire2.wav", 0x1000, 0x4},                        // 572
    {"Sound/Effects/Bugs/plasfire3.wav", 0x1000, 0x4},                        // 573
    {"Sound/Effects/Bugs/plaspwup.wav", 0x1000, 0x4},                         // 574
    {"Sound/Effects/Bugs/plasstmp1.wav", 0x1000, 0x4},                        // 575
    {"Sound/Effects/Bugs/plasstmp2.wav", 0x1000, 0x4},                        // 576
    {"Sound/Effects/Bugs/plasmanuke.wav", 0x1000, 0x4},                       // 577
    {"Sound/Effects/Bugs/plashit1.wav", 0x1000, 0x4},                         // 578
    {"Sound/Effects/Bugs/plashit2.wav", 0x1000, 0x4},                         // 579
    {"Sound/Effects/Bugs/plashit3.wav", 0x1000, 0x4},                         // 580
    {"Sound/Effects/Bugs/plaspain1.wav", 0x1000, 0x4},                        // 581
    {"Sound/Effects/Bugs/plaspain2.wav", 0x1000, 0x4},                        // 582
    {"Sound/Effects/Bugs/spitmetl1.wav", 0x1000, 0x4},                        // 583
    {"Sound/Effects/Bugs/spitmetl2.wav", 0x1000, 0x4},                        // 584
    {"Sound/Effects/Bugs/spitmetl3.wav", 0x1000, 0x4},                        // 585
    {"Sound/Effects/Bugs/spitmetl4.wav", 0x1000, 0x4},                        // 586
    {"Sound/Effects/Bugs/spitflsh1.wav", 0x1000, 0x4},                        // 587
    {"Sound/Effects/Bugs/spitflsh2.wav", 0x1000, 0x4},                        // 588
    {"Sound/Effects/Bugs/spitflsh3.wav", 0x1000, 0x4},                        // 589
    {"Sound/Effects/Bugs/spitfire1.wav", 0x1000, 0x4},                        // 590
    {"Sound/Effects/Bugs/spitfire2.wav", 0x1000, 0x4},                        // 591
    {"Sound/Effects/Bugs/spitsght.wav", 0x1000, 0x4},                         // 592
    {"Sound/Effects/Bugs/spitwoun1.wav", 0x1000, 0x4},                        // 593
    {"Sound/Effects/Bugs/spitwoun2.wav", 0x1000, 0x4},                        // 594
    {"Sound/Effects/Bugs/spitdie.wav", 0x1000, 0x4},                          // 595
    {"Sound/Effects/Bugs/spitchrp1.wav", 0x1000, 0x4},                        // 596
    {"Sound/Effects/Bugs/spitchrp2.wav", 0x1000, 0x4},                        // 597
    {"Sound/Effects/Bugs/tankfireB.wav", 0x1000, 0x4},                        // 598
    {"Sound/Effects/Bugs/tankfireL.wav", 0x1002, 0x4},                        // 599
    {"Sound/Effects/Bugs/tankfireE.wav", 0x1000, 0x4},                        // 600
    {"Sound/Effects/Bugs/tankpwup.wav", 0x1000, 0x4},                         // 601
    {"Sound/Effects/Bugs/tankdie.wav", 0x1000, 0x4},                          // 602
    {"Sound/Effects/Bugs/bugtunnl.wav", 0x1000, 0x4},                         // 603
    {"Sound/Effects/Bugs/tankbrst.wav", 0x1000, 0x4},                         // 604
    {"Sound/Effects/Bugs/tankchrp.wav", 0x1000, 0x4},                         // 605
    {"Sound/Effects/Bugs/tanksght.wav", 0x1000, 0x4},                         // 606
    {"Sound/Effects/Bugs/tankstmp1.wav", 0x1000, 0x4},                        // 607
    {"Sound/Effects/Bugs/tankstmp2.wav", 0x1000, 0x4},                        // 608
    {"Sound/Effects/Bugs/tankwoun.wav", 0x1000, 0x4},                         // 609
    {"Sound/Effects/Bugs/tankwoun2.wav", 0x1000, 0x4},                        // 610
    {"Sound/Effects/Bugs/lavadie1.wav", 0x1000, 0x4},                         // 611
    {"Sound/Effects/Bugs/lavadie1.wav", 0x1000, 0x4},                         // 612
    {"Sound/Effects/Bugs/lavaflsh1.wav", 0x1000, 0x4},                        // 613
    {"Sound/Effects/Bugs/lavaflsh1.wav", 0x1000, 0x4},                        // 614
    {"Sound/Effects/Bugs/lavamet1.wav", 0x1000, 0x4},                         // 615
    {"Sound/Effects/Bugs/lavamet1.wav", 0x1000, 0x4},                         // 616
    {"Sound/Effects/Bugs/lavamet1.wav", 0x1000, 0x4},                         // 617
    {"Sound/Effects/Bugs/lavachrp.wav", 0x1000, 0x4},                         // 618
    {"Sound/Effects/Bugs/lavasght.wav", 0x1000, 0x4},                         // 619
    {"Sound/Effects/Bugs/lavaspit.wav", 0x1000, 0x4},                         // 620
    {"Sound/Effects/Bugs/lavawoun.wav", 0x1000, 0x4},                         // 621
    {"Sound/Effects/Bugs/chamdie1.wav", 0x1000, 0x3fff000},                   // 622
    {"Sound/Effects/Bugs/chamdie2.wav", 0x1000, 0x3fff000},                   // 623
    {"Sound/Effects/Bugs/chambite1.wav", 0x1000, 0x3fff000},                  // 624
    {"Sound/Effects/Bugs/chambite2.wav", 0x1000, 0x3fff000},                  // 625
    {"Sound/Effects/Bugs/chambite3.wav", 0x1000, 0x3fff000},                  // 626
    {"Sound/Effects/Bugs/chamclkd.wav", 0x1000, 0x3fff000},                   // 627
    {"Sound/Effects/Bugs/chamclku.wav", 0x1000, 0x3fff000},                   // 628
    {"Sound/Effects/Bugs/chamflsh1.wav", 0x1000, 0x3fff000},                  // 629
    {"Sound/Effects/Bugs/chamflsh1.wav", 0x1000, 0x3fff000},                  // 630
    {"Sound/Effects/Bugs/chamsght.wav", 0x1000, 0x3fff000},                   // 631
    {"Sound/Effects/Bugs/chamwoun.wav", 0x1000, 0x3fff000},                   // 632
    {"Sound/Effects/Bugs/chbmdie.wav", 0x1000, 0x3fff000},                    // 633
    {"Sound/Effects/Bugs/chbmfart1.wav", 0x1000, 0x3fff000},                  // 634
    {"Sound/Effects/Bugs/chbmfart2.wav", 0x1000, 0x3fff000},                  // 635
    {"Sound/Effects/Bugs/chbmfart3.wav", 0x1000, 0x3fff000},                  // 636
    {"Sound/Effects/Weapons/fireflaml.wav", 0x1000, 0x3fff000},               // 637
    {"Sound/Effects/Weapons/fireflamE.wav", 0x1000, 0x3fff000},               // 638
    {"Sound/Effects/Bugs/chbmexpld.wav", 0x1000, 0x3fff000},                  // 639
    {"Sound/Effects/Bugs/chbmsght.wav", 0x1000, 0x3fff000},                   // 640
    {"Sound/Effects/Bugs/chbmpwup.wav", 0x1000, 0x3fff000},                   // 641
    {"Sound/Effects/Bugs/chbmchrp.wav", 0x1000, 0x3fff000},                   // 642
    {"Sound/Effects/Bugs/chbmwoun1.wav", 0x1000, 0x3fff000},                  // 643
    {"Sound/Effects/Bugs/chbmwoun2.wav", 0x1000, 0x3fff000},                  // 644
    {"Sound/Effects/Bugs/consdie1.wav", 0x1000, 0x3f80000},                   // 645
    {"Sound/Effects/Bugs/consdie2.wav", 0x1000, 0x3f80000},                   // 646
    {"Sound/Effects/Bugs/conswoun1.wav", 0x1000, 0x3f80000},                  // 647
    {"Sound/Effects/Bugs/conswoun2.wav", 0x1000, 0x3f80000},                  // 648
    {"Sound/Effects/Bugs/consbiop1.wav", 0x1000, 0x3f80000},                  // 649
    {"Sound/Effects/Bugs/consbiop2.wav", 0x1000, 0x3f80000},                  // 650
    {"Sound/Effects/Bugs/conspwup.wav", 0x1000, 0x3f80000},                   // 651
    {"Sound/Effects/Bugs/conschrp.wav", 0x1000, 0x3f80000},                   // 652
    {"Sound/Effects/Bugs/considle.wav", 0x1000, 0x3f80000},                   // 653
    {"Sound/Effects/Bugs/conssght.wav", 0x1000, 0x3f80000},                   // 654
    {"Sound/Effects/Bugs/rhnodie.wav", 0x1000, 0x3fff000},                    // 655
    {"Sound/Effects/Bugs/rhnochrp.wav", 0x1000, 0x3fff000},                   // 656
    {"Sound/Effects/Bugs/rhnowoun.wav", 0x1000, 0x3fff000},                   // 657
    {"Sound/Effects/Bugs/rhnosght.wav", 0x1000, 0x3fff000},                   // 658
    {"Sound/Effects/Bugs/brandie.wav", 0x1000, 0x4},                          // 659
    {"Sound/Effects/Bugs/branwoun1.wav", 0x1000, 0x4},                        // 660
    {"Sound/Effects/Bugs/branwoun2.wav", 0x1000, 0x4},                        // 661
    {"Sound/Effects/Bugs/branchrp.wav", 0x1000, 0x4},                         // 662
    {"Sound/Effects/Bugs/bransght.wav", 0x1000, 0x4},                         // 663
    {"Sound/Effects/Bugs/brainpsi.wav", 0x1000, 0x4},                         // 664
    {"Sound/Effects/Bugs/branloop.wav", 0x1000, 0x4},                         // 665
    {"Sound/Effects/Bugs/chrtdie1.wav", 0x1000, 0x4},                         // 666
    {"Sound/Effects/Bugs/chrtwoun1.wav", 0x1000, 0x4},                        // 667
    {"Sound/Effects/Bugs/chrtsght1.wav", 0x1000, 0x4},                        // 668
    {"Sound/Effects/Bugs/chrtchrp.wav", 0x1000, 0x4},                         // 669
    {"Sound/Effects/Bugs/hoppdie1.wav", 0x1000, 0x4},                         // 670
    {"Sound/Effects/Bugs/hoppidle1.wav", 0x1000, 0x4},                        // 671
    {"Sound/Effects/Bugs/hoppidle2.wav", 0x1000, 0x4},                        // 672
    {"Sound/Effects/Bugs/hoppwoun.wav", 0x1000, 0x4},                         // 673
    {"Sound/Effects/Bugs/hoppchrp.wav", 0x1000, 0x4},                         // 674
    {"Sound/Effects/Bugs/hoppsght.wav", 0x1000, 0x4},                         // 675
    {"Sound/Effects/Bugs/hoppflap.wav", 0x1000, 0x4},                         // 676
    {"Sound/Effects/Bugs/hoppflyloop.wav", 0x1000, 0x4},                      // 677
    {"Sound/Effects/Bugs/roywdie1.wav", 0x1000, 0x3f80000},                   // 678
    {"Sound/Effects/Bugs/roywdie1.wav", 0x1000, 0x3f80000},                   // 679
    {"Sound/Effects/Bugs/roywdie1.wav", 0x1000, 0x3f80000},                   // 680
    {"Sound/Effects/Bugs/roywbite1.wav", 0x1000, 0x3f80000},                  // 681
    {"Sound/Effects/Bugs/roywbite2.wav", 0x1000, 0x3f80000},                  // 682
    {"Sound/Effects/Bugs/roywchrp1.wav", 0x1000, 0x3f80000},                  // 683
    {"Sound/Effects/Bugs/roywchrp2.wav", 0x1000, 0x3f80000},                  // 684
    {"Sound/Effects/Bugs/roywchrp3.wav", 0x1000, 0x3f80000},                  // 685
    {"Sound/Effects/Bugs/roywwoun1.wav", 0x1000, 0x3f80000},                  // 686
    {"Sound/Effects/Bugs/roywwoun2.wav", 0x1000, 0x3f80000},                  // 687
    {"Sound/Effects/Bugs/roywsght1.wav", 0x1000, 0x3f80000},                  // 688
    {"Sound/Effects/Bugs/roywsght2.wav", 0x1000, 0x3f80000},                  // 689
    {"Sound/Effects/Bugs/quenchrp1.wav", 0x1000, 0x2000000},                  // 690
    {"Sound/Effects/Bugs/quenchrp2.wav", 0x1000, 0x2000000},                  // 691
    {"Sound/Effects/SS Sounds/C3M7queenscream.wav", 0x1000, 0x2000000},       // 692
    {"Sound/Effects/Weapons/explnova.wav", 0x2000, 0xa00000},                 // 693
    {"Sound/Effects/Weapons/explmine1.wav", 0x1000, 0x4},                     // 694
    {"Sound/Effects/Weapons/explmine2.wav", 0x1000, 0x4},                     // 695
    {"Sound/Effects/Weapons/explmine3.wav", 0x1000, 0x4},                     // 696
    {"Sound/Effects/Weapons/explhng.wav", 0x1000, 0x4},                       // 697
    {"Sound/Effects/Weapons/firegrenl.wav", 0x1000, 0x4},                     // 698
    {"Sound/Effects/Weapons/firenuke.wav", 0x1000, 0x4},                      // 699
    {"Sound/Effects/Weapons/explgren1.wav", 0x1000, 0x4},                     // 700
    {"Sound/Effects/Weapons/explgren2.wav", 0x1000, 0x4},                     // 701
    {"Sound/Effects/Weapons/explgren3.wav", 0x1000, 0x4},                     // 702
    {"Sound/Effects/Weapons/explmiss.wav", 0x1000, 0x4},                      // 703
    {"Sound/Effects/Weapons/explnuke.wav", 0x1000, 0x4},                      // 704
    {"Sound/Effects/Weapons/firegrenl.wav", 0x1000, 0x4},                     // 705
    {"Sound/Effects/Weapons/grn4bounS.wav", 0x1000, 0x4},                     // 706
    {"Sound/Effects/Weapons/Chaingunloop.wav", 0x1000, 0x4},                  // 707
    {"Sound/Effects/Weapons/Chaingunloop2.wav", 0x1000, 0x4},                 // 708
    {"Sound/Effects/Weapons/firecs1.wav", 0x1000, 0x4},                       // 709
    {"Sound/Effects/Weapons/firecs2.wav", 0x1000, 0x4},                       // 710
    {"Sound/Effects/Weapons/firecs3.wav", 0x1000, 0x4},                       // 711
    {"Sound/Effects/Weapons/firecs4.wav", 0x1000, 0x4},                       // 712
    {"Sound/Effects/Weapons/fireflaml.wav", 0x1000, 0x4},                     // 713
    {"Sound/Effects/Weapons/fireflaml.wav", 0x1000, 0x4},                     // 714
    {"Sound/Effects/Weapons/fireflaml.wav", 0x1002, 0x4},                     // 715
    {"Sound/Effects/Weapons/firelc1.wav", 0x1000, 0x4},                       // 716
    {"Sound/Effects/Weapons/firelc2.wav", 0x1000, 0x4},                       // 717
    {"Sound/Effects/Weapons/Moritaloop.wav", 0x1000, 0x4},                    // 718
    {"Sound/Effects/Weapons/Moritaloop2.wav", 0x1000, 0x4},                   // 719
    {"Sound/Effects/Weapons/Moritaloop.wav", 0x1000, 0x4},                    // 720
    {"Sound/Effects/Weapons/Moritaloop2.wav", 0x1000, 0x4},                   // 721
    {"Sound/Effects/Weapons/Moritaloop.wav", 0x1000, 0x4},                    // 722
    {"Sound/Effects/Weapons/scwbubble.wav", 0x1002, 0x4},                     // 723
    {"Sound/Effects/Weapons/firescw.wav", 0x1000, 0x4},                       // 724
    {"Sound/Effects/Weapons/firelrB.wav", 0x1000, 0x4},                       // 725
    {"Sound/Effects/Weapons/firelrB.wav", 0x1000, 0x4},                       // 726
    {"Sound/Effects/Weapons/firepigg1.wav", 0x1000, 0x4},                     // 727
    {"Sound/Effects/Weapons/firepigg2.wav", 0x1000, 0x4},                     // 728
    {"Sound/Effects/Weapons/firepc1.wav", 0x1000, 0x4},                       // 729
    {"Sound/Effects/Weapons/firepc2.wav", 0x1000, 0x4},                       // 730
    {"Sound/Effects/Weapons/firesnipe1.wav", 0x1000, 0x4},                    // 731
    {"Sound/Effects/Weapons/firesnipe2.wav", 0x1000, 0x4},                    // 732
    {"Sound/Effects/Weapons/firesilnc1.wav", 0x1000, 0x4},                    // 733
    {"Sound/Effects/Weapons/firesilnc2.wav", 0x1000, 0x4},                    // 734
    {"Sound/Effects/Weapons/firetw501.wav", 0x1000, 0x4},                     // 735
    {"Sound/Effects/Weapons/firetw502.wav", 0x1000, 0x4},                     // 736
    {"Sound/Effects/Weapons/firetw503.wav", 0x1000, 0x4},                     // 737
    {"Sound/Effects/Weapons/firetw504.wav", 0x1000, 0x4},                     // 738
    {"Sound/Effects/Weapons/micromssl.wav", 0x1000, 0x4},                     // 739
    {"Sound/Effects/Weapons/explmicro1.wav", 0x1000, 0x4},                    // 740
    {"Sound/Effects/Weapons/explmicro2.wav", 0x1000, 0x4},                    // 741
    {"Sound/Effects/Weapons/explmicro3.wav", 0x1000, 0x4},                    // 742
    {"Sound/Effects/Weapons/missloop.wav", 0x1002, 0x4},                      // 743
    {"Sound/Effects/Weapons/missileprojectile.wav", 0x1002, 0x4},             // 744
    {"Sound/Effects/Weapons/reldflam.wav", 0x1000, 0x4},                      // 745
    {"Sound/Effects/Weapons/reldgrn4.wav", 0x1000, 0x4},                      // 746
    {"Sound/Effects/Weapons/reldmlch.wav", 0x1000, 0x4},                      // 747
    {"Sound/Effects/Weapons/reldlc.wav", 0x1000, 0x4},                        // 748
    {"Sound/Effects/Weapons/reldlr.wav", 0x1000, 0x4},                        // 749
    {"Sound/Effects/Weapons/reldflam.wav", 0x1000, 0x4},                      // 750
    {"Sound/Effects/Weapons/reldflam.wav", 0x1000, 0x4},                      // 751
    {"Sound/Effects/Weapons/reldflam.wav", 0x1000, 0x4},                      // 752
    {"Sound/Effects/Weapons/reldsr.wav", 0x1000, 0x4},                        // 753
    {"Sound/Effects/Weapons/reldshot.wav", 0x1000, 0x4},                      // 754
    {"Sound/Effects/Weapons/reldsnipe.wav", 0x1000, 0x4},                     // 755
    {"Sound/Effects/Weapons/reldscw.wav", 0x1000, 0x4},                       // 756
    {"Sound/Effects/Weapons/ricochet1.wav", 0x1000, 0x4},                     // 757
    {"Sound/Effects/Weapons/ricochet2.wav", 0x1000, 0x4},                     // 758
    {"Sound/Effects/Weapons/ricochet3.wav", 0x1000, 0x4},                     // 759
    {"Sound/Effects/Weapons/ricochet4.wav", 0x1000, 0x4},                     // 760
    {"Sound/Effects/Vehicles/retbtko.wav", 0x1000, 0x4},                      // 761
    {"Sound/Effects/Vehicles/drpshpld.wav", 0x1000, 0x4},                     // 762
    {"Sound/Effects/Vehicles/flyloop.wav", 0x1002, 0x4},                      // 763
    {"Sound/Effects/Vehicles/drpshpipct.wav", 0x1000, 0x4},                   // 764
    {"Sound/Effects/Vehicles/drpshpdrO.wav", 0x1000, 0x4},                    // 765
    {"Sound/Effects/Vehicles/drpshpdrC.wav", 0x1000, 0x4},                    // 766
    {"Sound/Effects/Vehicles/retbtko.wav", 0x1000, 0x4},                      // 767
    {"Sound/Effects/Vehicles/retbld.wav", 0x1000, 0x4},                       // 768
    {"Sound/Effects/Vehicles/flyloop.wav", 0x1002, 0x4},                      // 769
    {"Sound/Effects/Vehicles/drpshpipct.wav", 0x1000, 0x4},                   // 770
    {"Sound/Effects/Vehicles/drpshpdrO.wav", 0x1000, 0x4},                    // 771
    {"Sound/Effects/Vehicles/drpshpdrC.wav", 0x1000, 0x4},                    // 772
    {"Sound/Effects/Vehicles/d10tko.wav", 0x1000, 0x4},                       // 773
    {"Sound/Effects/Vehicles/d10ld.wav", 0x1000, 0x4},                        // 774
    {"Sound/Effects/Vehicles/ds10flyloop.wav", 0x1002, 0x4},                  // 775
    {"Sound/Effects/Vehicles/drpshpdrO.wav", 0x1000, 0x4},                    // 776
    {"Sound/Effects/Vehicles/drpshpdrC.wav", 0x1000, 0x4},                    // 777
    {"Sound/Effects/Vehicles/tacloop.wav", 0x1002, 0x4},                      // 778
    {"Sound/Effects/Vehicles/tacloop.wav", 0x1002, 0x4},                      // 779
    {"Sound/Effects/Vehicles/tacloop.wav", 0x1002, 0x4},                      // 780
    {"Sound/Effects/Vehicles/vehicmov.wav", 0x1002, 0x200100},                // 781
    {"Sound/Effects/Vehicles/vehicexpl.wav", 0x1000, 0x240100},               // 782
    {"Sound/Effects/Vehicles/retbexpl.wav", 0x1000, 0x4},                     // 783
    {"Sound/Effects/Bugs/plasfire1.wav", 0x1000, 0x4},                        // 784
    {"Sound/Effects/Bugs/plasfire2.wav", 0x1000, 0x4},                        // 785
    {"Sound/Effects/Bugs/plasfire3.wav", 0x1000, 0x4},                        // 786
    {"Sound/Effects/Bugs/plasfire4.wav", 0x1000, 0x4},                        // 787
    {"Sound/Effects/Bugs/plasfire5.wav", 0x1000, 0x4},                        // 788
    {"Sound/Effects/Weapons/explode1.wav", 0x1000, 0x4},                      // 789
    {"Sound/Effects/Weapons/explode2.wav", 0x1000, 0x4},                      // 790
    {"Sound/Effects/Weapons/explode3.wav", 0x1000, 0x4},                      // 791
    {"Sound/Effects/Weapons/explode4.wav", 0x1000, 0x4},                      // 792
    {"Sound/Effects/Weapons/explode5.wav", 0x1000, 0x4},                      // 793
    {"Sound/Effects/SS Sounds/endships.wav", 0x2002, 0x3f80000},              // 794
    {"Sound/Effects/Structures/frtgtop.wav", 0x1000, 0x600},                  // 795
    {"Sound/Effects/Structures/frtgtcls.wav", 0x1000, 0x600},                 // 796
    {"Sound/Effects/Structures/pdooropn.wav", 0x1000, 0x4},                   // 797
    {"Sound/Effects/Structures/klaxon.wav", 0x1002, 0x4},                     // 798
    {"Sound/Effects/Structures/mayday.wav", 0x1002, 0x4},                     // 799
    {"Sound/Effects/Structures/windmill.wav", 0x1000, 0x200},                 // 800
    {"Sound/Effects/Structures/Adumpdoor.wav", 0x1000, 0x4},                  // 801
    {"Sound/Effects/Environments/literain.wav", 0x2002, 0x4},                 // 802
    {"Sound/Effects/Environments/moanwind.wav", 0x2002, 0x4},                 // 803
    {"Sound/Effects/Environments/thndabrk1.wav", 0x2000, 0x1000000},          // 804
    {"Sound/Effects/Environments/thndabrk2.wav", 0x2000, 0x1000000},          // 805
    {"Sound/Effects/Environments/thndabrk3.wav", 0x2000, 0x1000000},          // 806
    {"Sound/Effects/Environments/thndabrk4.wav", 0x2000, 0x1000000},          // 807
    {"Sound/Effects/Environments/rockimpct.wav", 0x1000, 0x20000},            // 808
    {"Sound/Effects/Environments/driploop.wav", 0x1000, 0x4},                 // 809
    {"Sound/Effects/Environments/echowind.wav", 0x2002, 0x800},               // 810
    {"Sound/Effects/Structures/retklaxxon.wav", 0x1002, 0x4},                 // 811
}};

constexpr std::array<MusicDef, kMusicTableSize> kMusic = {{
    {"Sound/Music/DropshipSequence.wav", 0x2000, 1},  // 0
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 1
    {"Sound/Music/GameOver.wav", 0x2002, 1},          // 2
    {"Sound/Music/C1 PM.wav", 0x2002, 1},             // 3
    {"Sound/Music/C2 PM.wav", 0x2002, 1},             // 4
    {"Sound/Music/C3 PM.wav", 0x2002, 1},             // 5
    {"Sound/Music/Genric theme.wav", 0x2002, 1},      // 6
    {"Sound/Music/TroopersChase.wav", 0x2002, 1},     // 7
    {"Sound/Music/Victory.wav", 0x2002, 1},           // 8
    {"Sound/Music/endgame.wav", 0x2000, 1},           // 9
    {"Sound/Music/Battle Track1.wav", 0x2002, 1},     // 10
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 11
    {"Sound/Music/Ambient track2.wav", 0x2002, 1},    // 12
    {"Sound/Music/Battle Track2.wav", 0x2002, 1},     // 13
    {"Sound/Music/Battle Track1.wav", 0x2002, 1},     // 14
    {"Sound/Music/Battle Track4.wav", 0x2002, 1},     // 15
    {"Sound/Music/Battle Track3.wav", 0x2002, 1},     // 16
    {"Sound/Music/Ambient track3.wav", 0x2002, 1},    // 17
    {"Sound/Music/Bug ambient.wav", 0x2002, 1},       // 18
    {"Sound/Music/Ambient track3.wav", 0x2002, 1},    // 19
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 20
    {"Sound/Music/Battle Track3.wav", 0x2002, 1},     // 21
    {"Sound/Music/Ambient track2.wav", 0x2002, 1},    // 22
    {"Sound/Music/Battle Track4.wav", 0x2002, 1},     // 23
    {"Sound/Music/Bug ambient.wav", 0x2002, 1},       // 24
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 25
    {"Sound/Music/Battle Track3.wav", 0x2002, 1},     // 26
    {"Sound/Music/Battle Track2.wav", 0x2002, 1},     // 27
    {"Sound/Music/Bug ambient.wav", 0x2002, 1},       // 28
    {"Sound/Music/c3m7_battle.wav", 0x2002, 1},       // 29
    {{}, 0x0, 0},                                     // 30
}};

// Gruppe 0: Tabelle 0x59e5f8 (Zeiger 0x5a3398), 58 Einträge mit Pfad.
constexpr std::array<VoiceDef, 58> kVoice0 = {{
    {0, "sound/profiles/generic toughguy/event01.wav", 0x2000},
    {1, "sound/profiles/generic toughguy/event01b.wav", 0x2000},
    {2, "sound/profiles/generic toughguy/event02.wav", 0x2000},
    {3, "sound/profiles/generic toughguy/event02b.wav", 0x2000},
    {4, "sound/profiles/generic toughguy/event03.wav", 0x2000},
    {5, "sound/profiles/generic toughguy/event03b.wav", 0x2000},
    {6, "sound/profiles/generic toughguy/event04.wav", 0x2000},
    {7, "sound/profiles/generic toughguy/event04b.wav", 0x2000},
    {8, "sound/profiles/generic toughguy/event05.wav", 0x2000},
    {9, "sound/profiles/generic toughguy/event05b.wav", 0x2000},
    {10, "sound/profiles/generic toughguy/event06.wav", 0x2000},
    {11, "sound/profiles/generic toughguy/event06b.wav", 0x2000},
    {12, "sound/profiles/generic toughguy/event07.wav", 0x2000},
    {13, "sound/profiles/generic toughguy/event07b.wav", 0x2000},
    {14, "sound/profiles/generic toughguy/event08.wav", 0x2000},
    {15, "sound/profiles/generic toughguy/event08b.wav", 0x2000},
    {16, "sound/profiles/generic toughguy/event09.wav", 0x2000},
    {17, "sound/profiles/generic toughguy/event09b.wav", 0x2000},
    {18, "sound/profiles/generic toughguy/event10.wav", 0x2000},
    {19, "sound/profiles/generic toughguy/event10b.wav", 0x2000},
    {20, "sound/profiles/generic toughguy/event11.wav", 0x2000},
    {21, "sound/profiles/generic toughguy/event11b.wav", 0x2000},
    {22, "sound/profiles/generic toughguy/event12.wav", 0x2000},
    {23, "sound/profiles/generic toughguy/event12b.wav", 0x2000},
    {24, "sound/profiles/generic toughguy/event13.wav", 0x2000},
    {25, "sound/profiles/generic toughguy/event13b.wav", 0x2000},
    {26, "sound/profiles/generic toughguy/event14.wav", 0x2000},
    {27, "sound/profiles/generic toughguy/event17.wav", 0x2000},
    {28, "sound/profiles/generic toughguy/event17b.wav", 0x2000},
    {29, "sound/profiles/generic toughguy/event19.wav", 0x2000},
    {30, "sound/profiles/generic toughguy/event20.wav", 0x2000},
    {31, "sound/profiles/generic toughguy/event21.wav", 0x2000},
    {32, "sound/profiles/generic toughguy/event21b.wav", 0x2000},
    {33, "sound/profiles/generic toughguy/event23.wav", 0x2000},
    {34, "sound/profiles/generic toughguy/event25.wav", 0x2000},
    {35, "sound/profiles/generic toughguy/event27.wav", 0x2000},
    {36, "sound/profiles/generic toughguy/event28.wav", 0x2000},
    {37, "sound/profiles/generic toughguy/event29.wav", 0x2000},
    {38, "sound/profiles/generic toughguy/event30.wav", 0x2000},
    {39, "sound/profiles/generic toughguy/event31.wav", 0x2000},
    {40, "sound/profiles/generic toughguy/event32.wav", 0x2000},
    {41, "sound/profiles/generic toughguy/event33.wav", 0x2000},
    {42, "sound/profiles/generic toughguy/event35.wav", 0x2000},
    {43, "sound/profiles/generic toughguy/event36.wav", 0x2000},
    {44, "sound/profiles/generic toughguy/event38.wav", 0x2000},
    {45, "sound/profiles/generic toughguy/event40a.wav", 0x2000},
    {46, "sound/profiles/generic toughguy/event40b.wav", 0x2000},
    {47, "sound/profiles/generic toughguy/event40c.wav", 0x2000},
    {48, "sound/profiles/generic/Mscream1.wav", 0x2000},
    {49, "sound/profiles/generic/Mscream2.wav", 0x2000},
    {50, "sound/profiles/generic/Mscream3.wav", 0x2000},
    {51, "sound/profiles/generic/Mscream4.wav", 0x2000},
    {52, "sound/profiles/generic/Mscream5.wav", 0x2000},
    {53, "sound/profiles/generic/Mscream6.wav", 0x2000},
    {54, "sound/profiles/generic/Mscream7.wav", 0x2000},
    {55, "sound/profiles/generic/Mscream8.wav", 0x2000},
    {56, "sound/profiles/generic/Mscream9.wav", 0x2000},
    {57, "sound/profiles/generic/Mscream10.wav", 0x2000},
}};

// Gruppe 1: Tabelle 0x59ee98 (Zeiger 0x5a339c), 58 Einträge mit Pfad.
constexpr std::array<VoiceDef, 58> kVoice1 = {{
    {0, "sound/profiles/generic hardgal/event01.wav", 0x2000},
    {1, "sound/profiles/generic hardgal/event01b.wav", 0x2000},
    {2, "sound/profiles/generic hardgal/event02.wav", 0x2000},
    {3, "sound/profiles/generic hardgal/event02b.wav", 0x2000},
    {4, "sound/profiles/generic hardgal/event03.wav", 0x2000},
    {5, "sound/profiles/generic hardgal/event03b.wav", 0x2000},
    {6, "sound/profiles/generic hardgal/event04.wav", 0x2000},
    {7, "sound/profiles/generic hardgal/event04b.wav", 0x2000},
    {8, "sound/profiles/generic hardgal/event05.wav", 0x2000},
    {9, "sound/profiles/generic hardgal/event05b.wav", 0x2000},
    {10, "sound/profiles/generic hardgal/event06.wav", 0x2000},
    {11, "sound/profiles/generic hardgal/event06b.wav", 0x2000},
    {12, "sound/profiles/generic hardgal/event07.wav", 0x2000},
    {13, "sound/profiles/generic hardgal/event07b.wav", 0x2000},
    {14, "sound/profiles/generic hardgal/event08.wav", 0x2000},
    {15, "sound/profiles/generic hardgal/event08b.wav", 0x2000},
    {16, "sound/profiles/generic hardgal/event09.wav", 0x2000},
    {17, "sound/profiles/generic hardgal/event09b.wav", 0x2000},
    {18, "sound/profiles/generic hardgal/event10.wav", 0x2000},
    {19, "sound/profiles/generic hardgal/event10b.wav", 0x2000},
    {20, "sound/profiles/generic hardgal/event11.wav", 0x2000},
    {21, "sound/profiles/generic hardgal/event11b.wav", 0x2000},
    {22, "sound/profiles/generic hardgal/event12.wav", 0x2000},
    {23, "sound/profiles/generic hardgal/event12b.wav", 0x2000},
    {24, "sound/profiles/generic hardgal/event13.wav", 0x2000},
    {25, "sound/profiles/generic hardgal/event13b.wav", 0x2000},
    {26, "sound/profiles/generic hardgal/event14.wav", 0x2000},
    {27, "sound/profiles/generic hardgal/event17.wav", 0x2000},
    {28, "sound/profiles/generic hardgal/event17b.wav", 0x2000},
    {29, "sound/profiles/generic hardgal/event19.wav", 0x2000},
    {30, "sound/profiles/generic hardgal/event20.wav", 0x2000},
    {31, "sound/profiles/generic hardgal/event21.wav", 0x2000},
    {32, "sound/profiles/generic hardgal/event21b.wav", 0x2000},
    {33, "sound/profiles/generic hardgal/event23.wav", 0x2000},
    {34, "sound/profiles/generic hardgal/event25.wav", 0x2000},
    {35, "sound/profiles/generic hardgal/event27.wav", 0x2000},
    {36, "sound/profiles/generic hardgal/event28.wav", 0x2000},
    {37, "sound/profiles/generic hardgal/event29.wav", 0x2000},
    {38, "sound/profiles/generic hardgal/event30.wav", 0x2000},
    {39, "sound/profiles/generic hardgal/event31.wav", 0x2000},
    {40, "sound/profiles/generic hardgal/event32.wav", 0x2000},
    {41, "sound/profiles/generic hardgal/event33.wav", 0x2000},
    {42, "sound/profiles/generic hardgal/event35.wav", 0x2000},
    {43, "sound/profiles/generic hardgal/event36.wav", 0x2000},
    {44, "sound/profiles/generic hardgal/event38.wav", 0x2000},
    {45, "sound/profiles/generic hardgal/event40a.wav", 0x2000},
    {46, "sound/profiles/generic hardgal/event40b.wav", 0x2000},
    {47, "sound/profiles/generic hardgal/event40c.wav", 0x2000},
    {48, "sound/profiles/generic/Fscream1.wav", 0x2000},
    {49, "sound/profiles/generic/Fscream2.wav", 0x2000},
    {50, "sound/profiles/generic/Fscream3.wav", 0x2000},
    {51, "sound/profiles/generic/Fscream4.wav", 0x2000},
    {52, "sound/profiles/generic/Fscream5.wav", 0x2000},
    {53, "sound/profiles/generic/Fscream6.wav", 0x2000},
    {54, "sound/profiles/generic/Fscream1.wav", 0x2000},
    {55, "sound/profiles/generic/Fscream2.wav", 0x2000},
    {56, "sound/profiles/generic/Fscream3.wav", 0x2000},
    {57, "sound/profiles/generic/Fscream4.wav", 0x2000},
}};

// Gruppe 3: Tabelle 0x59f738 (Zeiger 0x5a33a4), 6 Einträge mit Pfad.
constexpr std::array<VoiceDef, 6> kVoice3 = {{
    {0, "sound/profiles/generic characters/MB event01.wav", 0x2000},
    {2, "sound/profiles/generic characters/MB event01.wav", 0x2000},
    {6, "sound/profiles/generic characters/MB event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/MB event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/MB event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/MB event04.wav", 0x2000},
}};

// Gruppe 4: Tabelle 0x59ffd8 (Zeiger 0x5a33a8), 6 Einträge mit Pfad.
constexpr std::array<VoiceDef, 6> kVoice4 = {{
    {0, "sound/profiles/generic characters/CC event01.wav", 0x2000},
    {2, "sound/profiles/generic characters/CC event01.wav", 0x2000},
    {6, "sound/profiles/generic characters/CC event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/CC event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/CC event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/CC event04.wav", 0x2000},
}};

// Gruppe 5: Tabelle 0x5a0878 (Zeiger 0x5a33ac), 6 Einträge mit Pfad.
constexpr std::array<VoiceDef, 6> kVoice5 = {{
    {0, "sound/profiles/generic characters/MM event01.wav", 0x2000},
    {2, "sound/profiles/generic characters/MM event01.wav", 0x2000},
    {6, "sound/profiles/generic characters/MM event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/MM event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/MM event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/MM event04.wav", 0x2000},
}};

// Gruppe 6: Tabelle 0x5a1118 (Zeiger 0x5a33b0), 15 Einträge mit Pfad.
constexpr std::array<VoiceDef, 15> kVoice6 = {{
    {0, "sound/profiles/generic characters/ED event01a.wav", 0x2000},
    {2, "sound/profiles/generic characters/ED event01b.wav", 0x2000},
    {6, "sound/profiles/generic characters/ED event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/ED event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/ED event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/ED event04.wav", 0x2000},
    {58, "Sound/Profiles/ensigns/D retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/D retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/D medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/D retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/D Lt dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/D Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/D time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/D miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/D retclear.wav", 0x2000},
}};

// Gruppe 7: Tabelle 0x5a19b8 (Zeiger 0x5a33b4), 9 Einträge mit Pfad.
constexpr std::array<VoiceDef, 9> kVoice7 = {{
    {58, "Sound/Profiles/ensigns/K retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/K retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/K medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/K retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/K Lt dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/K Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/K time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/K miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/K retclear.wav", 0x2000},
}};

// Gruppe 8: Tabelle 0x5a2258 (Zeiger 0x5a33b8), 10 Einträge mit Pfad.
constexpr std::array<VoiceDef, 10> kVoice8 = {{
    {58, "Sound/Profiles/ensigns/B retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/B retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/B medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/B retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/B Lt dead.wav", 0x2000},
    {63, "Sound/Profiles/ensigns/B Maj dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/B Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/B time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/B miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/B retclear.wav", 0x2000},
}};

// Gruppe 9: Tabelle 0x5a2af8 (Zeiger 0x5a33bc), 10 Einträge mit Pfad.
constexpr std::array<VoiceDef, 10> kVoice9 = {{
    {58, "Sound/Profiles/ensigns/I retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/I retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/I medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/I retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/I Lt dead.wav", 0x2000},
    {63, "Sound/Profiles/ensigns/I Maj dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/I Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/I time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/I miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/I retclear.wav", 0x2000},
}};

// Gruppe 2: 0x5bb818 im BSS, zur Laufzeit gefüllt (ton-video.md 7.5), hier leer.
constexpr std::array<std::span<const VoiceDef>, kVoiceGroupCount> kVoiceGroups = {
    kVoice0, kVoice1, std::span<const VoiceDef>{}, kVoice3, kVoice4, kVoice5, kVoice6, kVoice7, kVoice8, kVoice9,
};

char lower(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

}  // namespace

std::span<const EffectDef> effect_table() {
    return kEffects;
}

const EffectDef* effect_def(int id) {
    if (id < 0 || id >= kEffectCount) return nullptr;
    return &kEffects[static_cast<size_t>(id)];
}

std::span<const MusicDef> music_table() {
    return kMusic;
}

const MusicDef* music_def(int track) {
    if (track < 0 || track >= kMusicTableSize) return nullptr;
    return &kMusic[static_cast<size_t>(track)];
}

std::span<const VoiceDef> voice_group(int group) {
    if (group < 0 || group >= kVoiceGroupCount) return {};
    return kVoiceGroups[static_cast<size_t>(group)];
}

std::string_view voice_path(int group, int entry) {
    for (const VoiceDef& v : voice_group(group))
        if (v.entry == entry) return v.path;
    return {};
}

std::string localized_sound_path(std::string_view path, std::string_view language_ext) {
    // _splitpath: Ordner bis einschließlich des letzten '/' oder '\', Endung ab dem letzten '.' im Dateinamen.
    const size_t slash = path.find_last_of("/\\");
    const size_t name_at = slash == std::string_view::npos ? 0 : slash + 1;
    size_t dot = path.rfind('.');
    if (dot == std::string_view::npos || dot < name_at) dot = path.size();
    std::string out(path.substr(0, dot));
    out += '_';  // 0x561040
    out += language_ext;
    out += path.substr(dot);
    return out;
}

bool wants_localized_sound(std::string_view language_ext) {
    if (language_ext.empty()) return false;
    constexpr std::string_view kEnglish = "eng";
    if (language_ext.size() != kEnglish.size()) return true;
    for (size_t i = 0; i < kEnglish.size(); ++i)
        if (lower(language_ext[i]) != kEnglish[i]) return true;
    return false;
}

int sound_rate_for_quality(int quality) {
    if (quality == 0) return 22050;  // ABWEICHUNG: Original 22000 (0x4f3ab0), übliche Geräterate stattdessen
    if (quality == 2) return 48000;
    return 44100;
}

}  // namespace restta::audio
