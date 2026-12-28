// Exe-Tabellen der Zugvorlagen und der Gesichter (game/units/preset_table.h).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000).
//
// Vorlagen von platoon_new_preset_4af160 (0x4af160): vier Einheitentabellen 0x593060, 0x593310, 0x5935c0, 0x593870,
// je 57 (0x39) Einträge zu 12 Byte, Abstand 0x2b0; zwischen den Tabellen liegt je ein Doppelwort 0 (0x59330c,
// 0x5935bc, 0x59386c), das die Schleife nicht liest, hinter der letzten gleich die Zeichenkette 0x593b1c. Feldaufbau
// je Eintrag:
//   +0x00 char*  Name des Soldaten; Nullzeiger = Platz leer (0x4af1dc "mov eax, [ebx]; test eax, eax; jz")
//   +0x04 int32  Rang, nach Soldat +0x54
//   +0x08 int32  Gesicht, nach Soldat +0x84 (Index in die Gesichtertabelle)
// Leser: 0x4af160 lädt per Sprungtabelle 0x4af398 für which 0..3 Tabelle und Levelnamen (mov ebx, 0x593060 bei
// 0x4af181 usw.; mov eax, [0x59647c] bei 0x4af17c usw.). Die Levelnamen sind +0x04 der Einträge 0, 2, 3, 1 der
// Leveltabelle 0x596478 (mission/level_table.cpp); game/units steht unter mission und trägt sie darum als Text.
// Belegte Plätze (sonst alles 0): Vorlage 0 nur Platz 36; Vorlagen 1 und 3 die Plätze 36 bis 47 (gleiche Einträge);
// Vorlage 2 die Plätze 0 bis 4, 6 bis 11 und 36.
//
// Vorlage des neuen Kampagnenzugs (platoon_new_from_template_4af050, 0x4af050): Tabelle 0x592db0 bis 0x59305c, 57
// Einträge zu 12 Byte wie oben, belegt die Plätze 0 bis 17 und 36. Die Schleife läuft mit dem Zeiger bis 0x59305c
// (Vergleichswert im Code bei 0x4af140); beim Eintrag 0x592f60 (Platz 36, Vergleichswerte bei 0x4af0b2 und 0x4af0d0)
// nimmt sie Name und
// Gesicht aus dem Zugblock statt aus der Tabelle, der Name dort ist ein Platzhalter.
//
// Gesichtertabelle 0x592488 bis 0x592dac: 117 Einträge zu 20 (0x14) Byte, Feldaufbau in preset_table.h. Leser:
// table_592488_entry 0x4b0040 (Adresse des Eintrags), table_592488_field4_of_84_4aeab0 (Feld +4), 0x4af160 und 0x4af050
// (Feld +4 wählt den Grundtyp 0x7b statt 0x7a), sound_table_592498_each_4f4810 (Feld +0x10). Leere Pfade sind Zeiger
// auf die leere Zeichenkette 0x5b188c (Einträge 0, 1, 20, 21, 82, 83, 106).
//
// Texte: Namen der Soldaten stehen nur als Quellenadresse und Locale-Zeile in der Tabelle (preset_table.h). "Johnny"
// (0x58b780) ist ein festes Literal der Exe (auch Vorgabe-Leutnant im Bildschirm des neuen Zugs, strncpy aus 0x58b780,
// src/re/game/text_w24_11.cpp); LocaleData line471 hat denselben Text. Ob das Original line471 je liest, ist nicht
// belegt; die Zeile dient hier nur als Textquelle ohne Spieltext im Repo.
//
// Prüfung: tests/game/test_preset_table.cpp, jedes Feld jedes Eintrags gegen die Exe der Installation.
#include "game/units/preset_table.h"

