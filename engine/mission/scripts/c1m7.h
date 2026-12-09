// Missionsskript C1M7, letzter Einsatz des ersten Kapitels (Klasse 14, table_entry_set_0e_4cff50 0x4cff50: Handler
// entry_e_message_4cffb0 0x4cffb0, Daten 0x150 Byte; docs/engine/ki-missionen.md 3.5). Paket w7-skripte-c1m6, seit
// Welle 8 (w8-c1m6) auf den gemeinsamen Ereignissen (Entscheidung 13.27).
//
// Das Original ist eine Nachrichtenfunktion mit einem Datenblock; hier eine eigene Zustandsmaschine mit denselben
// Feldern unter eigenen Namen (Offsets im Kommentar). Gelesen am Nachbau src/re/game/text_w24_8.cpp (0x4cffb0, naked
// asm) und text_4d.cpp (Hilfsfunktionen) über Ghidra (Decompilat und Disassembly, Zeichenketten an den push-Adressen):
//   0x4cffb0 entry_e_message_4cffb0   Nachrichten 1 Create, 2 Destroy, 8 je Bild, 0x10, 0x913 Knoten betreten, 0x915
//                                     Landung, 0x917 Rückholboot gelandet, 0x918 Wanzenloch zerstört, 0x919 Leutnant
//                                     tot, 0x91a Terraner tot, 0x91c Bug tot, 0x927 Terraner wach, 0x939 Resurrect,
//                                     0xc13 Skriptsequenz endet, 0x1413 Ton zu Ende, 0x1717 Sprechkopf zu Ende
//   0x4d0f80 c1m7_update_4d0f80       Zustände 0 bis 6 (Feld +0x64)
//   0x4d1470 fn_4d1470                Ereignisse (ein Bit je Ereignis in +0x00, Dialoge, Sequenzen, Sieg)
//   0x4d1380 c1m7_begin_mission_4d1380, 0x4d0bc0 c1m7_create_in_game_units_4d0bc0, 0x4d0cf0
//   c1m7_find_troopers_cb_4d0cf0, 0x4d0e50 c1m7_init_event_icons_4d0e50, 0x4d0ec0 c1m7_init_list_entries_74_4d0ec0,
//   0x4d0f30 c1m7_set_retrieval_zone_4d0f30, 0x4d1c00 c1m7_enable_sigma5_4d1c00, 0x4d1e10
//   c1m7_make_strike_team_non_passive_4d1e10, 0x4d1f90 grid_zone_query_4d1f90, 0x4d2180 c1m7_enable_escorts_4d2180,
//   0x4d2230 c1m7_send_escorts_to_retrieval_zone_4d2230, 0x4d22b0 c1m7_sigma5_begins_hauling_brain_4d22b0, 0x4d2330
//   fn_4d2330 (Leuchtfeuer), 0x4d2470 c1m7_check_velocity_distance_4d2470, 0x4d2570 c1m7_units_fade_421_4d2570,
//   0x4d26f0 c1m7_create_captured_brain_4d26f0, 0x4d27d0 c1m7_light_fade_4d27d0, 0x4d2900 c1m7_send_zim_to_exit_4d2900,
//   0x4d31d0 c1m7_find_drip_nodes_4d31d0, 0x4d3270 release_npc_88_c0_4d3270, 0x4d32d0 c1m7_wall_links_4d32d0, 0x4d3360
//   near_574ab8_4d3360, 0x4d34f0 c1m7_spitters_attack_sigma_4d34f0, 0x4d3620 c1m7_create_naomi_desilva_4d3620,
//   0x4d36f0 c1m7_halt_mission_4d36f0.
//
// Schnittstelle zur Engine (13.27): Sequenzen über mission::start_sequence (a = Index in c1m7_sequences()) und
// SequenceEnded; Rückholzone über mission::retrieval_zone; Rückholboot über RetrievalBoatLanded (0x917); Einsteigen
// über UnitRetrieved. Die Landung schickt das Skript sich selbst (0x915 in c1m7_begin_mission_4d1380) und setzt das
// Strike-Team über launch_v ab (13.16 i); DropshipLanded liest es nicht. Nachrichten an Einheiten gehen seit Welle 10
// als EventKind::UnitControl hinaus (13.73). Was weder eine eigene Art noch ein Befehl (mission::apply_command) bzw.
// ein Flag der Unit ist, bleibt ausgehende ScriptSignal mit Präfix "c1m7_" (13.27 d, Marken unten).
// Logzeilen wörtlich wie das Original (Logmarken; Dialogtexte kommen nur über STTH_DEF und Locale-Zeilen).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c1m7_table.cpp)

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

