// Missionsskript C3M7 (Klasse 28, table_entry_init_id1c_4e55a0 0x4e55a0: Handler entry_1c_message_4e5600 0x4e5600,
// Daten 0x2d4 Byte), der letzte Einsatz. Paket w9-skripte-c3.
//
// Gelesen am Decompilat und an der Disassembly (Nvidia-Stand):
//   0x4e5600 entry_1c_message_4e5600  Nachrichten 1, 2, 8, 0x73c, 0x913, 0x914, 0x916, 0x919, 0x91a, 0x91c, 0x929,
//                                     0x930 Nova-Bombe, 0x939, 0x93a, 0x93b, 0x93c, 0xc13, 0x1c13
//   0x4e63c0                          sechs Gehirnbugs an 0x57a520 und je drei Wanzenlöcher mit Datei-id 1 bis 6
//   0x4e6910 count_type_c4            mitgeführte Nova-Bomben (Typ 196) der Einheiten des Spielers
//   0x4e6360 check_units_set_state5   niemand mehr im Feld -> Sieg
//   0x50c110 c3m7_ss1_on_message      Sequenzobjekt SSC3M7SS1: schickt am Ende 0x93a
//
// Ablauf (Zustand +0x2c, Abschnitt +0x1a8):
//   Intro          Sequenz C3m7_Intro; ihr Ende (0x93a): Ziel 0x375, Sequenz init (Königin), Countdown 3600 s, Zustand
//   1 Zustand 1      nach 5 s Dialog 0, Zustand 2 (Gehirnbugs wecken ihre Löcher, Laute der Königin) SS2 Dialog 1,
//   Marke FakeT SS3            Sequenz ss3 (Königin), Ziel 0x376; danach die sechs Bombenpunkte Bomben Nova-Bombe
//   höchstens 7,07 m (Abstand² 50) von einem Punkt zählt; Ziel "noch n" (0x378/0x379), beim
//                  letzten 0x37a; alle sechs: Rückholzone (zum Betreten) aktiv, Dialog 2, Ziel 0x377
//   Sieg           niemand mehr im Feld: 0x924 mit 1
// Niederlage: Countdown abgelaufen (Grund 0x37c), weniger Bomben als offene Punkte (Grund 0x37b); Leutnant tot beendet
// die Missionssteuerung selbst.
//
// ORIGINAL: Beim Tod eines Terraners prüft das Original "übrige Bomben < 6" statt "< offene Punkte" (0x4e5e33), nach
// der ersten gelegten Bombe verliert also jeder Tod den Einsatz. ABWEICHUNG: hier wie beim Legen "< offene Punkte"
// (13.5). ABWEICHUNG: Gezählt wird die Munition der Waffen Typ 196. Ist sie unbegrenzt (so rüstet die Engine heute den
// Leutnant aus) oder führt niemand eine mit, gilt der Vorrat als unbegrenzt; sonst wäre jede Detonation eine
// Niederlage.
//
// Schnittstelle (13.27): SequenceStart/SequenceEnded/SequenceMessage 0x93a, RetrievalZone, UnitRetrieved, UnitKilled,
// DropshipDone; eingehend kSignalC3mNovaBomb. Nicht nachgebildet: Modell und Animation der Königin, Teleportereffekt,
// 0x93b, 0x93c, 0x939, 0x73c.
#pragma once

#include "mission/scripts/c3m_common.h"

#include <array>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c3m7_table.cpp)

enum C3m7Dialogue : int { kC3m7Start = 0, kC3m7Ss2, kC3m7AllPlanted };
inline constexpr int kC3m7DialogueCount = 3;  // 0x57a568, 0x57a580, 0x57a598
std::span<const C3mDialogue> c3m7_dialogues();

enum C3m7SequenceId : int { kC3m7SeqInit = 0, kC3m7SeqIntro, kC3m7SeqSs3 };
inline constexpr int kC3m7SequenceCount = 3;
std::span<const C3mSequence> c3m7_sequences();

inline constexpr int kC3m7Points = 6;

