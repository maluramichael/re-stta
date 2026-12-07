// Missionsskript C1M2, erster Kampagneneinsatz (Klasse 9, table_register_9_4b19d0 0x4b19d0: Handler fn_4b1a30
// 0x4b1a30, Daten 0x2a8 Byte; docs/engine/ki-missionen.md 3.5). Paket w7-skripte-c1m2, seit Welle 8 (w8-c1m2) nur
// noch über die gemeinsamen Ereignisse aus game/events.h (Entscheidung 13.27).
//
// Das Original ist eine einzige Nachrichtenfunktion ohne eigene Hilfsfunktionen außer den Rückrufen
// send_cmd_35fff_cb_4b2ce0, unit_type22_dispatch_350_4b2d00, computer_state3_send_353_4b2d30 und
// spawn_three_troopers_4b2db0. Gelesen am Nachbau (src/re/game/text_w24_7.cpp, naked asm, Befehl für Befehl) und am
// Decompilat aus dem eigenen Ghidra-Projekt. Anders als C1M1A schreibt C1M2 fast keine Logzeilen: es gibt weder
// "C1M2: Create" noch "C1M2: Mission completed". Wörtlich vorhanden sind nur "Unit entering SS2!" 0x56dda4,
// "Unit entering SS2A!" 0x56dd84, "Unit entering SS3!" 0x56dd6c, "Unit entering SS6" 0x56dd3c (steht auf dem Weg
// "alle Wanzenlöcher zerstört", obwohl es keinen Knoten SS6 gibt) und "Dropship complete!" 0x56dd54. Den Sieg
// belegen in der Engine darum die Zeilen der Steuerung und des Einsatzes: "Missionssteuerung: Ausgang gewonnen
// (Mission completed)" (MissionController::finish) und ">[MISSIONCONTROLLER] ... SUCCESS!! Hooray!!! :)" (0x584fbc,
// mission/mission_task.cpp nach 0x924 mit 1).
//
// Zielkette (Feld +0x18 ist der Zustand; Sieg allein über die Wanzenlöcher und die Rückholung):
//
//   Zustand/Feld        wartet auf                       Auslöser (Original -> Engine)          danach
//   Create              -                                Nachricht 1                            Zahl der Löcher
//                                                                                               +0x60 = Einheiten
//                                                                                               Typ 0x22 (UNIMAN
//                                                                                               0x134), Rückholzone
//                                                                                               RZone angelegt
//                                                                                               (RetrievalZone
//                                                                                               Create, b = 1),
//                                                                                               Sequenz DropShip,
//                                                                                               Zustand 0
//   0                   Landung                          0x915 vom Landungsschiff ->            Zustand 1
//                                                        DropshipLanded (nur die erste)
//   1                   nächstes Bild                    Nachricht 8                            Musik 0xb, Zustand 4
//   Sequenz DropShip    Ende der Sequenz                 0xc13 -> SequenceEnded (a = 0)         Dialog 0 (0x56dcd0),
//                                                                                               Zieltext 0x292 mit
//                                                                                               Zahl
//   Knoten SS2 / SS2A   Strike-Team betritt              0x913 -> "node:SS2", "node:SS2A"       Zustand 2 bzw. 3:
//                                                                                               Soldaten der Gruppe
//                                                                                               A bzw. B nach 10 s
//                                                                                               in Bewegung, dann 4
//   Knoten SS3, SS4     Strike-Team betritt              "node:SS3", "node:SS4"                 Sequenz ss2B bzw.
//                                                                                               Dialog 1 (0x56dce8)
//   +0x60 Löcher        jedes zerstörte Loch             0x918 (cleanup_spawn_effects_43b540)   Zieltext 0x292 mit
//                                                        -> UnitKilled mit a = 0x22             Zahl, bei 1 0x291
//   +0x60 == 0          letztes Loch                     0x918                                  "Unit entering SS6",
//                                                                                               Dialog 2 (0x56dd00),
//                                                                                               Zieltext 0x294 und
//                                                                                               0x290, Rückholzone
//                                                                                               aktiv (RetrievalZone
//                                                                                               Activate)
//   Rückholung          Leutnant ruft das Boot           0x928 (HUD, Sonderbefehl "call         Sequenz ret-in
//                                                        retrieval") -> RetrievalCalled
//   Sequenz ret-in      Ende der Sequenz                 0xc13 -> SequenceEnded (a = 2)          Dialog 3 (0x56dd18),
//                                                                                               Zustand 5
//   5                   Zeit +0x0c über 12 s (0x55c3f0)   Nachricht 8                            0x924 mit 1: Sieg
//
// Rückholung in C1M2 ohne Einsteigen (belegt): ret-in.sse ist "c1m2sBotched RetrievalD.max" (Kopf [Definition]) mit
// den Objekten SSRetrievalBoat, SSRetrievalBoatExplode und ExplosionEffect; das Boot wird abgeschossen
// (RetrievalBoatDie bei 86720 von 96000, ohne DoorOpen). fn_4b1a30 behandelt weder 0x917 (Boot gelandet) noch ruft es
// missioncont_unlock_rzone_4f3180; der Sieg folgt allein aus dem Ende von ret-in (Länge 96000, 20 s bei 4800 je s,
// vermutet) und 12 s. Darum schickt C1M2 nur Create und Activate an die Rückholung, liest weder RetrievalState noch
// RetrievalBoatLanded noch UnitRetrieved.
//
// Niederlage: Das Skript hat keinen eigenen Zweig. 0x919 (Leutnant tot) und 0x939 (Resurrect) merken bzw. holen nur
// die Zeit +0x0c; den Ausgang "Leutnant tot" meldet im Original das HUD (0x584ee0), in der Engine
// mission::MissionController (UnitLeader tot, MissionOutcome::LieutenantDead).
//
// Ereignisse (13.27): liest DropshipLanded, DropshipDone, SequenceEnded, SequenceMessage (a = 0x93a, 0x92c),
// RetrievalCalled, UnitKilled, ScriptSignal "node:..." (Steuerung) und die Eingangsmarke kSignalFlybyEnd; schreibt
// SequenceStart (mission::start_sequence, a = Index in c1m2_sequences()), RetrievalZone (mission::retrieval_zone) und
// den Zieltext über ScriptHost::show_objective_text. Was im Original an andere Objekte geht und keine eigene Art hat
// (Kartenobjekte zeigen und verbergen ohne Welt, Überflüge, Explosionen und Leuchtkörper), bleibt ausgehende
// ScriptSignal mit Präfix "c1m2_" (13.27 d); den Modus der Wanzenlöcher liest mission/bugholes (kSignalBugholeMode).
#pragma once

