// Leveltabelle und Levelnamen der Trainingsknöpfe (mission/level_table.h).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000).
//
// Leveltabelle 0x596478 bis 0x597800: 25 Einträge zu 200 (0xc8) Byte in Kampagnenreihenfolge
// (docs/engine/ki-missionen.md 2.9). Felder, die hier stehen:
//   +0x00 int32  Klasse des Missionsskripts (fn_4edb00 legt die Instanz der Klasse *(0x5b7f28) an)
//   +0x04 char*  Name, zugleich Ordner unter missions/
//   +0x08 char*  Titel der Debug-Levelauswahl (level_select_list_draw_52a280, "[Name]: [Titel]"); Spieltext, steht
//                nicht im Repo, dafür title_line (unten)
//   +0x0c int32  Kampagne 0, 1, 2
//   +0x10 char*  Zusatz ("_d1", "_a1"; leer = Zeiger auf die leere Zeichenkette 0x5b188c)
//   +0x14 char*  Gelände- bzw. Weltname
//   +0xac..+0xc4 int32  Vorgaben der Wanzenlöcher (bughole_init_43cba0 liest +0xac bis +0xc0 aus der Kopie 0x5b7f28)
//   +0x9c int32  Höchstzahl der Luftschläge (counter_below_field_9c_4f22a0 über die Kopie 0x5b7f28)
//   +0x24 uint32 Levelfarbe, aus der view_driver_call_74_534d80 die Nebelfarbe rechnet (world::mission_fog_colour)
//   +0x58 float  Sichtweite; fn_4edb00 übergibt die Kopie 0x5b7f80 als ferne Ebene an view_create_535680
//                (Befund w5-kamera, Vorbereitung Welle 6)
// Die übrigen Felder +0x18 bis +0xa8 (Licht, Himmel, Texturen) gehören der Welt und kommen bei Bedarf dazu.
// Leser: index_by_name_59647c_4f0380 (Suche nach Name), copy_next_name_d8_4b1700 (nächster Level),
// level_select_list_draw_52a280 und next_known_key_index_52a3a0 (Debug-Auswahl), fn_4edb00 (Kopie nach 0x5b7f28 beim
// Missionsstart), bughole_init_43cba0 (Vorgaben der Wanzenlöcher).
//
// Hinter dem letzten Eintrag (ENDGAME, Index 24) liegen ab 0x597800 die Zeichenketten der Tabelle (zuerst der
// Weltname von ENDGAME); copy_next_name_d8_4b1700 läse nach ENDGAME also Text als Zeiger. Darum liefert next_level
// dort nullptr (ABWEICHUNG im Header).
//
// Vergleichsregel der Namenssuche (belegt): index_by_name_59647c_4f0380 läuft mit dem Zeiger 0x59647c in Schritten von
// 0xc8 bis 0x597804 und ruft für jeden Namen __strcmpi 0x54e130 (Function ID, symbols/nvidia-StarshipTroopers-fid.txt).
// Dessen Zweig für das C-Locale (Bedingung [0x5caa48] == 0) faltet nur A bis Z auf a bis z; das ist files::iequals
// in level_index. Dass das Spiel nie ein anderes Locale setzt, ist vermutet (kein setlocale in symbols/); für die
// 25 Namen aus Großbuchstaben, Ziffern und ohne Zeichen über 0x7f macht es keinen Unterschied.
//
// Titel (+0x08): title_line ist die erste Zeile von Locale/LocaleData.eng mit genau diesem Text, sonst -1. Belegt ist
// das nur für C1M1A (Zeile 364, gleicher Text auch in 472) und C1M1D (365, auch 473). Die Titel von C1M1B und
// C1M1C weichen von den Knopftexten der Trainingsauswahl (Zeilen 366, 367) um einen Buchstaben ab, die übrigen 21
// stehen in keiner Zeile. Der Datentest belegt beides gegen die Exe und die Installation.
//
// Levelnamen der Trainingsknöpfe: entry_22_message_52abf0 liest bei Nachricht 5 von Bildschirm 0x31 mit der Kennung
// des Knopfs (TR_1 bis TR_4 = 0x93 bis 0x96) bei 0x52b066 "mov edi, [ecx*4 + 0x58bf4c]". Das ist keine Namenstabelle,
// sondern eine Zahl je Kennung: 0x58c198 bis 0x58c1a4 enthalten 0, 3, 1, 2. Diese Zahl bekommt
// platoon_new_preset_4af160 als Vorlage (which); dessen Sprungtabelle 0x4af398 lädt für which 0 bis 3 den Namen aus
// 0x59647c, 0x59660c, 0x5966d4, 0x596544, also aus den Einträgen 0, 2, 3, 1 der Leveltabelle (+0x04), und kopiert ihn
// nach Zug +0xd8 (CurrentLevel). TR_1 bis TR_4 starten damit C1M1A, C1M1D, C1M1B, C1M1C, die Tabellenreihenfolge der
// Training-Einträge. Die Knopftexte der Trainingsauswahl in LocaleData (Zeilen 363 bis 367: Abbruch, dann vier
// Trainings) stehen in derselben Reihenfolge.
//
// Prüfung: tests/mission/test_level_table.cpp, jedes Feld jeder Zeile gegen die Exe der Installation.
#include "mission/level_table.h"

