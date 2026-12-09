// Tabellen von C2M3 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15. Datentest:
// tests/mission/test_c2m3.cpp.
#include "mission/scripts/c2m3.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, 11> kDialogues = {{
    {0x570908, {12, 196, 906, -1, -1, 0}, 1},
    {0x570920, {12, 197, 906, -1, -1, 0}, 1},
    {0x570938, {12, 198, 906, -1, -1, 0}, 1},
    {0x570950, {12, 199, 906, -1, -1, 0}, 1},
    {0x570968, {12, 200, 906, -1, -1, 0}, 1},
    {0x570980, {12, 201, 906, -1, -1, 0}, 1},
    {0x570998, {12, 202, 906, -1, -1, 0}, 1},
    {0x5709b0, {12, 203, 906, -1, -1, 0}, 1},
    {0x5709c8, {12, 204, 906, -1, -1, 0}, 1},
    {0x5709e0, {12, 205, 906, -1, -1, 0}, 1},
    {0x5709f8, {12, 206, 906, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, 7> kSequences = {{
    {0x570eb4, "Export/SSE/c2m3/c2m3_initialise.sse", false},
    {0x570e90, "Export/SSE/c2m3/c2m3_DropShip.SSE", true},
    {0x570e70, "Export/SSE/c2m3/c2m3_SS2.SSE", false},
    {0x570e50, "Export/SSE/c2m3/c2m3_SS4.SSE", true},
    {0x570e30, "Export/SSE/c2m3/c2m3_SS5.SSE", true},
    {0x570e10, "Export/SSE/c2m3/c2m3_RetOUT.SSE", true},
    {0x570df0, "Export/SSE/c2m3/c2m3_RetIN.SSE", false},
}};

constexpr C2m3Values kValues = {
    {551.9f, 483.5f, 27.8f},
    {{{224.0f, 197.3f, 21.9f}, {246.2f, 219.0f, 19.5f}}},
    {{{551.0f, 503.0f, 37.4f}, {612.0f, 542.0f, 30.0f}}},
    4.0f,
    9.0f,
    120.0f,
    10.0f,
    20.0f,
    0x2e9,
    0x2ea,
    0x2eb,
    0x2ed,
    0x2ee,
    0x2ef,
    0x2f6,
    0x2f7,
    0x319,
    19,
    7,
    8,
    0x80,
    2,
    {0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7},
    0xd1,
    0x31e,
};

}  // namespace

std::span<const ChapterDialogue> c2m3_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m3_sequences() {
    return kSequences;
}
const C2m3Values& c2m3_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
