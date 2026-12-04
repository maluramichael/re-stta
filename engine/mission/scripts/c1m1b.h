// Missionsskript C1M1B, Training "Weapon Proficiency" (Klasse 6, table_entry_init_id06_4e8d90 0x4e8d90: Handler
// entry_6_message_4e8df0 0x4e8df0, Daten 0x224 Byte; docs/engine/ki-missionen.md 3.5 und 6 P12). Paket
// w7-skripte-training, seit w8-training auf die gemeinsamen Ereignisse umgestellt (Entscheidung 13.27).
//
// Das Original ist eine Nachrichtenfunktion mit einem Datenblock; hier eine eigene Zustandsmaschine mit denselben
// Feldern unter eigenen Namen (Offsets im Kommentar). Gelesen über Ghidra (Decompilat und Disassembly, Projekt des
// Community-Patches nur lesend) und an den Zeichenketten der Exe:
//   0x4e8df0 entry_6_message_4e8df0        Nachrichten 1 Create, 2 Destroy, 6 Zeitgeber 6000 ms, 8 je Bild, 0x23e
//                                          Klappziel zerstört, 0x913 Knoten betreten, 0x91a Terraner tot, 0x927
//                                          Terraner wach, 0x929 Zeitgeber der Taktikkarte abgelaufen, 0x932 falsche
//                                          Waffe am Klappziel, 0x939 Resurrect, 0x93b Beginn (SS1 und Zeitgeber),
//                                          0xc13, 0x1016, 0x1413, 0x1717 Sprechkopf zu Ende
//   0x4e9760 c1m1b_launch_v_start_4e9760   Landung "launch_v" am Knoten "LZ" mit Blick (1, 0, 0), Zustand 1,
//                                          Zieltext 0x273, Merker löschen, 0x93b an sich selbst
//   0x4e9810 c1m1b_state_step_4e9810       Zustände 0 bis 4 (Feld +0xc4, Sprungtabelle 0x4e991c)
//   0x4e9930 c1m1b_mission_completed_4e9930 "C1M1B: Mission completed", 0x924 mit 1, Zustand 3
//   0x4e9980 set_flag1_send_1713_4e9980    Sprechkopf (0x1713 an 0x5b82c8), Bit 0
//   0x4e99a0 computer_types_2a_2c_collect_4e99a0  Symbole der Taktikkarte an allen Klappzielen (Typen 0x2c, 0x2a,
//                                          0x2b, list_entry_add_4f9b40 Art 0xe)
//
// Zielkette (Zustand +0xc4):
//   Zustand  wartet auf                                  Auslöser                         nächster Zustand
//   0        erstes Bild                                 Nachricht 8                      1 (Landung, SS1, Zeitgeber 600 s)
//   1        alle Klappziele zerstört                    Tod der Typen 0x2a, 0x2b, 0x2c   2 (SS12, Symbol am Knoten LZ)
//            Restzeit <= 450, 300, 150 s                 Zeitgeber                        1 (SS3, SS4, SS5, je einmal)
//            Ende SS1 + 6 s                              Zeitgeber 6000 ms (Nachricht 6) 1 (Zieltext 0x270, SS2)
//            falsche Waffe (Gewehr / Rakete)             0x932                            1 (Zieltext 0x271 + SS10 bzw.
//                                                                                          0x272 + SS11, je einmal)
//            Knoten SS13                                 0x913                            1 (SS13, einmal)
//   2        eine Einheit am Knoten LZ                   0x913                            2 (SS6), dessen Ende Bit 0x80
//            Bit 0x80                                    Nachricht 8                      3 "C1M1B: Mission completed",
//                                                                                          0x924 mit 1 (Won)
//   1, 2     Zeitgeber der Taktikkarte abgelaufen        0x929                            SS7 (SS8, SS9 nach Neustarts),
//                                                                                          dessen Ende Zustand 4
//   4        nächstes Bild                               Nachricht 8                      3, Ergebnistext 0x276, 0x924 mit
//                                                                                          2 (Lost)
//
// Abbildung auf die Engine (Ereignisse aus der EventQueue statt Nachrichten):
//   0x23e  UnitKilled einer Einheit mit Typ 0x2a, 0x2b oder 0x2c (Klappziele, game/weapons.cpp: "0x23e an die Mission =
//          UnitKilled")
//   0x913  ScriptSignal "node:<Notiz>" (MissionController) einer lebenden Einheit der Partei Human
//   0x91a  UnitKilled einer Einheit der Partei Human (nur Logzeile)
//   0x927  UnitAwake (nur Logzeile)
//   0x929  eigener Zähler: Die Taktikkarte (TACTMAP 0x5b7efc, set_view_params_4f9ce0 setzt +0x14b0/+0x14b8 = 600.0) gibt
//          es in der Engine noch nicht. Das Skript zählt die 600 s selbst ab 0x93b; die Restzeit liest das Original
//          über sound_get_volume_4f9dd0 (Nachricht 0xb21 an die Taktikkarte; der Name ist irreführend, vermutet die
//          Restzeit). Das Skript meldet den Start als Marke kSignalC1m1bTimer, damit HUD bzw. Taktikkarte ihn zeigen
//          können.
//   0x932  ScriptSignal "poptarget.wrong_weapon" (game::kSignalPopWrongWeapon, b = Waffentyp)
//   0x939  ScriptSignal kSignalC1m1bMessage mit a = 0x939 (Resurrect; keine eigene Art, 13.27 d)
//   0xc13  SequenceEnded (nur Logzeile "C1M1B: Scripted Sequence Dying ..." 0x57b844; C1M1B startet selbst keine
//          Sequenz)
//   0x1717 DialogueFinished (a = SS-Nummer)
// Ergebnistext der Niederlage (set_string_copy_4f25b0 mit Zeile 0x276) über ScriptHost::set_result_text, nicht mehr als
// Marke "c1m1b_result_text". Landung über die gemeinsame Marke launch_v (kSignalLaunch, kein Präfix je Level, setzt
// MissionSystems::bridge_signals um); 0x915 wertet C1M1B nicht aus (keine Verzweigung in 0x4e8df0).
// Ohne Gegenstück und darum nicht nachgebildet: 0x1413 "Sound finished" (nur Logzeile); 0x1016 mit Bit 0x200 (Neustart über die Blende input_dispatch_1014_p4_404210): kein Weg im Skript setzt
// Bit 0x200, der Pfad ist tot. Die Ladegruppe der Effekte 0x8000000 (sound_table_597c80_by_mask_4f4550 in Create) und
// die HUD-Schalter (owner_flag80000_set_4ae340 mit 1, owner_flag28_bit7/bit8 und 0x737 bis 0x739 mit 0) gehören der
// Engine (app/mission_systems.cpp mission_sound_group, HUD).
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
#include <vector>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c1m1b_table.cpp)

