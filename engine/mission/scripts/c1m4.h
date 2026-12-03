// Missionsskript C1M4 (Klasse 11, table_register_11_4b5400 0x4b5400: Handler fn_4b5460 0x4b5460, Daten 0xf4 Byte;
// docs/engine/ki-missionen.md 3.5). Paket w7-skripte-c1m4.
//
// Das Original ist eine Nachrichtenfunktion mit einem Datenblock; hier eine eigene Zustandsmaschine mit denselben Feldern
// unter eigenen Namen (Offsets im Kommentar). Gelesen am Nachbau src/re/game/text_w24_7.cpp (fn_4b5460, naked asm) und
// den Hilfen in text_4b.cpp, text_4a.cpp, text_4f.cpp, text_w23_1.cpp, text_w23_4.cpp:
//   0x4b5460 fn_4b5460                       Nachrichten 1 Create, 2 Destroy, 8 je Bild, 0x10 Zeichnen (Billboards der
//                                            Transporter), 0x913 Knoten, 0x915 Musik, 0x916 Landungsschiff fertig,
//                                            0x919 Leutnant tot, 0x91a Terraner tot, 0x928 Rückholung gerufen,
//                                            0x92b Transporter fahren/halten, 0x92c, 0x935, 0x939, 0x93a bis 0x93d
//                                            (Befehle der Sequenz), 0xc13 Sequenz zu Ende
//   0x4b6550 select_first_one_4b6550         nächstes anstehendes Ereignis (+0x54 bis +0x68) nach +0x6c
//   0x4b6580 check_player_unit_set_state_4b6580  Rückholung fertig: Ret-out, Sieg nach 18 s
//   0x4b6620 mitransport_reset_4b6620        Transporter von seinem Eintrag der Sequenz lösen
//   0x4b6a60 mission_transports_launch_4b6a60 Transporter neu anlegen (nur über 0x939, siehe unten)
//   0x4b6670/0x4b6690 link_dir0/1_if_cb      Kanten der Knoten truck1..3 sperren bzw. öffnen
//   0x4b6c90 foreach_others_79c0_4b6c90      Kostenklasse der Kanten einer Zone außer zu "RWall" (0x4c79c0)
//   0x4b8230 node_find_rzone_4b8230          erster Nachbarknoten "RZone" einer Tür
//   0x4ae500 c1m4_toggle_truck_flag_4ae500   HUD-Knopf "move/stop the truck" (0x92b an die Mission)
//   0x4ade10 owner_set_mode_f70_4ade10       HUD-Sondermodus 0x1000 (Truck-Knopf) an/aus
//   0x5013d0 ssc1m4ss1_message_5013d0        Befehle der Sequenz c1m4_Transports.SSE: StopTrucks 0x93a,
//                                            CargoShipsLand 0x93b, PickupTrucks 0x93c, PickupTrucksGone 0x93d
//
// Zielkette (Ziel +0x50, Locale-Zeile 0x29e + 1 + Ziel; Logzeile Create 0x56ec1c nennt die Ziele):
//   Ziel | wartet auf                                  | Auslöser                               | danach
//   0    | Strike-Team betritt SS1                     | node:SS1 (0x913)                       | Dialog 0x56e9e8, 15 s
//   0    | 15 s nach SS1 (+0x70, +0x6c = 0)            | Zeit                                   | "SS1 trucks activated", 1
//   1    | Transporter fahren lassen (Knopf 12)        | HudCommand 12 (0x92b), Sequenz fährt   |
//   1    | Sequenz Transports: StopTrucks              | Marke c1m4_sse_cmd 0x93a               | 2, Dialog 0x56ea30
//   2    | Zonen T1/T2 frei vom Strike-Team            | Zählung je Tick                        | Zonen zu, Rate 0,8
//   2    | Sequenz: CargoShipsLand, PickupTrucks       | c1m4_sse_cmd 0x93b, 0x93c              | Zonen auf, Trucks weg
//   2    | Sequenz: PickupTrucksGone                   | c1m4_sse_cmd 0x93d                     | 3, Rückholzone aktiv
//   3    | Rückholung rufen (HUD, Leutnant)            | Marke c1m4_call_retrieval (0x928)      | Sequenz RetIN
//   3    | RetIN zu Ende                               | c1m4_sse_end RetIn (0xc13)             | 4, Zone RZone offen
//   4    | kein Mitglied des Strike-Teams mehr draußen | Zählung je Tick (Rückholung entfernt)  | 5, RetOUT, Musik 8
//   5    | 18 s (+0x04, Ende +0xd0 = 4)                | Zeit                                   | 0x924 mit 1: Sieg
//   Niederlage: Tod des dritten Transporters MITransport15 (+0x7c, Roscoe) -> Locale 0x2a5 als Grund, nach 5 s 0x924
//   mit 2. Tod des Leutnants beendet die Missionssteuerung selbst (MissionOutcome::LieutenantDead).
//
// Was das Original an Systeme schickt, die die Engine (noch) nicht hat (Sequenzen SSE, Rückholzonen von MISSCONT,
// HUD-Sondermodus, Symbole, Wanzenlöcher), meldet das Skript als GameEvent ScriptSignal mit den Marken unten; was diese
// Systeme an die Mission schicken, erwartet es als ScriptSignal mit den Eingangsmarken (Integration, Bericht).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace restta::nav {
class NavMesh;
}

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c1m4_table.cpp)

