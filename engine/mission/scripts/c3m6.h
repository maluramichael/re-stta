// Missionsskript C3M6 (Klasse 27, table_entry_init_id1b_4e3e80 0x4e3e80: Handler entry_1b_message_4e3ee0 0x4e3ee0,
// Daten 0x2a8 Byte). Paket w9-skripte-c3.
//
// Gelesen am Decompilat und an der Disassembly (Nvidia-Stand):
//   0x4e3ee0 entry_1b_message_4e3ee0  Nachrichten 1, 2, 3, 6 Zeitgeber, 8, 0x913, 0x914, 0x915, 0x916, 0x919, 0x91c
//                                     Bug getötet, 0x929 Countdown, 0x92c, 0x939, 0x93b, 0xc13, 0x1413, 0x1717
//   0x4e4ed0 spawn_12_objects         zwölf Soldaten der Basis (Tabellen 0x57a070 bis 0x57a1c0)
//   0x4e5190 spawn_type_19_pair       zwei Tanker-Bugs
//   0x4e4fe0                          Aufstellung "launch_v" vor dem Major
//   0x50d110 c3m6_ss5_on_message      Sequenzobjekt SSC3M6SS5: schickt 0x93b (Befehl "Talk")
//
// Ablauf:
//   Beginn      Sequenz Drop; 5 s nach ihrem Ende Dialog 0 und Sequenz ss1 (Ziel 0x36b nach Drop)
//   Countdown   nach ss1 600 s (Taktikkarte): alle Plasma-Bugs und Gehirnbugs töten
//   Basis       sind beide Arten weg: Countdown aus, Ziel 0x36c, Dialog 1, Tor "MAJOR" offen, Kuppel fällt
//   Meldung     Soldat betritt B1, B2 oder B3: der Trupp tritt an, Sequenz ss5, der Major spricht (Dialog 2)
//   Sieg        Ende von Dialog 2: 0x924 mit 1
// Niederlage: Countdown abgelaufen, solange ein Plasma-Bug, Gehirnbug oder Tanker lebt (Grund 0x372).
// ORIGINAL: Sind die Wiederholungen aufgebraucht (global_5b7e90 +0x77c = 0, beim Start 2), folgt statt der sofortigen
// Niederlage erst die Sprengung der Basis (ss2 bzw. ss3, Gründe 0x371/0x373); die Engine kennt keine Wiederholungen,
// sie nimmt den Fall mit Wiederholungen (Grund 0x372).
// ORIGINAL: Der Zähler +0x18 wird nie genullt; nach 5 s bekommt in jedem Bild ein zufälliger Soldat der Basis ein
// neues Ziel.
//
// Schnittstelle (13.27): SequenceStart/SequenceEnded/SequenceMessage 0x93b (ohne Klasse SSC3M6SS5 im Abspieler holt
// das Ende der Sequenz den Dialog nach), DialogueFinished, UnitKilled, DropshipLanded.
// Nicht nachgebildet: Plasmakugeln der Plasma-Bugs (Klasse 0x7b), Wetter und Einschläge, 0x92c, 0x939; die Zeilen "%d
// Plasma Bugs left" sind englischer Text der Exe und kommen nicht ins Repo (nur als Marke).
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c3m6_table.cpp)

enum C3m6Dialogue : int { kC3m6Order = 0, kC3m6Base, kC3m6Major };
inline constexpr int kC3m6DialogueCount = 3;  // 0x57a1f0, 0x57a208, 0x57a220
std::span<const ChapterDialogue> c3m6_dialogues();

enum C3m6SequenceId : int { kC3m6SeqDrop = 0, kC3m6SeqSs1, kC3m6SeqSs2, kC3m6SeqSs3, kC3m6SeqSs5 };
inline constexpr int kC3m6SequenceCount = 5;
std::span<const ChapterSequence> c3m6_sequences();

inline constexpr int kC3m6Soldiers = 12;

struct C3m6Soldier {
    int type = 0;    // 0x57a190
    int weapon = 0;  // 0x57a1c0 (Nachricht 0x23c)
    vec3 at;         // 0x57a070
    vec3 facing;     // 0x57a100
};
std::span<const C3m6Soldier> c3m6_soldiers();

struct C3m6Values {
    std::array<vec3, 2> tanker_at;  // Sofortwerte in 0x4e5190
    std::array<vec3, 2> tanker_facing;
    vec3 muster_at;        // (1058,2; 109,7; 58,2): Aufstellung "launch_v"
    vec3 major_goal;       // (1087,8; 108,8; 58,2): der Major (erster Soldat) geht dorthin
    int plasma_type;       // 0x15
    int brain_type;        // 0xd
    int tanker_type;       // 0x19
    int drop_line;         // 0x36b
    int base_line;         // 0x36c
    int fail_line;         // 0x372
    int timer_ms;          // 5000
    float countdown;       // 0x44160000 600 s
    int landing_music;     // 0x1c
    int battle_music;      // 7
    float wander_seconds;  // 0x55c344 5 s
};
const C3m6Values& c3m6_values();

inline constexpr std::string_view kC3m6NodeMajor = "MAJOR";  // 0x57a394
inline constexpr std::string_view kC3m6NodeB1 = "B1";        // 0x574734
inline constexpr std::string_view kC3m6NodeB2 = "B2";        // 0x574730
inline constexpr std::string_view kC3m6NodeB3 = "B3";        // 0x57a390

// ---------------------------------------------------------------- Marken (ScriptSignal, ausgehend)

// Kuppel über der Basis: a = 1 anlegen, 0 fällt.
inline constexpr std::string_view kSignalC3m6Dome = "c3m6_dome";
// Countdown der Taktikkarte: a = 1 läuft (value = Sekunden), 0 aus.
inline constexpr std::string_view kSignalC3m6Timer = "c3m6_timer";
// Stand der Jagd: a = Art (Typ), b = übrig.
inline constexpr std::string_view kSignalC3m6Count = "c3m6_count";
// Symbol an B2: a = 1 zeigen, 0 entfernen.
inline constexpr std::string_view kSignalC3m6Icon = "c3m6_icon";
// Plasma-Bugs in den Zustand 0x360 (1).
inline constexpr std::string_view kSignalC3m6Plasma = "c3m6_plasma";

class C3m6Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C3M6"; }

    // Für Tests und Debug (nur lesen).
    int phase() const { return phase_; }
    int plasma_left() const { return plasma_; }
    int brains_left() const { return brains_; }
    int tankers_left() const { return tankers_; }
    game::units::UnitId soldier(int i) const { return soldiers_[static_cast<size_t>(i)]; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c3m6_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c3m6_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int dialogue) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_countdown(ScriptHost& host) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    void on_frame(ScriptHost& host, double seconds) override;
    std::string state_lines() const override;

    void on_bug_killed(ScriptHost& host, int type);
    void report(ScriptHost& host);
    void muster(ScriptHost& host);
    void major_speaks(ScriptHost& host);

    int phase_ = 1;                                              // +0x1a0: 1 Jagd, 2 Basis, 3 Ende
    float time_ = 0.0f;                                          // +0x18
    float order_left_ = -1.0f;                                   // Zeitgeber +0x1b0
    int plasma_ = 0;                                             // +0x1bc
    int brains_ = 0;                                             // +0x1c4
    int tankers_ = 0;                                            // +0x1c8
    bool mustered_ = false;                                      // +0x168
    bool spoke_ = false;                                         // Dialog 2 gestartet
    std::array<game::units::UnitId, kC3m6Soldiers> soldiers_{};  // +0x1e8
};

}  // namespace restta::mission::scripts