#include "core/math.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c1m2_table.cpp)

// Sprechkopf-Dialoge: STTH_DEF ab 0x56dcd0, vier Einträge zu 24 Byte. C1M2 benennt sie nirgends; die Nummer ist die
// Reihenfolge in der Exe, der Name eigener Wahl ("C1M2_Dialogue_<Auslöser>").
struct C1m2Dialogue {
    int number = 0;
    uint32_t address = 0;   // Lage des STTH_DEF in der Exe
    std::string_view name;  // eigener Name (nur Engine: Status, Log, Debug)
    DialogueDef def;
};
inline constexpr int kC1m2DialogueCount = 4;
inline constexpr int kC1m2DialogueDropship = 0;   // 0x56dcd0: Sequenz DropShip zu Ende (0xc13)
inline constexpr int kC1m2DialogueSs4 = 1;        // 0x56dce8: Knoten SS4
inline constexpr int kC1m2DialogueBugholes = 2;   // 0x56dd00: alle Wanzenlöcher zerstört (0x918)
inline constexpr int kC1m2DialogueRetrieval = 3;  // 0x56dd18: Sequenz ret-in zu Ende (0xc13)
std::span<const C1m2Dialogue> c1m2_dialogues();
const C1m2Dialogue* c1m2_dialogue(int number);

