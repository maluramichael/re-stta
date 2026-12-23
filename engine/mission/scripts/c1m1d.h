// Missionsskript C1M1D, Training "Formations Drill" (Klasse 8, table_entry_init_id08_4eb1b0 0x4eb1b0: Handler
// c1m1d_mission_handler_4eb210 0x4eb210, Daten 0x74 Byte; docs/engine/ki-missionen.md 3.5 und 6 P11). Paket
// w7-skripte-training, seit w8-training auf die gemeinsamen Ereignisse umgestellt (Entscheidung 13.27).
//
// Eigene Zustandsmaschine mit den Feldern des Originals unter eigenen Namen (Offsets im Kommentar). Gelesen über Ghidra
// (Decompilat und Disassembly, Projekt des Community-Patches nur lesend) und an den Zeichenketten der Exe:
//   0x4eb210 c1m1d_mission_handler_4eb210  Nachrichten 1 Create, 2 Destroy, 8 je Bild, 0x10 Zeichnen (Rahmen des
//                                          Zielfelds), 0x913 (ohne Wirkung), 0x915 Landung, 0x91a Terraner tot, 0x927
//                                          Terraner wach, 0x931 Kamerafahrt zu Ende, 0x939 Resurrect, 0xc13, 0x1413,
//                                          0x1717 Sprechkopf zu Ende
//   0x4eb8a0 c1m1d_update_4eb8a0           Zustände 0 bis 10 (Feld +0x44)
//   0x4ebe00 c1m1d_begin_mission_4ebe00    Trupps aufstellen, Sonderfiguren, Reid, feste Kamera, Zieltext
//   0x4ebe80 c1m1d_event_4ebe80            Ereignisse (ein Bit je Dialog SS1 bis SS17, Sieg)
//   0x4ec690 c1m1d_deploy_squads_4ec690    Plätze 0 bis 5 nach 0x57c0a8, 6 bis 11 nach 0x57c0b8, Blick (0, -1, 0),
//   gewählt 0x4ec460 collect_state_aa_ad_units_4ec460  drei Sonderfiguren (+0x60): Platz 6, dann Träger der Waffen 0xaa
//   bis 0xad 0x4ec850 group_flag_800000_consistent_4ec850  Trupp n genau gewählt (Flag 0x800000 = gewählt, vermutet)
//   0x4ec550 three_units_flag_800000_4ec550 genau die drei Sonderfiguren gewählt
//   0x4ec5f0 three_units_in_rect_4ec5f0    die drei Sonderfiguren im Zielfeld 0x57c0c8 bis 0x57c0e0
//   0x4ec8c0 c1m1d_stage_advance_4ec8c0    Fehlversuch (SS15, SS16, SS17), Übung wiederholen
//   0x4ec9d0 advance_state_44_4ec9d0       nächste Übung
//   0x4ecb50 clear_state_bits_4ecb50       Resurrect (Übung +0x48 wiederholen)
//   0x4ecbd0 c1m1d_halt_mission_4ecbd0, 0x4ecb20 c1m1d_enable_major_reid_4ecb20, 0x4ec3b0/0x4ec3e0 Reid.
//
// Zielkette (Zustand +0x44; jede Übung: nach 2 s Anweisung, deren Ende startet die Prüfzeit (Bit 0x200000), Bedingung
// erfüllt (Bit 0x400000) innerhalb von 12 s (Übung 8: 30 s) spielt das Lob, dessen Ende schaltet weiter; Zeit um:
// Fehlversuch c1m1d_stage_advance_4ec8c0, nach drei Fehlversuchen SS17, dessen Ende 0x924 mit 2):
//   Zustand  Anweisung  Bedingung (Trupp 1 = Plätze 0..5, Trupp 2 = 6..11)        Lob   nächster Zustand
//   0        -          erstes Bild: Aufstellen, Kamera, Zieltext 0x283 + 1 + 1    -     1
//   1        SS1 nach 1 s, dessen Ende                                           -     2
//   2        SS2        Trupp 1 genau gewählt                                    SS3   3
//   3        SS4        Trupp 1 gewählt und Formation Spearhead (HUD-Bit 8)       SS5   4
//   4        SS6        Trupp 2 genau gewählt                                    SS3   5
//   5        SS7        Trupp 2 gewählt und Formation ArrowHead (HUD-Bit 1)       SS8   6
//   6, 7     SS9        Trupp 1 mit ArrowHead ("Squad1 set") und Trupp 2 mit     SS10  8
//                       Spearhead ("Squad2 set")
//   8        SS11       die drei Sonderfiguren im Zielfeld (30 s)                SS3   9
//   9        SS12       genau die drei Sonderfiguren gewählt, als Trupp 7         SS5   10
//                       gespeichert (HUD-Bit 0x4000, "Group 7 stored")
//   10       SS13       genau die drei gewählt und Formation ExtendedLine (4)    SS14  Ende SS14: "C1M1D: Mission
//                                                                                     completed", 0x924 mit 1 (Won)
//
// HUD-Bits (owner_flags3060_test_4ae2e0, owner_flags3060_take_4ae310, Feld +0x3060 des HUD fn_4a73d0): Knopf form_n und
// Taste F1 bis F8 setzen Bit n - 1 ("Form%d pressed" 0x56c6e8 L_4a882b, "Set formation[%d]" 0x56c81c L_4a8030), Alt+n
// "Group %d stored" (0x56c8b0, L_4a7a91) setzt Bit n + 7. In der Engine meldet das HUD das als GameEvent HudState
// (a = Bitmaske wie +0x3060, Entscheidung 13.27). Das Skript führt die Bits selbst wie +0x3060: jedes HudState setzt
// seine Bits dazu (owner_flags3060_test_4ae2e0 prüft, owner_flags3060_take_4ae310 löscht nur die Kopie des Skripts).
// Erwartung an das HUD: ein HudState je Druck von form_n bzw. Alt+n, auch wenn sich die Maske des HUD dabei nicht
// ändert. Im Original ist das jeder Druck nach einem take (das Feld steht dann auf 0), z.B. ArrowHead für Trupp 1 in
// Übung 6, nachdem Übung 5 ArrowHead schon für Trupp 2 verlangt hat.
//
// Abbildung auf die Engine: 0x91a UnitKilled (Partei Human), 0x927 UnitAwake, 0x931 ScriptSignal "camera", 0x1717
// DialogueFinished, 0x915 DropshipLanded (nur Logzeile "C1M1D: Dropship landed" 0x57c6c0, nur die erste Landung des
// Strike-Teams, 13.27 c), 0xc13 SequenceEnded (nur Logzeile 0x57c604), +0x3060 HudState, 0x939 ScriptSignal
// kSignalC1m1dMessage mit a = 0x939 (keine eigene Art, 13.27 d). Gewählt (Flag 0x800000) = UnitSelected, Trupps über
// mission::strike_team_place. Nachricht 0x24b (Ziel und Blick) an die Soldaten als Befehl Move des Skripts
// (apply_command, from_player = false). Ohne Gegenstück: 0x10 (Rahmen des Zielfelds blinkt in Zustand 8, Zeichnen
// über die Renderer-Tabelle +0xd4), 0x1413, Ladegruppe 0x20000000 und HUD-Schalter in Create (Engine),
// set_input_locked_52cfe0, node_acquire_491fa0 (+0x70).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace restta::mission::scripts {

