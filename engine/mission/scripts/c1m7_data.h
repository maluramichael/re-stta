// Missionsskript C1M7: the tables, single values, sequences and names of the exe (c1m7_table.cpp, data test against
// the exe). The script itself and the evidence are in c1m7.h.
#pragma once

#include "core/math.h"
#include "mission/script.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::mission::scripts {

// Tabellen der Exe (c1m7_table.cpp)

// Sprechkopf-Dialog: STTH_DEF ab 0x5749c8 (8 Einträge zu 24 Byte). tag ist der Teil hinter "C1M7_Dialogue_" in den
// Logzeilen "C1M7: End dialog C1M7_Dialogue_SSn (...)" bzw. "C1M7: Play SSn dialogue". number ist eine eigene Nummer
// für ScriptHost::play_dialogue und DialogueFinished (Platz in der Tabelle + 1), das Original vergleicht die Adresse.
struct C1m7Dialogue {
    int number = 0;
    std::string_view tag;  // "SS1", "SS7B" ...
    uint32_t address = 0;  // Lage des STTH_DEF (Logzeile 0x575038 "STTH_DEF=%08x")
    DialogueDef def;
};
inline constexpr int kC1m7DialogueCount = 8;
std::span<const C1m7Dialogue> c1m7_dialogues();
const C1m7Dialogue* c1m7_dialogue(int number);  // nullptr ohne
const C1m7Dialogue* c1m7_dialogue_tag(std::string_view tag);
// Eigene Nummern der Dialoge (Platz in c1m7_dialogues() + 1).
enum C1m7DialogueNumber : int {
    kC1m7Ss1 = 1,
    kC1m7Ss2,
    kC1m7Ss4,
    kC1m7Ss6,
    kC1m7Ss7,
    kC1m7Ss7b,
    kC1m7Ss8,
    kC1m7Ss9,
};

// Punkt der Exe mit Quellenadresse.
struct C1m7Point {
    uint32_t address = 0;
    vec3 p;
};
// Kamerahalt (camera_control_setup_4f18b0: Augpunkt und Drehung als Quaternion x, y, z, w; Create normiert die
// Quaternionen 0x574d10 bis 0x574d6f mit vec4_normalize_53cd80).
struct C1m7CameraKey {
    uint32_t eye_address = 0;
    vec3 eye;
    uint32_t rotation_address = 0;
    vec4 rotation;
};
inline constexpr int kC1m7CameraKeyCount = 6;
// 0..5: Augpunkte 0x574cc8 + 12 i, Quaternionen 0x574d10 + 16 i. Benutzt: 1 und 2 Bergen des Gehirns
// (c1m7_set_5b859c_mode80_idx_4d3390), 3 Abzug der Begleiter (c1m7_set_5b859c_mode80_4d3460), 4 Landung
// (c1m7_begin_mission_4d1380), 5 zweite Einstellung nach der Landung (c1m7_update_4d0f80 Zustand 1). Eintrag 0 nutzt
// kein Weg des Skripts (vermutet: Rest eines entfernten Halts).
std::span<const C1m7CameraKey> c1m7_camera_keys();
// Leuchtfeuer 0x574a88 (4 Punkte, fn_4d2330): 0 und 1 in Create, 2 und 3 mit Ereignis 0x80000.
std::span<const C1m7Point> c1m7_flares();
// Ziele der Begleiter 0x574ab8 (4 Punkte, c1m7_enable_escorts_4d2180; Punkt 0 auch near_574ab8_4d3360).
std::span<const C1m7Point> c1m7_escort_targets();
// Ziele der Sigma-5-Soldaten 0x574b28 (5 Punkte, c1m7_enable_sigma5_4d1c00, c1m7_check_velocity_distance_4d2470).
std::span<const C1m7Point> c1m7_sigma5_targets();

// Zufallspunkte für Spucker außerhalb der Zonen, je 5: Zone a 0x574d70, Zone b 0x574db0 (0x4d2040, 0x4d20e0).
std::span<const C1m7Point> c1m7_scatter_points(int zone);

