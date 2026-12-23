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
#include "mission/scripts/c1m7_data.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Marken für ScriptSignal (Text, ausgehend)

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

// Bits des Datenblocks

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

enum class Links : uint8_t;  // mission/scripts/script_support.h
struct C1m7PlayEvent;        // c1m7_trigger.cpp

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
    void escort_in_zone(ScriptHost& host, game::units::UnitId unit);  // 0x913 RZone (in_table_a8_4d35f0)
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);
    void after_dialogue(ScriptHost& host, int number);         // 0x1717 by STTH_DEF
    void on_dropship_landed(ScriptHost& host, vec3 position);  // 0x915
    void on_boat_landed(ScriptHost& host);                     // 0x917
    void on_sequence_end(ScriptHost& host, int32_t seq);       // 0xc13
    void on_unit_killed(ScriptHost& host, const game::GameEvent& e);
    void on_frame(ScriptHost& host, double seconds);  // 8

    // Funktionen des Originals.
    void update(ScriptHost& host, double seconds);                      // 0x4d0f80
    void update_landing(ScriptHost& host, double seconds);              // 0x4d0f80 state 1
    void landing_camera(ScriptHost& host, double seconds);              // 0x4d0f80 state 1, camera
    void update_crash_and_rescue(ScriptHost& host);                     // 0x4d0f80 state 2
    void update_sigma5(ScriptHost& host, double seconds);               // 0x4d0f80 state 3
    void update_retrieval(ScriptHost& host, double seconds);            // 0x4d0f80 state 5
    void update_escorts_leave(ScriptHost& host);                        // 0x4d0f80 state 6
    void trigger(ScriptHost& host, uint32_t ev);                        // 0x4d1470 (c1m7_trigger.cpp)
    bool dialogue_event(ScriptHost& host, const C1m7PlayEvent& p);      // 0x4d1470 dialogues
    bool story_event(ScriptHost& host, uint32_t ev);                    // 0x4d1470 up to "Found Zima"
    bool haul_event(ScriptHost& host, uint32_t ev);                     // 0x4d1470 from "Prepare to haul brain"
    void desilva_beacon_off(ScriptHost& host);                          // 0x4d1470 "Rescue DeSilva triggered"
    void create_retrieval_flares(ScriptHost& host);                     // 0x4d1470 "Create flares for retrieval"
    void escorts_leave(ScriptHost& host);                               // 0x4d1470 "Retrieval escort leave"
    void complete(ScriptHost& host);                                    // 0x4d1470 "Mission completed"
    void begin_mission(ScriptHost& host);                               // 0x4d1380
    void create_in_game_units(ScriptHost& host);                        // 0x4d0bc0
    void find_troopers(ScriptHost& host);                               // 0x4d0cd0 mit 0x4d0cf0
    void init_event_icons(ScriptHost& host);                            // 0x4d0e50
    void set_retrieval_zone(ScriptHost& host);                          // 0x4d0f30
    void protect_sigma5(ScriptHost& host);                              // 0x4d1d40
    void protect_escorts(ScriptHost& host);                             // 0x4d1dc0
    static void make_strike_team_non_passive(ScriptHost& host);         // 0x4d1e10
    void make_sigma5_non_passive(ScriptHost& host);                     // 0x4d33e0
    void make_escorts_non_passive(ScriptHost& host);                    // 0x4d34a0
    void enable_sigma5(ScriptHost& host);                               // 0x4d1c00
    void enable_escorts(ScriptHost& host);                              // 0x4d2180
    void send_escorts_to_retrieval_zone(ScriptHost& host);              // 0x4d2230
    void sigma5_begins_hauling(ScriptHost& host);                       // 0x4d22b0
    void clear_sigma5_flags(ScriptHost& host);                          // 0x4d1bb0
    void create_flares(ScriptHost& host, int first, int last);          // 0x4d2330
    static void wall_links(ScriptHost& host, Links links);              // 0x4d32d0
    void spitters_attack(ScriptHost& host);                             // 0x4d34f0
    void release_desilva(ScriptHost& host);                             // 0x4d3270
    void units_fade(ScriptHost& host);                                  // 0x4d2570 mit 0x4d27d0
    void fade_zim(ScriptHost& host);                                    // 0x4d2570 Zim
    float fade_troops(ScriptHost& host);                                // 0x4d2570 Sigma 5, gives y of trooper 1
    void fade_brain(ScriptHost& host, float troop1_y);                  // 0x4d27d0
    void send_zim_to_exit(ScriptHost& host);                            // 0x4d2900
    void camera_shot(ScriptHost& host, int key, double seconds);        // camera_control_setup_4f18b0, Halt ohne Fahrt
    void camera_end(ScriptHost& host);                                  // camera_control_end_4f1bc0
    void zone(ScriptHost& host, RetrievalAction action);                // table_add_entry_4f2a80, 0x4f2d00, 0x4f2da0
    void halt_mission(ScriptHost& host);                                // 0x4d36f0
    int zone_query(ScriptHost& host);                                   // 0x4d1f90
    bool sigma5_in_place(ScriptHost& host) const;                       // 0x4d2470
    static bool camera_near_escort_target(ScriptHost& host);            // 0x4d3360
    int player_troopers_left(ScriptHost& host) const;                   // unit_count_flag_filter_497ba0
    void play(ScriptHost& host, int number);                            // set_flag1_send_1713_4e8340
    void show_objective(ScriptHost& host, int n) const;                 // send_72b(locale_get_string_offset(0x2c7, n))
    void move(ScriptHost& host, game::units::UnitId unit, vec3 point);  // Nachricht 0x266 an die Einheit
    bool running(ScriptHost& host) const;                               // global_5b7e84_get() != 0

    // Datenblock (0x150 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;            // +0x00
    uint32_t bits2_ = 0;           // +0x04 Bit 0: DeSilva hat einen Zugplatz (release_npc_88_c0_4d3270)
    vec3 rzone_;                   // +0x38..+0x40 Lage des Knotens "RZone"
    double event_timer_ = 0.0f;    // +0x48 Zeit seit dem letzten Ereignis
    double flare_timer_ = 0.0f;    // +0x4c Zustand 5
    double haul_timer_ = 0.0f;     // +0x54 Bergen
    double zone_timer_ = 0.0f;     // +0x58 Zustand 3
    double halted_timer_ = 0.0f;   // +0x5c (c1m7_halt_mission_4d36f0)
    double camera_timer_ = 0.0f;   // +0x60 Zustand 1
    int state_ = 0;                // +0x64
    int halted_state_ = 0;         // +0x68
    double dialog_timer_ = 0.0f;   // +0x7c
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
    bool rzone_found_ = false;                    // Knoten "RZone" im Wegnetz
    bool camera_held_ = false;                    // Kamerahalt des Skripts aktiv (camera_move ohne camera_release)
    std::vector<game::units::UnitId> retrieved_;  // UnitRetrieved: an Bord
};

// Neues Skript C1M7 (Fabrik make_c1m7 in mission/scripts/scripts.h).
std::unique_ptr<MissionScript> make_c1m7_script();

}  // namespace restta::mission::scripts
