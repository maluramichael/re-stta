// Tabellen der Exe für das Skript C3M3 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m3.cpp gegen die Exe.
// 1. Sprechkopf-Dialoge 0x5761c8 bis 0x576310 (set_flag1_send_1713_4e8340).
// 2. Sequenzen: Pfade 0x5771bc, 0x57719c, 0x577180, 0x57715c, 0x577134, 0x577110, 0x5770ec, 0x5770cc, 0x5770ac,
//    0x577084, 0x57705c (scripted_sequence_load_51ad50 in Create); Kamera aus den Dateien.
// 3. Aufstellung: 0x576328 bis 0x576550 (c3m3_create_in_game_units_4da0b0, c3m3_assign_bug_holes_4dc8b0),
//    0x576340/0x576350 (c3m3_create_cheng_4dbdb0), 0x5763d0 (Eisturz).
// 4. Einzelwerte: Sofortwerte im Code, 0x55c308, Leveltabelle 0x596478 Eintrag 19 +0x74.
#include "mission/scripts/c3m3.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m3DialogueCount> kDialogues = {{
    {0x5761c8, {0x00, 0x153, 0x37e, -1, -1, 0}, 1},
    {0x5761e0, {0x00, 0x154, 0x37e, -1, -1, 0}, 1},
    {0x5761f8, {0x00, 0x155, 0x37e, -1, -1, 0}, 1},
    {0x576210, {0x06, 0x156, 0x384, -1, -1, 0}, 1},
    {0x576228, {0x00, 0x157, 0x37e, -1, -1, 0}, 1},
    {0x576240, {0x06, 0x158, 0x384, -1, -1, 0}, 1},
    {0x576258, {0x06, 0x159, 0x384, 0x00, 0x15a, 0x37e}, 2},
    {0x576280, {0x00, 0x15b, 0x37e, 0x18, 0x15c, 0x396}, 3},
    {0x5762b0, {0x06, 0x15e, 0x384, -1, -1, 0}, 1},
    {0x5762c8, {0x06, 0x15f, 0x384, -1, -1, 0}, 1},
    {0x5762e0, {0x06, 0x164, 0x384, -1, -1, 0}, 1},
    {0x5762f8, {0x06, 0x165, 0x384, -1, -1, 0}, 1},
    {0x576310, {0x06, 0x166, 0x384, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m3SequenceCount> kSequences = {{
    {0x5771bc, "Export/SSE/c3m3/c3m3_DropShip.SSE", true},
    {0x57719c, "Export/SSE/c3m3/c3m3init.SSE", false},
    {0x577180, "Export/SSE/c3m3/c3m3SS6.SSE", false},
    {0x57715c, "Export/SSE/c3m3/c3m3TechResc_In.SSE", false},
    {0x577134, "Export/SSE/c3m3/c3m3TechResc_Out.SSE", false},
    {0x577110, "Export/SSE/c3m3/c3m3StudentsIn.SSE", false},
    {0x5770ec, "Export/SSE/c3m3/c3m3StudentsOut.SSE", false},
    {0x5770cc, "Export/SSE/c3m3/c3m3_retin.SSE", false},
    {0x5770ac, "Export/SSE/c3m3/c3m3_retout.SSE", true},
    {0x577084, "Export/SSE/c3m3/c3m3_StudentTruckA.SSE", false},
    {0x57705c, "Export/SSE/c3m3/c3m3_StudentTruckB.SSE", false},
}};

// clang-format off
constexpr C3m3Values kValues = {
    {0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73},
    {{{322, 428, 32.7f}, {324, 430, 32.7f}, {324, 424, 32.7f}, {321, 423, 32.7f}, {325, 423, 32.7f}}},
    {{{314.33f, 393.29f, 32}, {315.63f, 394.79f, 32}, {312.33f, 394.29f, 32}, {316.33f, 393.29f, 32},
      {312.63f, 391.99f, 32}}},
    {{{337, 702, 35.3f}, {335, 704, 35.3f}, {333, 702, 35.3f}, {322, 703, 35.3f}, {319, 704, 35.3f},
      {327, 703.5f, 35.3f}, {324, 705, 35.3f}}},
    {{{166.4f, 707.1f, 35.1f}, {392.3f, 799.2f, 35.1f}, {324.3f, 950.7f, 37.3f}}},
    {{{269.8f, 861.1f, 43.9f}, {100.3f, 854.7f, 33.7f}, {45.2f, 909.5f, 31}}},
    {274, 651, 35},
    {-1, 0, 0},
    {987.4117431640625f, 281.2933044433594f, 27.780027389526367f},
    {-0.1638769954442978f, -0.9864810109138489f, 0},
    {953, 845, 19.2f},
    0x84, 0xc9, 0x7e, 0x21, 0x16, 0x22,
    0x343, 0x34e, 0x34f, 0x350, 0x351,
    7, 8, 25,
    0x167, 0x2b5, 0x30e,
    126.0f, 0.625f, 0.5f,
};
// clang-format on

}  // namespace

std::span<const ChapterDialogue> c3m3_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m3_sequences() {
    return kSequences;
}
const C3m3Values& c3m3_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
