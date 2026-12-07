// Tabellen der Exe für das Skript C1M2 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich). Datentest: tests/mission/test_c1m2.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x56dcd0, 4 Einträge zu 24 Byte (bis 0x56dd2f), je sechs int32
//    +0x00 head, +0x04 speech, +0x08 text_line, +0x0c, +0x10, +0x14 (Namen vermutet, mission/script.h DialogueDef).
//    Gespielt über global_5b82c8_get und send_1713_530c70 aus fn_4b1a30 (0xc13 DropShip, 0x913 SS4, 0x918 letztes
//    Loch, 0xc13 ret-in). C1M2 hört nicht auf das Ende (keine Nachricht 0x1717 im Handler).
// 2. Skriptsequenzen: Pfade 0x56de98, 0x56de7c, 0x56de60, geladen in Create (scripted_sequence_load_51ad50) nach
//    +0x16c, +0x184, +0x194. Schalter kSequenceCamera aus der Datei der Installation (Kamerakomponente mit Befehl
//    "1 1": DropShip.SSE und ret-in.SSE, nicht ss2B.SSE), nicht aus der Exe; Datentest gegen export/sse/c1m2/.
// 3. Einzelwerte: Gleitkommakonstanten 0x55c344, 0x55c4b0, 0x55c3ec, 0x55c3f0, 0x55c308, 0x55c30c, 0x55c4ac,
//    0x55c310, 0x55c640, 0x55c47c, 0x55c52c, 0x55c4c4 und 0x55c800 (double); Zahlen aus dem Code von fn_4b1a30
//    (0x41f00000, 0x42f00000, Suchpunkt 0x4397f148/0x4426e042/0x4169db23, Typ 0x22 über UNIMAN 0x134, Töne 0x7d,
//    0x7e, 0x323, 0x315, 0x317, Effekte 0x23, 0x24, Instanzen 0xef, 0x7b, Tongruppe 0x40, Musik 0xb), aus
//    spawn_three_troopers_4b2db0 (Typ 0x7a, 0x17) und computer_state3_send_353_4b2d30 (id 3, Modus 1).
// 4. Zufallston an der Kamera (sound_play_random_near_camera_4fe810): zehn Töne im Code der Funktion.
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m2.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m2Dialogue, kC1m2DialogueCount> kDialogues = {{
    {kC1m2DialogueDropship, 0x56dcd0, "C1M2_Dialogue_DropShip", {7, 0x78, 0x385, -1, -1, 0}},
    {kC1m2DialogueSs4, 0x56dce8, "C1M2_Dialogue_SS4", {7, 0x79, 0x385, -1, -1, 0}},
    {kC1m2DialogueBugholes, 0x56dd00, "C1M2_Dialogue_BugHoles", {7, 0x7a, 0x385, -1, -1, 0}},
    {kC1m2DialogueRetrieval, 0x56dd18, "C1M2_Dialogue_Retrieval", {7, 0x7c, 0x385, -1, -1, 0}},
}};

constexpr std::array<C1m2Sequence, kC1m2SequenceCount> kSequences = {{
    {kC1m2SequenceDropship, 0x56de98, "Export/SSE/c1m2/DropShip.SSE", game::kSequenceCamera},
    {kC1m2SequenceSs2b, 0x56de7c, "Export/SSE/c1m2/ss2B.SSE", 0},
    {kC1m2SequenceRetIn, 0x56de60, "Export/SSE/c1m2/ret-in.SSE", game::kSequenceCamera},
}};

// clang-format off
constexpr C1m2Values kValues = {
    5.0f,                      // first_sound_seconds 0x55c344
    6.0f,                      // trooper_sound_seconds 0x55c4b0
    10.0f,                     // trooper_move_seconds 0x55c3ec
    12.0f,                     // win_seconds 0x55c3f0
    0.5f,                      // group_a_dx 0x55c308
    1.0f,                      // group_b_dx 0x55c30c
    3.05185094e-05f,           // rand_scale 0x55c4ac (0x38000100)
    10.0f,                     // effect_period_min 0x55c3ec
    20.0f,                     // flyby_period_min 0x55c310
    30.0f,                     // first_flyby_seconds 0x41f00000
    70.0f,                     // far_offset 0x55c640
    6.28318548f,               // full_turn 0x55c47c
    50.0f,                     // near_offset 0x55c52c
    40.0f,                     // near_spread 0x55c4c4
    120.0f,                    // flare_height 0x42f00000
    20.0f,                     // explosion_height 0x55c310
    0.5,                       // trooper_health 0x55c800
    {303.885f, 667.504f, 14.616f},  // asthetic_point 0x4397f148, 0x4426e042, 0x4169db23
    {1.0f, 0.0f, 0.0f},        // damret_point 0x3f800000, 0, 0
    0x22,                      // bughole_type
    0x7a,                      // trooper_type
    0x17,                      // trooper_face
    3,                         // alert_bughole_id
    1,                         // alert_mode
    0x40,                      // sound_group
    0xb,                       // battle_music
    0x7d,                      // first_sound
    0x7e,                      // trooper_sound
    0x323,                     // dropship_sound
    0x317,                     // explosion_sound_a
    0x315,                     // explosion_sound_b
    0x24,                      // explosion_effect_a
    0x23,                      // explosion_effect_b
    0xef,                      // flyby_instance
    0x7b,                      // flare_instance
    1,                         // rzone_entry_flags: push 1 vor table_add_entry_4f2a80 in Create
};
// clang-format on

}  // namespace

std::span<const C1m2Dialogue> c1m2_dialogues() {
    return kDialogues;
}

const C1m2Dialogue* c1m2_dialogue(int number) {
    for (const C1m2Dialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

std::span<const C1m2Sequence> c1m2_sequences() {
    return kSequences;
}

const C1m2Values& c1m2_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