struct C3m7Values {
    std::array<vec3, kC3m7Points> bomb_points;   // 0x57a4d8
    std::array<vec3, kC3m7Points> brain_points;  // 0x57a520 (Abstand² <= 50)
    float point_distance_sq;                     // 0x55c52c 50
    float alarm_radius;                          // 0x42c80000 100 m (grid_visit_collect_4f1610)
    float alarm_seconds;                         // 0x55c564 45
    float countdown;                             // 0x45610000 3600 s
    int brain_type;                              // 0xd
    int start_line;                              // 0x375
    int queen_line;                              // 0x376
    int planted_line;                            // 0x377
    int left_before_line;                        // 0x378
    int left_after_line;                         // 0x379
    int last_line;                               // 0x37a
    int no_bombs_line;                           // 0x37b
    int time_up_line;                            // 0x37c
    int level_music;                             // Leveltabelle Eintrag 23 +0x74
    int queen_sound;                             // 0x2b2 bis 0x2b4
    int bomb_sound;                              // 0x2f4
    int retrieval_sound;                         // 0x146
};
const C3m7Values& c3m7_values();

inline constexpr std::string_view kC3m7NodeRZone = "RZone";  // 0x56ddcc
inline constexpr std::string_view kC3m7NodeSs2 = "SS2";      // 0x56ddb8
inline constexpr std::string_view kC3m7NodeSs3 = "SS3";      // 0x56dd80
inline constexpr std::string_view kC3m7NodeFake = "FakeT";   // 0x57a668
inline constexpr std::string_view kC3m7NodeQueen = "QUEEN";  // 0x57a660

// ---------------------------------------------------------------- Marken (ScriptSignal, ausgehend)

// Gehirnbug a = Nummer 1 bis 6 hat Terraner entdeckt: die Löcher mit Datei-id a bekommen 0x344 und 0x342.
inline constexpr std::string_view kSignalC3m7Alarm = "c3m7_alarm";
// Königin: a = 0 anlegen, 1 erwacht (Sequenz ss3).
inline constexpr std::string_view kSignalC3m7Queen = "c3m7_queen";
// Bugs des Computers zum Knoten QUEEN (0x317).
inline constexpr std::string_view kSignalC3m7Swarm = "c3m7_swarm";
// Marken: a = 0 bis 5 Bombenpunkt, 6 FakeT; b = 1 zeigen, 0 entfernen; pos.
inline constexpr std::string_view kSignalC3m7Marker = "c3m7_marker";
// Countdown der Taktikkarte: a = 1 läuft (value = Sekunden).
inline constexpr std::string_view kSignalC3m7Timer = "c3m7_timer";

class C3m7Script final : public C3mScript {
public:
    std::string_view name() const override { return "C3M7"; }
    void create(ScriptHost& host) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    int section() const { return section_; }
    int points_left() const { return needed_; }
    int bombs_left() const { return bombs_; }  // -1 unbegrenzt
    float countdown() const { return static_cast<float>(countdown_); }
    game::units::UnitId brain(int i) const { return brains_[static_cast<size_t>(i)]; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    void on_frame(ScriptHost& host, double seconds) override;

    void start(ScriptHost& host);  // 0x93a
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_bomb(ScriptHost& host, vec3 where);
    void log_bombs(ScriptHost& host) const;
    void check_bombs(ScriptHost& host);
    void fail(ScriptHost& host, int line);

    int state_ = 0;             // +0x2c: 1 Beginn, 2 Jagd, 4 verloren, 5 gewonnen
    int section_ = 0;           // +0x1a8: 1 Königin, 2 Rückzug
    float time_ = 0.0f;         // +0x24
    float growl_time_ = 0.0f;   // +0x200
    float growl_wait_ = 0.0f;   // +0x1fc
    float alarm_time_ = 45.0f;  // +0x2a0
    double countdown_ = -1.0;   // Taktikkarte (double: float liefe bei 3600 s um 12 s vor)
    int needed_ = kC3m7Points;  // +0x2a4
    int bombs_ = -1;            // +0x2a8
    bool started_ = false;      // 0x93a
    bool seen_ss2_ = false;     // +0x3c
    bool seen_ss3_ = false;     // +0x40
    bool seen_fake_ = false;    // +0x48
    std::array<bool, kC3m7Points> planted_{};
    std::array<game::units::UnitId, kC3m7Points> brains_{};  // +0x240
};

}  // namespace restta::mission::scripts
