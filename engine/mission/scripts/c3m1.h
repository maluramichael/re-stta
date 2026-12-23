// Missionsskript C3M1 (Klasse 22, table_entry_set_16_4d3720 0x4d3720: Handler entry_16_message_4d3790 0x4d3790, Daten
// 0x380 Byte). Paket w9-skripte-c3.
//
// Gelesen am Decompilat und an der Disassembly (Nvidia-Stand):
//   0x4d3790 entry_16_message_4d3790        Nachrichten 1 Create, 2 Destroy, 6 Zeitgeber in ms, 8 je Bild, 0x913
//   Knoten,
//                                           0x914, 0x915 (ohne Wirkung), 0x918 Wanzenloch zerstört, 0x91a Terraner tot,
//                                           0x930 Nova-Bombe, 0x935, 0x939, 0x93a Beginn, 0x93b Intro fertig, 0x93d
//                                           Sergeant da, 0x940 Sergeant spricht, 0xc13 Sequenz zu Ende
//   0x4d4170 fn_4d4170                      Zustände 1 bis 12 (Feld +0x18)
//   0x4d4b00 phase_enter_set_timer_4d4b00   Zustandswechsel, Verzögerung aus 0x575bd4, Bits aus 0x575c08, Zieltext
//   0x4d4b70 mission_state_reset_4d4b70     Zeitgeber: verzögerter Wechsel bzw. Niederlage
//   0x4d40d0 count_units_set_30_4d40d0      Mitglieder des Strike-Teams im Feld (0 -> Bit 0x80)
//   0x4d4e70 markers_reached_by_units_4d4e70 Erkennungsmarken der Zombies einsammeln (3 m)
//   0x4d4c90 c3m1_activate_zombies_4d4c90   Zombies wecken (Typen 135 bis 138)
//   0x4d4d00 toggle_flash_entries_4d4d00    Marken auf der Taktikkarte blinken (Zustand 9)
//   0x4d48f0 computer_spawn_markers_4d48f0  nach der Sprengung: erstes Wanzenloch im Modus 2 (0x342, 0x344)
//   0x50aa70 c3m1_ss1_on_message_50aa70     Sequenzobjekt SSC3M1SS1 (Intro): am Ende 0x93b
//   0x50ad10 c3m1_ss2_on_message_50ad10     Sequenzobjekt SSC3M1SS2 (Peatree): "Talk" schickt 0x940; beim Ende legt es
//                                           Sergeant Peatree im Strike-Team an (fn_4f2740(0x7a, 0x70, 3)) und schickt
//                                           0x93d mit seiner Kennung
//
// Zielkette (Zustand +0x18; Zieltext Locale-Zeile 0x330 + Zustand, nur bei Wechsel ohne Verzögerung):
//   Zustand | wartet auf                          | Auslöser (GameEvent)                  | danach
//   1       | -                                   | Create                                | Sequenz Intro, 2
//   2       | Intro fertig                        | SequenceEnded Intro (0xc13, 0x93b)    | 3 (1 s)
//   3       | Nova-Bombe höchstens 30 m von SS1   | NovaBomb gezündet (0x930)             | Sprengung, Tor, 4 (1 s)
//   4       | erstes Wanzenloch zerstört          | UnitKilled Typ 34 (0x918)             | 5 (4 s)
//   5       | -                                   |                                       | Dialog 0, 6 (22 s)
//   6       | Mensch betritt SgtPea               | node:SgtPea (0x913)                   | Sequenz Peatree, 7 (1 s)
//   7       | Sergeant da                         | Ende der Sequenz (0x93d)              | 8 (20 s)
//   8       | -                                   |                                       | 9
//   9       | alle Marken eingesammelt            | Einheit höchstens 3 m (je Tick)       | Dialog 3, 10
//   10      | -                                   |                                       | Rückholzone aktiv, 11
//   11      | niemand mehr im Feld                | UnitRetrieved (Zone zum Betreten)     | Musik 8, 12
//   12      | -                                   |                                       | 0x924 mit 1: Sieg
// Niederlagen: Sergeant Peatree tot (0x91a, Grund Locale 0x330), Nova-Bombe weiter als 30 m von SS1 (Grund 0x33f),
// niemand mehr im Feld (außerhalb von Zustand 12) nach 10 s; Tod des Leutnants beendet die Missionssteuerung selbst.
// Eine Nova-Bombe vor dem Ende des Intros wirkt nicht (Bit 1 fehlt).
//
// Schnittstelle (13.27): SequenceStart/SequenceEnded, SequenceMessage 0x93b, 0x93d, 0x940 (falls der Abspieler die
// Klassen SSC3M1SS1 und SSC3M1SS2 kennt; sonst gelten die Ersatzwege am Ende der Sequenz), RetrievalZone,
// UnitRetrieved, UnitKilled; eingehend NovaBomb mit b = gezündet (game/nova_bomb.h: 5 s nach dem Legen, C3M1 hat keinen
// Fall für 0x1c13). Ausgehend BugholeControl (Loch mit Datei-id 2) und die Marken unten.
//
// Nicht nachgebildet: 0x935 und 0x939 (Test- bzw. Schummelnachrichten), Effektbilder (Rauch, Leuchtkörper,
// c3m1_create_flares_4d5290), 0x161d an 0x5b7ef0 beim Beginn, HUD-Schalter in Create.
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>
#include <vector>

