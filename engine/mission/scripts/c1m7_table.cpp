// Tabellen der Exe für das Skript C1M7 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich). Datentest: tests/mission/test_c1m7.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): Start 0x5749c8, 8 Einträge zu 24 Byte (bis 0x574a87), je sechs int32
//    (mission/script.h DialogueDef). Gelesen über set_flag1_send_1713_4e8340 aus fn_4d1470; das Ende vergleicht
//    entry_e_message_4cffb0 (Nachricht 0x1717) mit diesen Adressen. Die Namen SS1 bis SS9 stehen in den Logzeilen
//    ("C1M7: Play SS1 dialogue" 0x57574c, "C1M7: End dialog C1M7_Dialogue_SS1 (...)" 0x575000 ...); SS3 ist ein
//    Geräusch (0x30f), SS5 und SS6 sind Skriptsequenzen, SS6 hat zusätzlich einen Dialog, den das Skript nicht startet.
// 2. Punkte (je 3 float): Leuchtfeuer 0x574a88 (4), Ziele der Begleiter 0x574ab8 (4), Ziele von Sigma 5 0x574b28 (5);
//    Einzelpunkte 0x574ba8 bis 0x574ca8 (Leser im Kopf von c1m7.h).
// 3. Kamerahalte: Augpunkte 0x574cc8 (6 x 3 float), Quaternionen 0x574d10 (6 x 4 float, x, y, z, w; Create normiert
//    0x574d10 bis 0x574d6f).
// 4. Einzelwerte: Gleitkommakonstanten 0x55c30c bis 0x55c8b4, Zahlen und Dauern aus dem Code der Funktionen (Typen
//    0x86, 0x18, 0x45, Töne, Locale-Zeilen 0x2c7 und 0x2d0).
// 5. Skriptsequenzen: Pfade 0x575298, 0x575278, 0x575258 (Create, scripted_sequence_load_51ad50); Schalter der Kamera
//    aus den .sse der Installation (Befehl 1 der Komponente "Camera"), nicht aus der Exe.
// Nur Zahlen und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m7.h"

#include <array>

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m7Dialogue, kC1m7DialogueCount> kDialogues = {{
    {kC1m7Ss1, "SS1", 0x5749c8, {0x7, 0xa0, 0x385, -1, -1, 0}},
    {kC1m7Ss2, "SS2", 0x5749e0, {0x6, 0xa1, 0x384, -1, -1, 0}},
    {kC1m7Ss4, "SS4", 0x5749f8, {0x7, 0xa2, 0x385, -1, -1, 0}},
    {kC1m7Ss6, "SS6", 0x574a10, {0x7, 0xa3, 0x385, -1, -1, 0}},
    {kC1m7Ss7, "SS7", 0x574a28, {0x5, 0xa4, 0x383, -1, -1, 0}},
    {kC1m7Ss7b, "SS7B", 0x574a40, {0x6, 0xa5, 0x384, -1, -1, 0}},
    {kC1m7Ss8, "SS8", 0x574a58, {0x6, 0xa6, 0x384, -1, -1, 0}},
    {kC1m7Ss9, "SS9", 0x574a70, {0x1a, 0xa7, 0x397, -1, -1, 0}},
}};

// Kamera (flags): Komponente "Camera" mit Befehl "N0C0=1 1" in SS5 und SS6 (SS6 schaltet sie mit "N1C0=1 0" wieder
// ab); init hat keine Kamera (Datentest in tests/mission/test_c1m7.cpp gegen die Dateien der Installation).
constexpr std::array<C1m7Sequence, kC1m7SequenceCount> kSequences = {{
    {kC1m7SeqInit, 0x575298, "Export/SSE/c1m7/c1m7_init.SSE", 0},
    {kC1m7SeqSs5, 0x575278, "Export/SSE/c1m7/c1m7_SS5.SSE", game::kSequenceCamera},
    {kC1m7SeqSs6, 0x575258, "Export/SSE/c1m7/c1m7_SS6.SSE", game::kSequenceCamera},
}};

constexpr std::array<C1m7Point, 4> kFlares = {{
    {0x574a88, {869.799988f, 1191.59998f, 0.800000012f}},
    {0x574a94, {908.0f, 1200.0f, 0.400000006f}},
    {0x574aa0, {1222.80005f, 850.0f, 11.8999996f}},
    {0x574aac, {1232.40002f, 814.5f, 12.1000004f}},
}};

