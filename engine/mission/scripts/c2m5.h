// Missionsskript C2M5 (Klasse 19, table_register_19_4bdba0: Handler fn_4bdc00 0x4bdc00, Daten 0x164 Byte; Welt
// "ice2": Labor). Paket w9-skripte-c2. Gelesen am Nachbau (src/re/game/text_w24_7.cpp) und am Dekompilat; Hilfen
// mission_create_units_bishop_4bf560, mission_create_warriors_bsw_4bf910, c2m5_request_selected_volunteer_4bfc60.
//
// Zielkette (Zustand +0x94, Zieltext locale_get_string_offset(0x30a, Zustand) = Zeile 0x30b + Zustand):
//   Zustand | wartet auf                                   | Auslöser (GameEvent)            | danach
//   0       | Soldat an SS3                                | node:SS3                        | 1
//   1       | keine Bugs im Umkreis von 20 m um Bishop     | Zählung je Tick                 | 2; Gruppe in den Trupp
//   2       | Bishop an SS4                                | node:SS4 (nur Bishop)           | 3
//   3       | keine Bugs 10 m um Oberst Schmidt            | Zählung je Tick                 | 4; Sequenz SS4
//   4       | Bishop an SS5                                | node:SS5                        | 5; Sequenz SS5, Bishop
//           |                                              |                                 | verlässt den Trupp
//   5       | Ende SS5, 15 s                               | SequenceEnded, Zeit             | vier Krieger an SWB3/4
//   5       | Krieger tot oder 120 s                       | UnitKilled, Zeit                | 6; Uhr 60 s
//   6       | 10 s, 10 s, 35 s                             | Zeit                            | Sequenz SS6
//   6       | Ende SS6                                     | SequenceEnded                   | 7; Bishop zurück
//   7       | genau Bishop und ein Soldat gewählt          | Auswahl (UnitSelected)          | 8; Auswahl aufgehoben
//   8       | genau dieser Soldat gewählt (nicht der       | Auswahl                         | 9; er ist Freiwilliger
//           | Leutnant, sonst zurück nach 7)               |                                 |
//   9       | der Freiwillige an SS5                       | node:SS5                        | 10; Sequenz SS6B,
//           | (stirbt ein Terraner: zurück nach 7)         |                                 | Rückholzone
//   10      | Ruf                                          | RetrievalCalled                 | 11; RetIN
//   11      | RetIN zu Ende, alle an Bord                  | SequenceEnded, UnitRetrieved    | 12; RetOUT, Musik 8,
//           |                                              |                                 | alle Gegner weg
//   12      | 22 s                                         | Zeit                            | Sieg
// Niederlage: Bishop tot (Locale 0x319); nach dem Beitritt der Gruppe weniger als drei Mann im Trupp, bevor der
// Freiwillige ankommt (0x318). Leutnant tot meldet die Missionssteuerung.
//
// Marken:
//   aus  c2m5_icon      a = 0 SS3, 1 SS4, 2 SS5, b = 1 zeigen, 0 entfernen
//        c2m5_countdown a = 1 an (value s), 0 aus
//        c2m5_hud       a = 1: Knöpfe der Verhaltensmodi frei (nur nach dem letzten Plasma-Bug)
//        c2m5_unit      unit, b = Nachricht (0x244 Freiwilliger hält)
#pragma once

#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// 0: Ende DropShip (0x570f90), 1: Gruppe im Trupp (0x570fa8), 2: Meldung der Sequenz (0x570fc0), 3: SS5 (0x570ff0),
// 4: nach der Selbstzerstörung (0x571008), 5: Freiwilliger bestätigt (0x571020), 6: Abholung (0x571038), 7: Bitte um
// einen Freiwilligen (0x571050), 8: der Leutnant (0x571068), 9: Freiwilliger verloren (0x571080).
std::span<const ChapterDialogue> c2m5_dialogues();

enum C2m5Sequence : int {
    kC2m5SeqInit,
    kC2m5SeqDropShip,
    kC2m5SeqSs2,
    kC2m5SeqSs4,
    kC2m5SeqSs5,
    kC2m5SeqSs6,
    kC2m5SeqSs6b,
    kC2m5SeqRetIn,
    kC2m5SeqRetOut,
};
std::span<const ChapterSequence> c2m5_sequences();

