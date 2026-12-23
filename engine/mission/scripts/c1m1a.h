// Missionsskript C1M1A, erstes Training (Klasse 5, table_entry_init_id05_4e6ac0 0x4e6ac0: Handler
// c1m1a_message_4e6b20 0x4e6b20, Daten 0x90 Byte; docs/engine/ki-missionen.md 3.5, docs/engine.md Vorbereitung
// Welle 6, Zielkette von C1M1A). Paket w6-missionsskript.
//
// Das Original ist eine Nachrichtenfunktion mit einem Datenblock; hier eine eigene Zustandsmaschine mit denselben
// Feldern unter eigenen Namen (Offsets im Kommentar). Gelesen am Nachbau src/re/game/text_4e.cpp und text_w23_1.cpp:
//   0x4e6b20 c1m1a_message_4e6b20   Nachrichten 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten betreten, 0x915 Landung,
//                                   0x91a Terraner tot, 0x91c Bug tot, 0x927 Terraner wach, 0x931 Kamerafahrt zu Ende,
//                                   0x939 Resurrect, 0x93a Stop gedrückt, 0xc13, 0x1413 Ton zu Ende, 0x1717 Sprechkopf
//                                   zu Ende
//   0x4e7680 c1m1a_update_4e7680    Zustände 0 bis 9 (Sprungtabelle 0x4e7a88)
//   0x4e7bd0 fn_4e7bd0              Ereignisse (ein Bit je Ereignis, Dialoge SS1 bis SS14, Modi, Klappziele, Sieg)
//   0x4e7ab0 c1m1a_begin_mission_4e7ab0, 0x4e8710 c1m1a_next_objective_4e8710,
//   0x4e8680 c1m1a_player_failed_objective_4e8680, 0x4e83f0 c1m1a_player_stopped_4e83f0,
//   0x4e8480 c1m1a_get_rmb_event_4e8480, 0x4e8920 fn_4e8920 (Ziel neu starten), 0x4e8d70 c1m1a_halt_mission_4e8d70,
//   0x4e8190/0x4e84e0/0x4e8c30 Käfig und Arbeiter-Bug, 0x4e8610/0x4e8a90 Käfig auf/zu, 0x4e81b0 Sonderfiguren,
//   0x4e83a0 speed_sq_below_limit_4e83a0, 0x4e88e0 send_255_equals_4e88e0 (Verhaltensmodus der Spielfigur).
//
// Was das Original über Nachrichten an andere Objekte schickt und im Ereignissatz (game/events.h) und in ScriptHost
// kein Gegenstück hat, meldet das Skript als GameEvent ScriptSignal mit den Marken unten (Wünsche an game/events.h
// stehen im Bericht des Pakets). Logzeilen wörtlich wie das Original (Logmarken; Dialogtexte kommen nicht ins Repo).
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

// Tabellen der Exe (c1m1a_table.cpp)

// Sprechkopf-Dialog: STTH_DEF ab 0x57a728 (13 Einträge zu 24 Byte, SS6 fehlt) mit der SS-Nummer der Logzeilen.
struct C1m1aDialogue {
    int number = 0;        // SS-Nummer (Logzeilen "C1M1A: Play SSn dialogue", "End dialog C1M1A_Dialogue_SSn")
    uint32_t address = 0;  // Lage des STTH_DEF in der Exe (Logzeile 0x57ace0 "STTH_DEF=%08x")
    DialogueDef def;
};
inline constexpr int kC1m1aDialogueCount = 13;
std::span<const C1m1aDialogue> c1m1a_dialogues();
// Eintrag zur SS-Nummer, nullptr ohne.
const C1m1aDialogue* c1m1a_dialogue(int number);

