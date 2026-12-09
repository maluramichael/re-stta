// Missionsskript C1M5 (Klasse 12, table_register_12_4b6cc0 0x4b6cc0: Handler fn_4b6d20 0x4b6d20, Daten 0x12c Byte;
// docs/engine/ki-missionen.md 3.5). Paket w7-skripte-c1m4, seit w8-c1m4 auf den gemeinsamen Ereignissen (13.27).
//
// Eigene Zustandsmaschine mit den Feldern des Datenblocks unter eigenen Namen (Offsets im Kommentar). Gelesen am
// Nachbau src/re/game/text_w24_7.cpp (fn_4b6d20, naked asm) und den Hilfen in text_4b.cpp, text_4f.cpp, text_50.cpp,
// text_w24_9.cpp, text_w24_10.cpp:
//   0x4b6d20 fn_4b6d20                       Nachrichten 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten, 0x915 Landung,
//                                            0x916 Landungsschiff fertig, 0x91a Terraner tot, 0x91c Bug tot (a5 = Typ),
//                                            0x91f Bug gefangen (a5 = Typ), 0x928 Rückholung gerufen, 0x92c, 0x935,
//                                            0x939, 0x93a, 0x93b (Befehle der Sequenzen), 0xc13 Sequenz zu Ende
//   0x4b7dc0 dispatch_113_create_6_objects_4b7dc0  drei Pioniere (0x74), Zivilistin (0x6f), Kind (0x8e), Kapsel (0x24)
//   0x4b80b0 dispatch_113_computer_4b80b0     ein Hopper (0x13) für "Computer" bei (192, 484, rand() % 100 + 250)
//   0x4b8030/0x4b8180 computer_state2_send_35b/342  Wanzenlöcher (0x22) mit Antwort 2 auf 0x34e: 0x35b(1) bzw. 0x342
//   0x4b8260 foreach_others_79c0_4b8260      Kostenklasse der Kanten der Zone CDoor außer zu "RWall" (0x4c79c0)
//   0x502480 c1m5_ss2_on_message_502480      Sequenz ss2: EngineerTalk -> 0x93a (Dialog 0x56ee08)
//   0x5028d0 fn_5028d0                       Sequenz ss4: CivsShipLand -> 0x93b (Zone CDoor offen), Pause
//   0x50de30 (Klasse 0xba, Fanggerät)        0x91f mit Kennung und Typ des gefangenen Bugs an die Mission
//
// Zielkette (Ziel +0x90, Locale-Zeile 0x2a6 + 1 + Ziel; Logzeile Create 0x56f090 nennt die Ziele):
//   Ziel | wartet auf                                    | Auslöser (GameEvent)              | danach
//   -    | Landung, Ende der Sequenz DropShip            | DropshipLanded, SequenceEnded     | Knoten frei (+0x88 = 0)
//   0    | Strike-Team betritt SS1 (Fort Joe Smith)      | ScriptSignal node:SS1             | 1, Dialog 0x56edf0
//   1    | SS2 (Pioniere)                                | node:SS2                          | 2, Sequenz ss2
//   2    | Ende ss2, dann SS4 (nicht Pionier 0x74)       | SequenceEnded ss2, node:SS4       | 3
//   3    | kein Bug im Umkreis 10 m um SS4               | Zählung je Tick (UnitKilled)      | 4, Familie, ss4, 3
//   Hopper 4    | Hopper gefangen und abgeholt                  | CaptureCollected a = 0x13 (0x91f) | 5 5    | 10 s |
//   Zeit +0x04                        | 6, Dialog, Zone RDoor aktiv 6    | Rückholung rufen (HUD, Leutnant) |
//   RetrievalCalled (0x928)           | 7, Sequenz Ret-in 7    | Ret-in zu Ende, dann niemand mehr draußen     |
//   SequenceEnded RetIn, UnitRetrieved | Ret-out, Musik 8 Ende (+0x10): 12 Sieg nach 10 s (0x924 mit 1), 11 Niederlage
//   nach 5 s (0x924 mit 2; +0x04 beginnt bei 10, endet also im nächsten Bild): stirbt ein Terraner, bevor ein Hopper
//   gefangen ist, und hat kein anderer der ersten sechs Plätze des Strike-Teams ein Fanggerät (Typ 0xba, 0xbb), Grund
//   Locale 0x2b0 (Ergebnistext). Der Tod des Leutnants beendet die Steuerung. Daneben (+0x10 = 6): 60 s nach dem Fund
//   der Familie wird die Zone CDoor aktiv; ist sie frei vom Strike-Team, läuft die Sequenz ss4 mit Rate 1 weiter
//   (Landung des Zivilschiffs, SequenceMessage 0x93b).
//
// Schnittstelle (Entscheidung 13.27, game/events.h):
//   liest     ScriptSignal "node:<Notiz>", UnitKilled, SequenceEnded, SequenceMessage (0x93a, 0x93b), DropshipLanded
//             (nur die erste), DropshipDone, RetrievalCalled, RetrievalState, UnitRetrieved, CaptureCollected. Nicht
//             BugCaptured: fn_4b6d20 hat keinen Fall für 0x91d (Sprungtabelle 0x4b7da0 beginnt bei 0x91f).
//   schreibt  SequenceStart (a = C1m5Sequence, text = Pfad aus c1m5_sequences(), unit/other = Darsteller wie die
//             Argumente b und c von table_instance_new_1f_51ba50, b = kSequenceCamera nach der Datei), SequenceRate,
//             RetrievalZone (text = Notiz der Tür RDoor/CDoor, pos = Knoten RZone daneben), ScriptSignal-Marken mit
//             Präfix für Dinge ohne eigene Art (unten).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c1m5_table.cpp)

