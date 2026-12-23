// Missionsskript C1M1C, Training "Simulate Combat" (Klasse 7, table_entry_init_id07_4e9ab0 0x4e9ab0: Handler
// entry_7_message_4e9b10 0x4e9b10, Daten 0x368 Byte; docs/engine/ki-missionen.md 3.5 und 6 P13). Paket
// w7-skripte-training, seit w8-training auf die gemeinsamen Ereignisse umgestellt (Entscheidung 13.27).
//
// Eigene Zustandsmaschine mit den Feldern des Originals unter eigenen Namen (Offsets im Kommentar). Gelesen über Ghidra
// (Decompilat und Disassembly, Projekt des Community-Patches nur lesend) und an den Zeichenketten der Exe:
//   0x4e9b10 entry_7_message_4e9b10        Nachrichten 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten, 0x918 Wanzenloch
//                                          zerstört, 0x91a Terraner tot, 0x91c Bug tot, 0x91d Bug gefangen, 0x91f Bug
//                                          abgeholt, 0x927 Terraner wach, 0x92c Skriptobjekt, 0x935 Rückholung, 0x939
//                                          Resurrect, 0xc13, 0x1413, 0x1717 Sprechkopf zu Ende
//   0x4ea5d0 mission_update_4ea5d0         Zustände 0, 1, 4, 5 (Feld +0x128)
//   0x4ea910 c1m1c_units_touched_4ea910    Fangspiel: ein Bug (Typ 13 bis 28) näher als 3 m an einem Soldaten
//                                          (Typ 92 bis 142) schickt ihn auf einen Verliererplatz ("loser1" bis
//                                          "loser9"); trifft es die Spielfigur, alle zurück an den Start
//   0x4eaef0 ret_boat_start_4eaef0         Rückholung: alle Soldaten zurück, SS11, nach 10 s das Rückholboot
//   0x4eafd0 deploy_units_from_slots_4eafd0  Resurrect (alle Soldaten an den Start)
//   0x4eae80 computer_units_1c_scale_4eae80  Psycho-Arbeiter (Typ 0x1c) halb so schnell
//   0x4ea8e0 set_flag1000_4ea8e0           Sprechkopf, Bit 0x1000
//   0x4eb130 slot_state_4eb130             Anzeige je Zugplatz: 1 im Spiel, 2 draußen, 4 befreit (HUD 0x4ab0c0)
//
// Zielkette (Zustand +0x128; Bits in +0x00):
//   Zustand  wartet auf                                     Auslöser                        Folge
//   0        erstes Bild                                    Nachricht 8                     Soldaten an den Start
//                                                                                           (Verliererplätze + 35 m in
//                                                                                           x), Kamerafahrt 25 s, 1
//   1        5 s                                            Zeit                            SS1; dessen Ende gibt frei
//   1        erster toter Bug                               0x91c                           SS2
//   1        alle Psycho-Arbeiter tot                       0x91c                           Zieltext 0x27c, Bit
//   0x1000000 1        Bug gefangen                                   0x91d                           SS3, Zieltext
//   0x27a 1        gefangener Bug abgeholt                        0x91f                           SS9, Zieltext 0x27b,
//   Bit 1 1        Wanzenloch zerstört                            0x918                           Bit 0x800000 1 Bits
//   1, 0x800000, 0x1000000                    Nachricht 8                     SS10, Rückholzone offen,
//                                                                                           Zieltext 0x27c, 4
//   1        Rückholung von außen (Herkunft offen)          0x935                           Rückholzone offen, 4
//   4        alle Soldaten an Bord (UnitRetrieved)          Nachricht 8                     SS11, nach 10 s Sequenz des
//                                                                                           Rückholboots, 5
//   5        10 s                                           Zeit                            0x924 mit 1 (Won)
// Niederlagen: Spielfigur berührt (SS7, dessen Ende 0x924 mit 2, Ergebnistext 0x282; beim zweiten Berühren sofort),
// kein Soldat mit Fanggewehr (Typ 186, 187) mehr im Spiel, solange kein Bug abgeholt ist (0x924 mit 2, Text 0x2b0).
// Andere berührte Soldaten: SS4, SS5 oder SS6 (Folge über rand), dann einmal SS8.
//
// Abbildung auf die Engine (nur gemeinsame Ereignisse aus game/events.h, Entscheidung 13.27):
//   0x91a/0x91c/0x918  UnitKilled (Partei Human; Bug Typ 13 bis 28; Wanzenloch Typ 34 ST_UNIT_TYPE_PE_BUGHOLE,
//                      mission/bugholes.cpp "0x918 ... als UnitKilled des Lochs")
//   0x913              ScriptSignal "node:<Notiz>" (MissionController)
//   0x91d              BugCaptured (unit = Bug; Bug-Klasse bug_message_431da0 L_43244b)
//   0x91f              CaptureCollected (unit = Bug; Klasse 0xba des Fangschiffs, entry_ba_message_50de30)
//   0x927              UnitAwake
//   0xc13              SequenceEnded (nur Logzeile "C1M1C: Scripted Sequence Dying ..." 0x57babc)
//   0x1717             DialogueFinished
//   0x935, 0x939       ScriptSignal kSignalC1m1cMessage mit a = Nummer (keine eigene Art, 13.27 d; wer 0x935 schickt,
//                      ist im Nachbau nicht gefunden, C1M1C wertet 0x928 "call retrieval" nicht aus)
// Nachrichten 0x24b und 0x266 an die Soldaten (Ziel mit bzw. ohne Blick) als Befehl Move des Skripts (apply_command,
// from_player = false).
// Rückholung über mission/retrieval.h: Create legt die Zone am Knoten "RZone" an (table_add_entry_4f2a80(Knoten, 1, 0):
// Bit 0x1 des Eintrags, RetrievalZone Create mit b = 0x1), die Rückholung öffnet sie (table_entry_flag4_set_4f2d00,
// missioncont_unlock_rzone_4f3180: Activate und Unlock), Soldaten in der offenen Zone gehen an Bord (Flags
// 0x1000000/0x4000 im Original, in der Engine UnitRetrieved). ret_boat_start_4eaef0 zählt mit
// unit_count_flag_filter_497ba0(Liste, 0x1004000, 0x10000000) die Soldaten im Spiel, die nicht an Bord sind; hier die
// lebenden Soldaten der Zugplätze, die weder draußen (vom Bug berührt) noch an Bord sind. Das Rückholboot ist eine
// Sequenz (C1M1C_ret.SSE über table_instance_new_1f_51ba50, Daten aus scripted_sequence_load_51ad50 in Create) mit
// kSequenceCamera: die Datei hat die Komponente "CAM" mit Befehl 1 1 beim Schlüssel 0 (export/sse/c1m1c/c1m1c_ret.sse,
// Länge 48000 = 10 s bei 4800 je s). Das Kartenobjekt "retBoat" verschwindet dabei (tree_find_by_key_field_ec_54a410:
// Bit 4 an der Instanz, world::kInstanceHidden). Der Sieg kommt 10 s nach dem Start der Sequenz (mission_update_4ea5d0
// Zustand 5), unabhängig von ihrem Ende.
// Gefangene Bugs (vermutet): 0x91c ("kein anderer Psycho-Arbeiter lebt") und das Berühren (0x4ea910) fragen den Bug mit
// 0x21c, ob er außer Gefecht ist (bug_message_431da0 L_432472: Bit 0x4000 von +0x58). Ob ein gefangener Bug dort mit
// 1 antwortet, ist nicht belegt; hier zählen Bugs nach BugCaptured wie tote. Sonst hinge der Sieg an der Reihenfolge:
// wird der letzte andere Arbeiter getötet, bevor das Fangschiff den gefangenen abholt, käme Bit 0x1000000 nie.
// Ohne Gegenstück: 0x92c (table_instance_new_5379f0 Klasse 0xf4), die fünf Objekte +0x348 (Sequenz-Teile,
// 0x4eae20), send_1213_to_5b7ffc_52cf50, prog0_setup_48ec20, dispatch_723_if_marked_4a7270, 0x1413, die
// Ladegruppe 0x10000000 und die HUD-Schalter in Create und bei der Rückholung (owner_flag28_bit7_4adea0, Engine).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Tabellen der Exe (c1m1c_table.cpp)

