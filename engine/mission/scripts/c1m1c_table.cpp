// Tabellen der Exe für das Skript C1M1C (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft. Datentest: tests/mission/test_c1m1c.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x57b9a0, 11 Einträge zu 24 Byte (bis 0x57baa7), je sechs int32 wie
//    mission/script.h DialogueDef. Gespielt über set_flag1000_4ea8e0; entry_7_message_4e9b10 vergleicht beim Ende
//    (0x1717) mit diesen Adressen ("C1M1C: End dialog C1M1C_Dialogue_SSn ()" 0x57bce4 bis 0x57bb2c). SS-Nummer =
//    Platz in der Tabelle + 1.
// 2. Einzelwerte: Gleitkommakonstanten 0x55c344, 0x55c30c, 0x55c358, 0x55c340, 0x55c4d8, 0x55c3ec, 0x55c308 (float),
//    0x55c900 (double); Quaternionen 0x57b980, 0x57b990; Zahlen im Code von 0x4e9b10 (Typgrenzen, Locale-Zeilen,
//    Ladegruppe, neun Verliererknoten, 18 Plätze, Abstand 7) und 0x4ea5d0 (Augpunkte, Dauer, Blick).
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m1c.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m1cDialogue, kC1m1cDialogueCount> kDialogues = {{
    {1, 0x57b9a0, {0xe, 0x5c, 0x38c, -1, -1, 0}},
    {2, 0x57b9b8, {0xe, 0x5d, 0x38c, -1, -1, 0}},
    {3, 0x57b9d0, {0xe, 0x5e, 0x38c, -1, -1, 0}},
    {4, 0x57b9e8, {0xe, 0x5f, 0x38c, -1, -1, 0}},
    {5, 0x57ba00, {0xe, 0x60, 0x38c, -1, -1, 0}},
    {6, 0x57ba18, {0xe, 0x61, 0x38c, -1, -1, 0}},
    {7, 0x57ba30, {0xe, 0x62, 0x38c, -1, -1, 0}},
    {8, 0x57ba48, {0xe, 0x63, 0x38c, -1, -1, 0}},
    {9, 0x57ba60, {0xe, 0x64, 0x38c, -1, -1, 0}},
    {10, 0x57ba78, {0xe, 0x65, 0x38c, -1, -1, 0}},
    {11, 0x57ba90, {0xe, 0x66, 0x38c, -1, -1, 0}},
}};

// clang-format off
constexpr C1m1cValues kValues = {
    5.0f,                                           // first_dialog_seconds 0x55c344
    1.0f,                                           // ss8_delay_seconds 0x55c30c
    2.0f,                                           // dialog_clear_seconds 0x55c358
    2.0f,                                           // marker_radius 0x55c358
    3.0f,                                           // touch_radius 0x55c340
    2.0f,                                           // icon_height 0x55c358
    35.0f,                                          // start_offset_x 0x55c4d8
    10.0,                                           // retboat_seconds 0x55c900
    10.0f,                                          // win_seconds 0x55c3ec
    0.5f,                                           // worker_speed_factor 0x55c308
    9,                                              // loser_nodes
    18,                                             // loser_count
    7.0f,                                           // loser_spacing
    {95.656f, 128.399002f, 4.36499977f},            // camera_eye_from
    {95.913002f, 193.203995f, 4.36499977f},         // camera_eye_to
    {0.501785994f, 0.472463012f, 0.496697009f, 0.527523994f},  // camera_rotation_from 0x57b980
    {0.501785994f, 0.472463012f, 0.496697009f, 0.527523994f},  // camera_rotation_to 0x57b990
    25.0f,                                          // camera_seconds
    {1.0f, 0.0f, 0.0f},                             // start_facing
    0x1c,                                           // psycho_worker
    13,                                             // bug_first
    28,                                             // bug_last
    92,                                             // terran_first
    142,                                            // terran_last
    186,                                            // capture_first
    187,                                            // capture_last
    6,                                              // capture_slots
    34,                                             // bughole_type
    6,                                              // marker_icon
    0x279,                                          // line_start
    0x27a,                                          // line_captured
    0x27b,                                          // line_pickup
    0x27c,                                          // line_workers
    0x277,                                          // line_retrieval_base
    0x282,                                          // line_failed_leader
    0x2b0,                                          // line_failed_capture
    0x10000000u,                                    // sound_group
};
// clang-format on

}  // namespace

std::span<const C1m1cDialogue> c1m1c_dialogues() {
    return kDialogues;
}

const C1m1cDialogue* c1m1c_dialogue(int number) {
    for (const C1m1cDialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

const C1m1cValues& c1m1c_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