// Sprechkopf-Dialog (STTH_DEF: Zeilen {Kopf, Sprache, Text}, Ende {-1, -1, 0}); Nummer = Index in der Tabelle.
struct C1m5Dialogue {
    int number = 0;
    uint32_t address = 0;
    DialogueDef def;  // die ersten 24 Byte (bei zwei Zeilen: unknown_0c bis unknown_14 = zweite Zeile)
    int lines = 1;
};
inline constexpr int kC1m5DialogueCount = 4;
// 0: Fort Smith (0x56edf0), 1: EngineerTalk (0x56ee08), 2: Familie gefunden (0x56ee20, zwei Zeilen), 3: Hopper
// gefangen, 10 s später (0x56ee48).
std::span<const C1m5Dialogue> c1m5_dialogues();

// Sequenzen (scripted_sequence_load_51ad50 in Create, Datenblock +0x20, +0x24, +0x2c bis +0x3c; +0x28 bleibt leer). Der
// Wert von C1m5Sequence ist die Kennung in SequenceStart/SequenceEnded (GameEvent::a, 13.27 b).
enum class C1m5Sequence : int { Initialise = 0, DropShip = 1, Ss2 = 2, Ss3 = 3, Ss4 = 4, RetIn = 5, RetOut = 6 };
inline constexpr int kC1m5SequenceCount = 7;
struct C1m5SequenceFile {
    C1m5Sequence id;
    uint32_t address;
    std::string_view path;
    bool camera;  // Datei führt die Kamera (Komponente "Camera", Befehl "1 1"; Datentest), wie C1m4SequenceFile
};
std::span<const C1m5SequenceFile> c1m5_sequences();

// Einträge der Pioniere in der Sequenz ss2 (Zeigertabelle 0x56eda4, 0x91a löst einen getöteten Pionier).
struct C1m5Engineer {
    uint32_t pointer_address;
    uint32_t name_address;
    std::string_view entry;
};
inline constexpr int kC1m5EngineerCount = 3;
std::span<const C1m5Engineer> c1m5_engineers();

// Darsteller der Sequenzen ss2 und ss4, die das Original in den Sequenzklassen an benannte Einträge hängt
// (c1m5_ss2_on_message_502480: die drei Pioniere aus dem Feld +0x98; fn_5028d0: dazu Zivilistin und Kind aus +0xbc).
// Index in SequenceAttach::b: 0 bis 2 "Eng01".."Eng03", 3 "Civilian01", 4 "Civilian02" (Namen beim Abspieler,
// sequence_class_table.cpp).
inline constexpr int kC1m5ActorCount = 5;