// Sprechkopf-Dialog (STTH_DEF, Folge von Zeilen zu drei int32 {Kopf, Sprache, Text}, Ende {-1, -1, 0}). Das Original
// schickt die Adresse mit 0x1713 an den Sprechkopf (send_1713_530c70); eine SS-Nummer gibt es in C1M4 nicht, die
// Nummer hier ist der Index in der Tabelle (für DialogueFinished und Logzeilen der Engine).
struct C1m4Dialogue {
    int number = 0;
    uint32_t address = 0;
    DialogueDef def;   // die ersten 24 Byte wie C1M1A (eine Zeile und das Ende)
    int lines = 1;     // Zeilen vor dem Ende {-1, -1, 0}
};
inline constexpr int kC1m4DialogueCount = 4;
// 0: SS1 (0x56e9e8), 1: zweiter Transporter verloren (0x56ea00), 2: nur noch einer (0x56ea18), 3: StopTrucks (0x56ea30).
std::span<const C1m4Dialogue> c1m4_dialogues();

// Sequenzen (scripted_sequence_load_51ad50 in Create, Datenblock +0x28 bis +0x38; Instanzen +0x3c bis +0x4c).
enum class C1m4Sequence : int { DropShip = 0, Init = 1, Transports = 2, RetIn = 3, RetOut = 4 };
inline constexpr int kC1m4SequenceCount = 5;
struct C1m4SequenceFile {
    C1m4Sequence id;
    uint32_t address;       // Lage des Pfads in der Exe (push in Create)
    std::string_view path;  // Datei der Installation
};
std::span<const C1m4SequenceFile> c1m4_sequences();

// Einträge der Transporter in den Sequenzen c1m4_init.SSE (Lage beim Anlegen) und c1m4_Transports.SSE (Fahrt):
// Zeigertabelle 0x56e9d4 (drei Zeiger). Eintrag 2 ist der Transporter von Roscoe (+0x7c).
struct C1m4Transport {
    uint32_t pointer_address;  // 0x56e9d4 + 4 * i
    uint32_t name_address;     // Ziel des Zeigers
    std::string_view entry;    // Name des Eintrags in der Sequenz
    std::string_view node;     // Knoten des Wegnetzes mit Notiz truck1..3 (Kanten gesperrt bis zur Abfahrt)
    uint32_t node_address;     // Lage der Notiz in der Exe
};
inline constexpr int kC1m4TransportCount = 3;
std::span<const C1m4Transport> c1m4_transports();