// Sprechkopf-Dialog: STTH_DEF ab 0x57b9a0 (11 Einträge zu 24 Byte, SS1 bis SS11 in Reihenfolge der Logzeilen
// "C1M1C: End dialog C1M1C_Dialogue_SSn ()" 0x57bce4 bis 0x57bb2c).
struct C1m1cDialogue {
    int number = 0;
    uint32_t address = 0;
    DialogueDef def;
};
inline constexpr int kC1m1cDialogueCount = 11;
std::span<const C1m1cDialogue> c1m1c_dialogues();
const C1m1cDialogue* c1m1c_dialogue(int number);  // nullptr ohne

struct C1m1cValues {
    double first_dialog_seconds{};        // 0x55c344 5.0: Zustand 1 spielt SS1
    double ss8_delay_seconds{};           // 0x55c30c 1.0: SS8 nach dem Ende von SS4/5/6
    double dialog_clear_seconds{};        // 0x55c358 2.0
    float marker_radius{};                // 0x55c358 2.0: Soldat am Symbol eines Ausgeschiedenen befreit ihn
    float touch_radius{};                 // 0x55c340 3.0: Bug berührt Soldat
    float icon_height{};                  // 0x55c358 2.0: Symbol über dem Ausgeschiedenen
    float start_offset_x{};               // 0x55c4d8 35.0: Startplatz = Verliererplatz + 35 m in x
    double retboat_seconds{};             // 0x55c900 10.0: nach SS11 das Rückholboot
    double win_seconds{};                 // 0x55c3ec 10.0: nach dem Boot der Sieg
    float worker_speed_factor{};          // 0x55c308 0.5 (computer_units_1c_scale_4eae80)
    int loser_nodes{};                    // 9 Knoten "loser1".."loser9" (Code 0x4e9b10)
    int loser_count{};                    // 18 Plätze (0x12)
    float loser_spacing{};                // 7.0: Plätze 10 bis 18 hinter "loser9" je 7 m in y (Code 0x4e9b10)
    vec3 camera_eye_from;                 // (0x42bf4fdf, 0x43006625, 0x408bae14) im Code von 0x4ea5d0
    vec3 camera_eye_to;                   // (0x42bfd375, 0x43413439, 0x408bae14)
    vec4 camera_rotation_from;            // 0x57b980
    vec4 camera_rotation_to;              // 0x57b990
    double camera_seconds{};              // 0x41c80000 (25.0) im Code von 0x4ea5d0
    vec3 start_facing;                    // (1, 0, 0) im Code von 0x4ea5d0 und 0x4eafd0
    int psycho_worker{};                  // 0x1c
    int bug_first{}, bug_last{};          // 13, 28 (cmp 0xc / 0x1d in 0x4ea910)
    int terran_first{}, terran_last{};    // 92, 142 (0x5b / 0x8f)
    int capture_first{}, capture_last{};  // 186, 187 (0xb9 / 0xbc in 0x4e9b10)
    int capture_slots{};        // 6: die Prüfung auf Fanggewehre läuft nur über die Zugplätze 0 bis 5 (Offsets
                                // 0x1f4 bis 0x208, cmp 0x20c in 0x4e9b10)
    int bughole_type{};         // 34 ST_UNIT_TYPE_PE_BUGHOLE (Engine: 0x918 als UnitKilled)
    int marker_icon{};          // 6 (world_icon_add_4948e0 Art 6)
    int line_start{};           // 0x279 Zieltext in Create
    int line_captured{};        // 0x27a
    int line_pickup{};          // 0x27b
    int line_workers{};         // 0x27c alle Psycho-Arbeiter tot
    int line_retrieval_base{};  // 0x277: locale_get_string_offset(0x277, 4) = 0x27c
    int line_failed_leader{};   // 0x282 Ergebnistext: Spielfigur berührt
    int line_failed_capture{};  // 0x2b0 Ergebnistext: kein Fanggewehr mehr
    uint32_t sound_group{};     // 0x10000000 (Create, Engine-Seite)
};
const C1m1cValues& c1m1c_values();