// Skriptsequenzen (scripted_sequence_load_51ad50 in Create, gestartet mit table_instance_new_1f_51ba50(def, 0, 0)).
// Das Skript startet sie über mission::start_sequence mit a = index (Kennung je Einsatz eindeutig, 13.27 b) und
// erkennt ihr Ende an SequenceEnded mit demselben a (im Original vergleicht 0xc13 den Zeiger der Definition).
// flags: kSequenceCamera, wenn die .sse eine Kamerakomponente mit Befehl 1 hat (DropShip "Camera" N0C0=1 1, ret-in
// "CAM" N0C0=1 1; ss2B hat keine Kamera); Datentest gegen die Installation.
struct C1m2Sequence {
    int index = 0;
    uint32_t address = 0;  // Pfad in der Exe
    std::string_view path;
    int32_t flags = 0;  // Schalter für SequenceStart (b)
};
inline constexpr int kC1m2SequenceCount = 3;
inline constexpr int kC1m2SequenceDropship = 0;  // Feld +0x16c, Instanz +0x1a4
inline constexpr int kC1m2SequenceSs2b = 1;      // Feld +0x184, Instanz +0x1bc
inline constexpr int kC1m2SequenceRetIn = 2;     // Feld +0x194, Instanz +0x1cc
std::span<const C1m2Sequence> c1m2_sequences();

// Einzelwerte mit Quellenadresse (c1m2_table.cpp, Datentest gegen die Exe).
struct C1m2Values {
    float first_sound_seconds;    // 0x55c344 5.0: Zustand 0 spielt Ton first_sound einmal
    float trooper_sound_seconds;  // 0x55c4b0 6.0: Zustand 2 spielt Ton trooper_sound am ersten Soldaten der Gruppe A
    float trooper_move_seconds;   // 0x55c3ec 10.0: Zustand 2/3 schickt die Gruppe los
    float win_seconds;            // 0x55c3f0 12.0: Zustand 5, danach 0x924 mit 1
    float group_a_dx;             // 0x55c308 0.5: Ziel der Gruppe A = Lage - (0.5, 0, 0)
    float group_b_dx;             // 0x55c30c 1.0: Ziel der Gruppe B = Lage + (1.0, 0, 0)
    float rand_scale;             // 0x55c4ac 1/32767: rand() in 0..1
    float effect_period_min;      // 0x55c3ec 10.0: Abstand der Explosionen rand * 10 + 10 s (+0x298)
    float flyby_period_min;       // 0x55c310 20.0: Abstand der Überflüge rand * 20 + 20 s (+0x228)
    float first_flyby_seconds;    // 0x41f00000 30.0 im Code (+0x224 beim Ende der Sequenz DropShip)
    float far_offset;             // 0x55c640 70.0: Explosion 70 bis 219 m neben der Kamera
    float full_turn;              // 0x55c47c 2 pi
    float near_offset;            // 0x55c52c 50.0: Leuchtkörper 50 bis 149 m neben der Kamera
    float near_spread;            // 0x55c4c4 40.0: Ziel des Leuchtkörpers
    float flare_height;           // 0x42f00000 120.0 im Code: Starthöhe des Leuchtkörpers
    float explosion_height;       // 0x55c310 20.0: Höhe der Explosion rand * 20 + 20 m über dem Boden
    double trooper_health;        // 0x55c800 0.5 (double): Gesundheit der Soldaten mal diesen Wert
    vec3 asthetic_point;          // Code von 0x4b1a30: (303.885, 667.504, 14.616), Suche nach kC1m2AstheticName
    vec3 damret_point;            // Code von 0x4b1a30: (1, 0, 0), Suche nach kC1m2DamRetName
    int bughole_type;             // 0x22: Typ der Wanzenlöcher (UNIMAN 0x134 entry_89_message_497f50)
    int trooper_type;             // 0x7a (ST_UNIT_TYPE_TERRAN_MI_0): spawn_three_troopers_4b2db0 über fn_4f2740
    int trooper_face;             // 0x17: zweiter Wert an fn_4f2740 (Bedeutung vermutet: Gesicht bzw. Kennung)
    int alert_bughole_id;         // 3: computer_state3_send_353_4b2d30 vergleicht die Antwort auf 0x34e (Datei: id)
    int alert_mode;               // 1: Wert der Nachricht 0x353 (Modus alarmiert)
    int sound_group;              // 0x40: sound_table_597c80_by_mask_4f4550 in Create
    int battle_music;             // 0xb: sound_stream_play_4f5260 in Zustand 1
    int first_sound;              // 0x7d: Zustand 0 an der Kamera
    int trooper_sound;            // 0x7e: Zustand 2 am ersten Soldaten der Gruppe A
    int dropship_sound;           // 0x323: Ende der Sequenz DropShip, an der Kamera (Kanal +0x2a4, Destroy hält an)
    int explosion_sound_a;        // 0x317 (rand gerade)
    int explosion_sound_b;        // 0x315 (rand ungerade)
    int explosion_effect_a;       // 0x24 (rand gerade): Effekt aus table_5bb148_int
    int explosion_effect_b;       // 0x23
    int flyby_instance;           // 0xef: table_instance_new_5379f0 in Zustand 4 (Überflug, Ende 0x1c14)
    int flare_instance;           // 0x7b: table_instance_new_5379f0 in Zustand 4
    int rzone_entry_flags;        // 1: table_add_entry_4f2a80(RZone, 1, 0) setzt Bit 0 des Eintrags (Bit 1 aus dem
                                  // dritten Wert bleibt aus); als RetrievalZone Create b
};
const C1m2Values& c1m2_values();

