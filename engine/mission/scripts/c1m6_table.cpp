// Tabellen der Exe für das Skript C1M6 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich). Datentest: tests/mission/test_c1m6.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x579ed8, 7 Einträge zu 24 Byte (bis 0x579f7f), je sechs int32
//    (mission/script.h DialogueDef). Gelesen über flag_40000_set_138_4e3e10 bzw. send_1713_530c70 aus fn_4e35f0 und
//    entry_d_message_4e27f0; das Ende (Nachricht 0x1717) vergleicht nur mit dem ersten Eintrag (Kamera frei).
// 2. Skriptsequenzen: Pfade 0x57a01c, 0x579ffc, 0x579fe0, 0x579fc4, 0x579fa4, 0x579f84 (Create, scripted_sequence_load);
//    Schalter der Kamera aus den .sse der Installation (Befehl 1 der Komponente "Camera"), nicht aus der Exe.
// 3. Zustandstabelle 0x579e84: 21 int32 (c1m6_change_state_4e3580 kopiert Eintrag [Zustand] nach +0x08).
// 4. Einzelwerte: Gleitkommakonstanten 0x55c358, 0x55c564, 0x55c864; Zeiten in ms, Typen, Töne und Locale-Zeilen aus dem
//    Code von fn_4e35f0 und entry_d_message_4e27f0; Tonpunkt 0x579e78; Kartenpunkt (166, 461, 0) als Direktwerte in
//    Create (0x43260000, 0x43e68000).
// Nur Zahlen, Pfade und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m6.h"

#include <array>

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m6Dialogue, kC1m6DialogueCount> kDialogues = {{
    {1, 0x579ed8, {0x9, 0x96, 0x387, -1, -1, 0}},
    {2, 0x579ef0, {0x3, 0x97, 0x381, -1, -1, 0}},
    {3, 0x579f08, {0x7, 0x98, 0x385, -1, -1, 0}},
    {4, 0x579f20, {0x3, 0x99, 0x381, -1, -1, 0}},
    {5, 0x579f38, {0x7, 0x9a, 0x385, -1, -1, 0}},
    {6, 0x579f50, {0x7, 0x9b, 0x385, -1, -1, 0}},
    {7, 0x579f68, {0x7, 0x9c, 0x385, -1, -1, 0}},
}};

// Kamera (flags): Komponente "Camera" mit Befehl "N0C0=1 1" in sDROP, s3, s4 und RET_OUT; initialize hat keine Kamera,
// RET_IN eine ohne Befehl (Datentest in tests/mission/test_c1m6.cpp gegen die Dateien der Installation).
constexpr std::array<C1m6Sequence, kC1m6SequenceCount> kSequences = {{
    {kC1m6SeqInit, 0x57a01c, "Export/SSE/c1m6/c1m6initialize.SSE", 0},
    {kC1m6SeqDrop, 0x579ffc, "Export/SSE/c1m6/c1m6sDROP.SSE", game::kSequenceCamera},
    {kC1m6SeqS3, 0x579fe0, "Export/SSE/c1m6/c1m6s3.SSE", game::kSequenceCamera},
    {kC1m6SeqS4, 0x579fc4, "Export/SSE/c1m6/c1m6s4.SSE", game::kSequenceCamera},
    {kC1m6SeqRetIn, 0x579fa4, "Export/SSE/C1M6/c1m6RET_IN.SSE", 0},
    {kC1m6SeqRetOut, 0x579f84, "Export/SSE/C1M6/c1m6RET_OUT.SSE", game::kSequenceCamera},
}};

constexpr std::array<int32_t, 21> kStateTable = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0,
                                                 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// clang-format off
constexpr C1m6Values kValues = {
    2.0f,                                          // dialog_clear_seconds 0x55c358
    45.0f,                                         // owen_wait_seconds 0x55c564
    22.0f,                                         // victory_seconds 0x55c864
    {15000, 9000, 0x5b04, 120000, 20000},          // timers (push 0x3a98, 0x2328, 0x5b04, 0x1d4c0, 0x4e20)
    0xba,                                          // capture_weapon_a
    0xbb,                                          // capture_weapon_b
    0x10,                                          // capture_type
    0x13,                                          // hopper_type
    0x22,                                          // bughole_type
    0x41,                                          // fortwall_type
    0x9e,                                          // beacon_sound
    0x9f,                                          // speech
    15,                                            // battle_music 0x596478 + 8 * 0xc8 + 0x74
    8,                                             // victory_music
    0x2b3,                                         // objective_line
    0x2b9,                                         // capture_failed_line
    0x2b1,                                         // objective_base
    {539.721375f, 1143.42700f, 3.31482005f},       // beacon_position 0x579e78
    {166.0f, 461.0f, 0.0f},                        // marker_point
};
// clang-format on

}  // namespace

std::span<const C1m6Dialogue> c1m6_dialogues() { return kDialogues; }

const C1m6Dialogue* c1m6_dialogue(int number) {
    for (const C1m6Dialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

std::span<const C1m6Sequence> c1m6_sequences() { return kSequences; }

const C1m6Sequence* c1m6_sequence(int32_t index) {
    for (const C1m6Sequence& q : kSequences)
        if (q.index == index) return &q;
    return nullptr;
}

std::span<const int32_t> c1m6_state_table() { return kStateTable; }
const C1m6Values& c1m6_values() { return kValues; }

}  // namespace restta::mission::scripts