struct C2m5Values {
    vec3 bishop;                                    // 0x570f70, die Gruppe steht im Abstand 2,5
    std::array<vec3, 5> offsets;                    // Nixon und vier Soldaten (mission_create_units_bishop_4bf560)
    std::array<std::string_view, 2> warrior_nodes;  // "SWB3" (0x5710a0), "SWB4" (0x571098)
    int32_t warrior_target{};                       // Knotenkennung 0x59a
    float bishop_clear{};                           // 20 m
    float schmidt_clear{};                          // 10 m
    float wave_after{};                             // 15 s nach SS5
    float destruct_after{};                         // 120 s
    double countdown{};                             // 60 s
    float fail_after{};                             // 10 s ("Auto Destruction Fail")
    float report_after{};                           // 10 s
    float leave_after{};                            // 35 s
    float win_after{};                              // 22 s
    int objective_base{};                           // 0x30a
    int failure_squad{};                            // 0x318
    int failure_bishop{};                           // 0x319
    int battle_music{};                             // Leveltabelle C2M5 +0x74
    int victory_music{};                            // 8
    int bishop_type{};                              // 0x80
    int nixon_type{};                               // 0xd4
    int trooper_type{};                             // 0x7a
    int schmidt_type{};                             // 0x82
    int volunteer_type{};                           // 0x83
    int warrior_type{};                             // 0x1a
    int plasma_type{};                              // 0x15
};
const C2m5Values& c2m5_values();

inline constexpr std::string_view kSignalC2m5Icon = "c2m5_icon";
inline constexpr std::string_view kSignalC2m5Countdown = "c2m5_countdown";
inline constexpr std::string_view kSignalC2m5Hud = "c2m5_hud";
inline constexpr std::string_view kSignalC2m5Unit = "c2m5_unit";

class C2m5Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C2M5"; }

    int state() const { return state_; }
    int end_state() const { return end_; }
    game::units::UnitId bishop() const { return group_[0]; }
    game::units::UnitId member(int i) const { return group_[static_cast<size_t>(i)]; }
    game::units::UnitId schmidt() const { return schmidt_; }
    game::units::UnitId volunteer() const { return candidate_; }
    game::units::UnitId warrior(int i) const { return warriors_[static_cast<size_t>(i)]; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c2m5_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m5_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
    void on_frame(ScriptHost& host, double seconds) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    std::string state_lines() const override;

    static void show(ScriptHost& host, int state);
    static void icon(ScriptHost& host, int slot, Icon shown, std::string_view note = {});
    void request_volunteer(ScriptHost& host);  // c2m5_request_selected_volunteer_4bfc60
    void accept_volunteer(ScriptHost& host);   // 0x940
    void spawn_wave(ScriptHost& host);         // mission_create_warriors_bsw_4bf910
    void fail(ScriptHost& host, int line, float elapsed);
    void advance_state(ScriptHost& host);
    void schmidt_clear(ScriptHost& host);  // state 3 -> 4, sequence SS4
    void group_joins(ScriptHost& host);    // state 1 -> 2
    bool warriors_gone(ScriptHost& host) const;
    void destruct_start(ScriptHost& host);  // state 5 -> 6, countdown 60 s
    void boat_out(ScriptHost& host);        // state 0xb -> 0xc, RetOUT
    void advance_end(ScriptHost& host);
    void second_wave(ScriptHost& host);    // end 7
    void destruct_fail(ScriptHost& host);  // end 8
    void bishop_leaves(ScriptHost& host);  // end 10, sequence SS6
    static bool bugs_near(ScriptHost& host, game::units::UnitId unit, float radius);
    static void bishop_back(ScriptHost& host, game::units::UnitId bishop);

    int state_ = 0;              // +0x94
    int end_ = 0;                // +0x48
    double timer_ = 0.0;         // +0x10
    bool ss2_ = false;           // +0x20
    bool landed_music_ = false;  // Bit 0x20
    bool volunteered_ = false;   // Bit 1
    bool wave_ = false;          // Bit 2
    bool boat_ = false;          // Bit 4
    bool joined_ = false;        // Bit 0x10
    int plasma_ = 0;             // +0x128 (ORIGINAL: beginnt bei 0)
    int failure_line_ = -1;
    std::array<game::units::UnitId, 6> group_{};            // +0xdc: Bishop, Nixon, vier Soldaten
    std::array<game::units::UnitId, 4> warriors_{};         // +0x100
    game::units::UnitId schmidt_ = game::units::kNoUnit;    // +0xf8
    game::units::UnitId extra_ = game::units::kNoUnit;      // +0x120 Figur der Sequenzen (Typ 0x83)
    game::units::UnitId candidate_ = game::units::kNoUnit;  // +0x114
};

}  // namespace restta::mission::scripts