namespace restta::mission::scripts {

// Tabellen der Exe (c3m1_table.cpp)

inline constexpr int kC3m1DialogueCount = 4;
// 0: Zustand 5 (0x575c40), 1: "Talk" der Sequenz Peatree (0x575c58), 2: SS3 (0x575c70), 3: alle Marken (0x575c88).
std::span<const ChapterDialogue> c3m1_dialogues();

enum C3m1SequenceId : int { kC3m1SeqIntro = 0, kC3m1SeqPeatree = 1 };
inline constexpr int kC3m1SequenceCount = 2;
std::span<const ChapterSequence> c3m1_sequences();

inline constexpr int kC3m1StateCount = 13;

struct C3m1Values {
    std::array<int, kC3m1StateCount> state_delay_ms{};   // 0x575bd4
    std::array<uint32_t, kC3m1StateCount> state_bits{};  // 0x575c08
    int objective_base{};                                // 0x32f (locale_get_string_offset: Zeile 0x330 + Zustand)
    int tags_before_line{};                              // 0x33d
    int tags_after_line{};                               // 0x33e
    int sergeant_dead_line{};                            // 0x330
    int wrong_blast_line{};                              // 0x33f
    float blast_radius{};                                // 0x55c3bc 30 m um SS1
    float tag_radius{};                                  // 0x55c340 3 m
    float tag_icon_height{};                             // 0x55c358 2 m
    int fail_ms{};                                       // 0x2710 (niemand mehr im Feld)
    int zombie_first{};                                  // 0x87 ST_UNIT_TYPE_TERRAN_ZOMBIE_ACTIVE
    int zombie_last{};                                   // 0x8a ST_UNIT_TYPE_TERRAN_ZOMBIE_FEM
    int bughole_type{};                                  // 0x22 ST_UNIT_TYPE_PE_BUGHOLE
    int sergeant_type{};                                 // 0x7a ST_UNIT_TYPE_TERRAN_MI_0 (fn_4f2740)
    int level_music{};                                   // Leveltabelle 0x596478 Eintrag 17 +0x74
    int victory_music{};                                 // 8 (sound_stream_close_then_play_8_4f2350)
    int blast_effect{};                                  // 700 (sound_play_slot_plain_4f4870 an Blast)
    vec3 gate_point;                                     // (937, 81, 15): Suche nach "Horizontal Gate" und "Building"
};
const C3m1Values& c3m1_values();

inline constexpr std::string_view kC3m1NodeHill = "Hill";        // 0x575ce4
inline constexpr std::string_view kC3m1NodeBlast = "Blast";      // 0x575ccc
inline constexpr std::string_view kC3m1NodeSs1 = "SS1";          // 0x5690b8
inline constexpr std::string_view kC3m1NodeSs3 = "SS3";          // 0x56dd80
inline constexpr std::string_view kC3m1NodeSergeant = "SgtPea";  // 0x575cc4
inline constexpr std::string_view kC3m1NodeRZone = "RZone";      // 0x56ddcc
// Bezeichner der Einheit von Sergeant Peatree (Anzeigename setzt die Engine, 13.10).
inline constexpr std::string_view kC3m1Sergeant = "SgtPeatree";

// Marken (ScriptSignal)

// Ausgehend: Objekt der Karte zeigen bzw. verbergen (Flag 4 am nächsten Objekt mit dem Namen): a = 0 "Horizontal Gate",
// 1 "Building"; b = 1 verbergen, 0 zeigen; pos = Suchpunkt.
inline constexpr std::string_view kSignalC3m1Object = "c3m1_object";
// Sprengung an Blast (Explosionen, Rauch; 0x637): pos.
inline constexpr std::string_view kSignalC3m1Blast = "c3m1_blast";
// Zombie geweckt (0x225, 0x228): unit.
inline constexpr std::string_view kSignalC3m1ZombieActive = "c3m1_zombie_active";
// Symbole: a = C3m1Marker (ab kC3m1MarkerTag je Erkennungsmarke), b = 1 zeigen, 0 entfernen, 2 hervorheben; pos.
inline constexpr std::string_view kSignalC3m1Marker = "c3m1_marker";
enum C3m1Marker : int32_t {
    kC3m1MarkerBlast = 0,     // world_icon_add_4948e0 Art 1 an Blast
    kC3m1MarkerSergeant = 1,  // Art 2 und Eintrag der Taktikkarte an SgtPea
    kC3m1MarkerFlash = 2,     // Blinken: Marke der Taktikkarte an Zombie (unit) bzw. Erkennungsmarke (0x4d4d00)
    kC3m1MarkerTag = 10,      // Art 6 am Ort eines getöteten Zombies
};
// Blinken der Zombies und Marken auf der Taktikkarte (Zustand 9): a = 1 an, 0 aus.
inline constexpr std::string_view kSignalC3m1Flash = "c3m1_flash";

// Bits +0x28 (aus 0x575c08 je Zustand, dazu zur Laufzeit).
enum C3m1StateBit : uint32_t {
    kC3m1Waiting = 0x1,    // verzögerter Wechsel läuft
    kC3m1Ss3Said = 0x100,  // Dialog an SS3 gespielt
    kC3m1SergeantDead = 0x200,
};
// Bits +0x2c.
enum C3m1Bit : uint32_t {
    kC3m1BitIntroDone = 0x1,
    kC3m1BitBlown = 0x2,
    kC3m1BitBughole = 0x4,
    kC3m1BitSergeantNode = 0x10,
    kC3m1BitSergeantHere = 0x20,
    kC3m1BitTagsDone = 0x40,
    kC3m1BitTeamGone = 0x80,
};

class C3m1Script final : public ChapterScript {
public:
    struct Tag {
        vec3 pos;
        bool collected = false;
    };