// Tabellen der Exe (c1m1d_table.cpp)

// Sprechkopf-Dialog: STTH_DEF ab 0x57bf10 (17 Einträge zu 24 Byte, SS1 bis SS17 in Reihenfolge der Logzeilen
// "C1M1D: Play SSn dialogue").
struct C1m1dDialogue {
    int number = 0;
    uint32_t address = 0;
    DialogueDef def;
};
inline constexpr int kC1m1dDialogueCount = 17;
std::span<const C1m1dDialogue> c1m1d_dialogues();
const C1m1dDialogue* c1m1d_dialogue(int number);  // nullptr ohne

struct C1m1dValues {
    double first_dialog_seconds{};  // 0x55c30c 1.0: Zustand 1 spielt SS1
    double instruction_seconds{};   // 0x55c358 2.0: Anweisung einer Übung nach dieser Zeit
    double dialog_clear_seconds{};  // 0x55c358 2.0: Ende eines Dialogs + diese Zeit löscht Bits 0 und 1
    double exam_seconds{};          // 0x55c3f0 12.0: Prüfzeit der Übungen
    double rect_exam_seconds{};     // 0x55c3bc 30.0: Prüfzeit der Übung 8 (Zielfeld)
    vec3 squad1_start;              // 0x57c0a8
    vec3 squad2_start;              // 0x57c0b8
    vec3 deploy_facing;             // (0, -1, 0) im Code von 0x4ec690
    float spacing_x{};              // 0x55c410 1.75: x -= Radius * 1.75 je Soldat
    float spacing_y{};              // 0x55c6e8 2.25: nach dem ersten Soldaten y += Radius * 2.25
    vec3 rect_min;                  // 0x57c0c8 (Ecke des Zielfelds, auch Rahmen in 0x4eca50)
    vec3 rect_max;                  // 0x57c0e0
    vec3 camera_eye;                // 0x57c0f8
    vec4 camera_rotation;           // 0x57c108 (x, y, z, w; Create normiert über vec4_normalize_53cd80)
    double camera_seconds{};        // 0x3f800000 im Code von 0x4ebe00
    int objective_base{};           // 0x283: Zieltext locale_get_string_offset(0x283, Zustand)
    int missile_first{};            // 0xaa: Waffentypen der Sonderfiguren 0xaa bis 0xad (0x4ec460)
    int missile_last{};             // 0xad
    int squad_size{};               // 6 Plätze je Trupp (0x4ec690, 0x4ec850)
    int special_slot{};             // 6: erste Sonderfigur ist Platz 6 (0x4ec460, Offset 0x20c)
    uint32_t hud_arrowhead{};       // 1 (form_1, TPL_ArrowHead)
    uint32_t hud_extended_line{};   // 4 (form_3, TPL_ExtendedLine)
    uint32_t hud_spearhead{};       // 8 (form_4, TPL_Spearhead)
    uint32_t hud_group7{};          // 0x4000 ("Group 7 stored")
    uint32_t sound_group{};         // 0x20000000 (Create, Engine-Seite)
};
const C1m1dValues& c1m1d_values();

