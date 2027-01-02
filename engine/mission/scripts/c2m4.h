// Missionsskript C2M4 (Klasse 18, table_entry_set_12_4c5290: Handler entry_12_message_4c52f0 0x4c52f0, Daten 0x630
// Byte; Welt "temperate": Siedler). Paket w9-skripte-c2. Gelesen am Dekompilat; Zustandsfunktion c2m4_update_4c6760,
// Auslöser fn_4c6c40, Höfe c2m4_farm_update_4c7f90 und c2m4_farm_event_4c83f0, Hilfen 0x4c7420 bis 0x4caa00.
//
// Zustand +0xd0, Bits +0x00; Zieltext locale_get_string_offset(0x2f9, n) = Zeile 0x2fa + n:
//   Zust. | wartet auf                                       | Auslöser (GameEvent)          | danach
//   0     | erstes Bild                                      | -                             | 1; Höfe, DropShip, 0x2fb
//   1     | DropShip zu Ende (Kampfmusik, zwei Krieger aus   | SequenceEnded,                | Dialog SS1
//         | dem Flugfeldloch), Loch "4_2" zerstört, 5 s,     | UnitKilled Typ 0x22, Zeit     |
//         | keine Bugs 40 m um die Landestelle               |                               |
//   1     | Dialog SS1 fertig                                | DialogueFinished              | 2; Tür MDoor aktiv
//   2     | Tür gesperrt (kein Terraner darin), 30 s         | RetrievalState "MDoor" Locked | Munroes Schiff
//   2     | Strike-Team 10 m neben Munroe                    | Zeit (Lage je Tick)           | Dialog SS2, Trupp
//   2     | Dialog SS2 fertig                                | DialogueFinished              | 3; SS3, Kameraorte
//   3     | Pionier an SS3, 10 s Reparatur, 8 s              | node:SS3, Zeit                | Dialog SS3
//   3     | Dialog SS3 fertig                                | DialogueFinished              | 4; SS5
//   4     | 20 s: Dialog SS4, Löcher der Welle 1             | Zeit                          |
//   4     | Munroe 10 m an der Funkstation                   | Zeit (Lage je Tick)           | Dialog SS5, Sequenz
//   4     | 60 s nach dem Eintritt: SS6a, Welle 2; 5 s: SS6b | Zeit                          |
//   4     | Dialog SS6b fertig                               | DialogueFinished              | 5; HPad3
//   5     | 20 s: Siedler auf Hof 3, Munroe empfängt sie     | Zeit, SequenceEnded           | Dialog SS8
//   5     | Dialog SS8 fertig                                | DialogueFinished              | 6; übrige Höfe frei
//   6     | Baken aller Höfe (Strike-Team an HPadNe), 5 s:   | Zeit (Lage je Tick)           |
//         | Welle 3; 20 s: SS9; 5 s: SS9b                    |                               |
//   6     | Dialog SS9 fertig                                | DialogueFinished              | Rückholzone aktiv
//   6     | Dialog SS9b fertig                               | DialogueFinished              | 7
//   7     | alle Höfe fertig: Siedler zur Abholung (Nebenziel: je Hof Bake, Schiff, Siedler zum Landeplatz)
//   7     | Ruf, RetBoatIn zu Ende                           | RetrievalCalled, SequenceEnded| 9
//   9     | alle an Bord, 7 s                                | UnitRetrieved, Zeit           | Sieg
// Niederlage: Munroe tot (0x306) oder der letzte Pionier tot, solange das Wasserkraftwerk steht (0x307).
// Ein Hof: Bake -> nach 10 s Schiff (FarmerIN) -> 2 s Tür -> Siedler einzeln vom Landeplatz ins Haus -> Start des
// Schiffs (FarmerOUT) -> alle im Haus: Schirm, Hof fertig. Hof 3 empfängt Munroe (erst zu ihm, nach SS8 ins Haus).
// Abholung: Bake -> Schiff -> Schirm aus -> Siedler vom Haus zum Landeplatz.
//
// Marken:
//   aus  c2m4_icon        a = 0 SS3, 1 SS5, 2 bis 7 HPad1e bis HPad6e, 8 Kameraorte cam1 bis cam9; b = 1 zeigen
//        BugholeControl   a = Datei-id der Löcher, b = Nachricht (0x344, 0x342; 0x341 mit value = Bugtyp)
//        c2m4_repair      unit = Pionier, b = 1 beginnt (0x272), 0 fertig
//        c2m4_water       Wasser am Kraftwerk läuft
//        c2m4_camera      unit = Munroe, b = 1 Kamera folgt ihm (camera_event_init_4c9f50, value = 30 s), 0 Ende
//        c2m4_ship        a = Hof 0..5, b = 1 Anflug, 0 Abflug, pos = Landeplatz, value = Gierwinkel (0x572538)
//        c2m4_dome        a = Hof, b = 1 Schirm an, 0 aus, pos (0x5724f0)
//        c2m4_dome_attack a = Hof: alle 5 s nach Welle 3 greifen Bugs um den Schirm an (computer_units_send_266_4c9860)
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// 0: SS1 (0x572308), 1: SS2, 2: SS3, 3: SS4, 4: SS5, 5: SS6a, 6: SS6b, 7: SS8 (zwei Zeilen), 8: SS9, 9: SS9b
// (0x5723f0).
std::span<const ChapterDialogue> c2m4_dialogues();

