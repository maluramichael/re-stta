// Tabellen der Exe für das Skript C3M2 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m2.cpp gegen die Exe.
// 1. Sprechkopf-Dialoge 0x575e90, 0x575ea8 (send_1713_530c70 aus fn_4d6d70).
// 2. Sequenzen: Pfade 0x576130, 0x576110, 0x5760f0 (scripted_sequence_load_51ad50 in Create); Kamera aus den Dateien.
// 3. Namen der Zustände: Zeigertabelle 0x575e10.
// 4. Inseln: Knotennotizen TEMP1..3 (0x576040, 0x576038, 0x576030), ISLE1..3 und ISL1A..3A (0x576048 bis 0x5760a0),
//    Teleporter TP2, TP5, TP8 (0x5760cc, 0x5760c0, 0x5760b4), Umkreise 250, 300, 350 (Sofortwerte bei 0x91c),
//    Flammenpunkte 0x575e38 bis 0x575e74.
// 5. Einzelwerte: Sofortwerte im Code und Konstanten 0x55c358, 0x55c3ec, 0x55c30c, 0x55c4ac.
#include "mission/scripts/c3m2.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m2DialogueCount> kDialogues = {{
    {0x575e90, {0x06, 0x144, 0x384, -1, -1, 0}, 1},
    {0x575ea8, {0x06, 0x145, 0x384, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m2SequenceCount> kSequences = {{
    {0x576130, "Export/SSE/c3m2/c3m2_dropship.SSE", true},
    {0x576110, "Export/SSE/c3m2/c3m2_retin.sse", false},
    {0x5760f0, "Export/SSE/c3m2/c3m2_retout.sse", true},
}};

constexpr std::array<std::string_view, 9> kStateNames = {
    "ST_C3M2_STATE_BEGIN",
    "ST_C3M2_STATE_WAIT_DEPLOYMENT",
    "ST_C3M2_STATE_WAIT_ALL_BUGS_DEAD",
    "ST_C3M2_STATE_RING_GONG_1",
    "ST_C3M2_STATE_RING_GONG_2",
    "ST_C3M2_STATE_RING_GONG_3",
    "ST_C3M2_STATE_WAIT_RETRIEVAL_LAND",
    "ST_C3M2_STATE_WAIT_RETRIEVAL_ALL_INSIDE",
    "ST_C3M2_STATE_WAIT_RETRIEVAL_GONE",
};

constexpr std::array<C3m2Island, kC3m2IslandCount> kIslands = {{
    {"TEMP1", "TEMP1", 250.0f, "TP2", "ISLE1", "ISL1A", 0x14a, {{{184.5f, 838.2f, 64.2f}, {206.9f, 854.7f, 64.2f}}}},
    {"TEMP2", "ISLE2", 300.0f, "TP5", "ISLE2", "ISL2A", 0x14b, {{{819.6f, 846.7f, 65.2f}, {847.9f, 849.6f, 65.2f}}}},
    {"TEMP3", "TEMP3", 350.0f, "TP8", "ISLE3", "ISL3A", 0x14c, {{{208.3f, 170.0f, 60.7f}, {189.3f, 190.3f, 60.7f}}}},
}};

constexpr C3m2Values kValues = {
    0x341, 0x342, 0x149, 0x148, 0x152, 0x147, 8, 2.0f, 10.0f, 1.0f, 1.0f / 32767.0f, 99, 33, 34, 13, 22, 27, 17, 15, 19,
};

}  // namespace

std::span<const ChapterDialogue> c3m2_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m2_sequences() {
    return kSequences;
}
std::span<const std::string_view> c3m2_state_names() {
    return kStateNames;
}
std::span<const C3m2Island> c3m2_islands() {
    return kIslands;
}
const C3m2Values& c3m2_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
