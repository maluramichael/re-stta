// Missionsskript C1M3, zweiter Kampagneneinsatz (Klasse 10, table_register_10_4b2f80 0x4b2f80: Handler fn_4b2fe0
// 0x4b2fe0, Daten 0x170 Byte; docs/engine/ki-missionen.md 3.5). Paket w7-skripte-c1m2, seit Welle 8 (w8-c1m2) nur
// noch über die gemeinsamen Ereignisse aus game/events.h (Entscheidung 13.27).
//
// Gelesen am Nachbau (src/re/game/text_w24_7.cpp, naked asm) und am Decompilat:
//   0x4b2fe0 fn_4b2fe0                         Nachrichten 1, 2, 8, 0x913, 0x915, 0x918 bis 0x91c, 0x927, 0x928, 0x929,
//                                              0x935, 0x939, 0xc13, 0x1413, 0x1717, 0x1c14
//   0x4b3ba0 c1m3_state_update_4b3ba0          Zustand +0x5c: 0 Beginn, 1/2 Suche, 3, 4 Rückholung, 5 Halt
//   0x4b3d30 fn_4b3d30                         Ereignisse (ein Bit je Ereignis in +0x00)
//   0x4b3cb0 c1m3_begin_mission_4b3cb0, 0x4b4070 c1m3_create_in_game_units_4b4070 (fn_4b4c50 je Verwundetem),
//   0x4b41a0 c1m3_find_special_units_4b41a0 (c1m3_found_plasma_bug_4b4200), 0x4b4270 c1m3_init_event_icons_4b4270,
//   0x4b4330 list_slots_init_4b4330, 0x4b4410 c1m3_set_retrieval_zone_4b4410, 0x4b4490
//   c1m3_begin_camp_fire_scene_4b4490, 0x4b4e90 c1m3_timer_reset_4b4e90, 0x4b4f10 c1m3_halt_mission_4b4f10,
//   0x4b4f60 timer_random_effect_near_5b7f18_4b4f60.
//
// Zielkette (Bits in +0x00, Zustand +0x5c; Zieltexte Locale 0x295 + 1 + Zustand mit Zahl "%s (%d %s)" 0x56e440):
//
//   Zustand/Bit      wartet auf                         Auslöser (Original -> Engine)            danach
//   Create           -                                  Nachricht 1                              RZone angelegt
//                                                                                                (RetrievalZone
//                                                                                                Create, b = 1)
//   0                erstes Bild                        Nachricht 8                              "Begin mission", 0x915
//                                                                                                an sich selbst:
//                                                                                                Lagerfeuer, Zustand 1,
//                                                                                                Zieltext 0x297
//   1/2, Bit 4       Zeit +0x4c über 4 s (0x55c3b0)     Nachricht 8                              Dialog SS1A
//   Dialog SS1A      Ende                               0x1717 -> DialogueFinished               Zustand 1, Zieltext
//                                                                                                0x297 mit Zahl
//   Wecken           Terraner höchstens 10 m neben      unit_order_step_41fce0: 0x927 ->         UnitAwake
//                    einem Verwundeten                  wake_wounded
//   Bit 8            alle sechs Verwundeten wach        0x927 -> UnitAwake                       "Found all wounded
//                                                                                                troopers", Dialog SS1B
//   Dialog SS1B      Ende                               DialogueFinished                         Zeiger auf die
//                                                                                                Plasma-Bugs, Zustand 2
//   Bit 0x40         Plasma-Bugs (Typ 0x15) tot         0x91c -> UnitKilled mit a = 0x15          bei 2 übrig SS3, bei
//   1
//                                                                                                SS4 (nur Zustand 2)
//   1/2, Bit 0x80    Bits 8 und 0x40, kein Dialog       Nachricht 8                              Dialog SS2
//   Dialog SS2       Ende                               DialogueFinished                         Bit 0x100 "Cleared for
//                                                                                                retrieval": Uhr 210 s,
//                                                                                                Zone aktiv (Retrieval-
//                                                                                                Zone Activate),
//                                                                                                Zustand 3
//   3                nächstes Bild                      Nachricht 8                              Zustand 4
//   Bit 0x200        Leutnant ruft die Rückholung       0x928 -> RetrievalCalled                 Sequenz ret_in,
//                                                                                                Zustand 4
//   Bit 0x400        Ende der Sequenz ret_in            0xc13 -> SequenceEnded (a = 1)           "Retrieval boat
//                                                                                                landed", Zone frei
//                                                                                                (RetrievalZone Unlock)
//   4, Bit 0x800     kein Strike-Team mehr am Boden     Nachricht 8 (unit_count_flag_filter_    Sequenz ret_out,
//                                                       497ba0); Einsteigen: UnitRetrieved       Siegmusik
//   4, Bit 0x1000    Zeit +0x4c über 24 s (0x55c844)    Nachricht 8                              "Mission completed",
//                                                                                                0x924 mit (1, 5): Sieg
//
// Niederlage: Uhr der Taktikkarte abgelaufen (0x929, im Original vom HUD) vor Bit 0x800: "Mission failed - time
// elapsed", 0x924 mit 2. Leutnant tot (0x919): "Lieutenant killed." und Halt (Zustand 5); den Ausgang meldet die
// Steuerung (MissionOutcome::LieutenantDead). Ein toter Verwundeter (0x91a) blockiert die Kette (ORIGINAL).
//
// Ereignisse (13.27): liest UnitAwake, UnitKilled, DialogueFinished, SequenceEnded, RetrievalCalled, UnitRetrieved
// und die Eingangsmarke kSignalFlybyEnd (c1m2.h); schreibt SequenceStart (mission::start_sequence, a = Index in
// c1m3_sequences()) und RetrievalZone (Create, Activate, Unlock). Das Boot gilt als gelandet, wenn ret_in endet
// (0xc13); fn_4b2fe0 behandelt 0x917 nicht, RetrievalBoatLanded liest das Skript darum nicht. Die einzige Landung des
// Originals ist 0x915, die c1m3_begin_mission_4b3cb0 sich selbst schickt (C1M3 hat kein Landungsschiff, das Strike-Team
// steht am Lagerfeuer); DropshipLanded der Engine (Tabellenlandung, 13.20) ist darum nie die erste Landung und wird
// nicht ausgewertet (13.27 c). Ohne eigene Art bleiben die Marken mit Präfix "c1m3_" unten (13.27 d).
//
// Wecken: Im Original gehört es zum Schritt jeder Einheit (unit_order_step_41fce0 0x41fce0, nach der Animation
// unit_event_cb_4207c0): eine schlafende Einheit (+0x18 Bit 0x1000000) mit +0x28 Bit 0x80000 (das Skript setzt 0x41c
// mit 0xc0000) meldet 0x927, sobald eine andere Einheit der eigenen Seite höchstens sqrt(0x55c318 = 100) = 10 m
// entfernt ist. Seit Welle 10 ist das die Regel mission::WakeSystem (13.75, mission/wake.h); das Skript reagiert nur
// noch auf UnitAwake. Bis die Integration das System an den Abnahmeläufen geprüft hat, weckt wake_wounded die sechs
// Verwundeten noch selbst, aber nur, solange kein System geweckt hat (UnitAwake mit Wecker in other); jede Meldung
// zählt je Platz nur einmal. Die Integration entfernt wake_wounded (entfällt mit der Integration von Welle 10).
// ABWEICHUNG: Ohne Animation des Aufstehens kommt die Meldung sofort.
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