// Einzelwerte mit Quellenadresse (Datentest gegen die Exe).
struct C1m4Values {
    float cruise_rate;           // 0x55c330 0.8 (Obergrenze der Rampe; dieselbe Zahl 0x3f4ccccd als Sofortwert im Code)
    float ramp_factor;           // 0x55c84c 0.0002 (Rate += Zeit +0x04 mal Faktor)
    float fail_seconds;          // 0x55c344 5.0 (Ende +0xd0 = 3)
    float win_seconds;           // 0x55c758 18.0 (Ende +0xd0 = 4)
    float trucks_delay_seconds;  // 0x41700000 im Code (15 s nach SS1)
    float lost_truck_seconds;    // 0x40a00000 im Code (5 s nach dem Verlust eines Transporters)
    int objective_base;          // 0x29e (locale_get_string_offset(0x29e, Ziel))
    int failure_line;            // 0x2a5 (locale_get_string, set_string_copy_4f25b0: Grund der Niederlage)
    int battle_music;            // Leveltabelle 0x596478 Eintrag 6 (C1M4) +0x74 (sound_stream_close_then_play_field_74)
    int victory_music;           // 8 (sound_stream_close_then_play_8_4f2350)
    int fence_effect;            // 0x8e an FEN1 und FEN2 (sound_play_plain_volume_4f4c10 in Create)
    int truck_effect;            // 0x30d am dritten Transporter (Abfahrt)
    int truck_lost_effect;       // 0x30e am getöteten Transporter
    int transport_type;          // 0xc9 ST_UNIT_TYPE_VEHICLE_TRANSPORT (Anlegen in Create, Ausschluss bei 0x913)
    int bughole_type;            // 0x22 ST_UNIT_TYPE_PE_BUGHOLE (Abfahrt: 0x34e == 2 -> 0x358)
    int sound_group;             // 0x100 (sound_table_597c80_by_mask_4f4550 in Create, sample_free in Destroy)
    int trucks;                  // 3 (+0x8c in Create)
};
const C1m4Values& c1m4_values();

// Notizen der Knoten (foreach_result_488110, Vergleich ohne Groß-/Kleinschreibung) mit Lage in der Exe.
inline constexpr std::string_view kC1m4NodeSs1 = "SS1";        // 0x5690b8
inline constexpr std::string_view kC1m4NodeFen1 = "FEN1";      // 0x56eb08
inline constexpr std::string_view kC1m4NodeFen2 = "FEN2";      // 0x56eb00
inline constexpr std::string_view kC1m4NodeRDoor = "RDOOR";    // 0x56eae0
inline constexpr std::string_view kC1m4NodeT1Door = "T1DOOR";  // 0x56ead8
inline constexpr std::string_view kC1m4NodeT2Door = "T2DOOR";  // 0x56ead0
inline constexpr std::string_view kC1m4NodeRZone = "RZone";    // 0x56ddcc (node_find_rzone_4b8230)
inline constexpr std::string_view kC1m4NodeRWall = "RWall";    // 0x56ed5c (0x4c79c0, rzone_table_update_4f2b10)

// ---------------------------------------------------------------- Marken für ScriptSignal (Text)

// Ausgehend (Skript an die Integration):
// Sequenz starten (table_instance_new_1f_51ba50): a = C1m4Sequence.
inline constexpr std::string_view kSignalC1m4SseStart = "c1m4_sse_start";
// Wiedergaberate einer Sequenz (field30_exchangef_51cbf0): a = C1m4Sequence, value = Rate; nur bei Änderung.
inline constexpr std::string_view kSignalC1m4SseRate = "c1m4_sse_rate";
// Einheit an einen Eintrag der Sequenz hängen (Eintrag +0x90, Bits +0x40) bzw. lösen (mitransport_reset_4b6620):
// a = C1m4Sequence, b = Index in c1m4_transports(), unit = Transporter.
inline constexpr std::string_view kSignalC1m4SseAttach = "c1m4_sse_attach";
inline constexpr std::string_view kSignalC1m4SseDetach = "c1m4_sse_detach";
// Rückholzone von MISSCONT (Tabelle 0x5b8620): a = C1m4ZoneAction, b = Zone (0 RDOOR, 1 T1DOOR, 2 T2DOOR), pos = Lage
// des Knotens RZone.
inline constexpr std::string_view kSignalC1m4Zone = "c1m4_zone";
// HUD-Sondermodus 0x1000 mit dem Knopf "move/stop the truck" (owner_set_mode_f70_4ade10): a = 1 an, 0 aus.
inline constexpr std::string_view kSignalC1m4TruckMode = "c1m4_truck_mode";
// Symbol am Knoten SS1 (world_icon_add_4948e0, Liste list_entry_add_4f9b40): a = Platz (0 SS1, 1 Marke T2DOOR),
// b = 1 zeigen, 0 entfernen, pos = Lage.
inline constexpr std::string_view kSignalC1m4Icon = "c1m4_icon";
// Nachricht an die Wanzenlöcher (Computer, Typ 0x22): a = Nachricht (0x358), b = Zustand, den 0x34e melden muss (2).
inline constexpr std::string_view kSignalC1m4Bugholes = "c1m4_bugholes";