// Einzelwerte mit Quellenadresse (c1m7_table.cpp, Datentest gegen die Exe).
struct C1m7Values {
    float dialog_clear_seconds;    // 0x55c358 2.0: Bits 0 und 1 löschen nach dem Ende eines Dialogs
    float camera2_seconds;         // 0x55c3b0 4.0: Zustand 1, zweite Einstellung nach der Landung
    float camera_end_seconds;      // 0x55c890 5.25: Zustand 1, Kamerafahrt beenden
    float ss1_seconds;             // 0x55c4e0 90: SS1 ohne Knoten
    float ss2_seconds;             // 0x55c310 20: SS2 ohne Knoten, Absturzgeräusch SS3
    float ss4_seconds;             // 0x55c4e4 15: SS4 nach dem Absturz; auch Breite der Ausblende am Ausgang
    float ss7_seconds;             // 0x55c4c4 40: SS7 nach der Rettung von DeSilva
    float ss7b_seconds;            // 0x55c6b8 17: SS7B nach SS7, SS8 nach dem Bergen; auch Lichtabstand
    float zone_timer_seconds;      // 0x55c30c 1.0: Zähler +0x58 in Zustand 3 zurücksetzen
    float second_shot_seconds;     // 0x55c570 7.0: zweite Einstellung beim Bergen
    float shot_end_seconds;        // 0x55c3bc 30.0: Kamerafahrt des Bergens zu Ende
    float flares_seconds;          // 0x55c344 5.0: Leuchtfeuer 2 und 3 in Zustand 5
    float complete_seconds;        // 0x55c3b0 4.0: Sieg nach den Begleitern
    float stop_speed_sq;           // 0x55c55c 0.125: Sigma 5 steht
    float target_dist_sq;          // 0x55c568 16: Sigma 5 am Ziel
    float escort_near_dist_sq;     // 0x55c8b0 1600: Kamera nahe Begleiterziel 0 (SS9)
    float spitter_dist_sq;         // 0x55c8b4 12100: Spucker um 0x574c98 greifen Sigma 5 an
    float zone_radius;             // 0x42200000 40 im Code von 0x4d1f90: Spucker nahe den Zonenpunkten
    float exit_y;                  // 0x55c89c 1260: Ausgang (y) für die Ausblende
    float fade_scale;              // 0x55c6d4 1/15
    float exit_sound_y;            // 0x55c898 1230: Ton 0x183 an Zim
    float brain_exit_y;            // 0x55c8a4 1258: Gehirn am Ausgang
    float drip_z;                  // 0x55c354 1.5: Höhe des Tropfgeräuschs über dem Knoten
    float flare_net_radius;        // 0x40000000 im Code von 0x4d1470: Netzobjekt der Leuchtfeuer 2 und 3
    float landing_camera_seconds;  // 0x40800000 im Code von 0x4d1380
    float second_camera_seconds;   // 0x3f800000 im Code von 0x4d0f80
    float haul_camera_seconds;     // 0x40e00000 im Code von 0x4d3390 und 0x4d3460
    int desilva_type;              // 0x86 ST_UNIT_TYPE_TERRAN_MI_ENSIGN_DESILVA (0x4d3620, 0x4d0cf0)
    int spitbug_type;              // 0x18 ST_UNIT_TYPE_BUG_SPITBUG (0x91c, 0x4d2040, 0x4d34f0)
    int rockwall_type;             // 0x45 ST_UNIT_TYPE_PE_ROCKWALL_C1M7 (0x4d0bc0)
    int bughole_type;              // 0x22 ST_UNIT_TYPE_PE_BUGHOLE (Ersatz für 0x918, siehe c1m7.cpp)
    int landing_sound;             // 0x32a (0x4d1380)
    int crash_sound;               // 0x30f (Ereignis 0x10)
    int beacon_sound;              // 0x31f (sound_entry_find_play_4b48b0 nach SS4)
    int haul_sound_a;              // 0x183 (Sigma-5-Soldat 0, Zim am Ausgang)
    int haul_sound_b;              // 0x18c (Sigma-5-Soldat 1)
    int drip_sound;                // 0x329 (c1m7_drip_node_found_4d3200)
    int victory_music;             // 8 (sound_stream_close_then_play_8_4f2350)
    int battle_music;            // Leveltabelle 0x596478 Eintrag 9 (C1M7) +0x74 (sound_stream_close_then_play_field_74)
    int objective_base;          // 0x2c7: locale_get_string_offset(0x2c7, n)
    int fail_line;               // 0x2d0: Text der Niederlage (set_string_copy_4f25b0)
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

// ---------------------------------------------------------------- Marken für ScriptSignal (Text, ausgehend)

// Landung des Strike-Teams (dispatch_133_497b60 mit "launch_v"), pos = Knoten "LZ", value = Gieren aus der Richtung
// (0, 1, 0). Gleicher Text wie kSignalLaunch in c1m1a.h, damit die Brücke der Integration (13.16 i) sie umsetzt.
inline constexpr std::string_view kSignalC1m7Launch = "launch_v";
// Nachrichten des Originals an eine Einheit, die weder ein Befehl (mission::apply_command) noch ein Flag der Unit
// sind, gehen als game::EventKind::UnitControl hinaus (13.73): unit, a = Nummer, b = Wert, value = Gleitwert, pos =
// Punkt. Gelesen im Original in der Nachrichtenfunktion der Einheit unit_message_427ad0 (Daten über +0xcc):
//   0x41c  b 0xc0000: Feld +0x28 der Einheit |= b (L_42903d; Bedeutung der Bits offen)
//   0x226  b 1: Feld +0x228 = b ("DormantActivity" der Platzierung, ki-missionen.md 2.4; Leser mission/wake)
//   0x260  Logzeile "set to non-passive"; entfernt Einträge 0x14, Feld +0x50 = 2, 0x17 an +0xc8 (L_42887e; offen)
//   0x232  Gehirn tragen, pos = Richtung (L_427ea6, Liste +0x30)
//   0x421  value = Deckkraft (auf 0..1 begrenzt, mal den Farben des Modells, L_4292e8): Ausblenden am Ausgang
//   0x317  an Spucker, pos = Ziel (zusätzlich zum Befehl Move)
//   0x20   (game::kUnitControlCostClass) b 4 an den Beweger (+0xc8, c1m7_enable_sigma5_4d1c00); vermutet die höchste
//          Kostenklasse der Wegsuche: die Kanten der Grube von Sigma 5 haben Klasse 3 (Test "Grube von Sigma 5"), mit
//          der Vorgabe 1 findet die Bewegung keinen Weg, und "Haul the brain away" kommt nie. Für den Sieg nötig;
//          app/mission_systems setzt sie um.
// Direkte Schreibzugriffe des Originals auf die Flags der Einheit (keine Nachricht) als Marke kSignalC1m7UnitFlags.
// Umgesetzt statt Nachricht: 0x225 SetDormant (L_427bf8: b != 0 setzt Flag 0x1000000 +0x18 und nimmt die Einheit aus
// dem Zähler der Rückholzone) = UnitAsleep; 0x228 Visible (L_427cfa: b = 0 verbirgt das Modell, Schalter 0x240) =
// UnitHidden; 0x423 (L_4294a3: b = 1 setzt Bit 0x10000 in +0x2c; vermutet: schützen) = UnitInvulnerable; 0x266
// (KI-Zustand 0x415314: Auftrag Art 3 mit Zielpunkt, vermutet laufen) = Befehl Move; 0x317 an Bugs (vermutet: zum
// Knoten angreifen) = Befehl Move; 0x114 an UNIMAN (löschen) = ScriptHost::remove.
// Alte Marke derselben Nachrichten, seit Welle 10 nicht mehr gesendet. Sie bleibt, solange app/mission_systems.cpp und
// mission/wake.cpp sie noch lesen (13.73), und entfällt dann.
inline constexpr std::string_view kSignalC1m7UnitMessage = "c1m7_unit_msg";
// Flags der Einheit direkt geändert (clear_unit_flags_ee7fffff_4d1bb0: +0x18 &= 0xee7fffff an Zim und Sigma 5): unit,
// a = UND-Maske. Bit 0x1000000 (schlafen, siehe 0x225) setzt das Skript selbst als UnitAsleep zurück; die Marke trägt
// die übrigen Bits 0x10000000 und 0x800000 (Bedeutung offen).
inline constexpr std::string_view kSignalC1m7UnitFlags = "c1m7_unit_flags";
// Marke auf Karte oder Welt (ausgehend): a = Marke (kC1m7Marker...), b = 1 anlegen, 2 hervorheben, 0 zurücknehmen,
// -1 entfernen (Destroy); pos = Lage.
inline constexpr std::string_view kSignalC1m7Marker = "c1m7_marker";
enum C1m7Marker : int32_t {
    kC1m7MarkerDeSilvaIcon = 0,  // world_icon_add_4948e0 Art 2 an SS6 (+0x6c)
    kC1m7MarkerRZoneIcon = 1,    // world_icon_add_4948e0 Art 0 an RZone (+0x70)
    kC1m7MarkerDeSilvaMap = 2,   // list_entry_add_4f9b40 an SS6 (+0x74, Farbe 0xffff0000)
    kC1m7MarkerZimMap = 3,       // list_entry_add_4f9b40 an 0x574ca8 (+0x78, Farbe 0xffffa800)
};
// Leuchtfeuer (fn_4d2330, ausgehend): a = Nummer 0..3, pos = Punkt, value = Lichtradius 60 (0x42700000); Licht,
// Partikel und Farbe 0xffffc8ff legt die Engine an. Das Modell kommt als eigene Einheit (spawn mit flare.pow).
inline constexpr std::string_view kSignalC1m7Flare = "c1m7_flare";
// Ton stoppen (sample_stop_4f4c70, ausgehend): a = Ton. ScriptHost kann Effekte nur starten.
inline constexpr std::string_view kSignalC1m7StopSound = "c1m7_stop_sound";

// ---------------------------------------------------------------- Bits des Datenblocks

// +0x00: ein Bit je Ereignis (fn_4d1470) und Zustandsbits. Namen nach den Logzeilen.
enum C1m7Bit : uint32_t {
    kC1m7DialogBusy = 0x1,   // set_flag1_send_1713_4e8340
    kC1m7DialogEnded = 0x2,  // Dialog zu Ende, Zähler +0x7c läuft
    kC1m7BitSs1 = 0x4,
    kC1m7BitSs2 = 0x8,
    kC1m7BitCrash = 0x10,  // "Play SS3 crash sound"
    kC1m7BitSs4 = 0x20,
    kC1m7BitWave1 = 0x40,  // "Bug hole wave 1 destroyed"
    kC1m7BitWave2 = 0x80,
    kC1m7BitTanker = 0x100,  // "Tanker triggered (SS5)"
    kC1m7BitRescue = 0x200,  // "Rescue DeSilva triggered (SS6)"
    kC1m7BitSs7 = 0x400,
    kC1m7BitSs7b = 0x800,
    kC1m7BitSpitters = 0x1000,     // "Spitters attacking Sigma5 triggered"
    kC1m7BitFoundZim = 0x2000,     // "Found Zima and Sigma5 troopers"
    kC1m7BitPrepareHaul = 0x4000,  // "Prepare to haul brain"
    kC1m7BitHaul = 0x8000,         // "Haul the brain away (SS8)"
    kC1m7BitZimExit = 0x10000,     // "Send Zim to exit"
    kC1m7BitSecondShot = 0x20000,  // "Set 2nd camera shot for hauling sequence"
    kC1m7BitShotDone = 0x40000,    // "Camera shot for hauling sequence finished"
    kC1m7BitFlares = 0x80000,      // "Create flares for retrieval"
    kC1m7BitSs8 = 0x100000,        // "Play SS8 dialogue (Cleared for retrieval)"
    kC1m7BitSs9 = 0x200000,
    kC1m7BitBoatLanded = 0x800000,    // "Retrieval boat landed"
    kC1m7BitEscortsDone = 0x1000000,  // gesetzt mit 0x4000000, wenn vier Begleiter zurückgeholt sind
    kC1m7BitEscortLeave = 0x2000000,  // "Retrieval escort leave"
    kC1m7BitEscortsRetrieved = 0x4000000,
    kC1m7BitCompleted = 0x8000000,
    kC1m7BitCamera2 = 0x10000000,     // Zustand 1: zweite Einstellung gesetzt
    kC1m7BitCameraDone = 0x20000000,  // Zustand 1: Kamerafahrt beendet
    kC1m7BitExitSound = 0x40000000,   // Ton 0x183 an Zim gespielt
};

// Blickziel eines Kamerahalts: Augpunkt plus Blickrichtung (Quaternion dreht (0, 0, -1), Sichtraum wie world/camera.h)
// mal distance. Abstand wie C1M1A (kC1m1aCameraTargetDistance, Annahme: Vorgabeabstand von input::CameraPose).
vec3 c1m7_camera_target(const C1m7CameraKey& key, float distance);
inline constexpr float kC1m7CameraTargetDistance = 32.5f;

class C1m7Script final : public MissionScript {
public:
    std::string_view name() const override { return "C1M7"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    bool desilva_joined() const { return (bits2_ & 1u) != 0; }
    game::units::UnitId desilva() const { return desilva_; }
    game::units::UnitId zim() const { return zim_; }
    game::units::UnitId troop(int i) const { return (i >= 0 && i < 5) ? troops_[i] : game::units::kNoUnit; }
    game::units::UnitId escort(int i) const { return (i >= 0 && i < 4) ? escorts_[i] : game::units::kNoUnit; }
    int escort_count() const { return escort_count_; }
    int escorts_retrieved() const { return escorts_retrieved_; }
    game::units::UnitId rockwall() const { return rockwall_; }
    game::units::UnitId brain() const { return brain_; }
    int spitters_near() const { return spitters_near_; }
    bool camera_held() const { return camera_held_; }
    size_t retrieved_count() const { return retrieved_.size(); }

private:
    // Nachrichten des Originals.
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);
    void on_dropship_landed(ScriptHost& host, vec3 position);  // 0x915
    void on_boat_landed(ScriptHost& host);                     // 0x917
    void on_sequence_end(ScriptHost& host, int32_t seq);       // 0xc13
    void on_unit_killed(ScriptHost& host, const game::GameEvent& e);
    void on_frame(ScriptHost& host, double seconds);  // 8