// Punkte der Exe (je drei float).
struct C1m5Point {
    uint32_t address;
    vec3 pos;
};
inline constexpr int kC1m5AmbientCount = 5;
// Töne 0x95 nacheinander im Abstand von 0,47 s (0x56edb0, Schritt 12 Byte; Nachricht 8 mit +0xe0/+0xe4).
std::span<const C1m5Point> c1m5_ambient_points();

struct C1m5Values {
    C1m5Point icon_ss1;        // 0x56ed98 Symbol "Fort Smith" (world_icon_add_4948e0 Art 0, Liste +0x110)
    C1m5Point icon_ss2;        // 0x56ed88 Symbol SS2 (Art 2, verborgen bis SS1)
    C1m5Point marker;          // 0x56ed78 Marke der Karte (+0x11c, Familie)
    float sound_interval;      // 0x55c850 0.47
    float ss2_reset_seconds;   // 0x55c4e4 15.0 (+0x08 nach dem Ende von ss2: +0x8c = 0)
    float dropship_seconds;    // 0x55c380 8.0 (+0x10 von 1 auf 2)
    float civil_ship_seconds;  // 0x55c550 60.0 (+0x10 = 6: Zone CDoor)
    float objective5_seconds;  // 0x55c3ec 10.0 (Ziel 5 -> 6; auch Sieg nach Ret-out, +0x10 = 12)
    float fail_seconds;        // 0x55c344 5.0 (+0x10 = 11)
    float fail_start;          // 0x41200000 im Code: +0x04 = 10 bei "kein Fanggerät"
    float family_radius;       // 0x41200000 im Code: grid_visit_collect_4f1610 um SS4
    float flare_rate;          // 0x40000000 im Code: Rate der Sequenz ss3
    float civil_ship_rate;     // 0x3f800000 im Code: Rate der Sequenz ss4 bei freier Zone CDoor
    vec3 hopper_position;      // (192, 484) aus 0x4b80b0 (z = rand() % 100 + hopper_height)
    float hopper_height;       // 0x55c484 250.0
    float object_depth;        // 0xc2c80000 (-100): Pioniere, Zivilistin, Kind
    float capsule_depth;       // 0xc3960000 (-300): Kapsel
    int objective_base;        // 0x2a6
    int failure_line;          // 0x2b0
    int battle_music;          // Leveltabelle 0x596478 Eintrag 7 (C1M5) +0x74
    int victory_music;         // 8
    int ambient_effect;        // 0x95
    int flare_effect;          // 0x94 (an der Fackel Flare01 der Sequenz ss3)
    int hopper_type;           // 0x13 ST_UNIT_TYPE_BUG_HOPPER
    int engineer_type;         // 0x74 ST_UNIT_TYPE_TERRAN_COMBATENG
    int civilian_type;         // 0x6f ST_UNIT_TYPE_TERRAN_CIVILIAN_FEM
    int child_type;            // 0x8e ST_UNIT_TYPE_TERRAN_CHILD
    int capsule_type;          // 0x24 ST_UNIT_TYPE_PE_DROPCAPSULE
    int capture_first;         // 0xba ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0
    int capture_last;          // 0xbb ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_1
    int capture_slots;         // 6 Plätze des Strike-Teams (+0x1f4 bis +0x208)
    int sound_group;           // 0x200
};
const C1m5Values& c1m5_values();

inline constexpr std::string_view kC1m5NodeSs1 = "SS1";      // 0x5690b8
inline constexpr std::string_view kC1m5NodeSs2 = "SS2";      // 0x56ddb8
inline constexpr std::string_view kC1m5NodeSs3 = "SS3";      // 0x56dd80
inline constexpr std::string_view kC1m5NodeSs4 = "SS4";      // 0x56dd68
inline constexpr std::string_view kC1m5NodeRDoor = "RDoor";  // 0x56ef7c
inline constexpr std::string_view kC1m5NodeCDoor = "CDoor";  // 0x56ef74
inline constexpr std::string_view kC1m5Flare = "Flare01";    // 0x56ee9c (Eintrag der Sequenz ss3)

// ---------------------------------------------------------------- Nachrichten der Sequenzen

