// Tabellen der Exe für das Skript C3M7 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m7.cpp gegen die Exe.
// Dialoge 0x57a568 bis 0x57a598; Sequenzpfade 0x57a6b0, 0x57a690, 0x57a670; Punkte 0x57a4d8 und 0x57a520; Konstanten
// 0x55c52c, 0x55c564; Sofortwerte im Code; Leveltabelle 0x596478 Eintrag 23 +0x74.
#include "mission/scripts/c3m7.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m7DialogueCount> kDialogues = {{
    {0x57a568, {0x07, 0x179, 0x385, -1, -1, 0}, 1},
    {0x57a580, {0x07, 0x17a, 0x385, -1, -1, 0}, 1},
    {0x57a598, {0x07, 0x17b, 0x385, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m7SequenceCount> kSequences = {{
    {0x57a6b0, "Export/SSE/C3M7/C3m7_init.SSE", false},
    {0x57a690, "Export/SSE/C3M7/C3m7_Intro.SSE", true},
    {0x57a670, "Export/SSE/C3M7/C3m7_SS3.SSE", true},
}};

// clang-format off
constexpr C3m7Values kValues = {
    {{{495.1000061035156f, 1019.0f, 18.799999237060547f},
      {592.7000122070312f, 982.5f, 11.199999809265137f},
      {518.0999755859375f, 968.4000244140625f, 8.600000381469727f},
      {468.79998779296875f, 976.7000122070312f, 9.399999618530273f},
      {447.6000061035156f, 927.5f, 18.299999237060547f},
      {672.2999877929688f, 971.7000122070312f, 12.5f}}},
    {{{1167.6669921875f, 165.46499633789062f, 94.81800079345703f},
      {846.0969848632812f, 168.90699768066406f, 81.3114013671875f},
      {388.4956970214844f, 254.01780700683594f, 55.111000061035156f},
      {45.35860061645508f, 1015.6069946289062f, 34.15679931640625f},
      {804.4739990234375f, 1236.0902099609375f, 22.954999923706055f},
      {768.5900268554688f, 440.0929870605469f, 19.381999969482422f}}},
    50.0f, 100.0f, 45.0f, 3600.0f,
    0xd,
    0x375, 0x376, 0x377, 0x378, 0x379, 0x37a, 0x37b, 0x37c,
    29, 0x2b2, 0x2f4, 0x146,
};
// clang-format on

}  // namespace

std::span<const ChapterDialogue> c3m7_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m7_sequences() {
    return kSequences;
}
const C3m7Values& c3m7_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