#include <array>

namespace restta::mission {

namespace {

// Felder: script_class, name, title_line, campaign, suffix, world, bughole_workers (+0xac), bughole_centrebugs (+0xb0),
// unknown_b4, timer_b8_ms, timer_bc_ms, total_bugs (+0xc0), unknown_c4, level_colour (+0x24), view_distance (+0x58),
// medevacs (+0x98), air_strikes (+0x9c).
constexpr std::array<LevelEntry, kLevelCount> kLevels = {{
    {5, "C1M1A", 364, 0, "", "training", 0, 0, 0, 1, 1, 0, 0, 0xff6d6f65u, 1200.0f, 0, 0},           // 0  0x596478
    {8, "C1M1D", 365, 0, "", "training", 0, 0, 0, 1, 1, 0, 0, 0xff6d6f65u, 1200.0f, 0, 0},           // 1  0x596540
    {6, "C1M1B", -1, 0, "", "training", 0, 0, 0, 1, 1, 0, 0, 0xff6d6f65u, 1200.0f, 0, 0},            // 2  0x596608
    {7, "C1M1C", -1, 0, "", "training", 0, 2, 4, 20000, 10000, 15, 20, 0xff6d6f65u, 1200.0f, 0, 0},  // 3  0x5966d0
    {9, "C1M2", -1, 0, "_d1", "klendathu", 5, 2, 1, 20000, 10000, 5, 100, 0xff00105fu, 500.0f, 3, 1,
     true},  // 4  0x596798
    {10, "C1M3", -1, 0, "_d1", "klendathu", 4, 2, 1, 20000, 10000, 5, 100, 0xff05105eu, 500.0f, 3, 1,
     true},                                                                                          // 5  0x596860
    {11, "C1M4", -1, 0, "", "earthish", 3, 2, 2, 20000, 9000, 6, 100, 0xff5a8bdau, 500.0f, 3, 1},    // 6  0x596928
    {12, "C1M5", -1, 0, "_d1", "desert2", 3, 2, 2, 20000, 9000, 6, 100, 0xffceba84u, 500.0f, 3, 1},  // 7  0x5969f0
    {13, "C1M6", -1, 0, "_d1", "desert", 3, 2, 3, 20000, 8000, 10, 80, 0xff6793dcu, 500.0f, 3, 1},   // 8  0x596ab8
    {14, "C1M7", -1, 0, "_d1", "desert", 3, 2, 3, 20000, 8000, 10, 100, 0xff000000u, 200.0f, 0, 0, true},  // 9 0x596b80
    {15, "C2M1", -1, 1, "_a1", "ice", 3, 3, 2, 20000, 7000, 10, 60, 0xffebeff4u, 600.0f, 3, 2},    // 10 0x596c48
    {16, "C2M2", -1, 1, "_d1", "mars", 3, 3, 2, 20000, 7000, 10, 100, 0xff7a3a1fu, 500.0f, 3, 2},  // 11 0x596d10
    {17, "C2M3", -1, 1, "_d1", "jungle", 2, 2, 10, 20000, 1000, -1, 100, 0xff181018u, 350.0f, 3, 2,
     true},                                                                                         // 12 0x596dd8
    {18, "C2M4", -1, 1, "", "earthish", 3, 3, 5, 20000, 6000, 10, 100, 0xff667bc6u, 500.0f, 3, 0},  // 13 0x596ea0
    {19, "C2M5", -1, 1, "_a1", "ice2", 3, 3, 6, 20000, 6000, -1, 100, 0xff9e9b94u, 300.0f, 3, 2},   // 14 0x596f68
    {20, "C2M6", -1, 1, "_d1", "desert", 3, 3, 7, 20000, 5000, 10, 100, 0xff842408u, 500.0f, 3, 2,
     true},                                                                                       // 15 0x597030
    {21, "C2M7", -1, 1, "", "jungle", 0, 4, 12, 1000, 3000, -1, 100, 0xffb5c7d6u, 500.0f, 3, 2},  // 16 0x5970f8
    {22, "C3M1", -1, 2, "_d1", "desert", 3, 4, 4, 20000, 5000, 10, 100, 0xff000000u, 100.0f, 0, 0,
     true},                                                                                              // 17 0x5971c0
    {23, "C3M2", -1, 2, "_a1", "ice2", 3, 4, 5, 20000, 2000, 10, 100, 0xff303e4bu, 400.0f, 3, 2, true},  // 18 0x597288
    {24, "C3M3", -1, 2, "", "jungle", 3, 2, 4, 20000, 2000, 10, 100, 0xff6996dfu, 500.0f, 3, 2},         // 19 0x597350
    {25, "C3M4", -1, 2, "_d1", "klendathu", 3, 2, 6, 20000, 4000, 10, 100, 0xffae8433u, 500.0f, 3, 2},   // 20 0x597418
    {26, "C3M5", -1, 2, "_d1", "klendathu", 0, 2, 10, 20000, 2000, -1, 100, 0xff7093ffu, 500.0f, 3, 0},  // 21 0x5974e0
    {27, "C3M6", -1, 2, "_d1", "klendathu", 3, 3, 6, 20000, 4000, -1, 100, 0xff752e30u, 400.0f, 3, 2},   // 22 0x5975a8
    {28, "C3M7", -1, 2, "_d1", "klendathu", 0, 3, 5, 20000, 4000, -1, 100, 0xff000000u, 200.0f, 0, 0,
     true},  // 23 0x597670
    {29, "ENDGAME", -1, 2, "_d1", "queen_dead", 3, 3, 6, 20000, 4000, 10, 100, 0xff8c2d1eu, 600.0f, 0,
     2},  // 24 0x597738
}};

// TR_1 bis TR_4 (0x93 bis 0x96) -> Vorlage 0, 3, 1, 2 (0x58c198 bis 0x58c1a4) -> Namenszeiger 0x59647c, 0x596544,
// 0x59660c, 0x5966d4 (Sprungtabelle 0x4af398 in platoon_new_preset_4af160).
constexpr std::array<std::string_view, kTrainingLevelCount> kTrainingLevels = {
    "C1M1A",  // TR_1 0x93
    "C1M1D",  // TR_2 0x94
    "C1M1B",  // TR_3 0x95
    "C1M1C",  // TR_4 0x96
};

}  // namespace

std::span<const LevelEntry> level_table() {
    return kLevels;
}

std::span<const std::string_view> training_levels() {
    return kTrainingLevels;
}

}  // namespace restta::mission