// Namen und Pfade der Exe (Bezeichner, keine Spieltexte).
inline constexpr std::string_view kC1m2RZone = "RZone";                       // 0x56ddcc
inline constexpr std::string_view kC1m2Ss2 = "SS2";                           // 0x56ddb8
inline constexpr std::string_view kC1m2Ss2a = "SS2A";                         // 0x56dd9c
inline constexpr std::string_view kC1m2Ss2b = "SS2B";                         // 0x56ddc4 (Soldaten der Gruppe A)
inline constexpr std::string_view kC1m2Ss2c = "SS2C";                         // 0x56ddbc (Soldaten der Gruppe B)
inline constexpr std::string_view kC1m2Ss3 = "SS3";                           // 0x56dd80
inline constexpr std::string_view kC1m2Ss4 = "SS4";                           // 0x56dd68
inline constexpr std::string_view kC1m2Ss7 = "SS7";                           // 0x56dd50 (nur 0x914, Verlassen)
inline constexpr std::string_view kC1m2TrooperLabel = "Trooper";              // 0x56deb8
inline constexpr std::string_view kC1m2AstheticName = "Strange Asthetic Th";  // 0x56dde0 (Klasse von Kartenobjekten)
inline constexpr std::string_view kC1m2DamRetName = "c1m2DamRet2";            // 0x56ddd4 (Name einer Instanz)
// Modelle, die Create vorlädt (file_load_dispatch_wrapper_545d20); die Engine lädt Modelle beim Anlegen.
inline constexpr std::array<std::string_view, 4> kC1m2Models = {
    "Export/Pows/retboat.pow",      // 0x56de48
    "Export/Pows/Dropship.pow",     // 0x56de2c
    "Export/Pows/MedEvacBoat.pow",  // 0x56de10
    "Export/Pows/captureboat.pow",  // 0x56ddf4
};

