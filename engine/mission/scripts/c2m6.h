// Missionsskript C2M6 (Klasse 20, table_register_20_4b8290: Handler fn_4b82f0 0x4b82f0, Daten 0x148 Byte; Welt
// "desert": Vulkan). Paket w9-skripte-c2. Gelesen am Nachbau (src/re/game/text_w24_7.cpp) und am Dekompilat; Hilfen
// c2m6_state_update_4b9270, c2m6_trigger_event_4b95c0 und 0x4b9530 bis 0x4bad10.
//
// Das Skript führt seinen Ablauf als Bits +0x00 (c2m6_trigger_event_4b95c0, jedes Ereignis höchstens einmal) und einen
// Zustand +0xac (Zieltext locale_get_string_offset(0x31a, Zustand) = Zeile 0x31b + Zustand):
//   Zustand | wartet auf                                   | Auslöser (GameEvent)           | Bit, danach
//   0       | erstes Bild                                  | -                              | 1; DropShip, 0x31b
//   1       | 16 s                                         | Zeit                           | 0x8: Dialog 0
//   1       | 15 s nach dem Ausstieg bzw. Soldat an SS2    | DropshipLanded, Zeit, node:SS2 | 0x10
//   1       | Dialog 0 fertig, 0x10, 1 s Ruhe              | DialogueFinished, Zeit         | 0x20: Dialog 1, 2
//   2       | alle Plasma-Bugs tot ("(n übrig)")           | UnitKilled Typ 0x15            | 0x40: Dialog 2
//   2       | Dialog 2 fertig                              | DialogueFinished               | 0x80, 0x100: 3, SS4
//   3       | Soldat (nicht Kursov) an SS4                 | node:SS4                       | 0x200: Sequenz, Dialog 3
//   3       | 5 s nach Dialog 3                            | Zeit                           | 0x1000: Vulkan bricht aus
//   3       | Kamerafahrten (9,5 s und 9 s), 3 s           | Zeit                           | 0x4000, 0x40000: Dialog 4
//   3       | Dialog 4 fertig                              | DialogueFinished               | 4; SS5
//   4       | Bishop und Kursov höchstens 15 m von SS5     | Zeit (Lage je Tick)            | 0x100000, 0x200000:
//           |                                              |                                | Dialog 5
//   4       | Dialog 5 fertig                              | DialogueFinished               | 6; Chaplin, Rückholzone
//   6       | Ruf, RetIN zu Ende, alle an Bord             | RetrievalCalled, ...           | 0x2000000: RetOUT
//   6       | 7 s                                          | Zeit                           | Sieg (0x924 mit 1)
// Niederlage: Bishop (0x324), Chaplin (0x326) oder Kursov (0x325) tot; Leutnant tot meldet die Missionssteuerung.
// Bishop gehört ab dem Ausstieg zum Trupp, Kursov nach der Sequenz an SS4, Chaplin nach dem Dialog an SS5.
//
// Marken:
//   aus  c2m6_icon       a = 0 SS4, 1 SS5, b = 1 zeigen, 0 entfernen
//        c2m6_hud        a = 1: Knöpfe der Verhaltensmodi frei (dispatch_737 bis 73a)
//        c2m6_transports a = 1: Frachter starten (0xc19 an "TransportExit" der Sequenz c2m6s3)
//        c2m6_volcano    a = 0 Ausbruch beginnt (Ton 0x115), 1 Eruption (Ton 0x116), 2 Ende, 3 Brocken
//        c2m6_camera     a = Fahrt 0, 1 bzw. 3, value = Dauer s
//        c2m6_awake      unit = geweckter Terraner (0x927: Flags |= 0xc00000)
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// 0: SS1 (0x56f130), 1: SS2 (0x56f148), 2: SS3 (0x56f188), 3: SS4A (0x56f1b8), 4: SS4B (0x56f1d0), 5: SS5 (0x56f1e8).
std::span<const ChapterDialogue> c2m6_dialogues();

enum C2m6Sequence : int {
    kC2m6SeqDropShip,    // dropplusone
    kC2m6SeqTransports,  // c2m6s3, Create startet sie
    kC2m6SeqSs4,
    kC2m6SeqSs5,  // geladen, nie gestartet
    kC2m6SeqRetIn,
    kC2m6SeqRetOut,
};
std::span<const ChapterSequence> c2m6_sequences();