// Eingehend (Integration an das Skript):
// Sequenz zu Ende (0xc13): a = C1m4Sequence.
inline constexpr std::string_view kSignalC1m4SseEnd = "c1m4_sse_end";
// Befehl der Sequenz an die Mission (ssc1m4ss1_message_5013d0): a = 0x93a StopTrucks, 0x93b CargoShipsLand,
// 0x93c PickupTrucks, 0x93d PickupTrucksGone.
inline constexpr std::string_view kSignalC1m4SseCmd = "c1m4_sse_cmd";
// Landungsschiff gelandet (0x915 vom SSDropShipTask: Musik des Levels) bzw. fertig (0x916).
inline constexpr std::string_view kSignalC1m4DropshipLanded = "c1m4_dropship_landed";
inline constexpr std::string_view kSignalC1m4DropshipComplete = "c1m4_dropship_complete";
// Rückholung gerufen (HUD "call retrieval" 0x56c96c, Sonderbefehl 12 des Leutnants -> 0x928).
inline constexpr std::string_view kSignalC1m4CallRetrieval = "c1m4_call_retrieval";

// Befehlsbit des HUD-Knopfs "move/stop the truck" (ui/ingame/hud.h StdCommand::TruckControl, Ext COM3 0x56ca30).
inline constexpr int kC1m4TruckButton = 12;

enum class C1m4ZoneAction : int {
    Add = 1,         // table_add_entry_4f2a80 (Create)
    Activate = 2,    // table_entry_flag4_set_4f2d00 (Bit 4)
    Deactivate = 3,  // table_entry_deactivate_4f2da0
    Lock = 4,        // misscont_lock_rzone_4f3290 (Bit 0x10, RWall-Kanten)
    Unlock = 5,      // missioncont_unlock_rzone_4f3180 (Bit 0x20, Strike-Team in der Zone wird zurückgeholt)
};

// Bits +0xe4.
enum C1m4Bit : uint32_t {
    kC1m4BitTrucksActivated = 0x10,  // "SS1 trucks activated"
    kC1m4BitZonesLocked = 0x20,      // T1/T2 gesperrt, Transporter fahren weiter
    kC1m4BitTrucksPicked = 0x40,     // PickupTrucks: Transporter entfernt
};

// Flags einer Zone (Tabelle 0x5b8620 +0x00).
enum C1m4ZoneFlag : uint32_t {
    kZoneRetrieval = 0x1,  // table_add_entry_4f2a80 b != 0
    kZoneFlag2 = 0x2,      // table_add_entry_4f2a80 c != 0
    kZoneActive = 0x4,
    kZoneLocked = 0x10,
    kZoneUnlocked = 0x20,
    kZoneFlag80 = 0x80,    // table_set_flag80_4f33e0
};

