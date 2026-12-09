// Missionsskript C3M2 (Klasse 23, table_entry_set_17_4d55a0 0x4d55a0: Handler entry_17_message_4d5600 0x4d5600, Daten
// 0x32c Byte). Paket w9-skripte-c3.
//
// Gelesen am Decompilat und an der Disassembly (Nvidia-Stand):
//   0x4d5600 entry_17_message_4d5600     Nachrichten 1 Create, 2 Destroy, 6, 8 je Bild, 0x913 Knoten, 0x914, 0x916,
//                                        0x91b Struktur zerstört, 0x91c Bug getötet, 0x928 Rückholung, 0x92c, 0x93a,
//                                        0xc13 Sequenz zu Ende, 0x1c14 Überflug zu Ende
//   0x4d6d70 fn_4d6d70                   Zustände 0, 1, 2, 6 bis 10 (Feld +0x00)
//   0x4d6d30 c3m2_change_state_4d6d30    Logzeile "C3M2 Changed State [%s]" (0x576174, Namen 0x575e10), sofort
//   fn_4d6d70 0x4d6fa0 set_flag20_if_no_blocker    alle Eier und Bugs (außer Chamäleon und Hopper) tot 0x4d7020
//   c3m2_check_unit_group       niemand mehr im Feld -> Bit 0x400 und Musik 8 0x4d7610 c3m2_generate_bug_4d7610 neuer
//   Bug am Teleporter, Marschziel ein Knoten der Insel 0x4d6b00/0x4d6ba0                    Licht der drei
//   Teleporterteile an bzw. aus (0x1c13) 0x4d6c20 collect_computer_units      Gehirnbugs (Typ 13), Teleporter (Typ 63),
//   Wanzenloch (Typ 34)
//
// Ablauf (Zustand +0x00, Bits +0x04):
//   Zustand | wartet auf                          | Auslöser (GameEvent)                    | danach
//   0       | -                                   | Create                                  | Sequenz Dropship, 1
//   1       | Dropship fertig                     | SequenceEnded Dropship (Bit 2)          | Ziel 0x341, Dialog 0, 2
//   2       | alle Eier und Bugs tot              | Einheiten je Tick (Bit 0x20)            | Dialog 1, Ziel 0x342,
//           |                                     |                                         | Zone aktiv, 6
//   3, 4, 5 | 2 s nach dem Gong                   | Zeit                                    | Ton 0x152, 2
//   6       | Rückholboot gelandet                | RetrievalCalled, SequenceEnded RetIn    | Zone offen, 7
//   7       | niemand mehr im Feld                | UnitRetrieved je Soldat                 | Musik 8, RetOut, 8
//   8       | Abflug fertig                       | SequenceEnded RetOut (Bit 0x800)        | 9
//   9       | -                                   |                                         | 0x924 mit 1: Sieg
//   10      | -                                   | (setzt niemand)                         | 0x924 mit 2
// Tempel: Betritt ein Terraner TEMP1, TEMP2 oder TEMP3 (je einmal), klingt der Gong, Flammen schlagen an zwei Punkten
// auf, der Zustand springt für 2 s auf 3, 4 oder 5 (ohne Logzeile) und kehrt nach 2 zurück.
// Nachschub: Jeder Bug, der nahe TEMP1 (250 m), ISLE2 (300 m) oder TEMP3 (350 m) stirbt, kommt zweimal in eine Liste
// (höchstens 100); die Insel des letzten Todes liefert, solange ihr Gehirnbug lebt, alle 1 bis 11 s einen Bug daraus
// (Nashorn, Gehirnbug und Arbeiter werden Cherrybomber) am Teleporter TP2, TP5 oder TP8.
// Niederlage: kein eigener Zweig; Tod des Leutnants beendet die Missionssteuerung selbst.
//
// Schnittstelle (13.27): SequenceStart/SequenceEnded, RetrievalZone, RetrievalCalled, UnitRetrieved, UnitKilled, Knoten
// über "node:"; ausgehend BugholeControl (nach jedem zerstörten Ei 0x343 an das Wanzenloch, das keine Datei-id hat,
// also id 0; das Original hat sich das Loch bei collect_computer_units gemerkt) und die Marken unten. Nicht
// nachgebildet: Überflug (Klasse 0xef alle 5 bis 20 s), 0x92c, Effektbilder der Teleporter, 0x915 an sich selbst im
// Zustand 0 (ohne Fall im Handler).
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>
#include <vector>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c3m2_table.cpp)

inline constexpr int kC3m2DialogueCount = 2;  // 0: Landung (0x575e90), 1: alle Bugs tot (0x575ea8)
std::span<const ChapterDialogue> c3m2_dialogues();

enum C3m2SequenceId : int { kC3m2SeqDropship = 0, kC3m2SeqRetIn = 1, kC3m2SeqRetOut = 2 };
inline constexpr int kC3m2SequenceCount = 3;
std::span<const ChapterSequence> c3m2_sequences();

