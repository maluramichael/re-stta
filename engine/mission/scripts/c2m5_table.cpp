// Tabellen von C2M5 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15. Datentest:
// tests/mission/test_c2m5.cpp.
#include "mission/scripts/c2m5.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, 10> kDialogues = {{
    {0x570f90, {12, 247, 906, -1, -1, 0}, 1},
    {0x570fa8, {12, 248, 906, -1, -1, 0}, 1},
    {0x570fc0, {12, 249, 906, 4, 250, 898}, 3},
    {0x570ff0, {12, 252, 906, -1, -1, 0}, 1},
    {0x571008, {12, 253, 906, -1, -1, 0}, 1},
    {0x571020, {12, 254, 906, -1, -1, 0}, 1},
    {0x571038, {12, 255, 906, -1, -1, 0}, 1},
    {0x571050, {12, 256, 906, -1, -1, 0}, 1},
    {0x571068, {12, 257, 906, -1, -1, 0}, 1},
    {0x571080, {12, 261, 906, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, 9> kSequences = {{
    {0x57136c, "Export/SSE/c2m5/c2m5init.SSE", false},
    {0x571348, "Export/SSE/c2m5/c2m5_DropShip.SSE", true},
    {0x571328, "Export/SSE/c2m5/c2m5_SS2.SSE", false},
    {0x571308, "Export/SSE/c2m5/c2m5_SS4.SSE", true},
    {0x5712e8, "Export/SSE/c2m5/c2m5_SS5.SSE", false},
    {0x5712c8, "Export/SSE/c2m5/c2m5_SS6.SSE", false},
    {0x5712a8, "Export/SSE/c2m5/c2m5_SS6B.SSE", true},
    {0x571288, "Export/SSE/c2m5/c2m5_RetIN.SSE", false},
    {0x571268, "Export/SSE/c2m5/c2m5_RetOUT.SSE", true},
}};

constexpr C2m5Values kValues = {
    {521.61f, 769.12f, 16.5f},
    {{{2.5f, 0.0f, 0.0f}, {2.5f, 2.5f, 0.0f}, {0.0f, 2.5f, 0.0f}, {0.0f, -2.5f, 0.0f}, {-2.5f, 0.0f, 0.0f}}},
    {"SWB3", "SWB4"},
    0x59a,
    20.0f,
    10.0f,
    15.0f,
    120.0f,
    60.0f,
    10.0f,
    10.0f,
    35.0f,
    22.0f,
    0x30a,
    0x318,
    0x319,
    21,
    8,
    0x80,
    0xd4,
    0x7a,
    0x82,
    0x83,
    0x1a,
    0x15,
};

}  // namespace

std::span<const ChapterDialogue> c2m5_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m5_sequences() {
    return kSequences;
}
const C2m5Values& c2m5_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