// ---------------------------------------------------------------- Tabellen der Exe (c1m3_table.cpp)

// Sprechkopf-Dialoge: STTH_DEF ab 0x56dec0, fünf Einträge zu 24 Byte. Name wie in den Logzeilen
// "C1M3: End dialog C1M3_Dialogue_SS1A (...)" (0x56e1cc ...).
struct C1m3Dialogue {
    int number = 0;
    uint32_t address = 0;
    std::string_view name;  // "C1M3_Dialogue_SS1A"
    uint32_t end_log = 0;   // Logzeile beim Ende (0x56e1cc ...)
    DialogueDef def;
};
inline constexpr int kC1m3DialogueCount = 5;
inline constexpr int kC1m3DialogueSs1a = 0;  // 0x56dec0
inline constexpr int kC1m3DialogueSs1b = 1;  // 0x56ded8
inline constexpr int kC1m3DialogueSs2 = 2;   // 0x56def0
inline constexpr int kC1m3DialogueSs3 = 3;   // 0x56df08
inline constexpr int kC1m3DialogueSs4 = 4;   // 0x56df20
std::span<const C1m3Dialogue> c1m3_dialogues();
const C1m3Dialogue* c1m3_dialogue(int number);

// Skriptsequenzen (Create: +0x0c, +0x10, +0x14; gestartet mit table_instance_new_1f_51ba50(def, 0, 0)). Das Skript
// startet sie über mission::start_sequence mit a = index. flags: kSequenceCamera nur für ret_out ("Camera" N0C0=1 1);
// ret_in hat eine Komponente "Camera" ohne Befehl, c1m3init keine; Datentest.
struct C1m3Sequence {
    int index = 0;
    uint32_t address = 0;
    std::string_view path;
    int32_t flags = 0;  // Schalter für SequenceStart (b)
};
inline constexpr int kC1m3SequenceCount = 3;
inline constexpr int kC1m3SequenceInit = 0;    // c1m3init (Lagerfeuer, Plätze "Trooper%02d", Fire01, Fire02)
inline constexpr int kC1m3SequenceRetIn = 1;   // Rückholboot landet
inline constexpr int kC1m3SequenceRetOut = 2;  // Rückholboot fliegt ab
std::span<const C1m3Sequence> c1m3_sequences();

