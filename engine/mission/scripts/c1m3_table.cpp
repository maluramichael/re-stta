// Tabellen der Exe für das Skript C1M3 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Datentest:
// tests/mission/test_c1m3.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x56dec0, 5 Einträge zu 24 Byte (bis 0x56df37), Felder wie
//    mission/script.h DialogueDef. Gespielt über set_flag1_send_1713_4e8340 aus fn_4b3d30 (Ereignisse 4, 8, 0x10, 0x20,
//    0x80); das Ende vergleicht fn_4b2fe0 (0x1717) mit diesen Adressen. Logzeilen beim Ende 0x56e1cc, 0x56e180,
//    0x56e144, 0x56e108, 0x56e0cc.
// 2. Skriptsequenzen: Pfade 0x56e5c8, 0x56e5ac, 0x56e590 (Create, scripted_sequence_load_51ad50). Schalter aus den
//    Dateien der Installation (Kamerakomponente mit Befehl "1 1" nur in ret_out.SSE); Datentest.
// 3. Verwundete: Lagen 0x56dfb0 (6 x 3 float), Richtungen 0x56dff8 (6 x 3 float), Faktoren der Gesundheit 0x56e040
//    (6 float), Namenszeiger 0x56df94 (6 Zeiger); Typ, Gesicht, Rang und Ausrüstung aus dem Code von fn_4b4c50.
// 4. Lagerfeuer 0x56df38, 0x56df48, 0x56df58, 0x56df68 (je 3 float, vierter Wert 0), Landerichtung 0x56df88.
// 5. Einzelwerte: 0x55c358, 0x55c3b0, 0x55c844, 0x55c848, 0x55c4ac, 0x55c3ec, 0x55c310, 0x55c640, 0x55c47c, 0x55c52c;
//    Zahlen aus dem Code (0x43520000 in fn_4b3d30, 0x42f00000 in 0x4b4f60, 0x40400000 und 0x41a00000 in 0x4b4490,
//    Typ 0x15 in 0x4b4200, Ton 0x183 in fn_4b2fe0, 0x87 in 0x4b4490, Tongruppe 0x80, Musik 7 in fn_4b3d30);
//    Leveltabelle 0x596478 Eintrag 5 +0x74.
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m3.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m3Dialogue, kC1m3DialogueCount> kDialogues = {{
    {kC1m3DialogueSs1a, 0x56dec0, "C1M3_Dialogue_SS1A", 0x56e1cc, {7, 0x80, 0x385, -1, -1, 0}},
    {kC1m3DialogueSs1b, 0x56ded8, "C1M3_Dialogue_SS1B", 0x56e180, {9, 0x81, 0x387, -1, -1, 0}},
    {kC1m3DialogueSs2, 0x56def0, "C1M3_Dialogue_SS2", 0x56e144, {9, 0x82, 0x387, -1, -1, 0}},
    {kC1m3DialogueSs3, 0x56df08, "C1M3_Dialogue_SS3", 0x56e108, {9, 0x83, 0x387, -1, -1, 0}},
    {kC1m3DialogueSs4, 0x56df20, "C1M3_Dialogue_SS4", 0x56e0cc, {9, 0x84, 0x387, -1, -1, 0}},
}};

constexpr std::array<C1m3Sequence, kC1m3SequenceCount> kSequences = {{
    {kC1m3SequenceInit, 0x56e5c8, "Export/SSE/C1M3/c1m3init.SSE", 0},
    {kC1m3SequenceRetIn, 0x56e5ac, "Export/SSE/C1M3/ret_in.SSE", 0},
    {kC1m3SequenceRetOut, 0x56e590, "Export/SSE/C1M3/ret_out.SSE", game::kSequenceCamera},
}};