// Einzelwerte mit Quellenadresse (c1m7_table.cpp, Datentest gegen die Exe).
struct C1m7Values {
    double dialog_clear_seconds{};    // 0x55c358 2.0: Bits 0 und 1 löschen nach dem Ende eines Dialogs
    double camera2_seconds{};         // 0x55c3b0 4.0: Zustand 1, zweite Einstellung nach der Landung
    double camera_end_seconds{};      // 0x55c890 5.25: Zustand 1, Kamerafahrt beenden
    double ss1_seconds{};             // 0x55c4e0 90: SS1 ohne Knoten
    double ss2_seconds{};             // 0x55c310 20: SS2 ohne Knoten, Absturzgeräusch SS3
    double ss4_seconds{};             // 0x55c4e4 15: SS4 nach dem Absturz; auch Breite der Ausblende am Ausgang
    double ss7_seconds{};             // 0x55c4c4 40: SS7 nach der Rettung von DeSilva
    double ss7b_seconds{};            // 0x55c6b8 17: SS7B nach SS7, SS8 nach dem Bergen; auch Lichtabstand
    double zone_timer_seconds{};      // 0x55c30c 1.0: Zähler +0x58 in Zustand 3 zurücksetzen
    double second_shot_seconds{};     // 0x55c570 7.0: zweite Einstellung beim Bergen
    double shot_end_seconds{};        // 0x55c3bc 30.0: Kamerafahrt des Bergens zu Ende
    double flares_seconds{};          // 0x55c344 5.0: Leuchtfeuer 2 und 3 in Zustand 5
    double complete_seconds{};        // 0x55c3b0 4.0: Sieg nach den Begleitern
    float stop_speed_sq{};            // 0x55c55c 0.125: Sigma 5 steht
    float target_dist_sq{};           // 0x55c568 16: Sigma 5 am Ziel
    float escort_near_dist_sq{};      // 0x55c8b0 1600: Kamera nahe Begleiterziel 0 (SS9)
    float spitter_dist_sq{};          // 0x55c8b4 12100: Spucker um 0x574c98 greifen Sigma 5 an
    float zone_radius{};              // 0x42200000 40 im Code von 0x4d1f90: Spucker nahe den Zonenpunkten
    float scatter_dist_sq{};          // 0x55c740 3600: nur Spucker so nah an scatter_centre weichen aus
    float exit_y{};                   // 0x55c89c 1260: Ausgang (y) für die Ausblende
    float fade_scale{};               // 0x55c6d4 1/15
    float exit_sound_y{};             // 0x55c898 1230: Ton 0x183 an Zim
    float brain_exit_y{};             // 0x55c8a4 1258: Gehirn am Ausgang
    float drip_z{};                   // 0x55c354 1.5: Höhe des Tropfgeräuschs über dem Knoten
    float flare_net_radius{};         // 0x40000000 im Code von 0x4d1470: Netzobjekt der Leuchtfeuer 2 und 3
    double landing_camera_seconds{};  // 0x40800000 im Code von 0x4d1380
    double second_camera_seconds{};   // 0x3f800000 im Code von 0x4d0f80
    double haul_camera_seconds{};     // 0x40e00000 im Code von 0x4d3390 und 0x4d3460
    int desilva_type{};               // 0x86 ST_UNIT_TYPE_TERRAN_MI_ENSIGN_DESILVA (0x4d3620, 0x4d0cf0)
    int spitbug_type{};               // 0x18 ST_UNIT_TYPE_BUG_SPITBUG (0x91c, 0x4d2040, 0x4d34f0)
    int rockwall_type{};              // 0x45 ST_UNIT_TYPE_PE_ROCKWALL_C1M7 (0x4d0bc0)
    int bughole_type{};               // 0x22 ST_UNIT_TYPE_PE_BUGHOLE (Ersatz für 0x918, siehe c1m7.cpp)
    int landing_sound{};              // 0x32a (0x4d1380)
    int crash_sound{};                // 0x30f (Ereignis 0x10)
    int beacon_sound{};               // 0x31f (sound_entry_find_play_4b48b0 nach SS4)
    int haul_sound_a{};               // 0x183 (Sigma-5-Soldat 0, Zim am Ausgang)
    int haul_sound_b{};               // 0x18c (Sigma-5-Soldat 1)
    int drip_sound{};                 // 0x329 (c1m7_drip_node_found_4d3200)
    int victory_music{};              // 8 (sound_stream_close_then_play_8_4f2350)
    int battle_music{};          // Leveltabelle 0x596478 Eintrag 9 (C1M7) +0x74 (sound_stream_close_then_play_field_74)
    int objective_base{};        // 0x2c7: locale_get_string_offset(0x2c7, n)
    int fail_line{};             // 0x2d0: Text der Niederlage (set_string_copy_4f25b0)
    vec3 landing_facing;         // (0, 1, 0) im Code von 0x4cffb0 Nachricht 0x915
    C1m7Point desilva_position;  // 0x574ba8
    C1m7Point desilva_facing;    // 0x574bb8
    C1m7Point haul_direction;    // 0x574bc8 (Nachricht 0x232)
    C1m7Point zim_target;        // 0x574be8 (c1m7_enable_sigma5_4d1c00)
    C1m7Point zim_exit;          // 0x574bf8 (c1m7_send_zim_to_exit_4d2900)
    C1m7Point brain_position;    // 0x574c08 (c1m7_create_captured_brain_4d26f0)
    C1m7Point rockwall_position;  // 0x574c28 (c1m7_create_in_game_units_4d0bc0)
    C1m7Point rockwall_facing;    // 0x574c38
    C1m7Point flare_direction;    // 0x574c58
    C1m7Point zone_a;             // 0x574c68 (grid_zone_query_4d1f90)
    C1m7Point zone_b;             // 0x574c78
    C1m7Point spitter_centre;     // 0x574c98 (c1m7_spitters_attack_sigma_4d34f0)
    C1m7Point zim_beacon;         // 0x574ca8 (Kartenmarke c1m7_init_list_entries_74_4d0ec0)
    C1m7Point scatter_centre;     // 0x574c88 (0x4d2040, 0x4d20e0)
};
const C1m7Values& c1m7_values();

