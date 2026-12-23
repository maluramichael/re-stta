// Missionsskript C1M6 (Klasse 13, table_entry_init_id0d_4e27a0 0x4e27a0: Handler entry_d_message_4e27f0 0x4e27f0,
// Daten 0x140 Byte; docs/engine/ki-missionen.md 3.5). Paket w7-skripte-c1m6, seit Welle 8 (w8-c1m6) auf den gemeinsamen
// Ereignissen (Entscheidung 13.27).
//
// Das Original ist eine Nachrichtenfunktion mit einem Datenblock und einer Zustandsmaschine; hier eine eigene Klasse
// mit denselben Feldern unter eigenen Namen (Offsets im Kommentar). Gelesen am Nachbau src/re/game/text_w24_8.cpp
// (0x4e27f0, naked asm) und text_4e.cpp über Ghidra (Decompilat und Disassembly, Zeichenketten an den push-Adressen):
//   0x4e27f0 entry_d_message_4e27f0   Nachrichten 1 Create, 2 Destroy, 6 Zeitgeber in ms, 8 je Bild, 0x913 Knoten,
//                                     0x915 Landung, Sprungtabelle re_sw_4e33ec für 0x916 bis 0x92c (0x916
//                                     Landungsschiff fertig, 0x91a Terraner tot, 0x91f Bug abgeholt, 0x92c Instanz der
//                                     Klasse 0xf4; alle übrigen, auch 0x91d und 0x928, ohne Fall), 0x935, 0x939 bis
//                                     0x940, 0xc13 Skriptsequenz endet, 0x1717 Sprechkopf zu Ende
//   0x4e35f0 fn_4e35f0                Zustände 0 bis 0x14 (Feld +0x00)
//   0x4e3580 c1m6_change_state_4e3580 Zustand wechseln: Logzeile "C1M6 Changed State [%d]" (0x57a040), Bit 0x8000
//   löschen,
//                                     +0x08 aus der Tabelle 0x579e84, sofort fn_4e35f0, Zieltext für 5, 6, 10, 13, 17
//   0x4e3560 c1m6_change_state_1_4e3560, 0x4e3430 collect_type_22_by_34e_4e3430 (Wanzenlöcher nach Modus),
//   0x4e3e10 flag_40000_set_138_4e3e10 (Dialog spielen oder vormerken), 0x4e3d70 flag_list_entries_41_4e3d70,
//   0x4e3db0 check_units_set_flag2000_4e3db0.
// C1M6 schreibt außer den Zustandswechseln und "Dropship complete!" keine eigenen Logzeilen; die Sequenzen
// (ssc1m6ss3_on_message_503290 "C1M6SS3 killed", c1m6_ss4_message_503430 "C1M6SS4 killed", Colonel Owen) gehören den
// Skriptsequenzen, nicht dem Missionsskript.
//
// Schnittstelle zur Engine (13.27): Sequenzen über mission::start_sequence (a = Index in c1m6_sequences()) und
// SequenceEnded; Landung über DropshipLanded (nur die erste), DropshipDone; Fang über CaptureCollected (0x91f);
// Rückholzone über mission::retrieval_zone, Stand der Zone über RetrievalState, Einsteigen über UnitRetrieved;
// Nachrichten der Sequenzobjekte (0x935, 0x939 bis 0x940) über SequenceMessage. Was keine eigene Art hat, bleibt
// ausgehende ScriptSignal mit Präfix "c1m6_" (13.27 d, Marken unten).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Tabellen der Exe (c1m6_table.cpp)

// Sprechkopf-Dialog: STTH_DEF ab 0x579ed8 (7 Einträge zu 24 Byte). Das Original hat für C1M6 keine Dialognamen in den
// Logzeilen; number ist eine eigene Nummer (Platz + 1), der Name für ScriptHost::play_dialogue "C1M6_Dialogue_<n>".
struct C1m6Dialogue {
    int number = 0;
    uint32_t address = 0;
    DialogueDef def;
};
inline constexpr int kC1m6DialogueCount = 7;
std::span<const C1m6Dialogue> c1m6_dialogues();
const C1m6Dialogue* c1m6_dialogue(int number);  // nullptr ohne

