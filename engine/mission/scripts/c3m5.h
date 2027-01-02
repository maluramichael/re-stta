// Missionsskript C3M5 (Klasse 26, table_entry_init_id1a_4e05e0 0x4e05e0: Handler entry_1a_message_4e0640 0x4e0640,
// Daten 0xac Byte). Paket w9-skripte-c3.
//
// Gelesen am Decompilat (Nvidia-Stand):
//   0x4e0640 entry_1a_message_4e0640  Nachrichten 1, 2, 8, 0x913, 0x915, 0x918, 0x919, 0x91a, 0x91c, 0x927, 0x928,
//   0x92c,
//                                     0x935, 0x939, 0x93b Consort am Loch, 0xc13, 0x1413, 0x1717
//   0x4e0ff0 c3m5_update_4e0ff0       Phasen 0 bis 4 (Feld +0x54)
//   0x4e1280 fn_4e1280                Ereignisse (Bits +0x00)
//   0x4e1710 c3m5_special_unit_check  Cheng (Typ 132), Consort mit Label "Leader" (0x579adc), Plasma-Bugs zählen
//   0x4e18a0, 0x4e1a00, 0x4e1bb0      Consort anhalten, losschicken, Eingang zum Bau der Königin öffnen
//   0x4e1ef0 c3m5_cheng_perceives     Cheng sieht einen Bug außer dem Consort
//
// Ablauf:
//   Phase | wartet auf                                  | danach
//   1     | Ende des Intros                             | Dialog SS1
//   1     | Ende von SS1                                | Consort läuft zum Bau, Ziel 0x362
//   1     | Cheng sieht Bugs (oder 75 s)                | SS2; 120 s später SS3, 60 s SS4, 20 s Nova-Schlag
//   1     | Cheng betritt SS5                           | SS5
//   1     | Consort am Bau (Loch "c_1")                 | Königswache kommt; Cheng höchstens 160 m: SS6
//   1     | 3,25 s nach SS6                             | Consort greift Cheng an
//   1     | Consort tot, 5 s                            | SS7, Peilton; Ende: Zone aktiv, Phase 2
//   3     | Ruf, Boot, alle an Bord, 8 s                | 0x924 mit 1: Sieg
// Niederlage: Cheng tot (Grund 0x367), Consort vor SS6 tot (Grund 0x368); Leutnant tot beendet die Missionssteuerung.
//
// ABWEICHUNG: Cheng sieht Bugs im Umkreis von 40 m (das Original nutzt seine Sichtliste +0xf0). Der Consort läuft
// unmittelbar zum Loch "c_1" (Datei bh_c_1.txt mit "queen") statt über seinen Wegpfad (consort_1.txt); am Ziel ist er
// höchstens 10 m davor (Rückruf 0x4e1b30). Cheng entsteht an der Lage der Exe und ist wie dort erst nach der Landung
// wach. Nicht nachgebildet: Pfade der Stampede (0x4e20a0), Aufstellung "launch_v" beim 0x915 (die Engine setzt das
// Strike-Team), 0x935. Only the collision interval of 0x939 is implemented.
#pragma once

#include "mission/scripts/chapter_script.h"