// Verwundete Soldaten (fn_4b4c50 Fall 0 bis 5 über fn_4f2740): Lage 0x56dfb0 + 12 i, Richtung 0x56dff8 + 12 i,
// Gesundheit mal 0x56e040 + 4 i (c1m3_create_in_game_units_4b4070), Name über den Zeiger 0x56df94 + 4 i.
struct C1m3Trooper {
    int type = 0;  // erster Wert an fn_4f2740 (0x7a ST_UNIT_TYPE_TERRAN_MI_0, 0x78 ST_UNIT_TYPE_TERRAN_MEDIC)
    int face = 0;  // zweiter Wert (0x1c bis 0x21, vermutet Gesicht)
    int rank = 0;  // dritter Wert (2, 0, 0, 0, 0, 3; vermutet Rang)
    int item = 0;  // letzter Wert (0x9c, 0, ..., 0xac; vermutet Ausrüstung)
    vec3 position;
    vec3 direction;
    float health = 1.0f;  // Faktor auf die Gesundheit
    uint32_t name_address = 0;
    std::string_view name;  // Bezeichner der Einheit (strcpy_at_100_49b310), auch in der Logzeile 0x56e4c0
};
inline constexpr int kC1m3TrooperCount = 6;
std::span<const C1m3Trooper> c1m3_troopers();

// Lagerfeuer: Vorgaben 0x56df38 (Fire01, im Original durch den Eintrag "Fire01" der Sequenz c1m3init ersetzt),
// 0x56df48 (Fire02, ebenso), 0x56df58, 0x56df68 (fest; dort auch Hindernisse im Wegnetz, Radius 3.0).
inline constexpr int kC1m3FireCount = 4;
std::span<const vec3> c1m3_fires();

struct C1m3Values {
    float dialog_clear_seconds;                  // 0x55c358 2.0: Bits 0 und 1 nach dem Ende eines Dialogs
    float ss1a_seconds;                          // 0x55c3b0 4.0
    float completed_seconds;                     // 0x55c844 24.0: nach "Play retrieval out"
    float retrieval_seconds;                     // 0x43520000 210.0 im Code von fn_4b3d30 (Uhr der Taktikkarte)
    float timer_min_seconds;                     // 0x55c848 52.5: c1m3_timer_reset_4b4e90 (Resurrect)
    float rand_scale;                            // 0x55c4ac
    float effect_period_min;                     // 0x55c3ec 10.0
    float explosion_height;                      // 0x55c310 20.0
    float far_offset;                            // 0x55c640 70.0
    float full_turn;                             // 0x55c47c
    float near_offset;                           // 0x55c52c 50.0
    float flare_height;                          // 0x42f00000 120.0 im Code von 0x4b4f60
    float fire_light_radius;                     // 0x40400000 3.0 (send_1c13_light_4b4ae0)
    float fire_light_range;                      // 0x41a00000 20.0
    vec3 landing_point;                          // 0x56df38 (Wert vor dem Lagerfeuer, Logzeile "Landing point")
    vec3 landing_direction;                      // 0x56df88
    int plasma_type;                             // 0x15 (c1m3_found_plasma_bug_4b4200)
    int max_plasma;                              // 3 (C1M3_MAX_PLASMA_BUGS, 0x56e820)
    int awake_sound;                             // 0x183 (0x927)
    int fire_sound;                              // 0x87 (sound_entry_find_play_4b48b0)
    int sound_group;                             // 0x80
    int battle_music;                            // Leveltabelle 0x596478 Eintrag 5 (C1M3) +0x74 = 0xc
    int retrieval_music;                         // 7 (sound_stream_play_4f5260 bei "Cleared for retrieval")
    int victory_music;                           // 8 (sound_stream_close_then_play_8_4f2350)
    int explosion_sound_a, explosion_sound_b;    // 0x317, 0x315
    int explosion_effect_a, explosion_effect_b;  // 0x24, 0x23
    int flare_instance;                          // 0x7b
    int rzone_entry_flags;   // 1: c1m3_set_retrieval_zone_4b4410 ruft table_add_entry_4f2a80(RZone, 1, 0)
    float wake_distance_sq;  // 0x55c318 100.0: Quadrat der Entfernung zum Wecken (unit_order_step_41fce0)
};
const C1m3Values& c1m3_values();