// Skriptsequenzen (scripted_sequence_load_51ad50 in Create; Platz +0x10 + 4 i, +0x18 bleibt leer). index ist die
// Kennung in SequenceStart/SequenceEnded (a), path der Spielpfad wie in der Exe. flags: kSequenceCamera, wo die .sse
// eine Komponente "Camera" mit Befehl "1 1" hat (Kamera an; Datentest gegen die Dateien der Installation).
struct C1m6Sequence {
    int32_t index = 0;
    uint32_t path_address = 0;
    std::string_view path;
    int32_t flags = 0;
};
inline constexpr int kC1m6SequenceCount = 6;
enum C1m6SequenceIndex : int32_t {
    kC1m6SeqInit = 0,    // c1m6initialize.SSE, +0x10, Instanz +0x2c in Create
    kC1m6SeqDrop = 1,    // c1m6sDROP.SSE, +0x14, Instanz +0x30 (Zustand 1)
    kC1m6SeqS3 = 2,      // c1m6s3.SSE, +0x1c, Instanz +0x38 mit der Einheit an SS3
    kC1m6SeqS4 = 3,      // c1m6s4.SSE, +0x20, Instanz +0x3c mit der Einheit an SS4 (legt Colonel Owen an)
    kC1m6SeqRetIn = 4,   // c1m6RET_IN.SSE, +0x24, Instanz +0x40
    kC1m6SeqRetOut = 5,  // c1m6RET_OUT.SSE, +0x28, Instanz +0x44
};
std::span<const C1m6Sequence> c1m6_sequences();
const C1m6Sequence* c1m6_sequence(int32_t index);  // nullptr ohne

// Zeitgeber in ms (timer_ms_add_e0_537530 in fn_4e35f0) je Zustand.
struct C1m6Timers {
    int state4_ms;   // 15000
    int state10_ms;  // 9000
    int state13_ms;  // 0x5b04 = 23300
    int state16_ms;  // 120000
    int state17_ms;  // 20000
};

struct C1m6Values {
    double dialog_clear_seconds{};  // 0x55c358 2.0: Dialog zu Ende, Bits 0x40000 und 0x80000 löschen
    double owen_wait_seconds{};     // 0x55c564 45: Zustand 0xf ohne Owen an SS3
    double victory_seconds{};       // 0x55c864 22: Zustand 0x13 bis zum Sieg
    C1m6Timers timers{};
    int capture_weapon_a{};     // 0xba ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0 (0x91a)
    int capture_weapon_b{};     // 0xbb ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_1
    int capture_type{};         // 0x10 ST_UNIT_TYPE_BUG_CHARIOT (0x91f mit diesem Typ)
    int hopper_type{};          // 0x13 ST_UNIT_TYPE_BUG_HOPPER (0x93b löscht)
    int bughole_type{};         // 0x22 ST_UNIT_TYPE_PE_BUGHOLE (collect_type_22_by_34e_4e3430, 0x93b)
    int fortwall_type{};        // 0x41 ST_UNIT_TYPE_PE_FORTWALL (Flags 0x600000)
    int beacon_sound{};         // 0x9e (Zustand 10, sound_play_slot_plain_4f4870)
    int speech{};               // 0x9f (Zustand 5, sound_play_dialogue_4f4c30)
    int battle_music{};         // Leveltabelle 0x596478 Eintrag 8 (C1M6) +0x74 (0x915)
    int victory_music{};        // 8 (sound_stream_close_then_play_8_4f2350, Zustand 0x12)
    int objective_line{};       // 0x2b3 (Create, locale_get_string)
    int capture_failed_line{};  // 0x2b9 (0x91a und Zustand 7)
    int objective_base{};       // 0x2b1 (c1m6_change_state_4e3580: locale_get_string_offset(0x2b1, Zustand))
    vec3 beacon_position;       // 0x579e78 (Ton 0x9e)
    vec3 marker_point;          // (166, 461, 0) im Code von Create (Kartenmarke +0x130)
};
const C1m6Values& c1m6_values();

