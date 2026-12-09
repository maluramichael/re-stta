// Tabellen von C2M7 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15. Datentest:
// tests/mission/test_c2m7.cpp.
#include "mission/scripts/c2m7.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, 10> kDialogues = {{
    {0x571448, {15, 282, 909, 12, 283, 906}, 6},
    {0x5714a0, {15, 288, 909, 12, 289, 906}, 8},
    {0x571510, {8, 297, 902, -1, -1, 0}, 1},
    {0x571528, {8, 298, 902, -1, -1, 0}, 1},
    {0x571540, {25, 299, 896, 12, 300, 906}, 5},
    {0x571588, {25, 304, 896, 12, 305, 906}, 4},
    {0x5715c8, {12, 308, 906, -1, -1, 0}, 1},
    {0x5715e0, {8, 310, 902, 12, 311, 906}, 2},
    {0x571608, {12, 312, 906, 8, 313, 902}, 2},
    {0x571630, {12, 314, 906, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, 10> kSequences = {{
    {0x571af0, "Export/SSE/c2m7/c2m7_dropship.SSE", true},
    {0x571ad4, "Export/SSE/c2m7/c2m7SS6.SSE", false},
    {0x571ab8, "Export/SSE/c2m7/c2m7SS7.SSE", true},
    {0x571a98, "Export/SSE/C2M7/c2m7ret-in.SSE", false},
    {0x571a78, "Export/SSE/C2M7/c2m7ret-out.SSE", true},
    {0x571a54, "Export/SSE/c2m4/c2m4_FarmerIN.SSE", false},
    {0x571a30, "Export/SSE/c2m4/c2m4_FarmerOUT.SSE", false},
    {0x571a08, "Export/SSE/c2m7/c2m7_hollandds10in.sse", false},
    {0x5719e0, "Export/SSE/c2m7/c2m7_hollandds10Out.sse", false},
    {0x5719c4, "Export/SSE/c2m7/c2m7ss8.sse", true},
}};

constexpr C2m7Values kValues = {
    {{{855.7f, 92.9f, 10.5f},
      {855.7f, 86.9f, 10.5f},
      {873.7f, 92.9f, 10.5f},
      {873.7f, 87.9f, 10.5f},
      {865.7f, 90.0f, 10.5f}}},
    {812.0f, 96.0f, 8.0f},
    {{{1127.7f, 213.9f, 11.5f}, {1131.7f, 231.9f, 10.5f}, {1138.7f, 253.9f, 10.5f}, {1168.7f, 253.9f, 11.5f}}},
    60.0f,
    420.0f,
    0x11,
    0x44,
    0x0f,
    0x0e,
    0x0d,
    0x80,
    0x14,
    0x328,
    0x329,
    0x32a,
    0x32b,
    0x319,
    23,
    8,
};

}  // namespace

std::span<const ChapterDialogue> c2m7_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m7_sequences() {
    return kSequences;
}
const C2m7Values& c2m7_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
