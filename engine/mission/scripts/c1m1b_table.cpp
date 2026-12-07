// Tabellen der Exe für das Skript C1M1B (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft. Datentest: tests/mission/test_c1m1b.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x57b4a0, 13 Einträge zu 24 Byte (bis 0x57b5d7), je sechs int32
//    (+0x00 head, +0x04 speech, +0x08 text_line, +0x0c, +0x10, +0x14; Namen vermutet, mission/script.h DialogueDef).
//    Gespielt über set_flag1_send_1713_4e9980; entry_6_message_4e8df0 vergleicht beim Ende (0x1717) mit diesen
//    Adressen und schreibt "C1M1B: End dialog C1M1B_Dialogue_SSn ()" (SS1 0x57b818 bis SS13 0x57b608), daher die
//    SS-Nummer in Reihenfolge der Tabelle.
// 2. Einzelwerte: Dauer 0x44160000 im Code von 0x4e8df0 (Nachricht 0x93b, push vor set_view_params_4f9ce0), Restzeiten
//    0x55c8f8, 0x55c8f0, 0x55c8e8 (double, c1m1b_state_step_4e9810), 6000 ms (push 0x1770 vor timer_ms_add_e0_537530),
//    Klappzieltypen 0x2a/0x2b/0x2c, Locale-Zeilen 0x270 bis 0x276 und Waffentypen der Nachricht 0x932 als Zahlen im
//    Code von 0x4e8df0 bzw. 0x4e9760/0x4e9810, Blick (1, 0, 0) im Code von 0x4e9760, Ladegruppe 0x8000000 im Code von
//    0x4e8df0.
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m1b.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m1bDialogue, kC1m1bDialogueCount> kDialogues = {{
    {1, 0x57b4a0, {0xe, 0x4f, 0x38c, -1, -1, 0}},
    {2, 0x57b4b8, {0xe, 0x50, 0x38c, -1, -1, 0}},
    {3, 0x57b4d0, {0xe, 0x51, 0x38c, -1, -1, 0}},
    {4, 0x57b4e8, {0xe, 0x52, 0x38c, -1, -1, 0}},
    {5, 0x57b500, {0xe, 0x53, 0x38c, -1, -1, 0}},
    {6, 0x57b518, {0xe, 0x54, 0x38c, -1, -1, 0}},
    {7, 0x57b530, {0xe, 0x55, 0x38c, -1, -1, 0}},
    {8, 0x57b548, {0xe, 0x56, 0x38c, -1, -1, 0}},
    {9, 0x57b560, {0xe, 0x57, 0x38c, -1, -1, 0}},
    {10, 0x57b578, {0xe, 0x58, 0x38c, -1, -1, 0}},
    {11, 0x57b590, {0xe, 0x59, 0x38c, -1, -1, 0}},
    {12, 0x57b5a8, {0xe, 0x5a, 0x38c, -1, -1, 0}},
    {13, 0x57b5c0, {0xe, 0x5b, 0x38c, -1, -1, 0}},
}};

// clang-format off
constexpr C1m1bValues kValues = {
    600.0f,                // timer_seconds 0x44160000
    {450.0, 300.0, 150.0},  // warn_seconds 0x55c8f8, 0x55c8f0, 0x55c8e8
    6000,                  // ss2_delay_ms
    0x2a,                  // popup_blue
    0x2b,                  // popup_green
    0x2c,                  // popup_red
    0x273,                 // line_launch
    0x270,                 // line_ss2
    0x271,                 // line_rifle
    0x272,                 // line_missile
    0x276,                 // line_failed
    {0xa7, 0xa8},          // wrong_light_rifle
    {0xbe, 0xbf},          // wrong_smart_rifle
    {0x53, 0x54},          // wrong_missile
    {1.0f, 0.0f, 0.0f},    // launch_facing
    0x8000000u,            // sound_group
};
// clang-format on

}  // namespace

std::span<const C1m1bDialogue> c1m1b_dialogues() {
    return kDialogues;
}

const C1m1bDialogue* c1m1b_dialogue(int number) {
    for (const C1m1bDialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

const C1m1bValues& c1m1b_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