// Tabelle 0x579e84 (21 int32, je Zustand nach +0x08 kopiert; nur Zustand 2 hat 2, Leser unbekannt).
std::span<const int32_t> c1m6_state_table();

// Namen der Exe (Bezeichner).
inline constexpr std::string_view kC1m6RZone = "RZone";  // 0x56ddcc
// Schalter der Rückholzone (RetrievalZone b beim Anlegen): table_add_entry_4f2a80(Knoten, 1, 0) in Create, also Bit 0
// (zweites Argument) ohne Bit 1 (drittes).
inline constexpr int32_t kC1m6ZoneFlags = 0x1;
// Typ des Colonel Owen im Typkatalog (ST_UNIT_TYPE_TERRAN_MI_OWEN, legt die Sequenz s4 an; nur Test und Bericht).
inline constexpr int kC1m6OwenType = 213;

// Wanzenlöcher nach "Modus" (collect_type_22_by_34e_4e3430 und 0x93a bis 0x93c), seit Welle 10 als BugholeControl
// (13.73, c1m26_events.h). Der Modus ist die Antwort auf 0x34e, also die Datei-id der bh-Dateien (missions/c1m6:
// bh_2_x id = 2, bh_3_1 id = 3, bh_4_1 id = 4, alle "dormant"). 0x93a bis 0x93c: 0x344 und 0x342 an die Löcher der
// id 2, 3 bzw. 4; id 4 dazu 0x113 an UNIMAN mit Wert 0x19, Lage des Lochs und Richtung zu +0xfc (L_4e3124; vermutet:
// neue Einheit am Loch). 0x93b außerdem 0x35c an die Löcher der id 0 und 1.
inline constexpr int32_t kC1m6UnitAtHoleType = 0x19;  // ST_UNIT_TYPE_BUG_TANKER (fn_43c3a0)
inline constexpr int32_t kC1m6UnitAtHoleId = 4;

// Marken für ScriptSignal (Text, ausgehend)

// Festungsmauern (Typ 0x41, Mensch): a = 1 Flags 0x600000 setzen (flag_list_entries_41_4e3d70), 0 löschen (Create).
inline constexpr std::string_view kSignalC1m6Fortwalls = "c1m6_fortwalls";
// Marke auf Karte oder Welt: a = Marke (kC1m6Marker...), b = 1 anlegen, 2 erledigt (Flags 0x20 und 0x200), 0 entfernen;
// pos = Lage.
inline constexpr std::string_view kSignalC1m6Marker = "c1m6_marker";
enum C1m6Marker : int32_t {
    kC1m6MarkerIcon = 0,   // world_icon_add_4948e0 Art 0 an SS3 (+0x120)
    kC1m6MarkerSs3 = 1,    // list_entry_add_4f9b40 an SS3 (+0x12c, Farbe 0xffffff00)
    kC1m6MarkerPoint = 2,  // list_entry_add_4f9b40 an (166, 461, 0) (+0x130)
};
// Zugwert setzen (slot_default_b0_4b1680 nach dem Fang, slot_default_ac_4b1650 bei der Rückholung mit lebendem Owen):
// a = Offset 0xb0 bzw. 0xac im Zug (Bedeutung vermutet: Punkte der Nachbesprechung).
inline constexpr std::string_view kSignalC1m6Platoon = "c1m6_platoon";
// Nachricht an eine Einheit: seit Welle 10 EventKind::UnitControl (13.73) mit unit = Empfänger, a = Nummer, b = erster
// Wert. Nur 0x277 (Zustand 0xf: an Owen, erster Wert 0x28, zweiter Wert Owens eigene Kennung = unit, 0x4e3aa5). Gelesen
// im Zustandsobjekt der Terraner-KI (0x415574): ohne die Einheit des zweiten Werts Feld +0x70 = -1, sonst Zustand 0x11
// der KI mit Dauer = erster Wert in s (vermutet: 40 s lang bei sich bleiben bzw. warten; C2M7 schickt 0x277 mit 0x14
// und 0 für "Possess", 0x4c2a20). Weder Laufen noch Folgen noch Halten belegt; die Engine setzt die Nummer noch nicht
// um.
inline constexpr int32_t kC1m6OwenMessage = 0x277;
inline constexpr int32_t kC1m6OwenMessageValue = 0x28;
// Ton bzw. Sprache ohne Sprechkopf: a = Ton; b = 0 stoppen (sample_stop_4f4c70), 1 Sprache (sound_play_dialogue_4f4c30,
// nach sound_stream_close_all_4f5230).
inline constexpr std::string_view kSignalC1m6Sound = "c1m6_sound";