// Halt einer Skriptfahrt der Kamera (camera_control_setup_4f18b0: Augpunkt und Drehung als Quaternion x, y, z, w;
// Create normiert die Quaternionen 0x57a960 bis 0x57a9a0 mit vec4_normalize_53cd80).
struct C1m1aCameraKey {
    uint32_t eye_address = 0;
    vec3 eye;
    uint32_t rotation_address = 0;
    vec4 rotation;
};
inline constexpr int kC1m1aCameraKeyCount = 3;
// 0: Start (0x57a938, 0x57a980), 1: nach 10 s (0x57a944, 0x57a990), 2: nach weiteren 4 s (0x57a950, 0x57a9a0).
std::span<const C1m1aCameraKey> c1m1a_camera_keys();

// Neustart eines Ziels (fn_4e8920, Sprungtabelle 0x4e8a78): Spielfigur an Start und Richtung, Kamera, Bits, Zähler.
struct C1m1aRestart {
    int first = 0, second = 0;  // altes Ziel +0x50 (3/4, 5/6, 7/8)
    uint32_t position_address = 0;
    vec3 position;
    uint32_t facing_address = 0;
    vec3 facing;
    uint32_t yaw_address = 0;  // Wert für 0x629 an die Kamera (dispatch_629_set_vec3_4e2440)
    float camera_yaw = 0.0f;
    uint32_t wall_address = 0;  // Zeiger auf die Notiz der Mauer (foreach_others_cb4e8850_4e8870 mit 0)
    std::string_view wall;
    uint32_t keep_bits = 0;  // Maske für +0x00
    int stop_count = 0;      // +0x70
    int objective = 0;       // neues Ziel +0x48 (12, 13, 14)
};
inline constexpr int kC1m1aRestartCount = 3;
std::span<const C1m1aRestart> c1m1a_restarts();

// Einzelwerte mit Quellenadresse (c1m1a_table.cpp, Datentest gegen die Exe).
struct C1m1aValues {
    double dialog_clear_seconds{};  // 0x55c30c 1.0: Ende eines Dialogs + diese Zeit löscht Bits 0 und 1 (Nachricht 8)
    double first_dialog_seconds{};  // 0x55c30c 1.0: Zustand 1 spielt SS1 nach dieser Zeit
    double stop_seconds{};          // 0x55c4b0 6.0: Anhalten in Zustand 3, 5, 7
    double mode_seconds{};          // 0x55c3ec 10.0: Verhaltensmodus in Zustand 4, 6, 8
    double popup_fail_seconds{};    // 0x55c358 2.0: Klappziele aktiv, danach Fehlversuch
    float stop_speed_sq{};          // 0x55c55c 0.125: speed_sq_below_limit_4e83a0
    int battle_music{};     // Leveltabelle 0x596478 Eintrag 0 +0x74 (sound_stream_close_then_play_field_74_4f2330)
    int worker_bug_type{};  // 0x1b (c1m1a_respawn_worker_bug_4e8c30, Nachricht 0x91c prüft denselben Typ)
    int poptarget_red{};    // 0x2c (ST_UNIT_TYPE_PE_POPTARGET_RED, c1m1a_find_special_units_4e81b0)
    int poptarget_green{};  // 0x2b
    int poptarget_blue{};   // 0x2a
    float poptarget_red_param{};     // 0x3da3d70a, Wert der Nachricht 0x242 an die roten Klappziele (4e81b0)
    float poptarget_blue_param{};    // 0x3d851eb8, an die blauen
    vec3 cage_position;              // 0x57a870
    vec3 worker_bug_position;        // 0x57a880
    double first_camera_seconds{};   // 0x41200000 im Code von 0x4e7ab0 (10 s)
    double second_camera_seconds{};  // 0x40800000 im Code von 0x4e6b20 (4 s)
    float camera_yaw_after_ss1{};    // 0x57a900 (pi/2), 0x629 an die Kamera nach SS1
};
const C1m1aValues& c1m1a_values();