    std::string_view name() const override { return "C3M1"; }

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t state_bits() const { return state_bits_; }
    uint32_t bits() const { return bits_; }
    game::units::UnitId sergeant() const { return sergeant_; }
    int zombies_open() const { return zombies_open_; }
    const std::vector<Tag>& tags() const { return tags_; }
    bool flashing() const { return flash_on_; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c3m1_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c3m1_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    void on_frame(ScriptHost& host, double seconds) override;
    std::string state_lines() const override;

    void on_blast(ScriptHost& host, vec3 where);
    void on_intro_end(ScriptHost& host);
    void on_peatree_end(ScriptHost& host);
    void sergeant_joins(ScriptHost& host, game::units::UnitId unit);
    void sergeant_talks(ScriptHost& host);

    void run_states(ScriptHost& host);
    bool step(ScriptHost& host);              // fn_4d4170, true: gleich noch einmal
    bool step_opening(ScriptHost& host);      // states 1 to 4: intro, blast, bughole
    bool step_sergeant(ScriptHost& host);     // states 5 to 8: Sergeant Peatree
    bool step_closing(ScriptHost& host);      // states 9 to 12: tags, retrieval, victory
    void enter(ScriptHost& host, int state);  // 0x4d4b00
    void count_team(ScriptHost& host);        // 0x4d40d0
    void collect_tags(ScriptHost& host);      // 0x4d4e70
    void toggle_flash(ScriptHost& host);      // 0x4d4d00
    static void blow_up(ScriptHost& host);    // Zustand 3

    int state_ = 0;            // +0x18
    int next_state_ = 0;       // +0x1c
    double phase_left_ = 0.0;  // +0x24 Zeitgeber des verzögerten Wechsels
    uint32_t state_bits_ = 0;  // +0x28
    uint32_t bits_ = 0;        // +0x2c
    int team_ = -1;            // +0x30
    bool failing_ = false;     // +0x74 Zeitgeber "niemand mehr im Feld"
    double fail_left_ = 0.0;
    double flash_time_ = 0.0;                              // +0x78
    float flash_interval_ = 0.0f;                          // +0x198
    bool flash_on_ = false;                                // +0x204
    game::units::UnitId sergeant_ = game::units::kNoUnit;  // +0x180
    game::units::UnitId trigger_ = game::units::kNoUnit;   // +0x184 Einheit an SgtPea
    int zombies_open_ = 0;                                 // +0x194
    std::vector<Tag> tags_;                                // +0x20c bis +0x34c
    bool talked_ = false;                                  // Dialog der Sequenz Peatree schon gespielt
};

}  // namespace restta::mission::scripts