// Bits des Datenblocks (+0x0c)

enum C1m6Bit : uint32_t {
    kC1m6BitDropDone = 0x1,     // 0x940 nach dem Ende von sDROP
    kC1m6BitSs1 = 0x2,          // Knoten SS1
    kC1m6BitCaptured = 0x4,     // 0x91f: Bug abgeholt
    kC1m6BitSs2 = 0x8,          // Knoten SS2
    kC1m6BitSs9 = 0x10,         // Knoten SS9
    kC1m6BitSs3 = 0x20,         // Knoten SS3 (Einheit nach +0x108)
    kC1m6BitS3Done = 0x40,      // Sequenz s3 zu Ende
    kC1m6BitSs4 = 0x80,         // Knoten SS4 (Einheit nach +0x10c), mit 0x400
    kC1m6BitS4Done = 0x100,     // Sequenz s4 zu Ende
    kC1m6BitOwenAtSs3 = 0x200,  // Owen (Rolle 2) an SS3
    kC1m6BitSs4b = 0x400,
    kC1m6BitRetInDone = 0x1000,   // Sequenz RET_IN zu Ende, Zone geöffnet
    kC1m6BitRetrieved = 0x2000,   // kein Soldat des Zugs mehr im Feld
    kC1m6BitRetOutDone = 0x4000,  // Sequenz RET_OUT zu Ende
    kC1m6BitTimer = 0x8000,       // Zeitgeber abgelaufen (Nachricht 6)
    kC1m6BitOwenDead = 0x10000,   // 0x91a mit Rolle 2
    kC1m6BitDialogBusy = 0x40000,
    kC1m6BitDialogEnded = 0x80000,
    kC1m6BitDialogQueued = 0x100000,
    kC1m6BitFinished = 0x200000,   // 0x924 geschickt
    kC1m6BitNoCapture = 0x400000,  // Fang nicht mehr möglich bzw. übergangen (SS2, SS9, Fangwaffen weg)
};

class C1m6Script final : public MissionScript {
public:
    std::string_view name() const override { return "C1M6"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    game::units::UnitId role(int i) const { return (i >= 0 && i < 3) ? roles_[i] : game::units::kNoUnit; }
    game::units::UnitId ss3_unit() const { return ss3_unit_; }
    game::units::UnitId ss4_unit() const { return ss4_unit_; }
    bool timer_running() const { return timer_active_; }
    int queued_dialogue() const { return queued_; }
    bool landed() const { return landed_; }
    int32_t zone_state() const { return zone_state_; }  // letzter RetrievalState b, -1 ohne
    float zone_count() const { return zone_count_; }    // letzter RetrievalState value (Zähler +8)
    size_t retrieved_count() const { return retrieved_.size(); }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_message(ScriptHost& host, int32_t msg, int32_t b, game::units::UnitId unit);  // 0x935, 0x939 bis 0x940
    void resurrect(ScriptHost& host) override { on_message(host, 0x939, 0, game::units::kNoUnit); }
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_terran_killed(ScriptHost& host, game::units::UnitId unit);      // 0x91a
    void on_capture_collected(ScriptHost& host, int32_t type);              // 0x91f
    void on_sequence_end(ScriptHost& host, int32_t seq);                    // 0xc13
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);  // 0x1717
    void on_frame(ScriptHost& host, double seconds);                        // 6 und 8

