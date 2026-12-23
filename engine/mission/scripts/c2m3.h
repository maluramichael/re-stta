// Missionsskript C2M3 (Klasse 17, table_register_17_4bae50: Handler fn_4baeb0 0x4baeb0, Daten 0x434 Byte; Welt
// "jungle": Stützpunkt unter Schildkuppel). Paket w9-skripte-c2. Gelesen am Nachbau (src/re/game/text_w24_7.cpp) und am
// Dekompilat; Hilfen 0x4bcc50 bis 0x4bdb70.
//
// Zielkette (Zustand +0x138; Bishop gehört von Anfang an zum Trupp):
//   Zustand | wartet auf                                    | Auslöser (GameEvent)          | danach
//   0       | Landung, Ende der Sequenz DropShip            | DropshipLanded, SequenceEnded | 2; Dialog 0, 0x2e9
//   (jeder) | SS1b, danach SS1c                             | node:                         | Dialoge 1, 2
//   2       | SS2 (Stützpunkt gefunden)                     | node:SS2                      | 3; 0x2ea
//   3       | SS3 (Sammellager)                             | node:SS3                      | 4; 0x2eb
//   4       | ein Soldat an SS4 (Strom)                     | node:SS4                      | 5; Tor A auf, er geht
//   5       | er an "D" (Tor A zu), 9 s                     | node:D, Torzeit, Zeit         | 6; 0x2ed, Tor A auf
//   6       | er an SS4B (Tor A zu)                         | node:SS4B                     | Dialog 5
//   6       | anderer Soldat (nicht Bishop) an SS5          | node:SS5                      | 7; 0x2ee, Sequenz SS5
//   7       | jemand an SS6 (Schildschalter)                | node:SS6                      | 8; 0x2ef, Tore DGATE auf
//           | (stirbt der Soldat aus SS5: zurück nach 6)    | UnitKilled                    |
//   8       | Bishop an SS7, geht durch Tor B hinein, SS7B  | node:SS7, node:SS7B           | 9; 0x2f6, Uhr 120 s,
//           |                                               |                               | Löcher id 2 wach
//   9       | Uhr abgelaufen                                | Zeit                          | 10; Rückholzone, 0x2f7,
//           |                                               |                               | Uhr 120 s, Bishop heraus
//   10      | Ruf, RetIN, alle an Bord                      | RetrievalCalled, ...          | 13; RetOUT, Musik 8
//   13      | RetOUT zu Ende                                | SequenceEnded                 | Sieg
// Niederlage: Bishop tot (Locale 0x319); Leutnant tot meldet die Missionssteuerung. Läuft die zweite Uhr ab, sprengt
// die Basis 20 s lang (Marke c2m3_nuke), ohne Niederlage.
// Die Tore A und B (Klassen aus SSC2M3INIT) spiegelt das Skript wie in C2M1 (C2Door).
//
// Marken:
//   aus  c2m3_door      a = 0 Tor A (Kraftwerk), 1 Tor B (Basis); b = 0x23b auf, 0x23c zu
//        BugholeControl a = Datei-id 2, b = 0x344 wecken, 0x342 aktiv
//        c2m3_countdown a = 1 an (value s), 0 aus
//        c2m3_shield    a = 0 Schildkuppel fällt (Ton 0xd1)
//        c2m3_power     a = 1 Lichter des Kraftwerks an
//        c2m3_nuke      a = Stufe 0..4, pos
//        c2m3_camera    unit = Einheit, der die Kamera folgt (units_flag_800000_dispatch_4f3840), value = s
//        c2m3_select    unit = Einheit, die das Spiel wählt (0x11f an SS5)
//        c2m3_icon      a = Platz (1 SS1b, 2 SS2, 3 SS3, 4 SS4, 5 SS5, 6 SS6, 7 SS7), b = 1 zeigen, 0 entfernen, pos
#pragma once

#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// 0: nach DropShip, 1: SS1b, 2: SS1c, 3: SS2, 4: SS3, 5: SS4B, 6: SS5, 7: SS6, 8: SS7B, 9: Soldat aus SS5 tot,
// 10: noch 10 s (0x570908 bis 0x5709f8, Abstand 0x18).
std::span<const ChapterDialogue> c2m3_dialogues();

enum C2m3Sequence : int {
    kC2m3SeqInit,
    kC2m3SeqDropShip,
    kC2m3SeqSs2,  // geladen, der Handler startet sie nie
    kC2m3SeqSs4,  // geladen, der Handler startet sie nie
    kC2m3SeqSs5,
    kC2m3SeqRetOut,
    kC2m3SeqRetIn,
};
std::span<const ChapterSequence> c2m3_sequences();