// Sprechkopf-Dialog: STTH_DEF ab 0x57b4a0 (13 Einträge zu 24 Byte, SS1 bis SS13 in Reihenfolge der Logzeilen
// "C1M1B: End dialog C1M1B_Dialogue_SSn ()" 0x57b818 bis 0x57b608).
struct C1m1bDialogue {
    int number = 0;        // SS-Nummer
    uint32_t address = 0;  // Lage des STTH_DEF in der Exe
    DialogueDef def;
};
inline constexpr int kC1m1bDialogueCount = 13;
std::span<const C1m1bDialogue> c1m1b_dialogues();
const C1m1bDialogue* c1m1b_dialogue(int number);  // nullptr ohne

// Einzelwerte mit Quellenadresse (Datentest gegen die Exe).
struct C1m1bValues {
    float timer_seconds;      // 0x44160000 (600.0) im Code von 0x4e8df0, Nachricht 0x93b (set_view_params_4f9ce0)
    double warn_seconds[3];   // 0x55c8f8 450.0, 0x55c8f0 300.0, 0x55c8e8 150.0: Restzeit für SS3, SS4, SS5
    int ss2_delay_ms;         // 6000 im Code von 0x4e8df0 (timer_ms_add_e0_537530 am Ende von SS1)
    int popup_blue;           // 0x2a (computer_types_2a_2c_collect_4e99a0, 0x135 in Create)
    int popup_green;          // 0x2b
    int popup_red;            // 0x2c
    int line_launch;          // 0x273 Zieltext nach der Landung (0x4e9760)
    int line_ss2;             // 0x270 Zieltext mit SS2 (Nachricht 6)
    int line_rifle;           // 0x271 Zieltext bei falscher Waffe (Gewehr)
    int line_missile;         // 0x272 Zieltext bei falscher Waffe (Rakete)
    int line_failed;          // 0x276 Ergebnistext der Niederlage (set_string_copy_4f25b0 in 0x4e9810)
    int wrong_light_rifle[2]; // 0xa7, 0xa8 Waffentypen der Nachricht 0x932 (Merker +0x80)
    int wrong_smart_rifle[2]; // 0xbe, 0xbf (Merker +0x84)
    int wrong_missile[2];     // 0x53, 0x54 (Merker +0x88)
    vec3 launch_facing;       // (1, 0, 0) im Code von 0x4e9760 (0x3f800000, 0, 0)
    uint32_t sound_group;     // 0x8000000 (sound_table_597c80_by_mask_4f4550 in Create, Engine-Seite)
};
const C1m1bValues& c1m1b_values();

// Notizen der Knoten (Bezeichner der Exe).
inline constexpr std::string_view kC1m1bNodeLz = "LZ";      // 0x5753e0 (Landung, Rückkehr nach den Klappzielen)
inline constexpr std::string_view kC1m1bNodeSs13 = "SS13";  // 0x574718
inline constexpr std::string_view kC1m1bNodeSs2 = "SS2";    // 0x56ddb8 (wird erkannt und übergangen)

// ---------------------------------------------------------------- Marken für ScriptSignal (Text)