// Skriptsequenzen (scripted_sequence_load_51ad50 in Create, drei Definitionen). index ist die Kennung in
// SequenceStart/SequenceEnded (a), path der Spielpfad wie in der Exe. flags: kSequenceCamera, wo die .sse eine
// Komponente "Camera" mit Befehl "1 1" hat (Datentest gegen die Installation). Gestartet werden nur SS5 und SS6
// (table_instance_new_1f_51ba50 nur bei 0x4d164a und 0x4d1687); init wird geladen, aber nie gestartet.
struct C1m7Sequence {
    int32_t index = 0;
    uint32_t path_address = 0;
    std::string_view path;
    int32_t flags = 0;
};
enum C1m7SequenceIndex : int32_t { kC1m7SeqInit = 0, kC1m7SeqSs5 = 1, kC1m7SeqSs6 = 2 };
inline constexpr int kC1m7SequenceCount = 3;
std::span<const C1m7Sequence> c1m7_sequences();
const C1m7Sequence* c1m7_sequence(int32_t index);  // nullptr ohne

// Namen und Pfade der Exe (Bezeichner, keine Spieltexte).
inline constexpr std::string_view kC1m7BrainPath = "Export/Pows/capturedbrain.pow";  // 0x564a20
inline constexpr std::string_view kC1m7FlarePath = "Export/Pows/flare.pow";          // 0x575914
inline constexpr std::string_view kC1m7Zim = "Zim";                                  // 0x575350
inline constexpr std::string_view kC1m7Troop = "Troop";                              // 0x575348 (5 Zeichen)
inline constexpr std::string_view kC1m7Escort = "Escort";                            // 0x57530c
inline constexpr std::string_view kC1m7DeSilva = "DeSilva";                          // 0x575b54
inline constexpr std::string_view kC1m7LandingZone = "LZ";                           // 0x5753e0
inline constexpr std::string_view kC1m7Drip = "Drip";                                // 0x575a3c
inline constexpr std::string_view kC1m7Wall = "Wall";                                // 0x575a74
inline constexpr std::string_view kC1m7Left = "Left";                                // 0x575b4c
inline constexpr std::string_view kC1m7Right = "Right";                              // 0x575b44
inline constexpr std::string_view kC1m7RZone = "RZone";                              // 0x56ddcc
inline constexpr std::string_view kC1m7Launch = "launch_v";                          // 0x57513c
// Schalter der Rückholzone (RetrievalZone b beim Anlegen): table_add_entry_4f2a80(Knoten, 1, 1) bei 0x4d0f52, also
// Bit 0 und Bit 1. Mit Bit 1 hält table_entries_update_4f2ea0 die aktive Zone in Zustand 1 ("call retrieval" wird nie
// frei), und rzone_table_update_4f2b10 holt Einheiten, die die Zone betreten, sofort an Bord
// (unit_mark_and_copy_4f26e0).
inline constexpr int32_t kC1m7ZoneFlags = 0x3;

}  // namespace restta::mission::scripts
