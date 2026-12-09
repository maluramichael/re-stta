// Tabellen von C2M2 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15. Datentest:
// tests/mission/test_c2m2.cpp.
#include "mission/scripts/c2m2.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, 9> kDialogues = {{
    {0x571ef8, {6, 181, 900, 18, 182, 912}, 5},
    {0x571f40, {6, 186, 900, -1, -1, 0}, 1},
    {0x571f58, {6, 187, 900, -1, -1, 0}, 1},
    {0x571f70, {6, 188, 900, -1, -1, 0}, 1},
    {0x571f88, {6, 189, 900, -1, -1, 0}, 1},
    {0x571fa0, {6, 190, 900, -1, -1, 0}, 1},
    {0x571fb8, {6, 191, 900, -1, -1, 0}, 1},
    {0x571fd0, {6, 192, 900, -1, -1, 0}, 1},
    {0x571fe8, {6, 193, 900, -1, -1, 0}, 1},
}};

// Create lädt in dieser Reihenfolge (+0x110 bis +0x128); die Boote der Arbeiter nehmen die Sequenzen von C2M4.
constexpr std::array<ChapterSequence, 7> kSequences = {{
    {0x57212c, "Export/SSE/c2m2/c2m2_DropShip.SSE", true},
    {0x571a54, "Export/SSE/c2m4/c2m4_FarmerIN.SSE", false},
    {0x571a30, "Export/SSE/c2m4/c2m4_FarmerOUT.SSE", false},
    {0x57210c, "Export/SSE/c2m2/c2m2_SS1.SSE", true},
    {0x5720ec, "Export/SSE/c2m2/c2m2_RetIN.SSE", false},
    {0x5720cc, "Export/SSE/c2m2/c2m2_RetOUT.SSE", true},
    {0x5720ac, "Export/SSE/c2m2/c2m2_INIT.SSE", false},
}};

constexpr C2m2Values kValues = {
    10.0f,
    24.0f,
    7.0f,
    8.0f,
    5.0f,
    4.0f,
    1000.0f,
    0x2dd,
    0x2e4,
    0x2e5,
    8,
    0x2000,
    0x72,
    0xc2,
    0x192,
    0x303,
    18,
    {{{80.0f, 699.0f, 20.0f},
      {836.0f, 822.0f, 20.0f},
      {832.0f, 439.0f, 11.0f},
      {106.0f, 215.0f, 24.0f},
      {628.0f, 209.0f, 24.0f},
      {79.0f, 271.0f, 26.0f}}},
};

}  // namespace

std::span<const ChapterDialogue> c2m2_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m2_sequences() {
    return kSequences;
}
const C2m2Values& c2m2_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
