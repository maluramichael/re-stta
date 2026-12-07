// Tabellen der Exe für das Skript C1M5 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft. Datentest: tests/mission/test_c1m5.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF, Zeilen zu drei int32 {Kopf, Sprache, Text}, Ende {-1, -1, 0}): 0x56edf0 (eine
//    Zeile), 0x56ee08 (eine), 0x56ee20 (zwei Zeilen, Ende bei 0x56ee38), 0x56ee48 (eine). Gelesen über send_1713_530c70
//    aus fn_4b6d20 (SS1, 0x93a, Ziel 3, Ziel 5).
// 2. Sequenzen: Pfade 0x56f024, 0x56f004, 0x56efec, 0x56efd4, 0x56efbc, 0x56efa0, 0x56ef84 (push vor
//    scripted_sequence_load_51ad50 in Create; Ablage +0x20, +0x24, +0x2c, +0x30, +0x34, +0x38, +0x3c). Der Schalter
//    camera stammt aus den Dateien unter export/sse/c1m5 (Datentest).
// 3. Pioniere: Zeigertabelle 0x56eda4 (3 Zeiger auf Eintragsnamen der Sequenz ss2, gelesen bei 0x91a).
// 4. Punkte: Töne 0x56edb0 (5 x 3 float, Schritt 12, Index +0xe4), Symbole 0x56ed98, 0x56ed88, Marke 0x56ed78.
// 5. Einzelwerte: Gleitkommakonstanten 0x55c850, 0x55c4e4, 0x55c380, 0x55c550, 0x55c3ec, 0x55c344, 0x55c484;
//    Sofortwerte im Code von fn_4b6d20 (0x41200000 zweimal, 0x40000000, 0x3f800000, 0x2a6, 0x2b0, 0x95, 0x94, 0x200,
//    0x13, 0x74, 0xba/0xbb, 0x20c als Ende der sechs Plätze ab 0x1f4), von dispatch_113_create_6_objects_4b7dc0 (Typen
//    0x74, 0x6f, 0x8e, 0x24, Tiefen 0xc2c80000 und 0xc3960000) und dispatch_113_computer_4b80b0 (192, 484, Typ 0x13);
//    Leveltabelle 0x596478 Eintrag 7 +0x74.
// Nur Zahlen, Pfade und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m5.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m5Dialogue, kC1m5DialogueCount> kDialogues = {{
    {0, 0x56edf0, {0x9, 0x8f, 0x387, -1, -1, 0}, 1},
    {1, 0x56ee08, {0x17, 0x90, 0x395, -1, -1, 0}, 1},
    {2, 0x56ee20, {0x9, 0x91, 0x387, 0x1, 0x92, 0x37f}, 2},
    {3, 0x56ee48, {0x9, 0x93, 0x387, -1, -1, 0}, 1},
}};

// camera: aus der Datei der Installation (Komponente "Camera" mit Befehl "1 1"), nicht aus der Exe; Datentest.
constexpr std::array<C1m5SequenceFile, kC1m5SequenceCount> kSequences = {{
    {C1m5Sequence::Initialise, 0x56f024, "Export/SSE/c1m5/c1m5s2Initialise.SSE", false},
    {C1m5Sequence::DropShip, 0x56f004, "Export/SSE/c1m5/DropShip.SSE", true},
    {C1m5Sequence::Ss2, 0x56efec, "Export/SSE/c1m5/ss2.SSE", true},
    {C1m5Sequence::Ss3, 0x56efd4, "Export/SSE/c1m5/ss3.SSE", true},
    {C1m5Sequence::Ss4, 0x56efbc, "Export/SSE/c1m5/ss4.SSE", true},
    {C1m5Sequence::RetIn, 0x56efa0, "Export/SSE/c1m5/Ret-in.SSE", false},
    {C1m5Sequence::RetOut, 0x56ef84, "Export/SSE/c1m5/Ret-out.SSE", true},
}};

constexpr std::array<C1m5Engineer, kC1m5EngineerCount> kEngineers = {{
    {0x56eda4, 0x56ee70, "Eng01"},
    {0x56eda8, 0x56ee68, "Eng02"},
    {0x56edac, 0x56ee60, "Eng03"},
}};

constexpr std::array<C1m5Point, kC1m5AmbientCount> kAmbient = {{
    {0x56edb0, {731.0f, 487.0f, 16.0f}},
    {0x56edbc, {772.0f, 470.0f, 16.0f}},
    {0x56edc8, {750.0f, 510.0f, 16.0f}},
    {0x56edd4, {771.0f, 501.0f, 23.0f}},
    {0x56ede0, {805.0f, 515.0f, 16.0f}},
}};

constexpr C1m5Values kValues = {
    {0x56ed98, {167.5f, 307.0f, 34.7f}},  // icon_ss1
    {0x56ed88, {209.5f, 775.0f, 25.7f}},  // icon_ss2
    {0x56ed78, {189.5f, 476.0f, 51.7f}},  // marker
    0.47f,                                // sound_interval 0x55c850
    15.0f,                                // ss2_reset_seconds 0x55c4e4
    8.0f,                                 // dropship_seconds 0x55c380
    60.0f,                                // civil_ship_seconds 0x55c550
    10.0f,                                // objective5_seconds 0x55c3ec
    5.0f,                                 // fail_seconds 0x55c344
    10.0f,                                // fail_start 0x41200000
    10.0f,                                // family_radius 0x41200000
    2.0f,                                 // flare_rate 0x40000000
    1.0f,                                 // civil_ship_rate 0x3f800000
    {192.0f, 484.0f, 0.0f},               // hopper_position (0x4b80b0)
    250.0f,                               // hopper_height 0x55c484
    -100.0f,                              // object_depth 0xc2c80000
    -300.0f,                              // capsule_depth 0xc3960000
    0x2a6,                                // objective_base
    0x2b0,                                // failure_line
    14,                                   // battle_music 0x596478 + 7 * 200 + 0x74
    8,                                    // victory_music
    0x95,                                 // ambient_effect
    0x94,                                 // flare_effect
    0x13,                                 // hopper_type
    0x74,                                 // engineer_type
    0x6f,                                 // civilian_type
    0x8e,                                 // child_type
    0x24,                                 // capsule_type
    0xba,                                 // capture_first
    0xbb,                                 // capture_last
    6,                                    // capture_slots ((0x20c - 0x1f4) / 4)
    0x200,                                // sound_group
};

}  // namespace

std::span<const C1m5Dialogue> c1m5_dialogues() {
    return kDialogues;
}
std::span<const C1m5SequenceFile> c1m5_sequences() {
    return kSequences;
}
std::span<const C1m5Engineer> c1m5_engineers() {
    return kEngineers;
}
std::span<const C1m5Point> c1m5_ambient_points() {
    return kAmbient;
}
const C1m5Values& c1m5_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