// Marken für ScriptSignal (Text)

// Eingehend: Nachricht des Originals ohne eigene Art (13.27 d), a = Nummer (0x939 Resurrect).
inline constexpr std::string_view kSignalC1m1dMessage = "c1m1d_message";

// Bits des Datenblocks (+0x00)

enum C1m1dBit : uint32_t {
    kC1m1dBitDialogBusy = 0x1,
    kC1m1dBitDialogEnded = 0x2,
    kC1m1dBitSs1 = 0x4,
    kC1m1dBitSs2 = 0x8,
    kC1m1dBitSs3 = 0x10,
    kC1m1dBitSs4 = 0x20,
    kC1m1dBitSs5 = 0x40,
    kC1m1dBitSs6 = 0x80,
    kC1m1dBitSs7 = 0x100,
    kC1m1dBitSs8 = 0x200,
    kC1m1dBitSs9 = 0x400,
    kC1m1dBitSs10 = 0x800,
    kC1m1dBitSs11 = 0x1000,
    kC1m1dBitSs12 = 0x2000,
    kC1m1dBitSs13 = 0x4000,
    kC1m1dBitSs14 = 0x8000,
    kC1m1dBitSs15 = 0x10000,
    kC1m1dBitSs16 = 0x20000,
    kC1m1dBitSs17 = 0x40000,
    kC1m1dBitSquad1Set = 0x80000,
    kC1m1dBitSquad2Set = 0x100000,
    kC1m1dBitExam = 0x200000,       // Prüfzeit läuft (Ende der Anweisung)
    kC1m1dBitCondition = 0x400000,  // Bedingung erfüllt
    kC1m1dBitCompleted = 0x10000000,
    kC1m1dBitFail = 0x20000000,  // im nächsten Bild 0x924 mit 2
};