    // Funktionen des Originals.
    void update(ScriptHost& host, double seconds);               // 0x4d0f80
    void trigger(ScriptHost& host, uint32_t ev);                 // 0x4d1470
    void begin_mission(ScriptHost& host);                        // 0x4d1380
    void create_in_game_units(ScriptHost& host);                 // 0x4d0bc0
    void find_troopers(ScriptHost& host);                        // 0x4d0cd0 mit 0x4d0cf0
    void init_event_icons(ScriptHost& host);                     // 0x4d0e50
    void init_list_entries(ScriptHost& host);                    // 0x4d0ec0
    void set_retrieval_zone(ScriptHost& host);                   // 0x4d0f30
    void protect_sigma5(ScriptHost& host);                       // 0x4d1d40
    void protect_escorts(ScriptHost& host);                      // 0x4d1dc0
    void make_strike_team_non_passive(ScriptHost& host);         // 0x4d1e10
    void make_sigma5_non_passive(ScriptHost& host);              // 0x4d33e0
    void make_escorts_non_passive(ScriptHost& host);             // 0x4d34a0
    void enable_sigma5(ScriptHost& host);                        // 0x4d1c00
    void enable_escorts(ScriptHost& host);                       // 0x4d2180
    void send_escorts_to_retrieval_zone(ScriptHost& host);       // 0x4d2230
    void sigma5_begins_hauling(ScriptHost& host);                // 0x4d22b0
    void clear_sigma5_flags(ScriptHost& host);                   // 0x4d1bb0
    void create_flares(ScriptHost& host, int first, int last);   // 0x4d2330
    void find_drip_nodes(ScriptHost& host);                      // 0x4d31d0
    void wall_links(ScriptHost& host, bool enable);              // 0x4d32d0
    void spitters_attack(ScriptHost& host);                      // 0x4d34f0
    void release_desilva(ScriptHost& host);                      // 0x4d3270
    void units_fade(ScriptHost& host);                           // 0x4d2570 mit 0x4d27d0
    void send_zim_to_exit(ScriptHost& host);                     // 0x4d2900
    void camera_shot(ScriptHost& host, int key, float seconds);  // camera_control_setup_4f18b0, Halt ohne Fahrt
    void camera_end(ScriptHost& host);                           // camera_control_end_4f1bc0
    void sequence(ScriptHost& host, int32_t seq, game::units::UnitId actor);  // table_instance_new_1f_51ba50
    void zone(ScriptHost& host, RetrievalAction action);                // table_add_entry_4f2a80, 0x4f2d00, 0x4f2da0
    void halt_mission(ScriptHost& host);                                // 0x4d36f0
    int zone_query(ScriptHost& host);                                   // 0x4d1f90
    bool sigma5_in_place(ScriptHost& host) const;                       // 0x4d2470
    bool camera_near_escort_target(ScriptHost& host) const;             // 0x4d3360
    int player_troopers_left(ScriptHost& host) const;                   // unit_count_flag_filter_497ba0
    void play(ScriptHost& host, int number);                            // set_flag1_send_1713_4e8340
    void show_objective(ScriptHost& host, int n);                       // send_72b(locale_get_string_offset(0x2c7, n))
    void move(ScriptHost& host, game::units::UnitId unit, vec3 point);  // Nachricht 0x266 an die Einheit
    void unit_message(ScriptHost& host, game::units::UnitId unit, int32_t msg, int32_t value = 0, float f = 0.0f,
                      vec3 pos = {});
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0, float value = 0.0f,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {});
    bool alive(ScriptHost& host, game::units::UnitId id) const;
    bool running(ScriptHost& host) const;  // global_5b7e84_get() != 0