enum C2m4Sequence : int {
    kC2m4SeqInit,
    kC2m4SeqDropShip,
    kC2m4SeqCrewDrop,  // camcrewdrop: Munroes Schiff
    kC2m4SeqSs5,       // Funkstation
    kC2m4SeqRetIn,
    kC2m4SeqRetOut,
    kC2m4SeqFarmIn,                        // + Hof 0..5
    kC2m4SeqFarmOut = kC2m4SeqFarmIn + 6,  // + Hof 0..5
};
std::span<const ChapterSequence> c2m4_sequences();

struct C2m4Values {
    vec3 munroe;                     // 0x572550
    std::array<vec3, 3> cameramen;   // 0x5725f0
    std::array<vec3, 6> domes;       // 0x5724f0
    std::array<float, 6> ship_yaw;   // 0x572538
    vec3 comms;                      // 0x572680 (Abstand² <= 100)
    std::array<int, 6> settlers;     // 0x572448: Typen der Erwachsenen
    int child_type;                  // 0x8e
    int munroe_type;                 // 0x85
    int cameraman_type;              // 0x8b
    int objective_base;              // 0x2f9
    int farms_line;                  // 0x309 ("%s (%d %s)")
    int failure_munroe;              // 0x306
    int failure_engineers;           // 0x307
    int battle_music;                // Leveltabelle C2M4 +0x74
    int victory_music;               // 8
    std::string_view airstrip_note;  // Notiz des Lochs mit Datei-id 5 (bh_4_2.txt, c2m4_airstrip_unit_id_4c75a0)
};
const C2m4Values& c2m4_values();

inline constexpr std::string_view kSignalC2m4Icon = "c2m4_icon";
inline constexpr std::string_view kSignalC2m4Repair = "c2m4_repair";
inline constexpr std::string_view kSignalC2m4Water = "c2m4_water";
inline constexpr std::string_view kSignalC2m4Camera = "c2m4_camera";
inline constexpr std::string_view kSignalC2m4Ship = "c2m4_ship";
inline constexpr std::string_view kSignalC2m4Dome = "c2m4_dome";
inline constexpr std::string_view kSignalC2m4DomeAttack = "c2m4_dome_attack";

inline constexpr std::array<std::string_view, 6> kC2m4HouseNodes = {"farmH1", "farmH2", "farmH3",
                                                                    "farmH4", "farmH5", "farmH6"};
inline constexpr std::array<std::string_view, 6> kC2m4PadNodes = {"HPad1", "HPad2", "HPad3", "HPad4", "HPad5", "HPad6"};
inline constexpr std::array<std::string_view, 6> kC2m4BeaconNodes = {"HPad1e", "HPad2e", "HPad3e",
                                                                     "HPad4e", "HPad5e", "HPad6e"};
// Dauer des Tons 0xf4 "Schirm fährt herunter" (vermutet; im Original endet der Schirm mit der Meldung 0x1413).
inline constexpr float kC2m4DomeDownSeconds = 3.0f;

