// Tabellen der Exe für das Skript C1M1A (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich). Datentest: tests/mission/test_c1m1a.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x57a728, 13 Einträge zu 24 Byte (bis 0x57a85f), je sechs int32:
//      +0x00 head, +0x04 speech, +0x08 text_line, +0x0c, +0x10, +0x14 (Namen vermutet, mission/script.h DialogueDef).
//    Gelesen über set_flag1_send_1713_4e8340 (Nachricht 0x1713 an den Sprechkopf 0x5b82c8) aus fn_4e7bd0 0x4e7bd0;
//    das Ende vergleicht c1m1a_message_4e6b20 (Nachricht 0x1717) mit diesen Adressen. Die SS-Nummer steht nicht in
//    der Tabelle, sondern in den Logzeilen "C1M1A: Play SSn dialogue" (0x57b1f8 ...) und "End dialog
//    C1M1A_Dialogue_SSn" (0x57acb4 ...); SS3 hat drei Auslöser (Ereignisse 0x20000, 0x40000, 0x100000), SS6 gibt es
//    nicht (speech 0x46 fehlt in der Folge).
// 2. Kamerahalte: Augpunkte 0x57a938, 0x57a944, 0x57a950 (je 3 float), Quaternionen 0x57a980, 0x57a990, 0x57a9a0
//    (je 4 float x, y, z, w; normiert in Create über vec4_normalize_53cd80 für 0x57a960 bis 0x57a9ab). Gelesen in
//    c1m1a_begin_mission_4e7ab0 (Halt 0 nach 1, 10 s) und c1m1a_message_4e6b20 Nachricht 0x931 (1 nach 2, 4 s).
// 3. Neustart eines Ziels (fn_4e8920, Sprungtabelle 0x4e8a78): Startpunkte 0x57a8ac, 0x57a8b8, 0x57a8c4 (je 3
//    float), Richtungen 0x57a8dc, 0x57a8e8, 0x57a8f4 (je 3 float), Gieren 0x57a904, 0x57a908, 0x57a90c (float),
//    Mauern 0x57a910, 0x57a914, 0x57a918 (Zeiger auf Notizen); Masken und Zähler stehen im Code von 0x4e8920.
// 4. Einzelwerte: Gleitkommakonstanten 0x55c30c, 0x55c4b0, 0x55c3ec, 0x55c358, 0x55c55c; Leveltabelle 0x596478
//    Eintrag 0 +0x74; Käfig 0x57a870, Arbeiter-Bug 0x57a880; Gieren nach SS1 0x57a900; Zahlen aus dem Code
//    (Typen 0x1b, 0x2a, 0x2b, 0x2c, Kennwerte 0x3da3d70a und 0x3d851eb8 in 0x4e81b0, Dauer 0x41200000 in 0x4e7ab0
//    und 0x40800000 in 0x4e6b20).
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m1a.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m1aDialogue, kC1m1aDialogueCount> kDialogues = {{
    {1, 0x57a728, {0xe, 0x41, 0x38c, -1, -1, 0}},
    {2, 0x57a740, {0xe, 0x42, 0x38c, -1, -1, 0}},
    {3, 0x57a758, {0xe, 0x43, 0x38c, -1, -1, 0}},
    {4, 0x57a770, {0xe, 0x44, 0x38c, -1, -1, 0}},
    {5, 0x57a788, {0xe, 0x45, 0x38c, -1, -1, 0}},
    {7, 0x57a7a0, {0xe, 0x47, 0x38c, -1, -1, 0}},
    {8, 0x57a7b8, {0xe, 0x48, 0x38c, -1, -1, 0}},
    {9, 0x57a7d0, {0xe, 0x49, 0x38c, -1, -1, 0}},
    {10, 0x57a7e8, {0xe, 0x4a, 0x38c, -1, -1, 0}},
    {11, 0x57a800, {0xe, 0x4b, 0x38c, -1, -1, 0}},
    {12, 0x57a818, {0xe, 0x4c, 0x38c, -1, -1, 0}},
    {13, 0x57a830, {0xe, 0x4d, 0x38c, -1, -1, 0}},
    {14, 0x57a848, {0xe, 0x4e, 0x38c, -1, -1, 0}},
}};

constexpr std::array<C1m1aCameraKey, kC1m1aCameraKeyCount> kCameraKeys = {{
    {0x57a938,
     {563.801025f, 335.35199f, 124.336998f},
     0x57a980,
     {0.298049986f, 0.522482991f, 0.693898022f, 0.395832986f}},
    {0x57a944,
     {182.481003f, 363.186005f, 68.336998f},
     0x57a990,
     {-0.157812998f, 0.516390979f, 0.804935992f, -0.245994002f}},
    {0x57a950,
     {170.959f, 279.64801f, 12.9809999f},
     0x57a9a0,
     {-0.474671006f, 0.468827009f, 0.523456991f, -0.529982984f}},
}};

constexpr float kPi = 3.14159265358979f;

constexpr std::array<C1m1aRestart, kC1m1aRestartCount> kRestarts = {{
    {3,
     4,
     0x57a8ac,
     {330.0f, 279.700012f, 6.4000001f},
     0x57a8dc,
     {1.0f, 0.0f, 0.0f},
     0x57a904,
     kPi / 2,
     0x57a910,
     "Wall4",
     0xafddffffu,
     0,
     12},
    {5,
     6,
     0x57a8b8,
     {400.200012f, 200.0f, 6.4000001f},
     0x57a8e8,
     {0.0f, -1.0f, 0.0f},
     0x57a908,
     0.0f,
     0x57a914,
     "Wall5",
     0xa7bbffffu,
     1,
     13},
    {7,
     8,
     0x57a8c4,
     {221.0f, 145.0f, 6.4000001f},
     0x57a8f4,
     {0.0f, 1.0f, 0.0f},
     0x57a90c,
     kPi,
     0x57a918,
     "Wall7",
     0xa76fffffu,
     2,
     14},
}};

constexpr C1m1aValues kValues = {
    1.0f,                                // dialog_clear_seconds 0x55c30c
    1.0f,                                // first_dialog_seconds 0x55c30c
    6.0f,                                // stop_seconds 0x55c4b0
    10.0f,                               // mode_seconds 0x55c3ec
    2.0f,                                // popup_fail_seconds 0x55c358
    0.125f,                              // stop_speed_sq 0x55c55c
    10,                                  // battle_music 0x596478 + 0x74
    0x1b,                                // worker_bug_type
    0x2c,                                // poptarget_red
    0x2b,                                // poptarget_green
    0x2a,                                // poptarget_blue
    0.08f,                               // 0x3da3d70a
    0.065f,                              // 0x3d851eb8
    {199.5f, 240.100006f, 12.1999998f},  // cage_position 0x57a870
    {199.699997f, 239.899994f, 16.5f},   // worker_bug_position 0x57a880
    10.0f,                               // first_camera_seconds 0x41200000
    4.0f,                                // second_camera_seconds 0x40800000
    kPi / 2,                             // camera_yaw_after_ss1 0x57a900 (0x3fc90fdb)
};

}  // namespace

std::span<const C1m1aDialogue> c1m1a_dialogues() {
    return kDialogues;
}

const C1m1aDialogue* c1m1a_dialogue(int number) {
    for (const C1m1aDialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

std::span<const C1m1aCameraKey> c1m1a_camera_keys() {
    return kCameraKeys;
}
std::span<const C1m1aRestart> c1m1a_restarts() {
    return kRestarts;
}
const C1m1aValues& c1m1a_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