// Bezeichner der Exe.
inline constexpr std::string_view kC1m1cNodeStart = "Start";                        // 0x57be30 (im Netz "START")
inline constexpr std::string_view kC1m1cNodeStartCaps = "START";                    // 0x5605a4 (Vergleich in 0x913)
inline constexpr std::string_view kC1m1cNodeLz = "LZ";                              // 0x5753e0
inline constexpr std::string_view kC1m1cLoserPrefix = "loser";                      // 0x57be28 mit "%s%1d" 0x57be20
inline constexpr std::string_view kC1m1cRetBoat = "retBoat";                        // 0x57bf04
inline constexpr std::string_view kC1m1cRetSse = "Export/SSE/C1M1c/C1M1C_ret.SSE";  // 0x57be00
inline constexpr std::string_view kC1m1cNodeRZone = "RZone";                        // 0x56ddcc (Rückholzone)

// Sequenztabelle des Skripts (Entscheidung 13.27 b): Kennung = Index. C1M1C lädt nur eine Sequenz (Create +0x08).
inline constexpr int32_t kC1m1cSequenceRetBoat = 0;
// Schalter der Rückholzone aus Create: table_add_entry_4f2a80(Knoten, 1, 0) setzt Bit 0x1 des Eintrags
// (Bedeutung offen).
inline constexpr int32_t kC1m1cZoneFlags = 0x1;