namespace restta::mission::scripts {

// Tabellen der Exe (c3m5_table.cpp)

enum C3m5Dialogue : int { kC3m5Ss1 = 0, kC3m5Ss2, kC3m5Ss3, kC3m5Ss4, kC3m5Ss5, kC3m5Ss6, kC3m5Ss7 };
inline constexpr int kC3m5DialogueCount = 7;
std::span<const ChapterDialogue> c3m5_dialogues();

enum C3m5SequenceId : int { kC3m5SeqIntro = 0, kC3m5SeqRetIn, kC3m5SeqRetOut };
inline constexpr int kC3m5SequenceCount = 3;
std::span<const ChapterSequence> c3m5_sequences();

struct C3m5Values {
    vec3 cheng_at;              // 0x579310
    vec3 cheng_facing;          // 0x579320
    double perceive_seconds{};  // 0x55c8e0 75
    double ss3_seconds{};       // 0x55c51c 120
    double ss4_seconds{};       // 0x55c550 60
    double nova_seconds{};      // 0x55c310 20
    double attack_seconds{};    // 0x55c8dc 3.25
    float lair_distance{};      // 0x55c8e4 25600 (Abstand² Cheng zum Consort)
    int cheng_type{};           // 0x84
    int consort_type{};         // 0x12
    int plasma_type{};          // 0x15
    int royal_type{};           // 0x17 Königswache
    int objective_base{};       // 0x360
    int lair_line{};            // 0x363
    int cheng_dead_line{};      // 0x367
    int consort_dead_line{};    // 0x368
    int level_music{};          // Leveltabelle Eintrag 21 +0x74
    int victory_music{};        // 8
    int nova_sound{};           // 0x2b5
    int beacon_sound{};         // 799
};
const C3m5Values& c3m5_values();

inline constexpr std::string_view kC3m5NodeRZone = "RZone";  // 0x56ddcc
inline constexpr std::string_view kC3m5NodeRDoor = "RDoor";  // 0x56ef7c
inline constexpr std::string_view kC3m5NodeSs5 = "SS5";      // 0x56fc4c
inline constexpr std::string_view kC3m5Leader = "Leader";    // 0x579adc
inline constexpr std::string_view kC3m5Lair = "c_1";         // Notiz des Lochs mit bh_c_1.txt (Datei, nicht Exe)

// Marken (ScriptSignal, ausgehend)

// Stampede: a = 1 Löcher 1 bis 3 treiben Bugs an (0x352), 0 vorbei.
inline constexpr std::string_view kSignalC3m5Stampede = "c3m5_stampede";
// Bau der Königin: Loch (unit) bekommt 0x342/0x344 und dreimal 0x341 mit Typ b.
inline constexpr std::string_view kSignalC3m5Lair = "c3m5_lair";
// Flugunterstützung wieder da (HUD 0x737 bis 0x739).
inline constexpr std::string_view kSignalC3m5Air = "c3m5_air";
// Nova-Schlag: a = 1 Beginn, 0 Ende.
inline constexpr std::string_view kSignalC3m5Nova = "c3m5_nova";

// Bits +0x00.
enum C3m5Event : uint32_t {
    kC3m5TalkDone = 0x2,
    kC3m5IntroDone = 0x8,
    kC3m5ConsortMoves = 0x10,
    kC3m5Ss2Said = 0x20,
    kC3m5Ss3Said = 0x80,
    kC3m5Ss4Said = 0x100,
    kC3m5Nova = 0x200,
    kC3m5NovaOver = 0x400,
    kC3m5Ss5Said = 0x1000,
    kC3m5AtLair = 0x2000,
    kC3m5Ss6Said = 0x4000,
    kC3m5ConsortDown = 0x8000,
    kC3m5ConsortLost = 0x10000,
    kC3m5ConsortRetry = 0x20000,
    kC3m5Attack = 0x40000,
    kC3m5Ss7Said = 0x80000,
    kC3m5Cleared = 0x100000,
    kC3m5Called = 0x200000,
    kC3m5BoatDown = 0x400000,
    kC3m5BoatOff = 0x800000,
    kC3m5Complete = 0x1000000,
};

class C3m5Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C3M5"; }
    void resurrect(ScriptHost& host) override;

    // Für Tests und Debug (nur lesen).
    int phase() const { return phase_; }
    uint32_t events() const { return events_; }
    game::units::UnitId cheng() const { return cheng_; }
    game::units::UnitId consort() const { return consort_; }
    game::units::UnitId lair() const { return lair_; }
    int plasma_left() const { return plasma_; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c3m5_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c3m5_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
    void on_event(ScriptHost& host, const GameEvent& e) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int dialogue) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    void on_frame(ScriptHost& host, double seconds) override;
    std::string state_lines() const override;

    // Whether an event restarts the phase timer since_ (+0x48).
    enum class SinceTimer : uint8_t { Keep, Reset };

    void update(ScriptHost& host);
    void update_stampede(ScriptHost& host);
    void update_consort(ScriptHost& host);
    void event(ScriptHost& host, uint32_t bit);
    SinceTimer stampede_event(ScriptHost& host, uint32_t bit);
    SinceTimer retrieval_event(ScriptHost& host, uint32_t bit);
    void talk(ScriptHost& host, uint32_t bit, int dialogue, const char* line);
    bool perceives(ScriptHost& host) const;
    void fail(ScriptHost& host, int line);

    int phase_ = 0;                                       // +0x54
    uint32_t events_ = 0;                                 // +0x00
    float since_ = 0.0f;                                  // +0x48
    double retry_time_ = 0.0;                             // +0x4c
    double talk_time_ = 0.0;                              // +0x64
    game::units::UnitId cheng_ = game::units::kNoUnit;    // +0x6c
    game::units::UnitId consort_ = game::units::kNoUnit;  // +0x70
    game::units::UnitId lair_ = game::units::kNoUnit;     // +0x74
    int plasma_ = 0;                                      // +0x7c
};

}  // namespace restta::mission::scripts