// Bits +0x00 (Namen nach den Logzeilen von fn_4c6c40).
inline constexpr uint32_t kC2m4Talking = 0x1, kC2m4DialogueDone = 0x2, kC2m4DropClear = 0x4, kC2m4Ss1 = 0x8,
                          kC2m4Airstrip = 0x10, kC2m4ZoneLocked = 0x20, kC2m4MunroeShip = 0x40, kC2m4Ss2 = 0x80,
                          kC2m4Repairing = 0x100, kC2m4Repaired = 0x200, kC2m4Water = 0x400, kC2m4Ss3 = 0x1000,
                          kC2m4Ss4 = 0x2000, kC2m4Ss5 = 0x4000, kC2m4InComms = 0x8000, kC2m4CommsDone = 0x10000,
                          kC2m4Ss6a = 0x80000, kC2m4Ss6b = 0x100000, kC2m4FirstFarm = 0x200000,
                          kC2m4FarmRetrieval = 0x800000, kC2m4Wave3 = 0x1000000, kC2m4Ss9 = 0x2000000,
                          kC2m4Ss9b = 0x400000, kC2m4Cleared = 0x8000000, kC2m4Retrieval = 0x10000000,
                          kC2m4Boat = 0x20000000, kC2m4Out = 0x40000000, kC2m4Done = 0x80000000u;

// Bits je Hof (+0x00 des Eintrags zu 0xac Byte).
inline constexpr uint32_t kFarmEnabled = 0x1, kFarmBeacon = 0x2, kFarmMetMunroe = 0x4, kFarmSs8 = 0x8,
                          kFarmGreeted = 0x10, kFarmShipStart = 0x20, kFarmLanded = 0x40, kFarmDoor = 0x80,
                          kFarmTakeoff = 0x100, kFarmDomeUp = 0x400, kFarmDomeDown = 0x800, kFarmDome = 0x1000;

class C2m4Script final : public ChapterScript {
public:
    static constexpr int kFarms = 6;
    static constexpr int kSettlers = 5;

    // state +0x18: 0 Empfang durch Munroe (Hof 3), 1 Siedler kommen, 2 Abholung, 3 warten auf die Bake, 4 fertig.
    struct Farm {
        uint32_t flags = 0;
        int state = 1;
        double timer = 0.0;
        std::array<game::units::UnitId, kSettlers> settlers{};  // kNoUnit: tot oder nie angelegt
        int count = 0;                                          // lebende Siedler (+0x34)
        int inside = 0;                                         // im Haus (+0x38)
        int pending = 0;                                        // draußen bzw. noch im Schiff (+0x3c)
        int next = -1;                                          // zuletzt losgeschickter Platz (+0x44)
        uint32_t arrived = 0;                                   // je Platz schon angekommen (+0x7c)
        float dome_down = -1.0f;
        float attack = 0.0f;
    };

    std::string_view name() const override { return "C2M4"; }

    int state() const { return state_; }
    bool bit(uint32_t b) const { return (bits_ & b) != 0; }
    const Farm& farm(int i) const { return farms_[static_cast<size_t>(i)]; }
    int beacons() const { return beacons_; }
    game::units::UnitId munroe() const { return munroe_; }
    game::units::UnitId cameraman(int i) const { return cameramen_[static_cast<size_t>(i)]; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c2m4_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m4_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
    void on_frame(ScriptHost& host, double seconds) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int number) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    std::string state_lines() const override;

    // Settlers, Munroe and the camera men before they appear (0x225, 0x226, 0x228).
    static constexpr uint32_t kWaiting =
        game::units::UnitNoSelect | game::units::UnitScripted | game::units::UnitHidden | game::units::UnitInvulnerable;
    static constexpr uint32_t kBusy = game::units::UnitNoSelect | game::units::UnitScripted;

    // A farm starts with new settlers or for the retrieval of those still alive.
    enum class FarmInit : uint8_t { Arrival, Retrieval };
    // Where release() sends a settler: to, after placing him at *from (nullptr: he stays where he is).
    struct Walk {
        vec3 to;
        const vec3* from = nullptr;
        bool passable = false;  // 0x4c8e51, no later step sets the bit again
    };