// Marken für ScriptSignal (Text)

// Eingehend: Nachricht des Originals ohne eigene Art (13.27 d), a = Nummer: 0x935 Rückholung von außen (Absender im
// Nachbau nicht gefunden), 0x939 Resurrect. Fangen, Abholen und Wanzenloch kommen seit w8-training als BugCaptured,
// CaptureCollected bzw. UnitKilled, nicht mehr als diese Marke.
inline constexpr std::string_view kSignalC1m1cMessage = "c1m1c_message";
// Ausgehend: Symbol über einem Ausgeschiedenen (world_icon_add_4948e0 bzw. list_remove_by_key_494b10), a = Art 6,
// b = 1 anlegen, 0 löschen, unit, pos.
inline constexpr std::string_view kSignalC1m1cIcon = "c1m1c_icon";
// Ausgehend: Symbol der Taktikkarte an der Rückholzone (list_entry_add_flags_400_4f78f0 mit der Lage des Knotens RZone,
// beim Öffnen der Zone), pos. Ersetzt zusammen mit RetrievalZone die Marke "c1m1c_retrieval" aus Welle 7.
inline constexpr std::string_view kSignalC1m1cZoneIcon = "c1m1c_zone_icon";

// Bits des Datenblocks (+0x00)

enum C1m1cBit : uint32_t {
    kC1m1cBitPickup = 0x1,  // gefangener Bug abgeholt (0x91f)
    kC1m1cBitSs1 = 0x2,
    kC1m1cBitSs2 = 0x4,   // erster toter Bug
    kC1m1cBitSs3 = 0x8,   // Bug gefangen
    kC1m1cBitSs7 = 0x80,  // Spielfigur berührt
    kC1m1cBitSs8 = 0x100,
    kC1m1cBitSs9 = 0x200,
    kC1m1cBitSs10 = 0x400,
    kC1m1cBitSs11 = 0x800,
    kC1m1cBitDialogBusy = 0x1000,
    kC1m1cBitDialogEnded = 0x2000,
    kC1m1cBitLeaderTouched = 0x100000,
    kC1m1cBitLeaderAtStart = 0x200000,
    kC1m1cBitOutEnded = 0x400000,  // Ende von SS4/5/6: SS8 steht an
    kC1m1cBitBugholeDestroyed = 0x800000,
    kC1m1cBitWorkersDead = 0x1000000,
    kC1m1cBitSs7Ended = 0x2000000,
};

// Ausgeschiedener Soldat (Einträge +0x14c, je 0x1c Byte).
struct C1m1cOut {
    bool icon = false;                                // +0x14c Symbol
    vec3 pos;                                         // +0x150
    game::units::UnitId unit = game::units::kNoUnit;  // +0x15c (-1 ohne)
    bool rescued = false;                             // +0x160 (befreit)
    bool dead = false;                                // +0x164 (0x91a)
};