constexpr std::array<C1m7Point, 4> kEscortTargets = {{
    {0x574ab8, {1214.14185f, 846.793152f, 11.5944490f}},
    {0x574ac4, {1225.27002f, 847.047485f, 11.9053240f}},
    {0x574ad0, {1227.78662f, 809.518066f, 12.0680370f}},
    {0x574adc, {1232.17871f, 818.257874f, 12.0460768f}},
}};

constexpr std::array<C1m7Point, 5> kSigma5Targets = {{
    {0x574b28, {886.5f, 1192.0f, 0.0f}},
    {0x574b34, {893.0f, 1194.0f, 0.0f}},
    {0x574b40, {896.5f, 1192.0f, 0.0f}},
    {0x574b4c, {889.0f, 1196.0f, 0.0f}},
    {0x574b58, {894.0f, 1196.0f, 0.0f}},
}};

constexpr std::array<C1m7CameraKey, kC1m7CameraKeyCount> kCameraKeys = {{
    {0x574cc8, {896.676025f, 1141.15002f, 10.0f}, 0x574d10, {0.673482001f, 0.0385110006f, 0.0421429984f, 0.736995995f}},
    {0x574cd4, {813.801025f, 1217.38306f, 55.0f}, 0x574d20, {0.290926993f, -0.392450988f, -0.700953007f, 0.519622982f}},
    {0x574ce0, {900.997986f, 1153.55005f, 47.0f}, 0x574d30, {0.483821988f, 0.0179680008f, 0.0324719995f, 0.874378979f}},
    {0x574cec,
     {1179.86304f, 792.249023f, 16.0720005f},
     0x574d40,
     {0.610741019f, -0.295020998f, -0.319620013f, 0.661665022f}},
    {0x574cf8,
     {511.468994f, 116.174004f, 33.0009995f},
     0x574d50,
     {-0.0600950010f, 0.671899974f, 0.735265017f, -0.0657629967f}},
    {0x574d04,
     {542.291016f, 11.6169996f, 35.8110008f},
     0x574d60,
     {0.626290023f, 0.115464002f, 0.139785007f, 0.758215010f}},
}};

constexpr std::array<C1m7Point, 5> kScatterA = {{
    {0x574d70, {874.599976f, 1216.40002f, 6.30000019f}},
    {0x574d7c, {882.900024f, 1221.90002f, 2.20000005f}},
    {0x574d88, {877.700012f, 1224.09998f, 9.30000019f}},
    {0x574d94, {883.599976f, 1227.80005f, 3.0f}},
    {0x574da0, {883.299988f, 1217.30005f, 1.5f}},
}};
constexpr std::array<C1m7Point, 5> kScatterB = {{
    {0x574db0, {907.5f, 1229.80005f, 7.5f}},
    {0x574dbc, {901.400024f, 1221.40002f, 1.0f}},
    {0x574dc8, {899.799988f, 1227.0f, 0.400000006f}},
    {0x574dd4, {898.200012f, 1234.5f, 0.300000012f}},
    {0x574de0, {906.099976f, 1225.0f, 4.69999981f}},
}};

