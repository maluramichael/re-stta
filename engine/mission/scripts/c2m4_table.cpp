// Tabellen von C2M4 aus StarshipTroopers.exe (Nvidia-Stand, Basis 0x400000) nach architektur.md 15. Datentest:
// tests/mission/test_c2m4.cpp.
#include "mission/scripts/c2m4.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, 10> kDialogues = {{
    {0x572308, {6, 219, 900, -1, -1, 0}, 1},
    {0x572320, {13, 220, 907, -1, -1, 0}, 1},
    {0x572338, {13, 221, 907, -1, -1, 0}, 1},
    {0x572350, {6, 222, 900, -1, -1, 0}, 1},
    {0x572368, {13, 223, 907, -1, -1, 0}, 1},
    {0x572380, {6, 224, 900, -1, -1, 0}, 1},
    {0x572398, {13, 225, 907, -1, -1, 0}, 1},
    {0x5723b0, {22, 226, 916, 13, 227, 907}, 2},
    {0x5723d8, {6, 228, 900, -1, -1, 0}, 1},
    {0x5723f0, {13, 229, 907, -1, -1, 0}, 1},
}};

// Create lädt FarmerIN und FarmerOUT sechsmal (+0x3c, +0x6c), hier je Hof eine Kennung.
constexpr ChapterSequence kFarmIn = {0x571a54, "Export/SSE/c2m4/c2m4_FarmerIN.SSE", false};
constexpr ChapterSequence kFarmOut = {0x571a30, "Export/SSE/c2m4/c2m4_FarmerOUT.SSE", false};

constexpr std::array<ChapterSequence, 18> kSequences = {{
    {0x572f68, "Export/SSE/c2m4/c2m4_init.sse", false},
    {0x572fd0, "Export/SSE/c2m4/c2m4_DropShip.SSE", true},
    {0x572fa8, "Export/SSE/c2m4/c2m4_camcrewdrop.SSE", false},
    {0x572f88, "Export/SSE/c2m4/c2m4_SS5.SSE", true},
    {0x572f44, "Export/SSE/c2m4/c2m4_RetBoatIn.SSE", false},
    {0x572f20, "Export/SSE/c2m4/c2m4_RetBoatOUT.SSE", true},
    kFarmIn,
    kFarmIn,
    kFarmIn,
    kFarmIn,
    kFarmIn,
    kFarmIn,
    kFarmOut,
    kFarmOut,
    kFarmOut,
    kFarmOut,
    kFarmOut,
    kFarmOut,
}};

constexpr C2m4Values kValues = {
    {566.0f, 708.0f, 24.0f},
    {{{566.0f, 712.0f, 24.0f}, {570.0f, 708.0f, 24.0f}, {570.0f, 712.0f, 24.0f}}},
    {{{272.3523f, 940.11f, 25.778f},
      {259.86f, 669.596f, 28.692f},
      {612.436f, 590.431f, 31.216f},
      {675.147f, 632.077f, 28.537f},
      {329.485f, 449.069f, 31.742f},
      {238.995f, 188.898f, 20.93f}}},
    {0.0f, 0.0f, 0.8727f, 0.8727f, -0.8727f, 0.8727f},
    {716.24f, 349.05f, 30.36f},
    {0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73},
    0x8e,
    0x85,
    0x8b,
    0x2f9,
    0x309,
    0x306,
    0x307,
    20,
    8,
    "4_2",
};

}  // namespace

std::span<const ChapterDialogue> c2m4_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c2m4_sequences() {
    return kSequences;
}
const C2m4Values& c2m4_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