inline constexpr std::string_view kC1m3RZone = "RZone";               // 0x56ddcc
inline constexpr std::string_view kC1m3TrooperEntry = "Trooper%02d";  // 0x56e900 (Einträge der Sequenz c1m3init)

// Locale-Zeilen (locale_get_string_offset(0x295, n) = Zeile 0x296 + n; locale_get_string 0x29c, 0x29d).
inline constexpr int kC1m3TextBase = 0x295;
constexpr int c1m3_text(int n) {
    return kC1m3TextBase + 1 + n;
}
inline constexpr int kC1m3TextCountSuffix = 0x29c;  // dritter Teil von "%s (%d %s)"
inline constexpr int kC1m3TextFailed = 0x29d;       // Grund der Niederlage (set_string_copy_4f25b0)

// Bits in +0x00.
enum C1m3Bit : uint32_t {
    kC1m3DialogBusy = 0x1,   // set_flag1_send_1713_4e8340
    kC1m3DialogEnded = 0x2,  // bis 2 s nach dem Ende ("Dialog timer cleared")
    kC1m3Ss1a = 0x4,
    kC1m3AllFound = 0x8,
    kC1m3Ss3 = 0x10,
    kC1m3Ss4 = 0x20,
    kC1m3PlasmaDead = 0x40,
    kC1m3Ss2 = 0x80,
    kC1m3Cleared = 0x100,         // SGF_C1M3_CLEARED_FOR_RETRIEVAL
    kC1m3RetrievalStart = 0x200,  // SGF_C1M3_RETRIEVAL_START
    kC1m3BoatLanded = 0x400,
    kC1m3RetrievalOut = 0x800,
    kC1m3Completed = 0x1000,
};

// ---------------------------------------------------------------- Marken für ScriptSignal (Text), 13.27 d

// Ausgehend (ohne eigene Art in game/events.h):
// Lagerfeuer i (send_1c13_light_4b4ae0 und spawn_smoke_c1m3_4b4910): a = i, pos = Feuer, value = Lichtweite.
inline constexpr std::string_view kSignalC1m3Fire = "c1m3_fire";
// Hindernis im Wegnetz (net_object_add_489930 an Feuer 3 und 4, Radius 3.0): pos, value = Radius.
inline constexpr std::string_view kSignalC1m3Obstacle = "c1m3_obstacle";
// Platz aus der Sequenz c1m3init ("Trooper%02d", 0x24b an die Einheit): unit, a = Nummer.
inline constexpr std::string_view kSignalC1m3Place = "c1m3_place";
// Ereignissymbol über einem Verwundeten (world_icon_add_4948e0 Art 2), a = Platz 0..5, b = 1 an, 0 weg, unit, pos.
inline constexpr std::string_view kSignalC1m3Icon = "c1m3_icon";
// Zeiger (list_entry_add_4f9b40): a = 0..2 Plasma-Bug, 3 Lager (Feuer 3); b = 1 zeigen, 0 verbergen; unit, pos.
inline constexpr std::string_view kSignalC1m3Pointer = "c1m3_pointer";
// Verwundeter schließt sich dem Strike-Team an (unit_slot_assign_4f1fa0): unit.
inline constexpr std::string_view kSignalC1m3Join = "c1m3_join";
// Uhr der Taktikkarte (set_view_params_4f9ce0, send_b1d_via_5b7efc_4f9d90): value = Sekunden, b = 1 läuft, 0 steht.
inline constexpr std::string_view kSignalC1m3Timer = "c1m3_timer";
// Explosion bzw. Leuchtkörper wie C1M2 (Art in a, pos, value).
inline constexpr std::string_view kSignalC1m3Ambient = "c1m3_ambient";
// Eingehend nur "flyby_end" (kSignalFlybyEnd in c1m2.h, 0x1c14, nur Logzeile).