    void begin(ScriptHost& host);                               // c2m4_begin_mission_4c6bd0
    void update(ScriptHost& host, double seconds);              // c2m4_update_4c6760
    void once(ScriptHost& host, uint32_t b, const char* line);  // set the bit, log, timer to 0
    void update_landing(ScriptHost& host);                      // state 1
    void update_crew(ScriptHost& host);                         // state 2
    void update_repair(ScriptHost& host);                       // state 3
    void update_comms(ScriptHost& host);                        // state 4
    void update_first_farm(ScriptHost& host);                   // state 5
    void update_wave3(ScriptHost& host);                        // state 6
    void update_retrieval(ScriptHost& host, double seconds);    // states 7 and 9
    void start_farm_retrieval(ScriptHost& host);
    void munroe_complaint(ScriptHost& host, double seconds);
    void say(ScriptHost& host, int number);      // sample_stop_send_1713_4c7800
    static void show(ScriptHost& host, int n);   // Zieltext 0x2fa + n
    void show_farms(ScriptHost& host) const;     // Zieltext 0x300 mit der Zahl der offenen Baken
    static void wave(ScriptHost& host, int id);  // handles_notify_5b8374_4f1880
    void bring_crew(ScriptHost& host);           // 0x92c im Zustand 2
    void wake_munroe(ScriptHost& host);          // 0x927
    void enter_comms(ScriptHost& host);          // end of dialogue SS5
    void greet_settlers(ScriptHost& host);       // end of dialogue SS8
    void clear_for_retrieval(ScriptHost& host);  // end of dialogue SS9
    void hole_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit);  // 0x918
    void cameraman_killed(ScriptHost& host);
    bool settler_killed(ScriptHost& host, game::units::UnitId id);  // false: no settler
    void engineer_killed(ScriptHost& host, const game::units::Unit& unit);
    void init_farm(ScriptHost& host, int i, FarmInit init);  // fn_4c7e50
    void create_settlers(ScriptHost& host, int i);           // c2m4_farm_create_settlers_4c8a80
    void farm_event(ScriptHost& host, int i, uint32_t event);
    void farm_frame(ScriptHost& host, int i, float dt);  // beacon, farm, dome of one farm on every frame
    void check_beacon(ScriptHost& host, int i);          // a soldier of the strike team at HPadNe
    void dome_timers(ScriptHost& host, int i, float dt);
    void farm_update(ScriptHost& host, int i, double seconds);  // c2m4_farm_update_4c7f90
    void farm_reception(ScriptHost& host, int i);               // farm state 0: Munroe receives the settlers
    void farm_ship(ScriptHost& host, int i);                    // farm states 1 and 2: ship and door
    void farm_unload(ScriptHost& host, int i);                  // farm state 1: settlers into the house
    void farm_pickup(ScriptHost& host, int i);                  // farm state 2: settlers to the pad
    void farm_settled(ScriptHost& host, int i);                 // farm states 0 and 1: takeoff, dome
    void farm_arrivals(ScriptHost& host, int i);
    // c2m4_farm_release_settler_4c8ca0: Ziel Haus, Landeplatz bzw. Munroe, from = Platz vorher (leer: bleibt).
    void release(ScriptHost& host, Farm& f, Walk walk, int& counter);

    uint32_t bits_ = 0;                                    // +0x00
    int state_ = 0;                                        // +0xd0
    double timer_ = 0.0;                                   // +0xc4
    float quiet_ = 0.0f;                                   // +0x10c
    float complaint_ = 0.0f;                               // +0xc8
    int complaints_ = 0;                                   // +0x610
    int comments_ = 0;                                     // +0x608
    int death_comments_ = 0;                               // +0x60c
    int beacons_ = 0;                                      // +0x154
    int visits_ = 0;                                       // +0x158
    int cameramen_dead_ = 0;                               // +0x134
    uint32_t cameras_seen_ = 0;                            // +0x604
    bool crew_here_ = false;                               // Munroe ist ausgestiegen
    vec3 drop_{};                                          // +0x9c: Landestelle
    game::units::UnitId munroe_ = game::units::kNoUnit;    // +0x120
    std::array<game::units::UnitId, 3> cameramen_{};       // +0x124
    game::units::UnitId engineer_ = game::units::kNoUnit;  // +0x148
    std::array<Farm, kFarms> farms_{};                     // +0x15c
};

}  // namespace restta::mission::scripts