constexpr std::array<C1m3Trooper, kC1m3TrooperCount> kTroopers = {{
    {0x7a,
     0x1c,
     2,
     0x9c,
     {518.900024f, 449.899994f, 14.8000002f},
     {-0.891287982f, 0.453438014f, 0.0f},
     0.600000024f,
     0x56e090,
     "Corporal"},
    {0x78,
     0x1d,
     0,
     0,
     {508.299988f, 469.600006f, 14.5f},
     {-0.836443007f, -0.548053026f, 0.0f},
     0.5f,
     0x56e088,
     "Medic"},
    {0x7a,
     0x1e,
     0,
     0,
     {559.0f, 432.5f, 14.3000002f},
     {-0.895658016f, -0.444743991f, 0.0f},
     0.550000012f,
     0x56e07c,
     "Private1"},
    {0x7a,
     0x1f,
     0,
     0,
     {540.200012f, 433.200012f, 13.6999998f},
     {-0.781921029f, -0.623377025f, 0.0f},
     0.349999994f,
     0x56e070,
     "Private2"},
    {0x7a,
     0x20,
     0,
     0,
     {535.5f, 454.100006f, 14.0f},
     {-0.302399009f, -0.953181028f, 0.0f},
     0.400000006f,
     0x56e064,
     "Private3"},
    {0x7a,
     0x21,
     3,
     0xac,
     {501.399994f, 443.899994f, 13.8999996f},
     {-0.745859027f, 0.666104019f, 0.0f},
     0.449999988f,
     0x56e058,
     "Sergeant"},
}};

constexpr std::array<vec3, kC1m3FireCount> kFires = {{
    {580.599976f, 1100.5f, 5.5f},
    {587.0f, 1103.69995f, 4.5999999f},
    {547.900024f, 442.600006f, 14.8000002f},
    {497.799988f, 465.399994f, 14.6999998f},
}};

// clang-format off
constexpr C1m3Values kValues = {
    2.0f,                        // dialog_clear_seconds 0x55c358
    4.0f,                        // ss1a_seconds 0x55c3b0
    24.0f,                       // completed_seconds 0x55c844
    210.0f,                      // retrieval_seconds 0x43520000
    52.5f,                       // timer_min_seconds 0x55c848
    3.05185094e-05f,             // rand_scale 0x55c4ac
    10.0f,                       // effect_period_min 0x55c3ec
    20.0f,                       // explosion_height 0x55c310
    70.0f,                       // far_offset 0x55c640
    6.28318548f,                 // full_turn 0x55c47c
    50.0f,                       // near_offset 0x55c52c
    120.0f,                      // flare_height 0x42f00000
    3.0f,                        // fire_light_radius 0x40400000
    20.0f,                       // fire_light_range 0x41a00000
    {580.599976f, 1100.5f, 5.5f},  // landing_point 0x56df38
    {1.0f, 0.0f, 0.0f},          // landing_direction 0x56df88
    0x15,                        // plasma_type
    3,                           // max_plasma
    0x183,                       // awake_sound
    0x87,                        // fire_sound
    0x80,                        // sound_group
    0xc,                         // battle_music (Leveltabelle C1M3 +0x74)
    7,                           // retrieval_music
    8,                           // victory_music
    0x317, 0x315,                // explosion_sound_a, explosion_sound_b
    0x24, 0x23,                  // explosion_effect_a, explosion_effect_b
    0x7b,                        // flare_instance
    1,                           // rzone_entry_flags: table_add_entry_4f2a80(RZone, 1, 0) in 0x4b4410
    100.0f,                      // wake_distance_sq 0x55c318
};
// clang-format on

}  // namespace

std::span<const C1m3Dialogue> c1m3_dialogues() {
    return kDialogues;
}

const C1m3Dialogue* c1m3_dialogue(int number) {
    for (const C1m3Dialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

std::span<const C1m3Sequence> c1m3_sequences() {
    return kSequences;
}
std::span<const C1m3Trooper> c1m3_troopers() {
    return kTroopers;
}
std::span<const vec3> c1m3_fires() {
    return kFires;
}
const C1m3Values& c1m3_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