// Namen und Pfade der Exe (Bezeichner, keine Spieltexte).
inline constexpr std::string_view kC1m1aCagePath = "Export/Pows/c1m1_bugcage.pow";  // 0x57b354
inline constexpr std::string_view kC1m1aCageOpenTrack = "open";                     // 0x57a9b0 -> 0x565598
inline constexpr std::string_view kC1m1aCageCloseTrack = "close";                   // 0x57a9b4 -> 0x563db4
inline constexpr std::string_view kC1m1aReidLabel = "Reid";                         // 0x57b2d8
inline constexpr std::string_view kC1m1aLaunch = "launch_v";                        // 0x57513c (dispatch_133_497b60)
inline constexpr std::string_view kC1m1aWall4 = "Wall4";                            // 0x57a910 -> 0x57a9c8
inline constexpr std::string_view kC1m1aWall5 = "Wall5";                            // 0x57a914 -> 0x57a9c0
inline constexpr std::string_view kC1m1aWall7 = "Wall7";                            // 0x57a918 -> 0x57a9b8

// Marken für ScriptSignal (Text)

// Klappziele: Nachricht des Originals an alle Computer-Einheiten eines Typs (send_23b_to_computer_type_4e8ae0,
// send_241_to_computer_type_4e8b50, send_242_to_computer_type_4e8bc0). a = Typ (0x2a, 0x2c), b = Wert, value =
// Gleitwert (nur 0x242). Bedeutung der Nachrichten vermutet: 0x23b aufstellen bzw. aktivieren, 0x241 scharf schalten,
// 0x242 Kennwert (Trefferfläche oder Takt).
inline constexpr std::string_view kSignalPopTarget23b = "poptarget_23b";
inline constexpr std::string_view kSignalPopTarget241 = "poptarget_241";
inline constexpr std::string_view kSignalPopTarget242 = "poptarget_242";
// Gieren der Kamera setzen (dispatch_629_set_vec3_4e2440: Nachricht 0x629 an die Kamera), value = Bogenmaß.
inline constexpr std::string_view kSignalCameraYaw = "camera_yaw";
// Käfig öffnen bzw. schließen (Animationsspur "open"/"close" des Objekts), unit = Käfig.
inline constexpr std::string_view kSignalCageOpen = "cage_open";
inline constexpr std::string_view kSignalCageClose = "cage_close";
// Mausblick prüfen an/aus (obj_flag8_set_481270), a = 1/0.
inline constexpr std::string_view kSignalMouseLook = "mouse_look";
// Landung des Strike-Teams (dispatch_133_497b60 mit "launch_v" an UNIMAN), pos = Landepunkt, value = Gieren.
inline constexpr std::string_view kSignalLaunch = "launch_v";
// Ereignissymbol am Knoten SS1 (world_icon_add_4948e0 Art 0, c1m1a_init_event_icons_4e82f0), pos = Lage.
inline constexpr std::string_view kSignalEventIcon = "event_icon";

// Bits des Datenblocks