// SequenceMessage a (Nummer des Originals) und text (Befehl der .sse): ss2 EngineerTalk (c1m5_ss2_on_message_502480 ->
// 0x93a), ss4 CivsShipLand (fn_5028d0 -> 0x93b).
inline constexpr int32_t kC1m5MsgEngineerTalk = 0x93a;
inline constexpr int32_t kC1m5MsgCivsShipLand = 0x93b;
inline constexpr std::string_view kC1m5CmdEngineerTalk = "EngineerTalk";
inline constexpr std::string_view kC1m5CmdCivsShipLand = "CivsShipLand";

// Schalter der Zonen bei RetrievalAction::Create (Tabelle 0x5b8620 +0x00): RDoor 0x1 (table_add_entry_4f2a80(Zone, 1,
// 0), Rückholzone), CDoor 0x80 (table_add_entry_4f2a80(Zone, 0, 0), table_set_flag80_4f33e0).
inline constexpr uint32_t kC1m5ZoneRetrieval = 0x1;
inline constexpr uint32_t kC1m5ZoneFlag80 = 0x80;

// ---------------------------------------------------------------- Marken für ScriptSignal (Text)

// Seit Welle 10 (13.73) mit eigener Art SequenceAttach/SequenceDetach (c1m26_events.h): Einheit an einen benannten
// Eintrag einer laufenden Sequenz hängen (a = C1m5Sequence, b = Darsteller wie bei kC1m5ActorCount, unit) bzw. lösen
// (Eintrag Eng0i von ss2 +0x90 = 0, Bits +0x40 = 4; b = Pionier; kein SequenceStop, die Sequenz läuft weiter). Die
// alten Marken _sse_attach/_sse_detach entfallen mit der Integration von Welle 10.
// Wanzenlöcher: seit Welle 10 als BugholeControl (c1m26_events.h) an die Datei-id, die 0x34e meldet.
// Ausgehend, ohne eigene Art (13.27 d): Symbol (a = Platz 0 SS1, 1 SS2, 2 SS4, 3 Marke Familie; b = 1 zeigen, 0
// entfernen; pos): Integration.
inline constexpr std::string_view kSignalC1m5SseAttach = "c1m5_sse_attach";
inline constexpr std::string_view kSignalC1m5SseDetach = "c1m5_sse_detach";
inline constexpr std::string_view kSignalC1m5Icon = "c1m5_icon";

// Bits +0x94.
enum C1m5Bit : uint32_t {
    kC1m5BitHopperCaptured = 0x1,  // 0x91f mit Typ 0x13
    kC1m5BitNoCapture = 0x2,       // kein Fanggerät mehr (Niederlage)
    kC1m5BitCDoorActive = 0x4,     // Zone CDoor nach 60 s aktiv
    kC1m5BitSs2Ended = 0x8,        // Sequenz ss2 zu Ende (+0x08 = 0)
    kC1m5BitSs2Settled = 0x10,     // 15 s nach ss2
};

class C1m5Script final : public MissionScript {
public:
    std::string_view name() const override { return "C1M5"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    struct Zone {
        std::string_view door;        // Notiz der Tür; Name der Zone in RetrievalZone
        uint32_t node = 0xffffffffu;  // nav::NodeIndex der RZone
        vec3 pos;                     // Lage der RZone (Nullvektor ohne Wegnetz)
        uint32_t flags = 0;
        int count = 0;
        int state = 0;  // letzter RetrievalState (mission::RetrievalZoneState), nur Debug
    };

    // Für Tests und Debug (nur lesen).
    int objective() const { return objective_; }
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    bool busy() const { return busy_; }
    bool family_found() const { return family_; }
    game::units::UnitId engineer(int i) const { return engineers_[static_cast<size_t>(i)]; }
    game::units::UnitId civilian() const { return civilian_; }
    game::units::UnitId child() const { return child_; }
    game::units::UnitId capsule() const { return capsule_; }
    const Zone& zone(int i) const { return zones_[static_cast<size_t>(i)]; }
    int ambient_started() const { return sounds_started_; }
    bool landed() const { return landed_; }
    int retrieved() const { return static_cast<int>(retrieved_.size()); }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note, vec3 node_pos);
    void on_frame(ScriptHost& host, double seconds);
    void on_terran_killed(ScriptHost& host, game::units::UnitId unit);  // 0x91a
    void on_sequence_end(ScriptHost& host, C1m5Sequence s);             // 0xc13
    void on_sequence_command(ScriptHost& host, int message);            // 0x93a, 0x93b
    void on_retrieval_called(ScriptHost& host);                         // 0x928
    bool outside(const game::units::Unit& u) const;                     // Mitglied draußen, nicht an Bord

