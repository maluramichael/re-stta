// Tabellen der Exe für das Skript C3M1 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m1.cpp gegen die Exe.
// 1. Sprechkopf-Dialoge (STTH_DEF) 0x575c40, 0x575c58, 0x575c70, 0x575c88 (send_1713_530c70 aus fn_4d4170 und
//    entry_16_message_4d3790).
// 2. Sequenzen: Pfade 0x575d0c, 0x575cec (scripted_sequence_load_51ad50 in Create); Kamera aus den Dateien.
// 3. Zustände: Verzögerung in ms 0x575bd4 und Bits 0x575c08 (13 Einträge, phase_enter_set_timer_4d4b00).
// 4. Einzelwerte: Gleitkommakonstanten 0x55c3bc, 0x55c340, 0x55c358; Sofortwerte im Code; Leveltabelle 0x596478
//    Eintrag 17 +0x74.
#include "mission/scripts/c3m1.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m1DialogueCount> kDialogues = {{
    {0x575c40, {0x06, 0x13f, 0x384, -1, -1, 0}, 1},
    {0x575c58, {0x13, 0x140, 0x391, -1, -1, 0}, 1},
    {0x575c70, {0x13, 0x142, 0x391, -1, -1, 0}, 1},
    {0x575c88, {0x06, 0x143, 0x384, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m1SequenceCount> kSequences = {{
    {0x575d0c, "Export/SSE/C3M1/Ss_Intro.sse", true},
    {0x575cec, "Export/SSE/C3M1/ss_peatree.sse", true},
}};

// clang-format off
constexpr C3m1Values kValues = {
    {0, 0, 0, 1000, 1000, 4000, 22000, 1000, 20000, 0, 0, 0, 0},  // 0x575bd4
    {0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0},                      // 0x575c08
    0x32f, 0x33d, 0x33e, 0x330, 0x33f,
    30.0f, 3.0f, 2.0f,
    10000,
    0x87, 0x8a, 0x22, 0x7a,
    24, 8, 700,
    {937.0f, 81.0f, 15.0f},
};
// clang-format on

}  // namespace

std::span<const ChapterDialogue> c3m1_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m1_sequences() {
    return kSequences;
}
const C3m1Values& c3m1_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
