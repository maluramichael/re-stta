// Missionsskript C3M4 (Klasse 25, table_entry_set_19_4dcc90 0x4dcc90: Handler entry_19_message_4dccf0 0x4dccf0, Daten
// 0x458 Byte). Paket w9-skripte-c3.
//
// Gelesen am Decompilat (Nvidia-Stand):
//   0x4dccf0 entry_19_message_4dccf0  Nachrichten 1, 2, 8, 0x913, 0x918 bis 0x91c, 0x927, 0x928, 0x92c, 0x937, 0x939,
//                                     0x93a (Consort am Ziel), 0xc13, 0xc1c, 0x1413, 0x1717
//   0x4ddc50 c3m4_update_4ddc50       Phasen 0 bis 6 (Feld +0x84)
//   0x4dde50 fn_4dde50                Ereignisse (Bits +0x00)
//   0x4dea70 c3m4_consort_killed      Wellen kämpfender Consorts, 0x4df120 Beginn, 0x4dee50 Sieger zur Rampe
//   0x4de220/0x4de2b0                 Cheng, Begleiter (Label "ChengDS" 0x578a3c, "SB16" 0x578a00), Plasma-Bugs
//
// Ablauf:
//   Phase | wartet auf                              | Auslöser                              | danach
//   1     | 5 s nach dem Abwurf                     | SequenceEnded Dropship                | Dialog SS1
//   1     | alle Plasma-Bugs tot, 3 s               | UnitKilled Typ 21                     | Dialog SS2, Zone Cheng
//   2     | 3 s                                     |                                       | Chengs Schiff
//   2     | Cheng gelandet, 1,5 s                   | SequenceEnded ChengDrop               | Befehle an die Begleiter
//   2     | Trupp höchstens 10 m neben Cheng        | UnitAwake (0x927)                     | Dialog SS5, Phase 3
//   3     | Cheng betritt SS3                       | node:SS3                              | Dialog SS3, Consort-Kampf
//   3     | nur noch ein Consort                    | UnitKilled Typ 18                     | Sieger zur Rampe
//   3     | Sieger an der Rampe, Cheng 20 m davor   | Lage je Tick                          | Dialog SS4
//   5     | Ende von SS4, 8 s                       | DialogueFinished                      | Kamerafahrt, 0x924 mit 1
// Niederlage: Cheng tot (Grund 0x35e), alle Consorts tot nach Kampfbeginn (Grund 0x35f); Leutnant tot beendet die
// Missionssteuerung selbst.
//
// Consort-Kampf (0x4df120, 0x4dea70, Nachricht 8): Die Consorts kämpfen gegeneinander, der Trupp sieht zu (Ziel 0x35d:
// nicht töten). Wellen von 3, 3, 4 Kämpfern (höchstens vier zugleich) laufen zu den Knoten "Battle" und nehmen dort
// auch andere Consorts als Ziel (0x332, units::hostile). Alle 10 s bekommen sie einen zufälligen Knoten (0x4ded30), ab
// 2 s danach kämpfen nur die höchstens 50 m von der Mitte der Arena (0x4dedd0). Stirbt ein Kämpfer, rückt die nächste
// Welle nach. Das Auto-Feuer des Trupps hat im Original keine Ausnahme für Consorts (target_find_nearest_423260
// 0x423260).
//
// ABWEICHUNG: Bleibt genau ein Consort und kämpfte er nicht, ist er trotzdem der Sieger (das Original fände keinen).
// "Am Ziel" (Rückruf 0x4df2f0) heißt höchstens 8 m von der Rampe. Cheng entsteht verborgen am Knoten RZone (das
// Original legt ihn im Landungsschiff an) und wird am Ende seiner Sequenz sichtbar. Wecken tut ihn mission::WakeSystem
// (13.75); das Skript wartet nur auf UnitAwake.
// The repair slots and retry (0x939) only affect collision here. Patrols, repair orders, jumps, the victor's
// stat changes (0x4dee50), rebuilding dead units and 0x92c are not implemented.
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>
#include <vector>