    void update(ScriptHost& host);                   // 0x4e35f0
    void update_opening(ScriptHost& host);           // states 0 to 4: landing, SS1, 15 s
    void update_capture(ScriptHost& host);           // state 5: capture or node SS2, SS3, SS4
    void update_search(ScriptHost& host);            // states 6 to 8: SS2, SS9, SS3 or SS4
    void update_beacon(ScriptHost& host);            // states 9 to 0xc: sequence s3, sound 0x9e, sequence s4
    void update_owen(ScriptHost& host);              // states 0xd to 0xf: Colonel Owen
    void update_retrieval(ScriptHost& host);         // states 0x10 to 0x14: retrieval and victory
    void stop_beacon(ScriptHost& host);              // sound 0x9e off (+0x118)
    void change_state(ScriptHost& host, int state);  // 0x4e3580
    void say(ScriptHost& host, int number);          // flag_40000_set_138_4e3e10
    static void play(ScriptHost& host, int number);  // send_1713_530c70
    void start_timer(int ms);                        // timer_ms_add_e0_537530
    static void sequence(ScriptHost& host, int32_t seq, game::units::UnitId actor);  // table_instance_new_1f_51ba50
    void zone(ScriptHost& host, RetrievalAction action);  // table_add_entry_4f2a80, 0x4f2d00, 0x4f3290, 0x4f3180
    void capture_failed(ScriptHost& host);                // 0x91a und Zustand 7
    static void bugholes(ScriptHost& host, int mode);     // 0x93a bis 0x93c
    int strike_team_in_field(ScriptHost& host) const;     // unit_count_flag_filter_497ba0
    bool zone_occupied() const;                           // !table_value_not_positive_4f2cc0
    static bool capture_weapon_left(ScriptHost& host, game::units::UnitId dying);

    // Datenblock (0x140 Byte im Original), Offsets im Kommentar.
    int state_ = 0;              // +0x00
    int return_state_ = 0;       // +0x04 (Zustand 0 springt dorthin; nie gesetzt)
    int32_t state_value_ = 0;    // +0x08 aus 0x579e84
    uint32_t bits_ = 0;          // +0x0c
    bool timer_active_ = false;  // +0x4c Zeitgeber in ms
    double timer_left_ = 0.0;
    game::units::UnitId roles_[3] = {};  // +0xe8, +0xec, +0xf0 (0x93d)
    double owen_timer_ = 0.0;            // +0xf8 Zeit seit dem letzten Zurücksetzen (Nachricht 8 zählt)
    game::units::UnitId ss3_unit_ = game::units::kNoUnit;  // +0x108
    game::units::UnitId ss4_unit_ = game::units::kNoUnit;  // +0x10c
    bool beacon_playing_ = false;                          // +0x118 Ton 0x9e (-1 ohne)
    double dialog_timer_ = 0.0;                            // +0x134
    int queued_ = 0;                                       // +0x138 vorgemerkter Dialog (Nummer)
    vec3 rzone_;                                           // Lage von +0x13c
    bool rzone_found_ = false;                             // +0x13c != 0 (Knoten "RZone" im Wegnetz)

    // Engine.
    uint64_t cursor_ = 0;
    bool created_ = false;
    bool landed_ = false;                         // erste DropshipLanded ausgewertet (13.27 c)
    int32_t zone_state_ = -1;                     // letzter RetrievalState (mission::RetrievalZoneState), -1 ohne
    float zone_count_ = 0.0f;                     // letzter RetrievalState value (Zähler +8 der Zone)
    std::vector<game::units::UnitId> retrieved_;  // UnitRetrieved: an Bord
    int depth_ = 0;                               // Tiefe der Zustandswechsel (das Original ruft fn_4e35f0 rekursiv)
};

// Neues Skript C1M6 (Fabrik make_c1m6 in mission/scripts/scripts.h).
std::unique_ptr<MissionScript> make_c1m6_script();

}  // namespace restta::mission::scripts