struct C2m3Values {
    vec3 bishop_inside;                  // 0x921 Tor B offen in Zustand 8
    std::array<vec3, 2> power_sounds;    // Orte der Töne 0xd2/0xd3 und 0xd4/0xd5
    std::array<vec3, 2> nuke;            // 0x5705a0, 0x5705ac (Radius 150)
    double power_seconds{};              // 4 (Zustand 5: Töne)
    double power_done_seconds{};         // 9
    double countdown{};                  // 120 (0x42f00000), beide Uhren
    float warning{};                     // 10: Dialog 10
    double nuke_seconds{};               // 20 (0x41a00000)
    int objective_ss2{};                 // 0x2e9
    int objective_ss3{};                 // 0x2ea
    int objective_ss4{};                 // 0x2eb
    int objective_ss5{};                 // 0x2ed
    int objective_ss6{};                 // 0x2ee
    int objective_ss7{};                 // 0x2ef
    int objective_hold{};                // 0x2f6
    int objective_retrieval{};           // 0x2f7
    int failure_bishop{};                // 0x319
    int battle_music{};                  // Leveltabelle C2M3 +0x74
    int nuke_music{};                    // 7
    int victory_music{};                 // 8
    int bishop_type{};                   // 0x80
    int hole_id{};                       // 2 (0x34e == 2)
    std::array<int, 6> power_effects{};  // 0xd2 bis 0xd7
    int shield_effect{};                 // 0xd1
    int nuke_effect{};                   // 0x31e
};
const C2m3Values& c2m3_values();

inline constexpr std::string_view kSignalC2m3Door = "c2m3_door";
inline constexpr std::string_view kSignalC2m3Countdown = "c2m3_countdown";
inline constexpr std::string_view kSignalC2m3Shield = "c2m3_shield";
inline constexpr std::string_view kSignalC2m3Power = "c2m3_power";
inline constexpr std::string_view kSignalC2m3Nuke = "c2m3_nuke";
inline constexpr std::string_view kSignalC2m3Camera = "c2m3_camera";
inline constexpr std::string_view kSignalC2m3Select = "c2m3_select";
inline constexpr std::string_view kSignalC2m3Icon = "c2m3_icon";

class C2m3Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C2M3"; }

    int state() const { return state_; }
    const C2Door& door(int i) const { return doors_[static_cast<size_t>(i)]; }
    game::units::UnitId bishop() const { return bishop_; }
    game::units::UnitId power_man() const { return power_man_; }
    game::units::UnitId activator() const { return activator_; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c2m3_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m3_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_frame(ScriptHost& host, double seconds) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int number) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    void on_countdown(ScriptHost& host) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    std::string state_lines() const override;

    // Knoten (0x913) by group; false when the note is not one of the group.
    bool approach_node(ScriptHost& host, std::string_view note);                              // SS1b, SS1c, SS2, SS3
    bool power_node(ScriptHost& host, const game::units::Unit& unit, std::string_view note);  // SS4, D, SS4B, SS5, SS6
    void bishop_node(ScriptHost& host, game::units::Unit& unit, std::string_view note);       // SS7, SS7B, SS7A, SS7C

    void door_command(ScriptHost& host, int i, DoorMove direction);
    void door_done(ScriptHost& host, int i, bool open);  // 0x921
    enum class DoorLink { Free, Blocked };
    static void set_door_link(ScriptHost& host, int i, DoorLink link);  // Kante des Tors (0x23d)
    // Icon at the node note, lift metres higher; hide_icon removes it.
    static void show_icon(ScriptHost& host, int slot, std::string_view note, float lift = 0.0f);
    static void hide_icon(ScriptHost& host, int slot);
    void take_over(ScriptHost& host, game::units::UnitId unit);  // the script controls the unit
    static void hand_back(ScriptHost& host, game::units::UnitId unit);

    int state_ = 0;            // +0x138
    double timer_ = 0.0;       // +0x18 (float in the original)
    float nuke_left_ = 20.0f;  // +0x328
    bool nuke_ = false;        // +0x364
    int nuke_step_ = 0;
    // einmalige Auslöser
    bool ss1b_ = false;              // +0x34
    bool ss1c_done_ = true;          // +0x38 (Create setzt 1; SS1b gibt SS1c frei)
    bool ss2_ = false;               // +0x3c
    bool ss4_ = false;               // +0x44
    bool door_a_closed_ = false;     // +0x48
    bool power_sounds_ = false;      // +0x4c
    bool d_ = false;                 // +0x50
    bool ss4b_ = false;              // +0x54
    bool ss7_ = false;               // +0x60
    bool warned_ = false;            // +0x64
    bool ss7a_ = false;              // +0x68
    bool ss7c_ = false;              // +0x6c
    bool expired_ = false;           // +0x70
    std::array<C2Door, 2> doors_{};  // +0x27c Tor A, +0x280 Tor B
    game::units::UnitId bishop_ = game::units::kNoUnit;
    game::units::UnitId power_man_ = game::units::kNoUnit;  // +0x1f0
    game::units::UnitId activator_ = game::units::kNoUnit;  // +0x1ec
};

}  // namespace restta::mission::scripts