namespace restta::mission::scripts {

// Tabellen der Exe (c3m4_table.cpp)

enum C3m4Dialogue : int { kC3m4Ss1 = 0, kC3m4Ss2, kC3m4Ss3, kC3m4Ss4, kC3m4Ss5 };
inline constexpr int kC3m4DialogueCount = 5;
std::span<const ChapterDialogue> c3m4_dialogues();

enum C3m4SequenceId : int { kC3m4SeqDropship = 0, kC3m4SeqChengDrop, kC3m4SeqSs3, kC3m4SeqExit };
inline constexpr int kC3m4SequenceCount = 4;
std::span<const ChapterSequence> c3m4_sequences();

struct C3m4Values {
    vec3 ramp;                  // 0x578200
    std::array<int, 3> wave{};  // 0x57820c: kämpfende Consorts je Welle
    float ramp_distance{};      // 0x55c3b8 400 (Abstand² Cheng zur Rampe)
    int cheng_type{};           // 0x84
    int consort_type{};         // 0x12
    int plasma_type{};          // 0x15
    int consort_target{};       // 6 Consorts beim Kampfbeginn
    int consort_max{};          // 9 (Nachschub bis dahin)
    double consort_seconds{};   // 0x55c310 20 s
    int objective_base{};       // 0x352
    int plasma_line{};          // 0x35b
    int ramp_line{};            // 0x357
    int battle_line{};          // 0x35d
    int cheng_dead_line{};      // 0x35e
    int consorts_dead_line{};   // 0x35f
    int level_music{};          // Leveltabelle Eintrag 20 +0x74
    int victory_music{};        // 8
    vec3 arena;                 // 0x5781c0: Mitte der Arena
    float arena_radius_sq{};    // 0x55c8d8 2500 (3D): nur darin kämpft ein Consort
    double node_seconds{};      // 0x55c3ec 10 s: neuer Kampfknoten
    double arena_seconds{};     // 0x55c358 2 s nach dem Knotenwechsel gilt der Abstand zur Mitte
};
const C3m4Values& c3m4_values();

inline constexpr std::string_view kC3m4NodeRZone = "RZone";    // 0x56ddcc
inline constexpr std::string_view kC3m4NodeSs3 = "SS3";        // 0x56dd80
inline constexpr std::string_view kC3m4NodeSs5 = "SS5";        // 0x56fc4c (Symbol)
inline constexpr std::string_view kC3m4NodeBattle = "Battle";  // 0x578bac

// Marken (ScriptSignal, ausgehend)

// Eines der höchstens drei Löcher mit Datei-id 5 (c3m4_consort_bug_holes_4dfc30), zufällig gewählt, erzeugt einen
// Consort (0x341 mit Typ 0x12, c3m4_send_341_random_consort_4dfcd0). Kein BugholeControl: das ginge an alle drei.
inline constexpr std::string_view kSignalC3m4ConsortSpawn = "c3m4_consort_spawn";
// Befehle an Chengs Begleiter (0x226, 0x41c): a = 1.
inline constexpr std::string_view kSignalC3m4Escort = "c3m4_escort";
// Tactical map mark: a = 0 SS5, 1 the consort ramp (0x578200); b = 1 show, 0 hide; pos.
inline constexpr std::string_view kSignalC3m4Marker = "c3m4_marker";
inline constexpr vec3 kC3m4RampMark{1071.5f, 195.5f, 58.1f};

// Bits +0x00.
enum C3m4Event : uint32_t {
    kC3m4TalkDone = 0x2,
    kC3m4Clear = 0x4,
    kC3m4Ss1Said = 0x8,
    kC3m4Ss2Said = 0x10,
    kC3m4ChengShip = 0x20,
    kC3m4ChengDown = 0x40,
    kC3m4Orders = 0x80,
    kC3m4Ss5Said = 0x200,
    kC3m4Ss3Said = 0x400,
    kC3m4Battle = 0x1800,
    kC3m4Victor = 0x2000,
    kC3m4AtRamp = 0x4000,
    kC3m4Respawning = 0x8000,
    kC3m4Ss4Said = 0x10000,
    kC3m4Pan = 0x20000,
    kC3m4VictorRetry = 0x40000,
    kC3m4Failed = 0x80000,
    kC3m4ZoneLocked = 0x100000,
    kC3m4Complete = 0x2000000,
};

class C3m4Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C3M4"; }
    void resurrect(ScriptHost& host) override;

    // Für Tests und Debug (nur lesen).
    int phase() const { return phase_; }
    uint32_t events() const { return events_; }
    game::units::UnitId cheng() const { return cheng_; }
    game::units::UnitId victor() const { return victor_; }
    int plasma_left() const { return plasma_; }
    static int consorts(ScriptHost& host) { return static_cast<int>(living_consorts(host).size()); }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c3m4_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c3m4_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int dialogue) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    void on_frame(ScriptHost& host, double seconds) override;
    std::string state_lines() const override;

    void update(ScriptHost& host);
    void event(ScriptHost& host, uint32_t bit);
    static void show_phase(ScriptHost& host, int phase);
    void start_battle(ScriptHost& host);
    void send_victor(ScriptHost& host);
    static std::vector<game::units::UnitId> living_consorts(ScriptHost& host);
    void find_battle_nodes(ScriptHost& host);
    vec3 random_battle_node(ScriptHost& host) const;
    int fighting_count() const;
    game::units::UnitId* fighting_slot(game::units::UnitId id);
    void join_battle(ScriptHost& host, game::units::UnitId id, vec3 node);
    void refill_battle(ScriptHost& host, int left);
    void run_battle(ScriptHost& host, double seconds);
    void update_victor(ScriptHost& host, float dt);
    void disembark_escort(ScriptHost& host);
    void assign_repair(UnitId id);
    void change_repair(ScriptHost& host);
    void fail(ScriptHost& host, int line);

    struct RepairSlot {
        uint32_t node = 0;
        UnitId engineer = kNoUnit;
    };
    std::vector<RepairSlot> repairs_;
    double repair_time_ = 0.0;   // +0x68
    int phase_ = 0;              // +0x84
    uint32_t events_ = 0;        // +0x00
    float since_ = 0.0f;         // +0x60
    double respawn_time_ = 0.0;  // +0x78
    double talk_time_ = 0.0;     // +0x138
    double resend_time_ = 0.0;
    double retry_time_ = 0.0;                            // +0x80
    game::units::UnitId cheng_ = game::units::kNoUnit;   // +0x140
    game::units::UnitId victor_ = game::units::kNoUnit;  // +0x1c4
    int plasma_ = 0;                                     // +0x1b4
    std::vector<vec3> battle_nodes_;                     // +0x208, Anzahl +0x300
    std::array<game::units::UnitId, 4> fighting_{};      // +0x1c8, Anzahl +0x1bc; kNoUnit = frei
    size_t wave_ = 0;                                    // +0x1c0
    double node_time_ = 0.0;                             // +0x70
};

}  // namespace restta::mission::scripts