// Ausgehend: Zeitgeber der Taktikkarte gestartet (set_view_params_4f9ce0, send_b28_then_b1e_4f9eb0(1),
// send_b1d_via_5b7efc_4f9d90, send_b23_then_b1f_1_4f9e00), value = Sekunden.
inline constexpr std::string_view kSignalC1m1bTimer = "c1m1b_timer";
// Ausgehend: Symbol der Taktikkarte (list_entry_add_4f9b40 bzw. list_delete_by_key_4f9c20): a = Art (0xe Klappziel,
// 0xf Landepunkt), b = 1 anlegen, 0 löschen, unit (Klappziel), pos.
inline constexpr std::string_view kSignalC1m1bIcon = "c1m1b_icon";
// Eingehend: Nachricht des Originals ohne Engine-Ereignis, a = Nummer (0x939 Resurrect).
inline constexpr std::string_view kSignalC1m1bMessage = "c1m1b_message";

// ---------------------------------------------------------------- Bits des Datenblocks (+0x00)

enum C1m1bBit : uint32_t {
    kC1m1bBitDialog = 0x1,      // set_flag1_send_1713_4e9980 (wird nie gelöscht)
    kC1m1bBitLzReached = 0x80,  // Ende SS6: Zustand 2 meldet den Sieg
    kC1m1bBitRelaunch = 0x100,  // Nachricht 0x1016: Blende und neue Landung (Bit 0x200 setzt niemand)
    kC1m1bBitFadeWait = 0x200,
};

// Zustand +0xc4.
enum C1m1bState : int {
    kC1m1bStateLaunch = 0,
    kC1m1bStateTargets = 1,
    kC1m1bStateReturn = 2,
    kC1m1bStateDone = 3,
    kC1m1bStateFailed = 4,
};

class C1m1bScript final : public MissionScript {
public:
    std::string_view name() const override { return "C1M1B"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    int targets_left() const { return targets_; }
    double timer_left() const { return timer_left_; }
    bool timer_running() const { return timer_running_; }
    int restarts() const { return restarts_; }
    vec3 lz() const { return lz_; }
    const std::vector<game::units::UnitId>& target_icons() const { return target_icons_; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);
    void on_target_killed(ScriptHost& host, game::units::UnitId unit);    // 0x23e
    void on_wrong_weapon(ScriptHost& host, int weapon);                   // 0x932
    void on_timer_expired(ScriptHost& host);                              // 0x929
    void on_restart(ScriptHost& host);                                    // 0x939
    void on_frame(ScriptHost& host, double seconds);                      // 8
    void on_ss2_timer(ScriptHost& host);                                  // 6

    void launch(ScriptHost& host);         // 0x4e9760
    void begin(ScriptHost& host);          // 0x93b
    void step(ScriptHost& host);           // 0x4e9810
    void completed(ScriptHost& host);      // 0x4e9930
    void targets_done(ScriptHost& host);   // Zustand 2, SS12, Symbol am Landepunkt (L_4e9303)
    void play(ScriptHost& host, int number);  // 0x4e9980
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0, float value = 0.0f,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {});

    // Datenblock (0x224 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;                     // +0x00
    bool lz_entered_ = false;               // +0x68 Knoten LZ außerhalb von Zustand 2 (nur Merker)
    std::array<bool, 3> warned_{};          // +0x6c, +0x70, +0x74 SS3, SS4, SS5
    bool ss13_ = false;                     // +0x7c
    std::array<bool, 3> wrong_{};           // +0x80 Leichtgewehr, +0x84 Smart Rifle, +0x88 Rakete
    bool lz_return_ = false;                // +0x8c Knoten LZ in Zustand 2
    vec3 lz_;                               // +0x94..+0x9c Lage des Knotens "LZ"
    vec3 rzone_;                            // +0xac..+0xb4 Lage des Knotens "RZone"
    float timer_ = 0.0f;                    // +0xbc Zeit (Nachricht 8 zählt weiter, Sieg setzt 0)
    bool ss2_pending_ = false;              // +0xc0 Zeitgeber 6000 ms läuft (Nachricht 6)
    double ss2_left_ = 0.0;
    int state_ = kC1m1bStateLaunch;         // +0xc4
    int targets_ = 0;                       // +0xd8 Klappziele übrig
    std::vector<game::units::UnitId> target_icons_;  // +0xdc Symbole, +0x12c Lagen (je bis 20 im Original)
    bool lz_icon_ = false;                  // +0x21c Symbol am Landepunkt
    int restarts_ = 0;                      // +0x220 Zähler der Nachricht 0x939

    // Taktikkarte (TACTMAP +0x14b0): Restzeit, läuft ab 0x93b.
    bool timer_running_ = false;
    double timer_left_ = 0.0;

    uint64_t cursor_ = 0;
    bool created_ = false;
};

// Die Fabrik make_c1m1b steht in mission/scripts/scripts.h.

}  // namespace restta::mission::scripts
