// Tabellen von C2M1 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15: nur Namen, Pfade
// und Zahlen mit Quellenadresse. Datentest: tests/mission/test_c2m1.cpp.
#include "mission/scripts/c2m1.h"

namespace restta::mission::scripts {

namespace {

// Je Zeile {Kopf, Sprache, Text}; die ersten 24 Byte wie im Speicher (def), lines = Zeilen vor {-1, -1, 0}.
constexpr std::array<ChapterDialogue, 4> kDialogues = {{
    {0x573f28, {12, 170, 906, -1, -1, 0}, 1},
    {0x573f40, {12, 171, 906, -1, -1, 0}, 1},
    {0x573f58, {12, 172, 906, 6, 173, 900}, 3},
    {0x573f88, {6, 175, 900, 12, 176, 906}, 2},
}};

// scripted_sequence_load_51ad50 in Create (+0x84, +0x88, +0x9c, +0xa4, +0xb0, +0xb4).
constexpr std::array<ChapterSequence, 6> kSequences = {{
    {0x574828, "Export/SSE/c2m1/c2m1_INIT.SSE", false},
    {0x574804, "Export/SSE/c2m1/c2m1_DropShip.SSE", true},
    {0x5747e4, "Export/SSE/c2m1/c2m1_SS3.SSE", false},
    {0x5747c4, "Export/SSE/c2m1/c2m1_SS3B.SSE", false},
    {0x5747a4, "Export/SSE/c2m1/c2m1_RetIN.SSE", false},
    {0x574784, "Export/SSE/c2m1/c2m1_RetOUT.SSE", true},
}};

constexpr C2m1Values kValues = {
    {983.9840f, 103.460f, 7.8f},
    {975.5f, 133.0f, 8.2f},
    {198.5f, 1088.4f, 18.6f},
    {{{649.5f, 858.3f, 20.3f}, {348.8f, 905.8f, 21.1f}, {219.5f, 969.3f, 19.0f}}},
    {{{648.26f, 863.39f, 26.59f}, {351.14f, 909.87f, 26.59f}, {219.39f, 974.60f, 24.96f}}},
    {199.58f, 1080.04f, 24.12f},
    {{{285.0f, 851.0f, 26.7f}, {299.0f, 869.0f, 25.0f}, {266.0f, 862.0f, 27.0f}}},
    {{{393.99f, 329.12f, 54.69f}, {716.21f, 573.23f, 44.17f}}},
    {2.6205f, 2.4799f},
    {{{666.14f, 635.0f, 32.27f}, {340.8f, 383.07f, 36.78f}}},
    {190.0f, 1110.0f, 32.0f},
    {{{190.0f, 1110.0f, 28.0f},
      {200.0f, 1120.0f, 28.0f},
      {246.9f, 1054.6f, 25.0f},
      {256.9f, 1064.6f, 25.0f},
      {348.2f, 1110.0f, 25.0f},
      {368.2f, 1120.0f, 25.0f},
      {550.8f, 1073.7f, 25.0f},
      {560.8f, 1083.7f, 25.0f},
      {204.7f, 1122.6f, 21.1f},
      {204.7f, 1122.6f, 21.1f},
      {198.0f, 1091.2f, 26.0f},
      {198.0f, 1091.2f, 26.0f},
      {822.0f, 1093.0f, 35.8f},
      {842.0f, 2003.0f, 35.8f}}},
    5.0f,
    6.0f,
    5.0f,
    30.0f,
    180.0f,
    60.0f,
    15.0f,
    90.0f,
    165.0f,
    {193.0f, 253.0f},
    {200.0f, 260.0f},
    0x2d3,
    0x2d4,
    0x2d5,
    0x2d6,
    0x2d7,
    0x2d8,
    0x319,
    17,
    8,
    0x1000,
    0x41,
    0x80,
    0x19,
    0xc7,
    0x9e,
    0x9f,
    {0xb3, 0xb4},
    0x31e,
    0x316,
};

}  // namespace

std::span<const ChapterDialogue> c2m1_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m1_sequences() {
    return kSequences;
}
const C2m1Values& c2m1_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