// +0x00 (Ereignisse und Zustand). Namen nach der Wirkung im Original.
enum C1m1aBit : uint32_t {
    kBitDialogBusy = 0x1,   // Dialog läuft (set_flag1_send_1713_4e8340), bis 1 s nach dem Ende
    kBitDialogEnded = 0x2,  // Dialog zu Ende, Zeitzähler +0x5c läuft
    kBitSs1 = 0x4,
    kBitSs2 = 0x8,
    kBitSs4 = 0x10,
    kBitSs5 = 0x20,
    kBitSs7 = 0x80,
    kBitSs8 = 0x100,
    kBitSs9 = 0x200,
    kBitSs10 = 0x400,
    kBitSs11 = 0x800,
    kBitSs12 = 0x1000,
    kBitSs13 = 0x2000,
    kBitSs14 = 0x4000,
    kBitMouseLook = 0x8000,   // Knoten "Look": Rechtsklick prüfen
    kBitStopCheck = 0x10000,  // Anhalten prüfen (Zustand 3, 5, 7)
    kBitStopIssuedSs4 = 0x20000,
    kBitStopIssuedSs5 = 0x40000,
    kBitStopIssuedSs7 = 0x100000,
    kBitStealth = 0x200000,
    kBitAggressive = 0x400000,
    kBitBerserk = 0x800000,
    kBitPopup1 = 0x1000000,  // Ereignis "PopUp targets 1 activated"
    kBitPopup2 = 0x2000000,  // Ereignis "PopUp targets 2 deactivated"
    kBitPopup1Active = 0x4000000,
    kBitPopup2Done = 0x8000000,
    kBitExamTimer = 0x10000000,    // Prüfzeit +0x44 läuft
    kBitFailMission = 0x20000000,  // im nächsten Bild 0x924 mit 2 (Ziele verfehlt)
    kBitStopped = 0x40000000,      // Spielfigur steht bzw. Modus erreicht
    kBitCompleted = 0x80000000,
};
// +0x04: bestandene Modusprüfungen und Knoten SS8.
enum C1m1aBit2 : uint32_t { kBit2Stealth = 0x1, kBit2Aggressive = 0x2, kBit2Berserk = 0x4, kBit2Ss8 = 0x8 };

// Verhaltensmodus wie Antwort 0x255 der Einheit (send_255_equals_4e88e0; Farben in effect_spawn_4a48f0 0x4a48f0):
// 0 Stealth, 1 Normal, 2 Aggressive, 3 Berserk. Zuordnung zu units::Behaviour vermutet (Namen aus fn_4e7bd0).
int original_mode(game::units::Behaviour b);
// Blickziel einer Kamerahalt: Augpunkt plus Blickrichtung (Quaternion dreht (0, 0, -1), Sichtraum wie
// world/camera.h) mal distance.
vec3 camera_key_target(const C1m1aCameraKey& key, float distance);
// Abstand des Blickziels für ScriptHost::camera_move (Annahme: Vorgabeabstand von input::CameraPose; der letzte Halt
// blickt damit auf den Knoten SS1, der 30,9 m vor dem Augpunkt liegt).
inline constexpr float kC1m1aCameraTargetDistance = 32.5f;

struct C1m1aPlayEvent;  // c1m1a_trigger.cpp

class C1m1aScript final : public MissionScript {
public:
    std::string_view name() const override { return "C1M1A"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int objective() const { return objective_; }
    uint32_t bits() const { return bits_; }
    uint32_t bits2() const { return bits2_; }
    int stop_count() const { return stop_count_; }
    int failed_count() const { return failed_count_; }
    int old_objective() const { return old_objective_; }
    game::units::UnitId player() const { return player_; }
    game::units::UnitId reid() const { return reid_; }
    game::units::UnitId worker_bug() const { return worker_; }
    game::units::UnitId cage() const { return cage_; }

private:
    // Nachrichten des Originals.
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_unit_killed(ScriptHost& host, const game::GameEvent& e);   // 0x91a, 0x91c
    void on_order_issued(ScriptHost& host, const game::GameEvent& e);  // 0x93a and the move button
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_look_node(ScriptHost& host, std::string_view note);
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);
    void after_dialogue(ScriptHost& host, int number);
    void on_camera_end(ScriptHost& host);
    void on_frame(ScriptHost& host, double seconds);

