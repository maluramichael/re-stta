// Tabellen der Exe für das Skript C1M1D (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft. Datentest: tests/mission/test_c1m1d.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x57bf10, 17 Einträge zu 24 Byte (bis 0x57c0a7), je sechs int32 wie
//    mission/script.h DialogueDef. Gespielt über set_flag1_send_1713_4e8340 aus c1m1d_event_4ebe80 (Logzeilen
//    "C1M1D: Play SSn dialogue" 0x57c950 bis 0x57c790); c1m1d_mission_handler_4eb210 vergleicht beim Ende (0x1717)
//    mit diesen Adressen. SS-Nummer = Platz in der Tabelle + 1.
// 2. Einzelwerte: Gleitkommakonstanten 0x55c30c, 0x55c358, 0x55c3f0, 0x55c3bc, 0x55c410, 0x55c6e8; Punkte 0x57c0a8,
//    0x57c0b8, 0x57c0c8, 0x57c0e0, 0x57c0f8 (je 3 float); Quaternion 0x57c108 (4 float); Zahlen im Code von 0x4ebe00
//    (Dauer 0x3f800000, Zeilen 0x283), 0x4ec690 (Blick 0xbf800000 in y, sechs Plätze), 0x4ec460 (Waffentypen 0xaa bis
//    0xad, Platz 6 = Offset 0x20c), 0x4eb8a0 (HUD-Bits 1, 8, 2, 4, 0x4000 an owner_flags3060_test_4ae2e0), 0x4eb210
//    (Ladegruppe 0x20000000).
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m1d.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m1dDialogue, kC1m1dDialogueCount> kDialogues = {{
    {1, 0x57bf10, {0xe, 0x67, 0x38c, -1, -1, 0}},   // 0
    {2, 0x57bf28, {0xe, 0x68, 0x38c, -1, -1, 0}},   // 1
    {3, 0x57bf40, {0xe, 0x69, 0x38c, -1, -1, 0}},   // 2
    {4, 0x57bf58, {0xe, 0x6a, 0x38c, -1, -1, 0}},   // 3
    {5, 0x57bf70, {0xe, 0x6b, 0x38c, -1, -1, 0}},   // 4
    {6, 0x57bf88, {0xe, 0x6c, 0x38c, -1, -1, 0}},   // 5
    {7, 0x57bfa0, {0xe, 0x6d, 0x38c, -1, -1, 0}},   // 6
    {8, 0x57bfb8, {0xe, 0x6e, 0x38c, -1, -1, 0}},   // 7
    {9, 0x57bfd0, {0xe, 0x6f, 0x38c, -1, -1, 0}},   // 8
    {10, 0x57bfe8, {0xe, 0x70, 0x38c, -1, -1, 0}},  // 9
    {11, 0x57c000, {0xe, 0x71, 0x38c, -1, -1, 0}},  // 10
    {12, 0x57c018, {0xe, 0x72, 0x38c, -1, -1, 0}},  // 11
    {13, 0x57c030, {0xe, 0x73, 0x38c, -1, -1, 0}},  // 12
    {14, 0x57c048, {0xe, 0x74, 0x38c, -1, -1, 0}},  // 13
    {15, 0x57c060, {0xe, 0x75, 0x38c, -1, -1, 0}},  // 14
    {16, 0x57c078, {0xe, 0x76, 0x38c, -1, -1, 0}},  // 15
    {17, 0x57c090, {0xe, 0x77, 0x38c, -1, -1, 0}},  // 16
}};

// clang-format off
constexpr C1m1dValues kValues = {
    1.0f,                                                     // first_dialog_seconds 0x55c30c
    2.0f,                                                     // instruction_seconds 0x55c358
    2.0f,                                                     // dialog_clear_seconds 0x55c358
    12.0f,                                                    // exam_seconds 0x55c3f0
    30.0f,                                                    // rect_exam_seconds 0x55c3bc
    {305.0f, 220.0f, 10.0f},                                  // squad1_start 0x57c0a8
    {290.0f, 220.0f, 10.0f},                                  // squad2_start 0x57c0b8
    {0.0f, -1.0f, 0.0f},                                      // deploy_facing
    1.75f,                                                    // spacing_x 0x55c410
    2.25f,                                                    // spacing_y 0x55c6e8
    {270.0f, 180.0f, 10.5f},                                  // rect_min 0x57c0c8
    {310.0f, 200.0f, 10.5f},                                  // rect_max 0x57c0e0
    {290.0f, 260.0f, 20.5f},                                  // camera_eye 0x57c0f8
    {-0.0153519996f, 0.60530901f, 0.795587003f, -0.0201769993f},  // camera_rotation 0x57c108
    1.0f,                                                     // camera_seconds
    0x283,                                                    // objective_base
    0xaa,                                                     // missile_first
    0xad,                                                     // missile_last
    6,                                                        // squad_size
    6,                                                        // special_slot
    0x1u,                                                     // hud_arrowhead
    0x4u,                                                     // hud_extended_line
    0x8u,                                                     // hud_spearhead
    0x4000u,                                                  // hud_group7
    0x20000000u,                                              // sound_group
};
// clang-format on

}  // namespace

std::span<const C1m1dDialogue> c1m1d_dialogues() {
    return kDialogues;
}

const C1m1dDialogue* c1m1d_dialogue(int number) {
    for (const C1m1dDialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

const C1m1dValues& c1m1d_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