// clang-format off
constexpr C1m7Values kValues = {
    2.0f,                                                   // dialog_clear_seconds 0x55c358
    4.0f,                                                   // camera2_seconds 0x55c3b0
    5.25f,                                                  // camera_end_seconds 0x55c890
    90.0f,                                                  // ss1_seconds 0x55c4e0
    20.0f,                                                  // ss2_seconds 0x55c310
    15.0f,                                                  // ss4_seconds 0x55c4e4
    40.0f,                                                  // ss7_seconds 0x55c4c4
    17.0f,                                                  // ss7b_seconds 0x55c6b8
    1.0f,                                                   // zone_timer_seconds 0x55c30c
    7.0f,                                                   // second_shot_seconds 0x55c570
    30.0f,                                                  // shot_end_seconds 0x55c3bc
    5.0f,                                                   // flares_seconds 0x55c344
    4.0f,                                                   // complete_seconds 0x55c3b0
    0.125f,                                                 // stop_speed_sq 0x55c55c
    16.0f,                                                  // target_dist_sq 0x55c568
    1600.0f,                                                // escort_near_dist_sq 0x55c8b0
    12100.0f,                                               // spitter_dist_sq 0x55c8b4
    40.0f,                                                  // zone_radius 0x42200000 in 0x4d1f90
    3600.0f,                                                // scatter_dist_sq 0x55c740
    1260.0f,                                                // exit_y 0x55c89c
    0.0666666701f,                                          // fade_scale 0x55c6d4
    1230.0f,                                                // exit_sound_y 0x55c898
    1258.0f,                                                // brain_exit_y 0x55c8a4
    1.5f,                                                   // drip_z 0x55c354
    2.0f,                                                   // flare_net_radius 0x40000000 in 0x4d1470
    4.0f,                                                   // landing_camera_seconds 0x40800000 in 0x4d1380
    1.0f,                                                   // second_camera_seconds 0x3f800000 in 0x4d0f80
    7.0f,                                                   // haul_camera_seconds 0x40e00000 in 0x4d3390
    0x86,                                                   // desilva_type
    0x18,                                                   // spitbug_type
    0x45,                                                   // rockwall_type
    0x22,                                                   // bughole_type
    0x32a,                                                  // landing_sound
    0x30f,                                                  // crash_sound
    0x31f,                                                  // beacon_sound
    0x183,                                                  // haul_sound_a
    0x18c,                                                  // haul_sound_b
    0x329,                                                  // drip_sound
    8,                                                      // victory_music
    16,                                                     // battle_music 0x596478 + 9 * 0xc8 + 0x74
    0x2c7,                                                  // objective_base
    0x2d0,                                                  // fail_line
    {0.0f, 1.0f, 0.0f},                                     // landing_facing
    {0x574ba8, {733.0f, 380.399994f, 2.9000001f}},          // desilva_position
    {0x574bb8, {-0.854328990f, -0.519731998f, 0.0f}},       // desilva_facing
    {0x574bc8, {0.0f, 1.0f, 0.0f}},                         // haul_direction
    {0x574be8, {900.900024f, 1205.30005f, 2.9000001f}},     // zim_target
    {0x574bf8, {894.0f, 1265.0f, 0.0f}},                    // zim_exit
    {0x574c08, {891.5f, 1180.5f, 0.0f}},                    // brain_position
    {0x574c28, {50.0f, 50.0f, 50.0f}},                      // rockwall_position
    {0x574c38, {0.0f, 1.0f, 0.0f}},                         // rockwall_facing
    {0x574c58, {0.0f, 0.0f, 1.0f}},                         // flare_direction
    {0x574c68, {829.400024f, 1224.80005f, 15.6000004f}},    // zone_a
    {0x574c78, {948.599976f, 1236.09998f, 15.8999996f}},    // zone_b
    {0x574c98, {891.0f, 1195.5f, 2.0f}},                    // spitter_centre
    {0x574ca8, {917.799988f, 1223.0f, 14.8999996f}},        // zim_beacon
    {0x574c88, {891.0f, 1226.5f, 0.0f}},                    // scatter_centre
};
// clang-format on

}  // namespace

std::span<const C1m7Dialogue> c1m7_dialogues() {
    return kDialogues;
}

const C1m7Dialogue* c1m7_dialogue(int number) {
    for (const C1m7Dialogue& d : kDialogues)
        if (d.number == number) return &d;
    return nullptr;
}

const C1m7Dialogue* c1m7_dialogue_tag(std::string_view tag) {
    for (const C1m7Dialogue& d : kDialogues)
        if (d.tag == tag) return &d;
    return nullptr;
}

std::span<const C1m7Sequence> c1m7_sequences() {
    return kSequences;
}

const C1m7Sequence* c1m7_sequence(int32_t index) {
    for (const C1m7Sequence& q : kSequences)
        if (q.index == index) return &q;
    return nullptr;
}

std::span<const C1m7CameraKey> c1m7_camera_keys() {
    return kCameraKeys;
}
std::span<const C1m7Point> c1m7_scatter_points(int zone) {
    return zone == 0 ? kScatterA : kScatterB;
}

std::span<const C1m7Point> c1m7_flares() {
    return kFlares;
}
std::span<const C1m7Point> c1m7_escort_targets() {
    return kEscortTargets;
}
std::span<const C1m7Point> c1m7_sigma5_targets() {
    return kSigma5Targets;
}
const C1m7Values& c1m7_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
