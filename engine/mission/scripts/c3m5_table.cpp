// Tabellen der Exe für das Skript C3M5 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m5.cpp gegen die Exe.
// Dialoge 0x579238 bis 0x5792d8; Sequenzpfade 0x579868, 0x579848, 0x579828; Cheng 0x579310/0x579320; Konstanten
// 0x55c8e0, 0x55c51c, 0x55c550, 0x55c310, 0x55c8dc, 0x55c8e4; Sofortwerte im Code; Leveltabelle Eintrag 21 +0x74.
#include "mission/scripts/c3m5.h"

#include <array>

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m5DialogueCount> kDialogues = {{
    {0x579238, {0x00, 0x16e, 0x37e, -1, -1, 0}, 1},
    {0x579250, {0x00, 0x16f, 0x37e, -1, -1, 0}, 1},
    {0x579268, {0x0e, 0x170, 0x38c, 0x00, 0x171, 0x37e}, 2},
    {0x579290, {0x07, 0x172, 0x385, -1, -1, 0}, 1},
    {0x5792a8, {0x00, 0x173, 0x37e, -1, -1, 0}, 1},
    {0x5792c0, {0x00, 0x174, 0x37e, -1, -1, 0}, 1},
    {0x5792d8, {0x00, 0x175, 0x37e, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m5SequenceCount> kSequences = {{
    {0x579868, "Export/SSE/c3m5/c3m5_intro.SSE", true},
    {0x579848, "Export/SSE/c3m5/c3m5RET_IN.SSE", false},
    {0x579828, "Export/SSE/c3m5/c3m5RET_OUT.SSE", true},
}};

constexpr C3m5Values kValues = {
    {132.9527130126953f, 1215.3359375f, 95.03612518310547f},
    {0.9475449919700623f, -0.3196229934692383f, 0.0f},
    75.0f,
    120.0f,
    60.0f,
    20.0f,
    3.25f,
    25600.0f,
    0x84,
    0x12,
    0x15,
    0x17,
    0x360,
    0x363,
    0x367,
    0x368,
    27,
    8,
    0x2b5,
    799,
};

}  // namespace

std::span<const ChapterDialogue> c3m5_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m5_sequences() {
    return kSequences;
}
const C3m5Values& c3m5_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