    void create_objects(ScriptHost& host);  // 0x4b7dc0
    // Darsteller 0 bis count - 1 sichtbar machen und an ihre Einträge der Sequenz s hängen.
    void show_actors(ScriptHost& host, C1m5Sequence s, int count);
    game::units::UnitId actor_unit(int i) const;
    void spawn_hopper(ScriptHost& host);                           // 0x4b80b0
    void found_family(ScriptHost& host);                           // Ziel 3, "Unit entering SS4 (found family)!"
    bool bugs_near(ScriptHost& host, vec3 p, float radius) const;  // grid_visit_collect_4f1610
    void start_sequence(ScriptHost& host, C1m5Sequence s, game::units::UnitId unit = game::units::kNoUnit,
                        game::units::UnitId other = game::units::kNoUnit);
    void set_rate(ScriptHost& host, C1m5Sequence s, float rate);
    void zone_action(ScriptHost& host, int zone, RetrievalAction a);
    void zone_link_class(ScriptHost& host, int zone, int cost_class);  // foreach_others_79c0_4b8260
    void update_zone_counts(ScriptHost& host);
    void play(ScriptHost& host, int index);
    void show_objective(ScriptHost& host, int n);  // send_72b_4add70(0x2a6 + 1 + n)
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0, float value = 0.0f,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {},
                game::units::UnitId other = game::units::kNoUnit);

    // Datenblock (0x12c Byte im Original).
    float time_ = 0.0f;      // +0x04 (Ziel 5, Ende +0x10)
    float time_ss2_ = 0.0f;  // +0x08 (seit dem Ende von ss2)
    float time3_ = 0.0f;     // +0x0c (nur gezählt)
    int state_ = 0;          // +0x10 1 gelandet, 2 ruht, 6 Zivilschiff, 7, 10, 11 Niederlage, 12 Sieg
    int retout_flag_ = 0;    // +0x1c
    std::array<bool, kC1m5SequenceCount> running_{};  // Instanzen +0x40 .. +0x5c
    bool ss1_ = false;                                // +0x68
    bool ss2_ = false;                                // +0x6c
    bool ss3_ = false;                                // +0x70
    bool family_ = false;                             // +0x74
    bool retrieval_called_ = false;                   // +0x78
    bool retout_ = false;                             // +0x7c
    bool seq_active_ = false;                         // +0x80 ss2 bzw. ss3 läuft (sperrt SS4)
    bool busy_ = false;                               // +0x88 eine Sequenz läuft (sperrt Knoten und Rückholung)
    int ss4_reached_ = 0;                             // +0x8c
    int objective_ = 0;                               // +0x90
    uint32_t bits_ = 0;                               // +0x94
    std::array<game::units::UnitId, kC1m5EngineerCount> engineers_{};  // +0x98 .. +0xa0 (Objekte +0xb0 ..)
    game::units::UnitId civilian_ = game::units::kNoUnit;              // +0xbc (Objekt +0xc4)
    game::units::UnitId child_ = game::units::kNoUnit;                 // +0xc0 (Objekt +0xc8)
    game::units::UnitId capsule_ = game::units::kNoUnit;               // +0xcc (Objekt +0xd0)
    vec3 ss4_pos_;                                                     // +0xd4 Lage des Knotens SS4
    float sound_timer_ = 0.0f;                                         // +0xe0
    int sounds_started_ = 0;                                           // +0xe4
    int flag_fc_ = 0;                                                  // +0xfc (Create 0, Familie 1)
    std::array<Zone, 2> zones_{};                                      // +0x120 RDoor, +0x124 CDoor
    game::units::UnitId last_killed_ = game::units::kNoUnit;           // +0x128
    std::array<float, kC1m5SequenceCount> sent_rate_{};

    // Engine: Zeiger der Ereigniswarteschlange, Grund der Niederlage, erste Landung, Einheiten an Bord (UnitRetrieved).
    uint64_t cursor_ = 0;
    bool created_ = false;
    int failure_line_ = -1;
    bool landed_ = false;
    std::vector<game::units::UnitId> retrieved_;
};

}  // namespace restta::mission::scripts