// Locale-Zeilen der Zieltexte (locale_get_string 0x401730: Zeile n).
inline constexpr int kC1m2TextCleared = 0x290;    // alle Löcher zerstört
inline constexpr int kC1m2TextOneLeft = 0x291;    // noch ein Loch
inline constexpr int kC1m2TextCountHead = 0x292;  // "%s %d %s" 0x56dd30: 0x292, Zahl, 0x293
inline constexpr int kC1m2TextCountTail = 0x293;
inline constexpr int kC1m2TextRetrieval = 0x294;                  // Rückholung
inline constexpr std::string_view kC1m2CountFormat = "%s %d %s";  // 0x56dd30

// Nachrichten der Sequenzobjekte an die Mission (SequenceMessage a), die fn_4b1a30 behandelt.
inline constexpr int32_t kC1m2MessageShowAsthetic = 0x93a;   // ssc1m2ss2_on_message_501120 (SSC1M2SS2 in ss2B.SSE):
                                                             // Kartenobjekt "Strange Asthetic Th" zeigen; in C1M2 ist
                                                             // 0x93a nicht der Stop-Knopf (nur C1M1A)
inline constexpr int32_t kC1m2MessageDropshipLeave = 0x92c;  // Landungsschiff, solange DropShip läuft: Instanz 0xf4
                                                             // (SSDropShipLeave) setzt das Strike-Team ab

// ---------------------------------------------------------------- Marken für ScriptSignal (Text), 13.27 d

// Ausgehend (das Skript sendet; ohne eigene Art in game/events.h):
// Den Modus der Wanzenlöcher (computer_state3_send_353_4b2d30) schickt das Skript mit mission::kSignalBugholeMode
// (mission/bugholes.h, a = Datei-id 3, b = Modus 1 alarmiert).
// Dinge der Umgebung in Zustand 4 (nur Darstellung): a = Art (Instanz 0xef Überflug, 0x7b Leuchtkörper, Effekt 0x23
// oder 0x24 Explosion), pos = Ort, value = Größe (nur Explosion).
inline constexpr std::string_view kSignalC1m2Ambient = "c1m2_ambient";
// Kartenobjekt zeigen bzw. verbergen, wenn das Skript keine Welt hat (Tests): a = 0 Klasse "Strange Asthetic Th",
// 1 Instanz "c1m2DamRet2", b = 1 verbergen, 0 zeigen. Mit Welt setzt das Skript world::kInstanceHidden selbst.
inline constexpr std::string_view kSignalC1m2Instance = "c1m2_instance";

// Eingehend (ohne eigene Art): 0x1c14 Überflug zu Ende (Instanz 0xef, angelegt über kSignalC1m2Ambient). Gilt für
// C1M2 und C1M3 (dieselbe Nachricht an jede Mission); niemand sendet sie bisher, das Skript liest sie nur.
inline constexpr std::string_view kSignalFlybyEnd = "flyby_end";