inline constexpr int kC3m2StateCount = 10;
// Namen der Zustände (Zeigertabelle 0x575e10), nur für die Logzeile; Zustand 9 und 10 liegen hinter den Namen.
std::span<const std::string_view> c3m2_state_names();

// Eine Insel mit Tempel: Auslöser, Umkreis für den Nachschub, Teleporter, Marschziele.
struct C3m2Island {
    std::string_view temple;      // TEMP1..3
    std::string_view range_node;  // Mitte des Umkreises (TEMP1, ISLE2, TEMP3)
    float range = 0.0f;
    std::string_view teleporter;  // TP2, TP5, TP8
    std::string_view goal;        // ISLE1..3
    std::string_view goal_a;      // ISL1A..3A
    int gong_effect = 0;          // 0x14a, 0x14b, 0x14c
    std::array<vec3, 2> flames;   // 0x575e38 + 24 i
};
inline constexpr int kC3m2IslandCount = 3;
std::span<const C3m2Island> c3m2_islands();

struct C3m2Values {
    int landed_line;         // 0x341
    int retrieval_line;      // 0x342
    int gong_common_effect;  // 0x149
    int teleport_effect;     // 0x148
    int gong_end_effect;     // 0x152
    int spawn_effect;        // 0x147
    int victory_music;       // 8
    float gong_seconds;      // 0x55c358 2 s
    float spawn_scale;       // 0x55c3ec 10
    float spawn_base;        // 0x55c30c 1
    float rand_unit;         // 0x55c4ac 1/32767
    int queue_limit;         // 99
    int egg_type;            // 33 ST_UNIT_TYPE_PE_EGG_CLUSTER
    int bughole_type;        // 34
    int brain_type;          // 13
    int rhino_type;          // 22
    int worker_type;         // 27
    int bomber_type;         // 17 ST_UNIT_TYPE_BUG_CHERRYBOMBER
    int chameleon_type;      // 15
    int hopper_type;         // 19
};
const C3m2Values& c3m2_values();

inline constexpr std::string_view kC3m2NodeRZone = "RZone";  // 0x56ddcc
inline constexpr std::string_view kC3m2NodeDz = "DZ";        // 0x576190

// ---------------------------------------------------------------- Marken (ScriptSignal, ausgehend)

// Flammen am Tempel (dynamisches Objekt Typ 0x4f, spawn_4f_scatter_1c13_4d7080): a = Insel 0..2, pos.
inline constexpr std::string_view kSignalC3m2Flames = "c3m2_flames";
// Teleporter leuchtet auf (marker_spawn_color_4d73c0): a = Nummer des Knotens TP<a>, b = Farbe, pos.
inline constexpr std::string_view kSignalC3m2Teleport = "c3m2_teleport";
// Alle drei Gongs geschlagen (0x1c13 mit 1 an drei Teile des Teleporters); a = 0 beim Anlegen, 1 an.
inline constexpr std::string_view kSignalC3m2Gate = "c3m2_gate";

// Bits +0x04.
enum C3m2Bit : uint32_t {
    kC3m2BitDropDone = 0x2,
    kC3m2BitTemple1 = 0x4,  // 0x8, 0x10: Tempel 2 und 3
    kC3m2BitBugsDead = 0x20,
    kC3m2BitCalled = 0x40,
    kC3m2BitRetIn = 0x200,
    kC3m2BitTeamGone = 0x400,
    kC3m2BitRetOut = 0x800,
};

class C3m2Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C3M2"; }

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    int island() const { return island_; }
    int queued() const { return static_cast<int>(queue_.size()); }
    game::units::UnitId brain(int i) const { return brains_[static_cast<size_t>(i)]; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c3m2_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c3m2_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    void on_frame(ScriptHost& host, double seconds) override;
    std::string state_lines() const override;

    void on_temple(ScriptHost& host, int island);
    void on_teleporter(ScriptHost& host, int number, int colour);
    void on_bug_killed(ScriptHost& host, game::units::UnitId unit, int type);
    void change_state(ScriptHost& host, int state);  // 0x4d6d30
    void step(ScriptHost& host);                     // 0x4d6d70
    bool bugs_left(ScriptHost& host) const;          // 0x4d6fa0
    void reinforce(ScriptHost& host);
    void spawn_bug(ScriptHost& host, int island, int type);  // 0x4d7610
    float next_interval(ScriptHost& host) const;

    int state_ = 0;                                               // +0x00
    uint32_t bits_ = 0;                                           // +0x04
    float gong_time_ = 0.0f;                                      // +0x28
    int island_ = 0;                                              // +0x178
    bool reinforcing_ = false;                                    // +0x17c
    std::vector<int> queue_;                                      // +0x180 Typen, +0x310 Anzahl
    float spawn_time_ = 0.0f;                                     // +0x314
    float spawn_interval_ = 0.0f;                                 // +0x318
    std::array<game::units::UnitId, kC3m2IslandCount> brains_{};  // +0x70 bis +0x78
    std::array<bool, 11> revealed_{};                             // +0xc4 je Teleporter TP1..TP10
};

}  // namespace restta::mission::scripts