    // Funktionen des Originals.
    void update(ScriptHost& host, double seconds);                       // 0x4e7680
    void update_stop_exam(ScriptHost& host, double seconds, int state);  // 0x4e7680 states 3, 5, 7
    void update_mode_exam(ScriptHost& host, double seconds, int state);  // 0x4e7680 states 4, 6, 8
    void trigger(ScriptHost& host, uint32_t ev);                         // 0x4e7bd0 (c1m1a_trigger.cpp)
    void stop_issued(ScriptHost& host, uint32_t ev);                     // 0x4e7bd0 stop issued at SS4, SS5, SS7
    void popups(ScriptHost& host, uint32_t ev);                          // 0x4e7bd0 popup targets 1 and 2
    void begin_mission(ScriptHost& host);                                // 0x4e7ab0
    void next_objective(ScriptHost& host);                               // 0x4e8710
    void player_failed(ScriptHost& host);                                // 0x4e8680
    void player_stopped(ScriptHost& host);                               // 0x4e83f0
    void get_rmb_event(ScriptHost& host);                                // 0x4e8480
    void restart_objective(ScriptHost& host);                            // 0x4e8920
    void halt_mission(ScriptHost& host);                                 // 0x4e8d70
    void respawn_worker_bug(ScriptHost& host);                           // 0x4e8c30
    void find_special_units(ScriptHost& host);                           // 0x4e81b0
    void play(ScriptHost& host, int number);                             // set_flag1_send_1713_4e8340
    void log_play(ScriptHost& host, const C1m1aPlayEvent& event);        // log_flag_send
    void show_objective(ScriptHost& host, int n) const;  // send_72b_4add70(locale_get_string_offset(0x261, n), 1)
    void open_wall_and_exam(ScriptHost& host, std::string_view wall);
    void start_exam();
    void lower_red_popups(ScriptHost& host);
    bool stop_timer_over(double seconds, double limit);  // c1m1a_timer_over (Zähler +0x44)
    bool speed_below_limit(ScriptHost& host) const;      // 0x4e83a0
    bool mode_is(ScriptHost& host, int mode) const;      // 0x4e88e0
    static std::string objective_text(const ScriptHost& host, int n);

    // Datenblock (0x90 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;           // +0x00
    uint32_t bits2_ = 0;          // +0x04
    vec3 rzone_;                  // +0x30..+0x38 Lage des Knotens "RZone"
    double timer_ = 0.0f;         // +0x40 Zeit seit dem letzten Ereignis (Nachricht 8 zählt weiter)
    double stop_timer_ = 0.0f;    // +0x44 Prüfzeit (nur beim Prüfen weitergezählt)
    int objective_ = 0;           // +0x48
    int halted_objective_ = 0;    // +0x4c (c1m1a_halt_mission_4e8d70)
    int old_objective_ = 11;      // +0x50 (Create setzt 0xb)
    double dialog_timer_ = 0.0f;  // +0x5c
    game::units::UnitId reid_ = game::units::kNoUnit;       // +0x64 Major Reid
    game::units::UnitId player_ = game::units::kNoUnit;     // +0x68 Spielfigur (HUD 0x71d)
    game::units::UnitId worker_ = game::units::kNoUnit;     // +0x6c Arbeiter-Bug
    int stop_count_ = 0;                                    // +0x70 bestandene Anhalteprüfungen
    int failed_count_ = 0;                                  // +0x74 Fehlversuche
    game::units::UnitId cage_ = game::units::kNoUnit;       // +0x78 Käfig
    int popup_red_ = 0, popup_green_ = 0, popup_blue_ = 0;  // +0x84, +0x88, +0x8c
    int camera_tag_ = 0;  // Feld +0x68 der Kamerasteuerung 0x5b859c (2: erste Fahrt, 3: zweite)

    // Engine: Zeiger der Ereigniswarteschlange, Rechtsklick seit "Look" (obj_value64_if_flags_481240), Befehle.
    uint64_t cursor_ = 0;
    bool cursor_set_ = false;
    bool rmb_pending_ = false;
    float rmb_hold_ = 0.0f;
    uint32_t last_move_serial_ = 0;
    uint32_t last_stop_serial_ = 0;
    bool stop_event_ = false;  // UnitStopped der Spielfigur seit dem letzten Bild
    bool created_ = false;
};

// Neues Skript C1M1A (für mission/script_registry).
std::unique_ptr<MissionScript> make_c1m1a();

}  // namespace restta::mission::scripts