    // Datenblock (0x150 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;            // +0x00
    uint32_t bits2_ = 0;           // +0x04 Bit 0: DeSilva hat einen Zugplatz (release_npc_88_c0_4d3270)
    vec3 rzone_;                   // +0x38..+0x40 Lage des Knotens "RZone"
    float event_timer_ = 0.0f;     // +0x48 Zeit seit dem letzten Ereignis
    float flare_timer_ = 0.0f;     // +0x4c Zustand 5
    float haul_timer_ = 0.0f;      // +0x54 Bergen
    float zone_timer_ = 0.0f;      // +0x58 Zustand 3
    float halted_timer_ = 0.0f;    // +0x5c (c1m7_halt_mission_4d36f0)
    float camera_timer_ = 0.0f;    // +0x60 Zustand 1
    int state_ = 0;                // +0x64
    int halted_state_ = 0;         // +0x68
    float dialog_timer_ = 0.0f;    // +0x7c
    bool beacon_playing_ = false;  // +0x80 Ton des Peilsenders (-1 ohne)
    game::units::UnitId rockwall_ = game::units::kNoUnit;  // +0x84
    game::units::UnitId desilva_ = game::units::kNoUnit;   // +0x88
    game::units::UnitId zim_ = game::units::kNoUnit;       // +0x8c
    game::units::UnitId troops_[5] = {};                   // +0x90..+0xa0 ("Troop1" bis "Troop5")
    game::units::UnitId escorts_[4] = {};                  // +0xa8..+0xb4
    int escort_count_ = 0;                                 // +0xb8
    int escorts_retrieved_ = 0;                            // +0xbc
    int spitters_near_ = 0;                                // +0xc4 (grid_zone_query_4d1f90)
    game::units::UnitId flares_[4] = {};                   // +0xe8..+0xf4 Modelle der Leuchtfeuer
    game::units::UnitId brain_ = game::units::kNoUnit;     // +0xf8
    float brain_y_ = 0.0f;             // +0xfc letzte y-Lage von Sigma-5-Soldat 1 (Gehirn folgt ihm)
    float fade_[5] = {1, 1, 1, 1, 1};  // +0x100..+0x110 Deckkraft der Sigma-5-Soldaten
    float brain_fade_ = 1.0f;          // +0x114

    // Engine: Zeiger der Ereigniswarteschlange, Befehlszähler.
    uint64_t cursor_ = 0;
    uint32_t order_serial_ = 0x40000000u;  // eigener Bereich, damit Aufträge des Skripts neue serial tragen
    float zim_fade_ = 1.0f;
    bool created_ = false;
    bool finished_ = false;                       // eigener Ausgang gemeldet (0x924)
    bool landed_ = false;                         // 0x915 ausgewertet (begin_mission)
    bool rzone_found_ = false;                    // Knoten "RZone" im Wegnetz
    bool camera_held_ = false;                    // Kamerahalt des Skripts aktiv (camera_move ohne camera_release)
    std::vector<game::units::UnitId> retrieved_;  // UnitRetrieved: an Bord
};

// Neues Skript C1M7 (Fabrik make_c1m7 in mission/scripts/scripts.h).
std::unique_ptr<MissionScript> make_c1m7_script();

}  // namespace restta::mission::scripts
