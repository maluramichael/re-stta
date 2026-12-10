// Tabellen der Exe für das Skript C3M4 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m4.cpp gegen die Exe.
// Dialoge 0x578130 bis 0x578190; Sequenzpfade 0x57872c, 0x578708, 0x5786e8, 0x5786c8; Rampe 0x578200; Wellen 0x57820c;
// Konstanten 0x55c3b8, 0x55c310; Arena 0x5781c0, 0x55c8d8, 0x55c3ec, 0x55c358; Sofortwerte im Code; Leveltabelle
// 0x596478 Eintrag 20 +0x74.
#include "mission/scripts/c3m4.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m4DialogueCount> kDialogues = {{
    {0x578130, {0x07, 0x169, 0x385, -1, -1, 0}, 1},
    {0x578148, {0x07, 0x16a, 0x385, -1, -1, 0}, 1},
    {0x578160, {0x00, 0x16b, 0x37e, -1, -1, 0}, 1},
    {0x578178, {0x00, 0x16c, 0x37e, -1, -1, 0}, 1},
    {0x578190, {0x00, 0x16d, 0x37e, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m4SequenceCount> kSequences = {{
    {0x57872c, "Export/SSE/c3m4/c3m4_DropShip.SSE", true},
    {0x578708, "Export/SSE/c3m4/c3m4_ChengDrop.SSE", false},
    {0x5786e8, "Export/SSE/c3m4/c3m4_SS3.SSE", true},
    {0x5786c8, "Export/SSE/c3m4/c3m4_Exit.SSE", true},
}};

constexpr C3m4Values kValues = {
    {1071.5f, 195.5f, 58.1f},
    {3, 3, 4},
    400.0f,
    0x84,
    0x12,
    0x15,
    6,
    9,
    20.0f,
    0x352,
    0x35b,
    0x357,
    0x35d,
    0x35e,
    0x35f,
    26,
    8,
    {620.0f, 628.6f, 0.0f},
    2500.0f,
    10.0,
    2.0,
};

}  // namespace

std::span<const ChapterDialogue> c3m4_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m4_sequences() {
    return kSequences;
}
const C3m4Values& c3m4_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