class C1m1cScript final : public MissionScript {
public:
    std::string_view name() const override { return "C1M1C"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    int out_count() const { return out_count_; }
    const std::array<C1m1cOut, 18>& outs() const { return outs_; }
    const std::array<vec3, 18>& losers() const { return losers_; }
    int leader_touches() const { return leader_touches_; }
    // slot_state_4eb130: 1 im Spiel, 2 draußen, 4 befreit.
    int slot_state(game::units::UnitId unit) const;
    bool retrieved(game::units::UnitId unit) const { return retrieved_.contains(unit); }
    bool captured(game::units::UnitId unit) const { return captured_.contains(unit); }
    // Letzter Zustand der Rückholzone aus RetrievalState (mission::RetrievalZoneState als int), -1 ohne Meldung.
    int zone_state() const { return zone_state_; }
    bool sequence_started() const { return sequence_started_; }
    bool sequence_ended() const { return sequence_ended_; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_message(ScriptHost& host, int msg);                     // 0x935, 0x939
    void on_captured(ScriptHost& host, game::units::UnitId unit);   // 0x91d
    void on_collected(ScriptHost& host, game::units::UnitId unit);  // 0x91f
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);
    void on_bug_killed(ScriptHost& host, game::units::UnitId unit);   // 0x91c
    void on_unit_killed(ScriptHost& host, const game::GameEvent& e);  // 0x91a, 0x918, 0x91c
    void on_frame(ScriptHost& host, double seconds);

    void update(ScriptHost& host);                                                               // 0x4ea5d0
    void begin(ScriptHost& host);                                                                // 0x4ea5d0 state 0
    void touch(ScriptHost& host);                                                                // 0x4ea910
    void free_outs_at(ScriptHost& host, game::units::UnitId soldier, vec3 position);             // 0x4ea910
    game::units::UnitId touching_bug(ScriptHost& host, const game::units::Unit& soldier) const;  // 0x4ea910
    void leader_touched(ScriptHost& host, game::units::UnitId lead, const std::vector<game::units::UnitId>& humans);
    void soldier_touched(ScriptHost& host, game::units::UnitId soldier, game::units::Unit& h);  // 0x4ea910
    void play_out_dialogue(ScriptHost& host);                                                   // SS4, SS5, SS6
    bool capture_rifle_left(ScriptHost& host) const;  // Nachricht 8 (0x4e9b10)
    void open_zone(ScriptHost& host);                 // Teil von Nachricht 8 und 0x935
    void ret_boat(ScriptHost& host);                  // 0x4eaef0
    void hide_ret_boat(ScriptHost& host);             // tree_find_by_key_field_ec_54a410("retBoat"), Bit 4
    void resurrect(ScriptHost& host);                 // 0x4eafd0
    static void fail(ScriptHost& host, int line);
    void play(ScriptHost& host, int number);  // 0x4ea8e0
    void move(ScriptHost& host, game::units::UnitId unit, vec3 point, vec3 facing);
    vec3 loser(int index) const;
    bool is_out(game::units::UnitId unit) const;
    bool bug_active(const game::units::Unit& u) const;    // lebt und ist nicht gefangen (0x21c, siehe Kopf)
    static game::units::UnitId leader(ScriptHost& host);  // HUD 0x71d (vermutet: der Leutnant)

    // Datenblock (0x368 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;                                // +0x00
    vec3 lz_;                                          // +0x14
    vec3 rzone_;                                       // +0x2c
    vec3 start_;                                       // +0x38 Knoten "Start"
    std::array<vec3, 18> losers_{};                    // +0x44 Verliererplätze
    int next_loser_ = 0;                               // +0x11c
    double timer_ = 0.0f;                              // +0x124
    int state_ = 0;                                    // +0x128
    double dialog_timer_ = 0.0f;                       // +0x134
    game::units::UnitId reid_ = game::units::kNoUnit;  // +0x13c
    int cycle_ = 6;                                    // +0x140 Wahl von SS4/SS5/SS6 (4, 5, 6)
    int leader_touches_ = 0;                           // +0x148
    std::array<C1m1cOut, 18> outs_{};                  // +0x14c
    int out_count_ = 0;                                // +0x344

    bool has_zone_ = false;                    // +0x364 Knoten "RZone" gefunden, Zone angelegt
    std::set<game::units::UnitId> retrieved_;  // an Bord (UnitRetrieved)
    std::set<game::units::UnitId> captured_;   // gefangen (BugCaptured)
    int zone_state_ = -1;                      // RetrievalState der Zone (nur lesen, Debug)
    bool sequence_started_ = false;            // Sequenz des Rückholboots gestartet (+0x10)
    bool sequence_ended_ = false;              // SequenceEnded mit kC1m1cSequenceRetBoat
    int ret_boat_hidden_ = -1;                 // Objekt "retBoat": -1 nicht versucht, 0 nicht gefunden, 1 verborgen
    uint32_t serial_ = 0x50000000u;            // eigene Befehlsnummern (apply_command)
    uint64_t cursor_ = 0;
    bool created_ = false;
};

// Die Fabrik make_c1m1c steht in mission/scripts/scripts.h.

}  // namespace restta::mission::scripts