class C1m1dScript final : public MissionScript {
public:
    std::string_view name() const override { return "C1M1D"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    uint32_t hud_bits() const { return hud_bits_; }
    int fail_count() const { return fail_count_; }
    game::units::UnitId reid() const { return reid_; }
    const std::array<game::units::UnitId, 3>& specials() const { return specials_; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);
    void on_frame(ScriptHost& host, double seconds);

    void update(ScriptHost& host);                                          // 0x4eb8a0
    void squad_formation(ScriptHost& host, int squad, uint32_t formation);  // 0x4eb8a0 states 3, 5
    void specials_formation(ScriptHost& host, uint32_t mask);               // 0x4eb8a0 states 9, 10
    void both_formations(ScriptHost& host);                                 // 0x4eb8a0 states 6, 7
    void trigger(ScriptHost& host, uint32_t ev);                            // 0x4ebe80
    void begin_mission(ScriptHost& host);                                   // 0x4ebe00
    void deploy_squads(ScriptHost& host);                                   // 0x4ec690
    void collect_specials(ScriptHost& host);                                // 0x4ec460
    void fail_step(ScriptHost& host);                                       // 0x4ec8c0
    void advance(ScriptHost& host);                                         // 0x4ec9d0
    void resurrect(ScriptHost& host);                                       // 0x4ecb50
    void halt_mission(ScriptHost& host);                                    // 0x4ecbd0
    void exam_started();                                                    // Ende einer Anweisung: Prüfzeit läuft
    // Gemeinsamer Ablauf der Übungen 2 bis 10: Anweisung nach 2 s, Prüfzeit, Lob oder Fehlversuch. false, solange die
    // Anweisung noch nicht gespielt ist.
    bool exam(ScriptHost& host, uint32_t instruction, uint32_t praise, double limit);
    static bool squad_selected(ScriptHost& host, int squad);           // 0x4ec850
    bool specials_selected(ScriptHost& host) const;                    // 0x4ec550
    bool specials_in_rect(ScriptHost& host) const;                     // 0x4ec5f0
    bool hud(uint32_t mask) const { return (hud_bits_ & mask) != 0; }  // owner_flags3060_test_4ae2e0
    void take_hud() { hud_bits_ = 0; }                                 // owner_flags3060_take_4ae310
    void play(ScriptHost& host, int number);                           // set_flag1_send_1713_4e8340
    void show_objective(ScriptHost& host, int n) const;
    void condition(bool ok);  // Bit 0x400000 setzen bzw. löschen

    // Datenblock (0x74 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;                                // +0x00
    vec3 rzone_;                                       // +0x2c..+0x34 Lage des Knotens "RZone"
    double timer_ = 0.0f;                              // +0x3c Zeit seit dem letzten Ereignis
    int state_ = 0;                                    // +0x44
    int halted_state_ = 0;                             // +0x48 (c1m1d_halt_mission_4ecbd0, Resurrect)
    double dialog_timer_ = 0.0f;                       // +0x54
    game::units::UnitId reid_ = game::units::kNoUnit;  // +0x5c Major Reid
    std::array<game::units::UnitId, 3> specials_{};    // +0x60..+0x68 Sonderfiguren
    int fail_count_ = 0;                               // +0x6c
    uint32_t hud_bits_ = 0;                            // HUD +0x3060 (owner_flags3060), Kopie aus HudState
    bool landed_ = false;                              // erste Landung gemeldet (0x915, 13.27 c)

    uint32_t serial_ = 0x40000000u;  // eigene Befehlsnummern (apply_command), getrennt von denen des HUD
    uint64_t cursor_ = 0;
    bool created_ = false;
};

// Die Fabrik make_c1m1d steht in mission/scripts/scripts.h.

}  // namespace restta::mission::scripts