class C1m4Script final : public MissionScript {
public:
    std::string_view name() const override { return "C1M4"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    struct Zone {
        std::string_view door;   // Notiz der Tür, deren Nachbar "RZone" die Zone ist
        uint32_t node = 0xffffffffu;  // Knoten RZone (nav::NodeIndex), kNoIndex ohne Wegnetz
        vec3 pos;
        uint32_t flags = 0;
        int count = 0;           // Soldaten des Spielers in der Zone (Tabelle +0x08)
    };

    // Für Tests und Debug (nur lesen).
    int objective() const { return objective_; }
    uint32_t bits() const { return bits_; }
    int ramp() const { return ramp_; }
    float rate() const { return rate_; }
    int end_state() const { return end_state_; }
    int pending() const { return pending_; }
    int trucks_left() const { return trucks_left_; }
    bool truck_mode() const { return truck_mode_; }
    game::units::UnitId truck(int i) const { return trucks_[static_cast<size_t>(i)]; }
    const Zone& zone(int i) const { return zones_[static_cast<size_t>(i)]; }
    bool sequence_running(C1m4Sequence s) const { return running_[static_cast<size_t>(s)]; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_frame(ScriptHost& host, double seconds);
    void on_terran_killed(ScriptHost& host, game::units::UnitId unit);   // 0x91a
    void on_truck_button(ScriptHost& host, bool drive);                  // 0x92b
    void on_sequence_end(ScriptHost& host, C1m4Sequence s);              // 0xc13
    void on_sequence_command(ScriptHost& host, int message);             // 0x93a bis 0x93d

    void activate_trucks(ScriptHost& host);                              // "SS1 trucks activated"
    void select_first_one();                                             // 0x4b6550
    void check_player_units(ScriptHost& host);                           // 0x4b6580
    void detach_truck(ScriptHost& host, int index);                      // 0x4b6620
    void set_truck_mode(ScriptHost& host, bool on);                      // 0x4ade10
    void start_sequence(ScriptHost& host, C1m4Sequence s);
    void set_rate(ScriptHost& host, C1m4Sequence s, float rate);
    void zone_action(ScriptHost& host, int zone, C1m4ZoneAction a);
    void zone_link_class(ScriptHost& host, int zone, int cost_class);    // foreach_others_79c0_4b6c90
    void truck_links(ScriptHost& host, bool open);                       // 0x4b6670 / 0x4b6690
    void update_zone_counts(ScriptHost& host);
    void play(ScriptHost& host, int index);                              // send_1713_530c70
    void show_objective(ScriptHost& host, int n);                        // send_72b_4add70(0x29e + 1 + n)
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0, float value = 0.0f,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {});

    // Datenblock (0xf4 Byte im Original).
    float time_ = 0.0f;           // +0x04 (Rampe, Ende +0xd0; nur an wenigen Stellen genullt)
    float time2_ = 0.0f;          // +0x08 (nur gezählt)
    int never_set_20_ = 0;        // +0x20 (nur in Create genullt; schützt den Weg "Roscoe tot" nie)
    int objective_ = 0;           // +0x50
    std::array<int, 6> pending_flags_{};  // +0x54 .. +0x68
    int pending_ = -1;            // +0x6c
    float pending_timer_ = 0.0f;  // +0x70
    std::array<game::units::UnitId, kC1m4TransportCount> trucks_{};  // +0x74 .. +0x7c Objekte, +0x80 .. Kennungen
    int trucks_left_ = 0;         // +0x8c
    float rate_ = 0.0f;           // +0xc4 Wiedergaberate der Sequenz Transports
    int ramp_ = 4;                // +0xc8 1 anfahren, 2 bremsen, 4 steht, 8 fährt mit 0,8
    bool truck_sound_ = false;    // +0xcc Ton 0x30d läuft (>= 0)
    int end_state_ = 0;           // +0xd0 0, 1 ruht, 3 Niederlage nach 5 s, 4 Sieg nach 18 s
    bool draw_trucks_ = false;    // +0xe0 Billboards der Transporter (Nachricht 0x10)
    uint32_t bits_ = 0;           // +0xe4
    std::array<Zone, 3> zones_{};  // +0xe8 RDOOR, +0xec T1DOOR, +0xf0 T2DOOR
    std::array<bool, kC1m4SequenceCount> running_{};  // Instanzen +0x3c .. +0x4c ungleich 0
    std::array<float, kC1m4SequenceCount> sent_rate_{};

    // Engine: Zeiger der Ereigniswarteschlange, HUD-Knopf (Bit 0 von +0x3054 im HUD), Grund der Niederlage.
    uint64_t cursor_ = 0;
    bool created_ = false;
    bool truck_mode_ = false;
    bool truck_toggle_ = false;
    int failure_line_ = -1;
};

}  // namespace restta::mission::scripts