class C1m2Script final : public MissionScript {
public:
    std::string_view name() const override { return "C1M2"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int state() const { return state_; }
    int bugholes_left() const { return bugholes_left_; }
    float timer() const { return timer_; }
    bool sequence_busy() const { return sequence_busy_; }
    const std::array<game::units::UnitId, 3>& group_a() const { return group_a_; }
    const std::array<game::units::UnitId, 3>& group_b() const { return group_b_; }
    bool bugholes_cleared() const { return cleared_; }
    int rzone_leave_count() const { return rzone_leave_; }
    const std::string& objective_text() const { return objective_text_; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_bughole_destroyed(ScriptHost& host);        // 0x918
    void on_sequence_end(ScriptHost& host, int index);  // 0xc13
    void on_call_retrieval(ScriptHost& host);           // 0x928
    void on_frame(ScriptHost& host, double seconds);    // 8
    void ambient(ScriptHost& host, double seconds);     // Zustand 4

    void spawn_troopers(ScriptHost& host, vec3 at, std::array<game::units::UnitId, 3>& out);  // 0x4b2db0
    void alert_troopers(ScriptHost& host, const std::array<game::units::UnitId, 3>& group);
    bool move_group(ScriptHost& host, const std::array<game::units::UnitId, 3>& group, float dx);
    void start_sequence(ScriptHost& host, int index);
    void show_count(ScriptHost& host);  // "%s %d %s" nach +0x68, send_72b_4add70
    void play(ScriptHost& host, int number);
    void set_instance_hidden(ScriptHost& host, int which, bool hidden);
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0, float value = 0.0f,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {});
    bool strike_team(ScriptHost& host, game::units::UnitId unit) const;
    vec3 camera_point(ScriptHost& host) const;
    int rand(ScriptHost& host) { return host.rng().next(); }
    float rand_unit(ScriptHost& host) { return static_cast<float>(rand(host)) * c1m2_values().rand_scale; }
    bool rand_even(ScriptHost& host);

    // Datenblock (0x2a8 Byte im Original), Offsets im Kommentar.
    float timer_ = 0.0f;                            // +0x0c Zeit seit dem letzten Abschnitt
    float saved_timer_ = 0.0f;                      // +0x10 (0x919 Leutnant tot merkt, 0x939 Resurrect holt zurück)
    float run_time_ = 0.0f;                         // +0x14 Zeit seit Create (nur gezählt)
    int state_ = 0;                                 // +0x18
    bool first_sound_ = false;                      // +0x28
    bool dropship_done_ = false;                    // +0x2c
    bool ss2_ = false;                              // +0x30
    bool trooper_sound_ = false;                    // +0x34
    bool ss2a_ = false;                             // +0x38
    bool ss3_ = false;                              // +0x3c
    bool ss4_ = false;                              // +0x40
    bool cleared_ = false;                          // +0x48 alle Löcher zerstört ("Unit entering SS6")
    bool flag_4c_ = false;                          // +0x4c (Create 1, alle Löcher 0, 0x928 1; nicht gelesen)
    bool retrieval_done_ = false;                   // +0x54 Sequenz ret-in zu Ende
    int bugholes_left_ = 0;                         // +0x60
    int objective_line_ = -1;                       // Text +0x68 (char[]): zuletzt gezeigte Zeile, bei "%s %d %s" 0x292
    std::string objective_text_;                    // Text +0x68 zusammengesetzt (leer, wenn eine Zeile gilt)
    std::optional<vec3> rzone_;                     // +0x168 Knoten RZone
    bool dropship_playing_ = false;                 // +0x1a4 Instanz der Sequenz DropShip (0x92c prüft sie)
    bool sequence_busy_ = false;                    // +0x1dc
    int rzone_leave_ = 0;                           // +0x1e0 (0x914 SS7 nach "SS6"; nicht gelesen)
    float flyby_timer_ = 0.0f;                      // +0x224
    float flyby_delay_ = 0.0f;                      // +0x228
    bool flyby_active_ = false;                     // +0x22c
    std::array<game::units::UnitId, 3> group_a_{};  // +0x230 Soldaten am Knoten SS2B
    std::array<game::units::UnitId, 3> group_b_{};  // +0x23c Soldaten am Knoten SS2C
    float trooper_timer_ = 0.0f;                    // +0x260
    bool group_a_moved_ = false;                    // +0x264
    bool group_b_moved_ = false;                    // +0x268
    float effect_delay_ = 0.0f;                     // +0x298
    float effect_timer_ = 0.0f;                     // +0x29c

    // Engine: Zeiger der Ereigniswarteschlange, gezählte Löcher, erste Landung, ret-in gestartet.
    uint64_t cursor_ = 0;
    bool created_ = false;
    bool finished_ = false;
    bool landed_ = false;             // erste DropshipLanded ausgewertet (13.27 c)
    bool retrieval_started_ = false;  // ret-in einmal gestartet (+0x1cc gesetzt)
    uint32_t move_serial_ = 0;
    std::vector<game::units::UnitId> holes_seen_;  // schon gezählte Löcher (je Einheit nur ein 0x918)
};

}  // namespace restta::mission::scripts