namespace restta::game::units {

namespace {

// Text, den nur die Exe enthält (keine Zeile in LocaleData).
constexpr PresetText exe_text(uint32_t address) {
    return PresetText{address, -1};
}
constexpr PresetText kJohnny{0x58b780, 471};

constexpr PresetUnit unit(PresetText name, int32_t rank, int32_t face) {
    return PresetUnit{name, rank, face};
}

// Erster Truppplatz; die Vorlagen belegen ab hier.
constexpr int kSquad = game_data::kLieutenantSlot;

// Die zwölf Plätze 36..47 der Vorlagen 1 und 3 (Tabellen 0x593310 und 0x593870 sind ab Platz 36 gleich).
constexpr void fill_squad(PresetUnits& t) {
    t[kSquad] = unit(kJohnny, 4, 2);
    t[kSquad + 1] = unit(exe_text(0x593c44), 0, 84);
    t[kSquad + 2] = unit(exe_text(0x593c30), 0, 85);
    t[kSquad + 3] = unit(exe_text(0x593c20), 0, 23);
    t[kSquad + 4] = unit(exe_text(0x593c10), 0, 24);
    t[kSquad + 5] = unit(exe_text(0x593c00), 0, 25);
    t[kSquad + 6] = unit(exe_text(0x593b1c), 3, 30);
    t[kSquad + 7] = unit(exe_text(0x593bdc), 0, 26);
    t[kSquad + 8] = unit(exe_text(0x593bd0), 0, 27);
    t[kSquad + 9] = unit(exe_text(0x593bc0), 0, 28);
    t[kSquad + 10] = unit(exe_text(0x593bac), 0, 29);
    t[kSquad + 11] = unit(exe_text(0x593b9c), 0, 87);
}

// Vorlage 0, 0x593060 (C1M1A).
constexpr PresetUnits make_preset_0() {
    PresetUnits t{};
    t[kSquad] = unit(kJohnny, 4, 2);  // 0x593210
    return t;
}

// Vorlage 1, 0x593310 (C1M1B): Einträge 0x5934c0 bis 0x593544.
constexpr PresetUnits make_preset_1() {
    PresetUnits t{};
    fill_squad(t);
    return t;
}

// Vorlage 2, 0x5935c0 (C1M1C).
constexpr PresetUnits make_preset_2() {
    PresetUnits t{};
    t[0] = unit(exe_text(0x593c54), 2, 22);   // 0x5935c0
    t[1] = unit(exe_text(0x593c44), 0, 84);   // 0x5935cc
    t[2] = unit(exe_text(0x593c30), 0, 85);   // 0x5935d8
    t[3] = unit(exe_text(0x593c20), 0, 23);   // 0x5935e4
    t[4] = unit(exe_text(0x593c10), 0, 24);   // 0x5935f0
    t[6] = unit(exe_text(0x593bec), 3, 86);   // 0x593608
    t[7] = unit(exe_text(0x593bdc), 0, 26);   // 0x593614
    t[8] = unit(exe_text(0x593bd0), 0, 27);   // 0x593620
    t[9] = unit(exe_text(0x593bc0), 0, 28);   // 0x59362c
    t[10] = unit(exe_text(0x593bac), 0, 29);  // 0x593638
    t[11] = unit(exe_text(0x593b9c), 0, 87);  // 0x593644
    t[kSquad] = unit(kJohnny, 4, 2);          // 0x593770
    return t;
}

// Vorlage 3, 0x593870 (C1M1D): Einträge 0x593a20 bis 0x593aa4.
constexpr PresetUnits make_preset_3() {
    PresetUnits t{};
    fill_squad(t);
    return t;
}

// Vorlage des neuen Kampagnenzugs, 0x592db0.
constexpr PresetUnits make_template() {
    PresetUnits t{};
    t[0] = unit(exe_text(0x593c54), 2, 22);      // 0x592db0
    t[1] = unit(exe_text(0x593c44), 0, 84);      // 0x592dbc
    t[2] = unit(exe_text(0x593c30), 0, 85);      // 0x592dc8
    t[3] = unit(exe_text(0x593c20), 0, 23);      // 0x592dd4
    t[4] = unit(exe_text(0x593c10), 0, 24);      // 0x592de0
    t[5] = unit(exe_text(0x593c00), 0, 25);      // 0x592dec
    t[6] = unit(exe_text(0x593bec), 1, 86);      // 0x592df8
    t[7] = unit(exe_text(0x593bdc), 0, 26);      // 0x592e04
    t[8] = unit(exe_text(0x593bd0), 0, 27);      // 0x592e10
    t[9] = unit(exe_text(0x593bc0), 0, 28);      // 0x592e1c
    t[10] = unit(exe_text(0x593bac), 0, 29);     // 0x592e28
    t[11] = unit(exe_text(0x593b9c), 0, 87);     // 0x592e34
    t[12] = unit(exe_text(0x593b8c), 0, 17);     // 0x592e40
    t[13] = unit(exe_text(0x593b80), 0, 30);     // 0x592e4c
    t[14] = unit(exe_text(0x593b70), 0, 31);     // 0x592e58
    t[15] = unit(exe_text(0x593b60), 0, 32);     // 0x592e64
    t[16] = unit(exe_text(0x593b50), 0, 33);     // 0x592e70
    t[17] = unit(exe_text(0x593b40), 0, 34);     // 0x592e7c
    t[kSquad] = unit(exe_text(0x593b2c), 4, 2);  // 0x592f60, Name und Gesicht ersetzt 0x4af050 aus dem Zugblock
    return t;
}

constexpr PlatoonPreset kPresets[kPresetCount] = {
    {0x593060, "C1M1A", 0x59647c, false, make_preset_0()},  // which 0, Leveltabelle Eintrag 0
    {0x593310, "C1M1B", 0x59660c, true, make_preset_1()},   // which 1, Eintrag 2
    {0x5935c0, "C1M1C", 0x5966d4, false, make_preset_2()},  // which 2, Eintrag 3
    {0x593870, "C1M1D", 0x596544, true, make_preset_3()},   // which 3, Eintrag 1
};

constexpr PresetUnits kTemplate = make_template();

// 0x4af2a2 (which 1 oder 3) bis 0x4af38a: Zeile a = 0x73c8 (Typ 190) für die Plätze 36..40, c = 0x6798 (170) für 41 und
// 47, b = 0x65c4 (167) für 42..46; Reihenfolge der Aufrufe wie hier.
constexpr PresetWeapon kExtraWeapons[] = {
    {kSquad + 0, 190}, {kSquad + 1, 190}, {kSquad + 2, 190}, {kSquad + 3, 190}, {kSquad + 4, 190},  {kSquad + 5, 170},
    {kSquad + 6, 167}, {kSquad + 7, 167}, {kSquad + 8, 167}, {kSquad + 9, 167}, {kSquad + 10, 167}, {kSquad + 11, 170},
};

// Gesichtertabelle 0x592488: index, female, icon, icon_lit, voice_group.
// clang-format off
constexpr FaceEntry kFaces[kFaceCount] = {
    {0, 0, "", "", 0},  // 0
    {1, 0, "", "", 0},  // 1
    {2, 0, "Common/ProfileIcons/Male/PIML_0.ppm", "Common/ProfileIcons/Male/PIML_0_H.ppm", 0},  // 2
    {3, 0, "Common/ProfileIcons/Male/PIML_1.ppm", "Common/ProfileIcons/Male/PIML_1_H.ppm", 0},  // 3
    {4, 0, "Common/ProfileIcons/Male/PIML_2.ppm", "Common/ProfileIcons/Male/PIML_2_H.ppm", 0},  // 4
    {5, 0, "Common/ProfileIcons/Male/PIML_3.ppm", "Common/ProfileIcons/Male/PIML_3_H.ppm", 0},  // 5
    {6, 0, "Common/ProfileIcons/Male/PIML_4.ppm", "Common/ProfileIcons/Male/PIML_4_H.ppm", 0},  // 6
    {7, 0, "Common/ProfileIcons/Male/PIML_5.ppm", "Common/ProfileIcons/Male/PIML_5_H.ppm", 0},  // 7
    {8, 0, "Common/ProfileIcons/Male/PIML_6.ppm", "Common/ProfileIcons/Male/PIML_6_H.ppm", 0},  // 8
    {9, 0, "Common/ProfileIcons/Male/PIML_7.ppm", "Common/ProfileIcons/Male/PIML_7_H.ppm", 0},  // 9
    {10, 0, "Common/ProfileIcons/Male/PIML_8.ppm", "Common/ProfileIcons/Male/PIML_8_H.ppm", 0},  // 10
    {11, 0, "Common/ProfileIcons/Male/PIML_9.ppm", "Common/ProfileIcons/Male/PIML_9_H.ppm", 0},  // 11
    {12, 0, "Common/ProfileIcons/Male/PIML_10.ppm", "Common/ProfileIcons/Male/PIML_10_H.ppm", 0},  // 12
    {13, 0, "Common/ProfileIcons/Male/PIML_11.ppm", "Common/ProfileIcons/Male/PIML_11_H.ppm", 0},  // 13
    {14, 0, "Common/ProfileIcons/Male/PIML_12.ppm", "Common/ProfileIcons/Male/PIML_12_H.ppm", 0},  // 14
    {15, 1, "Common/ProfileIcons/Female/PIFL_0.ppm", "Common/ProfileIcons/Female/PIFL_0_H.ppm", 1},  // 15
    {16, 1, "Common/ProfileIcons/Female/PIFL_1.ppm", "Common/ProfileIcons/Female/PIFL_1_H.ppm", 1},  // 16
    {17, 1, "Common/ProfileIcons/Female/PIFL_2.ppm", "Common/ProfileIcons/Female/PIFL_2_H.ppm", 1},  // 17
    {18, 1, "Common/ProfileIcons/Female/PIFL_3.ppm", "Common/ProfileIcons/Female/PIFL_3_H.ppm", 1},  // 18
    {19, 1, "Common/ProfileIcons/Female/PIFL_4.ppm", "Common/ProfileIcons/Female/PIFL_4_H.ppm", 1},  // 19
    {20, 0, "", "", 0},  // 20
    {21, 0, "", "", 0},  // 21
    {22, 0, "Common/ProfileIcons/Male/PIM_0.ppm", "Common/ProfileIcons/Male/PIM_0_H.ppm", 0},  // 22
    {23, 0, "Common/ProfileIcons/Male/PIM_1.ppm", "Common/ProfileIcons/Male/PIM_1_H.ppm", 0},  // 23
    {24, 0, "Common/ProfileIcons/Male/PIM_2.ppm", "Common/ProfileIcons/Male/PIM_2_H.ppm", 0},  // 24
    {25, 0, "Common/ProfileIcons/Male/PIM_3.ppm", "Common/ProfileIcons/Male/PIM_3_H.ppm", 0},  // 25
    {26, 0, "Common/ProfileIcons/Male/PIM_4.ppm", "Common/ProfileIcons/Male/PIM_4_H.ppm", 0},  // 26
    {27, 0, "Common/ProfileIcons/Male/PIM_5.ppm", "Common/ProfileIcons/Male/PIM_5_H.ppm", 0},  // 27
    {28, 0, "Common/ProfileIcons/Male/PIM_6.ppm", "Common/ProfileIcons/Male/PIM_6_H.ppm", 0},  // 28
    {29, 0, "Common/ProfileIcons/Male/PIM_7.ppm", "Common/ProfileIcons/Male/PIM_7_H.ppm", 0},  // 29
    {30, 0, "Common/ProfileIcons/Male/PIM_8.ppm", "Common/ProfileIcons/Male/PIM_8_H.ppm", 0},  // 30
    {31, 0, "Common/ProfileIcons/Male/PIM_9.ppm", "Common/ProfileIcons/Male/PIM_9_H.ppm", 0},  // 31
    {32, 0, "Common/ProfileIcons/Male/PIM_10.ppm", "Common/ProfileIcons/Male/PIM_10_H.ppm", 0},  // 32
    {33, 0, "Common/ProfileIcons/Male/PIM_11.ppm", "Common/ProfileIcons/Male/PIM_11_H.ppm", 0},  // 33
    {34, 0, "Common/ProfileIcons/Male/PIM_12.ppm", "Common/ProfileIcons/Male/PIM_12_H.ppm", 0},  // 34
    {35, 0, "Common/ProfileIcons/Male/PIM_13.ppm", "Common/ProfileIcons/Male/PIM_13_H.ppm", 0},  // 35
    {36, 0, "Common/ProfileIcons/Male/PIM_14.ppm", "Common/ProfileIcons/Male/PIM_14_H.ppm", 0},  // 36
    {37, 0, "Common/ProfileIcons/Male/PIM_15.ppm", "Common/ProfileIcons/Male/PIM_15_H.ppm", 0},  // 37
    {38, 0, "Common/ProfileIcons/Male/PIM_16.ppm", "Common/ProfileIcons/Male/PIM_16_H.ppm", 0},  // 38
    {39, 0, "Common/ProfileIcons/Male/PIM_17.ppm", "Common/ProfileIcons/Male/PIM_17_H.ppm", 0},  // 39
    {40, 0, "Common/ProfileIcons/Male/PIM_18.ppm", "Common/ProfileIcons/Male/PIM_18_H.ppm", 0},  // 40
    {41, 0, "Common/ProfileIcons/Male/PIM_19.ppm", "Common/ProfileIcons/Male/PIM_19_H.ppm", 0},  // 41
    {42, 0, "Common/ProfileIcons/Male/PIM_20.ppm", "Common/ProfileIcons/Male/PIM_20_H.ppm", 0},  // 42
    {43, 0, "Common/ProfileIcons/Male/PIM_21.ppm", "Common/ProfileIcons/Male/PIM_21_H.ppm", 0},  // 43
    {44, 0, "Common/ProfileIcons/Male/PIM_22.ppm", "Common/ProfileIcons/Male/PIM_22_H.ppm", 0},  // 44
    {45, 0, "Common/ProfileIcons/Male/PIM_23.ppm", "Common/ProfileIcons/Male/PIM_23_H.ppm", 0},  // 45
    {46, 0, "Common/ProfileIcons/Male/PIM_24.ppm", "Common/ProfileIcons/Male/PIM_24_H.ppm", 0},  // 46
    {47, 0, "Common/ProfileIcons/Male/PIM_25.ppm", "Common/ProfileIcons/Male/PIM_25_H.ppm", 0},  // 47
    {48, 0, "Common/ProfileIcons/Male/PIM_26.ppm", "Common/ProfileIcons/Male/PIM_26_H.ppm", 0},  // 48
    {49, 0, "Common/ProfileIcons/Male/PIM_27.ppm", "Common/ProfileIcons/Male/PIM_27_H.ppm", 0},  // 49
    {50, 0, "Common/ProfileIcons/Male/PIM_28.ppm", "Common/ProfileIcons/Male/PIM_28_H.ppm", 0},  // 50
    {51, 0, "Common/ProfileIcons/Male/PIM_29.ppm", "Common/ProfileIcons/Male/PIM_29_H.ppm", 0},  // 51
    {52, 0, "Common/ProfileIcons/Male/PIM_30.ppm", "Common/ProfileIcons/Male/PIM_30_H.ppm", 0},  // 52
    {53, 0, "Common/ProfileIcons/Male/PIM_31.ppm", "Common/ProfileIcons/Male/PIM_31_H.ppm", 0},  // 53
    {54, 0, "Common/ProfileIcons/Male/PIM_32.ppm", "Common/ProfileIcons/Male/PIM_32_H.ppm", 0},  // 54
    {55, 0, "Common/ProfileIcons/Male/PIM_33.ppm", "Common/ProfileIcons/Male/PIM_33_H.ppm", 0},  // 55
    {56, 0, "Common/ProfileIcons/Male/PIM_34.ppm", "Common/ProfileIcons/Male/PIM_34_H.ppm", 0},  // 56
    {57, 0, "Common/ProfileIcons/Male/PIM_35.ppm", "Common/ProfileIcons/Male/PIM_35_H.ppm", 0},  // 57
    {58, 0, "Common/ProfileIcons/Male/PIM_36.ppm", "Common/ProfileIcons/Male/PIM_36_H.ppm", 0},  // 58
    {59, 0, "Common/ProfileIcons/Male/PIM_37.ppm", "Common/ProfileIcons/Male/PIM_37_H.ppm", 0},  // 59
    {60, 0, "Common/ProfileIcons/Male/PIM_38.ppm", "Common/ProfileIcons/Male/PIM_38_H.ppm", 0},  // 60
    {61, 0, "Common/ProfileIcons/Male/PIM_39.ppm", "Common/ProfileIcons/Male/PIM_39_H.ppm", 0},  // 61
    {62, 0, "Common/ProfileIcons/Male/PIM_40.ppm", "Common/ProfileIcons/Male/PIM_40_H.ppm", 0},  // 62
    {63, 0, "Common/ProfileIcons/Male/PIM_41.ppm", "Common/ProfileIcons/Male/PIM_41_H.ppm", 0},  // 63
    {64, 0, "Common/ProfileIcons/Male/PIM_42.ppm", "Common/ProfileIcons/Male/PIM_42_H.ppm", 0},  // 64
    {65, 0, "Common/ProfileIcons/Male/PIM_43.ppm", "Common/ProfileIcons/Male/PIM_43_H.ppm", 0},  // 65
    {66, 0, "Common/ProfileIcons/Male/PIM_44.ppm", "Common/ProfileIcons/Male/PIM_44_H.ppm", 0},  // 66
    {67, 0, "Common/ProfileIcons/Male/PIM_45.ppm", "Common/ProfileIcons/Male/PIM_45_H.ppm", 0},  // 67
    {68, 0, "Common/ProfileIcons/Male/PIM_46.ppm", "Common/ProfileIcons/Male/PIM_46_H.ppm", 0},  // 68
    {69, 0, "Common/ProfileIcons/Male/PIM_47.ppm", "Common/ProfileIcons/Male/PIM_47_H.ppm", 0},  // 69
    {70, 0, "Common/ProfileIcons/Male/PIM_48.ppm", "Common/ProfileIcons/Male/PIM_48_H.ppm", 0},  // 70
    {71, 0, "Common/ProfileIcons/Male/PIM_49.ppm", "Common/ProfileIcons/Male/PIM_49_H.ppm", 0},  // 71
    {72, 0, "Common/ProfileIcons/Male/PIM_50.ppm", "Common/ProfileIcons/Male/PIM_50_H.ppm", 0},  // 72
    {73, 0, "Common/ProfileIcons/Male/PIM_51.ppm", "Common/ProfileIcons/Male/PIM_51_H.ppm", 0},  // 73
    {74, 0, "Common/ProfileIcons/Male/PIM_52.ppm", "Common/ProfileIcons/Male/PIM_52_H.ppm", 0},  // 74
    {75, 0, "Common/ProfileIcons/Male/PIM_53.ppm", "Common/ProfileIcons/Male/PIM_53_H.ppm", 0},  // 75
    {76, 0, "Common/ProfileIcons/Male/PIM_54.ppm", "Common/ProfileIcons/Male/PIM_54_H.ppm", 0},  // 76
    {77, 0, "Common/ProfileIcons/Male/PIM_55.ppm", "Common/ProfileIcons/Male/PIM_55_H.ppm", 0},  // 77
    {78, 0, "Common/ProfileIcons/Male/PIM_56.ppm", "Common/ProfileIcons/Male/PIM_56_H.ppm", 0},  // 78
    {79, 0, "Common/ProfileIcons/Male/PIM_57.ppm", "Common/ProfileIcons/Male/PIM_57_H.ppm", 0},  // 79
    {80, 0, "Common/ProfileIcons/Male/PIM_58.ppm", "Common/ProfileIcons/Male/PIM_58_H.ppm", 0},  // 80
    {81, 0, "Common/ProfileIcons/Male/PIM_59.ppm", "Common/ProfileIcons/Male/PIM_59_H.ppm", 0},  // 81
    {82, 0, "", "", 0},  // 82
    {83, 0, "", "", 0},  // 83
    {84, 1, "Common/ProfileIcons/Female/PIF_0.ppm", "Common/ProfileIcons/Female/PIF_0_H.ppm", 1},  // 84
    {85, 1, "Common/ProfileIcons/Female/PIF_1.ppm", "Common/ProfileIcons/Female/PIF_1_H.ppm", 1},  // 85
    {86, 1, "Common/ProfileIcons/Female/PIF_2.ppm", "Common/ProfileIcons/Female/PIF_2_H.ppm", 1},  // 86
    {87, 1, "Common/ProfileIcons/Female/PIF_3.ppm", "Common/ProfileIcons/Female/PIF_3_H.ppm", 1},  // 87
    {88, 1, "Common/ProfileIcons/Female/PIF_4.ppm", "Common/ProfileIcons/Female/PIF_4_H.ppm", 1},  // 88
    {89, 1, "Common/ProfileIcons/Female/PIF_5.ppm", "Common/ProfileIcons/Female/PIF_5_H.ppm", 1},  // 89
    {90, 1, "Common/ProfileIcons/Female/PIF_6.ppm", "Common/ProfileIcons/Female/PIF_6_H.ppm", 1},  // 90
    {91, 1, "Common/ProfileIcons/Female/PIF_7.ppm", "Common/ProfileIcons/Female/PIF_7_H.ppm", 1},  // 91
    {92, 1, "Common/ProfileIcons/Female/PIF_8.ppm", "Common/ProfileIcons/Female/PIF_8_H.ppm", 1},  // 92
    {93, 1, "Common/ProfileIcons/Female/PIF_9.ppm", "Common/ProfileIcons/Female/PIF_9_H.ppm", 1},  // 93
    {94, 1, "Common/ProfileIcons/Female/PIF_10.ppm", "Common/ProfileIcons/Female/PIF_10_H.ppm", 1},  // 94
    {95, 1, "Common/ProfileIcons/Female/PIF_11.ppm", "Common/ProfileIcons/Female/PIF_11_H.ppm", 1},  // 95
    {96, 1, "Common/ProfileIcons/Female/PIF_12.ppm", "Common/ProfileIcons/Female/PIF_12_H.ppm", 1},  // 96
    {97, 1, "Common/ProfileIcons/Female/PIF_13.ppm", "Common/ProfileIcons/Female/PIF_13_H.ppm", 1},  // 97
    {98, 1, "Common/ProfileIcons/Female/PIF_14.ppm", "Common/ProfileIcons/Female/PIF_14_H.ppm", 1},  // 98
    {99, 1, "Common/ProfileIcons/Female/PIF_15.ppm", "Common/ProfileIcons/Female/PIF_15_H.ppm", 1},  // 99
    {100, 1, "Common/ProfileIcons/Female/PIF_16.ppm", "Common/ProfileIcons/Female/PIF_16_H.ppm", 1},  // 100
    {101, 1, "Common/ProfileIcons/Female/PIF_17.ppm", "Common/ProfileIcons/Female/PIF_17_H.ppm", 1},  // 101
    {102, 1, "Common/ProfileIcons/Female/PIF_18.ppm", "Common/ProfileIcons/Female/PIF_18_H.ppm", 1},  // 102
    {103, 1, "Common/ProfileIcons/Female/PIF_19.ppm", "Common/ProfileIcons/Female/PIF_19_H.ppm", 1},  // 103
    {104, 1, "Common/ProfileIcons/Female/PIF_20.ppm", "Common/ProfileIcons/Female/PIF_20_H.ppm", 1},  // 104
    {105, 1, "Common/ProfileIcons/Female/PIF_21.ppm", "Common/ProfileIcons/Female/PIF_21_H.ppm", 1},  // 105
    {106, 0, "", "", 0},  // 106
    {107, 0, "Common/ProfileIcons/Special/Colonel_Cheng.ppm", "Common/ProfileIcons/Special/Colonel_Cheng.ppm", 4},  // 107
    {108, 0, "Common/ProfileIcons/Special/Colonel_Owen.ppm", "Common/ProfileIcons/Special/Colonel_Owen.ppm", 0},  // 108
    {109, 1, "Common/ProfileIcons/Special/Enign_DeSilva.ppm", "Common/ProfileIcons/Special/Enign_DeSilva.ppm", 6},  // 109
    {110, 0, "Common/ProfileIcons/Special/Major_Bishop.ppm", "Common/ProfileIcons/Special/Major_Bishop.ppm", 3},  // 110
    {111, 0, "Common/ProfileIcons/Special/Major_Munroe.ppm", "Common/ProfileIcons/Special/Major_Munroe.ppm", 5},  // 111
    {112, 0, "Common/ProfileIcons/Special/Sergeant_Peatree.ppm", "Common/ProfileIcons/Special/Sergeant_Peatree.ppm",
     0},  // 112
    {113, 0, "Common/ProfileIcons/Special/Lt.Kursov.ppm", "Common/ProfileIcons/Special/Lt.Kursov.ppm", 0},  // 113
    {114, 0, "Common/ProfileIcons/Special/CameraMan.ppm", "Common/ProfileIcons/Special/CameraMan.ppm", 0},  // 114
    {115, 0, "Common/ProfileIcons/Special/Sergeant_Nixon.ppm", "Common/ProfileIcons/Special/Sergeant_Nixon.ppm",
     0},  // 115
    {116, 1, "Common/ProfileIcons/Special/Lt.Col.Chaplain.ppm", "Common/ProfileIcons/Special/Lt.Col.Chaplain.ppm",
     1},  // 116
};
// clang-format on

}  // namespace

std::span<const PlatoonPreset> platoon_presets() {
    return kPresets;
}

const PresetUnits& template_units() {
    return kTemplate;
}

std::span<const PresetWeapon> preset_extra_weapons() {
    return kExtraWeapons;
}

std::span<const FaceEntry> face_table() {
    return kFaces;
}

bool face_is_female(int face) {
    if (face < 0 || face >= kFaceCount) return false;  // ABWEICHUNG siehe preset_table.h
    return kFaces[face].female == 1;
}

std::string_view face_image(int face, bool lit) {
    if (face < 0 || face >= kFaceCount) return {};  // ABWEICHUNG siehe preset_table.h
    return lit ? kFaces[face].icon_lit : kFaces[face].icon;
}

bool face_lit(TypeId suit, TypeId specialist) {
    if (specialist == kNoType) return suit != kNoType;
    // 0x4aecb0: d = Typ - 0x74 ohne Vorzeichen, d <= 9 und (d <= 1 oder d >= 8).
    const uint32_t d = static_cast<uint32_t>(static_cast<int>(specialist) - 0x74);
    return d <= 9 && (d <= 1 || d >= 8);
}

}  // namespace restta::game::units
