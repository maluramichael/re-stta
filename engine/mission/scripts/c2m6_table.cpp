// Tabellen von C2M6 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15. Datentest:
// tests/mission/test_c2m6.cpp.
#include "mission/scripts/c2m6.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, 6> kDialogues = {{
    {0x56f130, {8, 262, 902, -1, -1, 0}, 1},
    {0x56f148, {10, 263, 904, 12, 264, 906}, 4},
    {0x56f188, {12, 267, 906, 10, 268, 904}, 3},
    {0x56f1b8, {11, 270, 905, -1, -1, 0}, 1},
    {0x56f1d0, {12, 271, 906, -1, -1, 0}, 1},
    {0x56f1e8, {12, 272, 906, 10, 273, 904}, 5},
}};

constexpr std::array<ChapterSequence, 6> kSequences = {{
    {0x56fde0, "Export/SSE/C2M6/dropplusone.SSE", true},
    {0x56fdc4, "Export/SSE/C2M6/c2m6s3.SSE", false},
    {0x56fda8, "Export/SSE/C2M6/c2m6s4.SSE", true},
    {0x56fd8c, "Export/SSE/C2M6/c2m6s5.SSE", true},
    {0x56fd70, "Export/SSE/C2M6/ret_in.SSE", false},
    {0x56fd54, "Export/SSE/C2M6/ret_out.SSE", true},
}};

constexpr C2m6Values kValues = {
    {1034.9f, 1081.0f, 26.4f},
    {151.5f, 133.4f, 28.2f},
    {{{1014.7f, 1045.5f, 26.4f}, {1020.7f, 1044.2f, 26.4f}, {1018.5f, 1041.6f, 26.4f}}},
    {{{216.0f, 543.8f, 82.1f}, {700.0f, 404.2f, 66.3f}, {785.0f, 827.0f, 79.0f}}},
    16.0f,
    15.0f,
    5.0f,
    9.5f,
    9.0f,
    3.0f,
    7.0f,
    15.0f,
    0x31a,
    0x323,
    0x324,
    0x325,
    0x326,
    22,
    8,
    0x80,
    0xd3,
    0x7c,
    0x15,
};

}  // namespace

std::span<const ChapterDialogue> c2m6_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m6_sequences() {
    return kSequences;
}
const C2m6Values& c2m6_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