class C1m3Script final : public MissionScript {
public:
    std::string_view name() const override { return "C1M3"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    int state() const { return state_; }
    uint32_t bits() const { return bits_; }
    int troopers_left() const { return troopers_left_; }
    int plasma_left() const { return plasma_left_; }
    const std::array<game::units::UnitId, 6>& troopers() const { return troopers_; }
    float retrieval_left() const { return retrieval_left_; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e);
    void on_landed(ScriptHost& host);                                       // 0x915
    void wake_wounded(ScriptHost& host);                                    // 0x41fce0 für die Verwundeten
    void on_awake(ScriptHost& host, game::units::UnitId unit);              // 0x927
    void on_unit_killed(ScriptHost& host, const game::GameEvent& e);        // 0x918, 0x919, 0x91a, 0x91c
    void on_dialogue_finished(ScriptHost& host, const game::GameEvent& e);  // 0x1717
    void on_sequence_end(ScriptHost& host, int index);                      // 0xc13
    void start_sequence(ScriptHost& host, int index);                       // table_instance_new_1f_51ba50
    void zone(ScriptHost& host, int action);                                // RetrievalZone an RZone
    void on_call_retrieval(ScriptHost& host);                               // 0x928
    void on_timer_expired(ScriptHost& host);                                // 0x929
    void on_frame(ScriptHost& host, double seconds);                        // 8
    void update(ScriptHost& host);                                          // 0x4b3ba0
    void trigger(ScriptHost& host, uint32_t ev);                            // 0x4b3d30
    void begin_mission(ScriptHost& host);                                   // 0x4b3cb0
    void camp_fire(ScriptHost& host);                                       // 0x4b4490
    void halt(ScriptHost& host);                                            // 0x4b4f10
    void ambient(ScriptHost& host, double seconds);                         // 0x4b4f60
    int on_ground(ScriptHost& host) const;                                  // unit_count_flag_filter_497ba0
    int slot_of(game::units::UnitId unit) const;                            // find_slot_tablecc_4b4460
    void show_count(ScriptHost& host, int count);                           // "%s (%d %s)" mit Zeile des Zustands
    void play(ScriptHost& host, int number);
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0, float value = 0.0f,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {});
    int rand(ScriptHost& host) { return host.rng().next(); }
    float rand_unit(ScriptHost& host);
    bool rand_even(ScriptHost& host) { return (rand(host) & 1) == 0; }

    // Datenblock (0x170 Byte im Original), Offsets im Kommentar.
    uint32_t bits_ = 0;                              // +0x00
    uint32_t joined_ = 0;                            // +0x04 Verwundete im Strike-Team (Bit je Platz)
    vec3 landing_point_, landing_direction_;         // +0x24, +0x30
    std::optional<vec3> rzone_;                      // +0x3c, Knoten +0x16c
    float timer_ = 0.0f;                             // +0x4c
    float stopped_at_ = 0.0f;                        // +0x58 Uhr beim Halt
    int state_ = 0;                                  // +0x5c
    int saved_state_ = 0;                            // +0x60
    float dialog_timer_ = 0.0f;                      // +0xb4
    std::array<game::units::UnitId, 6> troopers_{};  // +0xcc
    int trooper_count_ = 0;                          // +0xe4
    int troopers_left_ = 0;                          // +0xe8
    std::array<bool, 6> icon_{};                     // +0x84 Ereignissymbole
    int plasma_left_ = 0;                            // +0x104
    std::array<game::units::UnitId, 3> plasma_{};    // +0x10c
    float effect_delay_ = 0.0f;                      // +0x124
    float effect_timer_ = 0.0f;                      // +0x128

    // Engine: Uhr der Taktikkarte (im Original HUD), Zeiger, Einheiten an Bord, ret_in gestartet.
    bool retrieval_running_ = false;
    bool retrieval_started_ = false;
    float retrieval_left_ = 0.0f;
    uint64_t cursor_ = 0;
    bool created_ = false;
    bool finished_ = false;
    std::vector<game::units::UnitId> retrieved_;
    // Engine (13.75): verarbeitetes Wecken je Platz (jede Meldung zählt nur einmal) und ob schon ein System der
    // Einheiten weckt (UnitAwake mit Wecker); dann weckt das Skript nicht mehr selbst.
    uint32_t woken_ = 0;
    bool system_wakes_ = false;
};

}  // namespace restta::mission::scripts