struct C2m6Values {
    vec3 chaplin;                // 0x56f330
    vec3 kursov;                 // 0x56f350
    std::array<vec3, 3> meet;    // 0x56f390: Bishop, 0x56f3a0: Chaplin, 0x56f3b0: Kursov
    std::array<vec3, 3> rumble;  // 0x56f3c0: Ton 0x119
    double ss1_seconds{};        // 16
    double left_seconds{};       // 15
    float eruption_after{};      // 5
    float camera_first{};        // 9.5
    double camera_second{};      // 9
    float dialogue_after{};      // 3
    double rout_seconds{};       // 7
    float meet_radius{};         // 15 (Abstand² <= 225)
    int objective_base{};        // 0x31a
    int plasma_line{};           // 0x323 ("%s (%d %s)" 0x56e440)
    int failure_bishop{};        // 0x324
    int failure_kursov{};        // 0x325
    int failure_chaplin{};       // 0x326
    int battle_music{};          // Leveltabelle C2M6 +0x74
    int victory_music{};         // 8
    int bishop_type{};           // 0x80
    int chaplin_type{};          // 0xd3
    int kursov_type{};           // 0x7c
    int plasma_type{};           // 0x15
};
const C2m6Values& c2m6_values();

inline constexpr std::string_view kSignalC2m6Icon = "c2m6_icon";
inline constexpr std::string_view kSignalC2m6Hud = "c2m6_hud";
inline constexpr std::string_view kSignalC2m6Transports = "c2m6_transports";
inline constexpr std::string_view kSignalC2m6Volcano = "c2m6_volcano";
inline constexpr std::string_view kSignalC2m6Camera = "c2m6_camera";
inline constexpr std::string_view kSignalC2m6Awake = "c2m6_awake";

class C2m6Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C2M6"; }

    int state() const { return state_; }
    bool bit(uint32_t b) const { return (bits_ & b) != 0; }
    int plasma_left() const { return plasma_; }
    game::units::UnitId bishop() const { return bishop_; }
    game::units::UnitId chaplin() const { return chaplin_; }
    game::units::UnitId kursov() const { return kursov_; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c2m6_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m6_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_frame(ScriptHost& host, double seconds) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int number) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    std::string state_lines() const override;

    void trigger(ScriptHost& host, uint32_t b);            // c2m6_trigger_event_4b95c0 (nur beim ersten Mal)
    void trigger_story(ScriptHost& host, uint32_t b);      // bits below 0x1000: dialogues, transports, Kursov
    void trigger_volcano(ScriptHost& host, uint32_t b);    // 0x1000 to 0x40000: eruption and SS4B
    void trigger_end(ScriptHost& host, uint32_t b);        // from 0x100000: Chaplin, retrieval, victory
    void trigger_retrieval(ScriptHost& host, uint32_t b);  // 0x800000, 0x1000000: keep the timer
    void show(ScriptHost& host) const;                     // Zieltext zum Zustand
    void say(ScriptHost& host, int number);                // set_flag1_send_1713_4e8340
    void dialogue_lock(ScriptHost& host, float dt);        // Bit 0 falls 2 s after a dialogue
    void advance_state(ScriptHost& host, float dt);
    void begin_mission(ScriptHost& host);  // c2m6_begin_mission_4b9530
    void wait_ss2(ScriptHost& host, float dt);
    void meet_at_ss5(ScriptHost& host);
    void camera_ride(ScriptHost& host, float dt);
    void meet_stages(ScriptHost& host, float dt);  // c2m6_timer_stages_4bad10

    uint32_t bits_ = 0;    // +0x00
    int state_ = 0;        // +0xac
    double timer_ = 0.0;   // +0x8c
    float left_ = 0.0f;    // +0xa8
    float quiet_ = 0.0f;   // +0xc8 (Dialogsperre: Bit 0 fällt 2 s nach dem Ende)
    float stage_ = 0.0f;   // +0xa4 (Begegnung an SS5)
    float camera_ = 0.0f;  // Kamerafahrt des Ausbruchs
    int camera_step_ = 0;
    int stage_step_ = -1;
    int plasma_ = 0;                                      // +0x100
    game::units::UnitId bishop_ = game::units::kNoUnit;   // +0xe8
    game::units::UnitId chaplin_ = game::units::kNoUnit;  // +0xec
    game::units::UnitId kursov_ = game::units::kNoUnit;   // +0xf0
};

// Bits +0x00 (Namen nach den Logzeilen von c2m6_trigger_event_4b95c0).
inline constexpr uint32_t kC2m6Talking = 0x1, kC2m6DialogueDone = 0x2, kC2m6DropClear = 0x4, kC2m6Ss1 = 0x8,
                          kC2m6Left = 0x10, kC2m6Ss2 = 0x20, kC2m6Ss3 = 0x40, kC2m6Transport = 0x80, kC2m6Crash = 0x100,
                          kC2m6Kursov = 0x200, kC2m6KursovSaid = 0x400, kC2m6Eruption = 0x1000, kC2m6Erupts = 0x2000,
                          kC2m6VolcanoOver = 0x4000, kC2m6Ss4b = 0x40000, kC2m6Chaplin = 0x100000, kC2m6Ss5 = 0x200000,
                          kC2m6Cleared = 0x400000, kC2m6Retrieval = 0x800000, kC2m6Boat = 0x1000000,
                          kC2m6Out = 0x2000000, kC2m6Done = 0x4000000, kC2m6Disembark = 0x8000000;

}  // namespace restta::mission::scripts
