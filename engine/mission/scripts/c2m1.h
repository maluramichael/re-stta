// Missionsskript C2M1 (Klasse 15, table_entry_set_0f_4caa40: Handler entry_f_message_4caaa0 0x4caaa0, Daten 0x480
// Byte; Eiswelt "ice"). Paket w9-skripte-c2. Gelesen am Nachbau (src/re/game/text_w24_8.cpp) und am Dekompilat; Hilfen
// 0x4cdb80 bis 0x4cfec0, Türklasse 0xc1 (fn_46f6c0), Sequenzklasse SSC2M1INIT (entry_4e_message_509190).
//
// Zielkette (Zustand +0x110; Zieltexte Locale 0x2d3 bis 0x2d8):
//   Zustand | wartet auf                                  | Auslöser (GameEvent)                  | danach
//   0       | Landung, 6 s (Nachricht 6)                  | DropshipLanded, Zeit                  | Bishop im Team,
//   0x2d3 0       | Soldat bei SS2                              | ScriptSignal node:SS2                 | 1; 0x2d4
//   (Flammenwerfer)
//           |                                             |                                       | bzw. 0x2d6 (ohne)
//   0       | Soldat bei SS11, SS12 oder SS13             | node:SS11.. (2. Welle)                | 1; 0x2d5 bzw. 0x2d6
//   1       | drei Schneehügel schmelzen                  | UnitKilled Bauwerk nahe der Punkte    | Tore bedienbar,
//   0x2d5 1       | Tor öffnen oder Torwand zerstört            | ScriptSignal c2m1_door_use, UnitKilled| 2; 0x2d7 2 |
//   Bishop bei SS3                              | node:SS3 (nur Bishop)                 | Haupttor auf, Bishop hinein
//   2       | Bishop bei BASE, Haupttor zu                | node:BASE, Torzeit                    | 3
//   3       | 5 s                                         | Zeit                                  | 4; 0x2d8, Uhr 180 s
//   4       | Ende Dialog 2                               | DialogueFinished                      | 3. Welle
//   4       | 30 s, Haupttor auf, Bishop bei SS3, Tor zu  | Zeit, node:SS3, Torzeit               | 5; Rückholzone, Uhr
//   60 s,
//           |                                             |                                       | 4. Welle, zwei
//           Tanker
//   5       | Ruf, RetIN zu Ende, alle an Bord            | RetrievalCalled, SequenceEnded,       | 6; RetOUT, Musik 8
//           |                                             | UnitRetrieved                         |
//   6       | RetOUT zu Ende                              | SequenceEnded                         | Sieg (0x924 mit 1)
//   7       | Bishop tot (Locale 0x319) bzw. Leutnant tot | UnitKilled                            | Niederlage
// Läuft die zweite Uhr (60 s) ab, folgt 15 s später die Sprengung der Basis (Effekte und Stoß, keine Niederlage).
// Töten die Spieler die Tanker nicht, schmelzen sie nach 200 bzw. 260 s die Brücken B1 und B2.
//
// Türen: Die vier Tore sind im Original Einheiten der Klasse 0xc1 (Haupttor Typ 0x24 am Sequenzpunkt Point01, drei
// Außentore Typ 0x2d an DoorPoint1..3), angelegt von der Sequenzklasse SSC2M1INIT. Die Engine hat keine Türklasse;
// das Skript spiegelt Zustand und Zeiten (C2Door, kC2DoorSeconds) und meldet die Befehle als
// Marke c2m1_door. Ein Spieler bedient ein freigeschaltetes Tor mit der Marke c2m1_door_use (0x22f).
//
// Marken (a, b, pos, value):
//   ein  c2m1_door_use  a = Tor 1..3 (Bedienen durch den Spieler, Nachricht 0x22f an das Tor)
//   aus  c2m1_door      a = Tor 0..3, b = 0x23b öffnen, 0x23c schließen, 0x241 bedienbar, 0x23e zerstört, pos
//        BugholeControl a = Datei-id des Lochs (bh_*.txt), b = 0x342 aktiv, 0x343 inaktiv, 0x344 wecken, 0x345
//                       Zeit (value ms), 0x346 Zahl (value), beide im Modus speziell, 0x35e Tanker nach pos; immer mit
//                       kBugholeOnlyLast (ein Loch je Datei-id)
//        c2m1_bugs_move pos = Ziel (0x317 an alle Bugs bzw. 0x32c im Umkreis; a = 0 alle, sonst Radius in m)
//        c2m1_countdown a = 1 Uhr an (value s), 0 aus
//        c2m1_turret    unit = Geschütz Twin80 bei einem geschmolzenen Hügel (0x1c1e)
//        c2m1_bridge    a = Brücke 1 oder 2 geschmolzen (MeltingBridge1/2, Knoten B1/B2 gesperrt)
//        c2m1_nuke      a = Stufe 0..4 der Sprengung (Effekte, Modelle der Basis), pos = Mitte
//        c2m1_icon      a = Platz (0 SS2, 1 Hügel, 2 SS3), b = 1 zeigen, 0 entfernen, pos
//        c2m1_unit      unit = Einheit, b = Nachricht (0x319 Tanker, 0x31b Tanker greift an, 0x27e Salut)
#pragma once

#include "game/turrets.h"
#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// Tabellen der Exe (c2m1_table.cpp)

// 0: Bishop dabei (0x573f28), 1: SS2 (0x573f40), 2: Verteidigen (0x573f58), 3: Uhr 180 s abgelaufen (0x573f88).
std::span<const ChapterDialogue> c2m1_dialogues();

enum C2m1Sequence : int { kC2m1SeqInit, kC2m1SeqDropShip, kC2m1SeqSs3, kC2m1SeqSs3b, kC2m1SeqRetIn, kC2m1SeqRetOut };
// Alle sechs lädt Create; SS3 und SS3B startet der Handler nie.
std::span<const ChapterSequence> c2m1_sequences();

struct C2m1Values {
    vec3 bishop_start;                    // 0x4ce8a0: (983.98, 103.46, 7.8), Blick (0, 1, 0)
    vec3 bishop_disembark;                // 0xc1c: (975.5, 133, 8.2)
    vec3 bishop_inside;                   // 0x921 Haupttor offen in Zustand 2: (198.5, 1088.4, 18.6)
    std::array<vec3, 3> walls;            // 0x4cdb80: Torwände (Typ 0x41) vor den Außentoren 1..3
    std::array<vec3, 3> doors;            // DoorPoint1..3 in c2m1_INIT.SSE (cm / 100)
    vec3 main_door;                       // Point01
    std::array<vec3, 3> mounds;           // 0x573bb8, 0x573bc4, 0x573bd0
    std::array<vec3, 2> tankers;          // 0x4cefe0
    std::array<float, 2> tanker_yaw{};    // aus den Richtungen dort
    std::array<vec3, 2> bridge_sound;     // 0x93e, 0x93f
    vec3 nuke_centre;                     // 0x573be0
    std::array<vec3, 14> nuke_dust;       // 0x573d1c, z - 4: dust before the end
    float mound_radius{};                 // 5
    double disembark_seconds{};           // 6 (timer_ms_add 6000)
    float defend_after{};                 // 5 (Zustand 3)
    float door_again{};                   // 30 (Zustand 4)
    double defend_countdown{};            // 180
    double retrieval_countdown{};         // 60
    double nuke_seconds{};                // 15
    double wave2_seconds{};               // 90
    double wave3_seconds{};               // 165
    std::array<float, 2> bridge_block{};  // 193, 253: Knoten B1/B2 gesperrt
    std::array<float, 2> bridge_melt{};   // 200, 260
    int objective_start{};                // 0x2d3
    int objective_mounds{};               // 0x2d4
    int objective_doors{};                // 0x2d5
    int objective_noflame{};              // 0x2d6
    int objective_ss3{};                  // 0x2d7
    int objective_defend{};               // 0x2d8
    int failure_bishop{};                 // 0x319
    int battle_music{};                   // Leveltabelle C2M1 +0x74
    int victory_music{};                  // 8
    int sound_group{};                    // 0x1000
    int wall_type{};                      // 0x41 ST_UNIT_TYPE_PE_FORTWALL
    int bishop_type{};                    // 0x80 ST_UNIT_TYPE_TERRAN_MI_BISHOP
    int tanker_type{};                    // 0x19 ST_UNIT_TYPE_BUG_TANKER
    int twin_type{};                      // 0xc7 ST_UNIT_TYPE_WEAPON_TWIN80
    int flame_first{};                    // 0x9e
    int flame_last{};                     // 0x9f
    std::array<int, 2> bridge_effect{};   // 0xb3, 0xb4
    int nuke_effect{};                    // 0x31e
    int door_effect{};                    // 0x316 (Tor zerstört)
};
const C2m1Values& c2m1_values();

// Marken

inline constexpr std::string_view kSignalC2m1DoorUse = "c2m1_door_use";
inline constexpr std::string_view kSignalC2m1Door = "c2m1_door";
inline constexpr std::string_view kSignalC2m1BugsMove = "c2m1_bugs_move";
inline constexpr std::string_view kSignalC2m1Countdown = "c2m1_countdown";
inline constexpr std::string_view kSignalC2m1Turret = game::kSignalC2m1Turret;
inline constexpr std::string_view kSignalC2m1Bridge = "c2m1_bridge";
inline constexpr std::string_view kSignalC2m1Nuke = "c2m1_nuke";
inline constexpr std::string_view kSignalC2m1Icon = "c2m1_icon";
inline constexpr std::string_view kSignalC2m1Unit = "c2m1_unit";

// The wall in front of an outer door: seen by AI and weapons (flag 0x400000 in the object grid) or not.
enum class C2m1Wall : uint8_t { Hidden, Targetable };

class C2m1Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C2M1"; }

    int state() const { return state_; }
    int wave() const { return wave_; }
    const C2Door& door(int i) const { return doors_[static_cast<size_t>(i)]; }
    game::units::UnitId bishop() const { return bishop_; }
    game::units::UnitId wall(int i) const { return walls_[static_cast<size_t>(i)]; }
    game::units::UnitId tanker(int i) const { return tankers_[static_cast<size_t>(i)]; }
    int mounds() const { return mounds_; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c2m1_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m1_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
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

    void join_bishop(ScriptHost& host);                              // Nachricht 6
    static game::units::Unit* door_unit(ScriptHost& host, int i);    // Einheit des Tors (0 Haupttor), sonst nullptr
    void door_command(ScriptHost& host, int i, DoorMove direction);  // 0x23b / 0x23c
    void use_door(ScriptHost& host, int i);                          // 0x22f
    void door_done(ScriptHost& host, int i, bool open);              // 0x921
    void door_destroyed(ScriptHost& host, int i);                    // 0x23e
    void set_wall(ScriptHost& host, int i, C2m1Wall wall);           // Flag 0x400000 der Torwand
    static void block_main_link(ScriptHost& host, bool blocked);     // Kante des Haupttors (0x23d)
    static void cost_class(ScriptHost& host, game::units::UnitId unit, int32_t cls);  // Nachricht 0x20
    void mound_destroyed(ScriptHost& host, int index, vec3 pos);
    void enter_ss3_state(ScriptHost& host);           // Zustand 2
    void second_wave(ScriptHost& host, int variant);  // c2_computer_setup_4ceb50
    void third_wave(ScriptHost& host);                // props_reset_by_variant_4cec70
    void fourth_wave(ScriptHost& host);               // spawn_two_units_set_2c8_4cefe0
    void retrieval_open(ScriptHost& host);            // Zustand 4 -> 5
    // Nachricht an das eine Loch der Datei-id, das das Skript kennt.
    static void one_hole(ScriptHost& host, int id, const HoleMessage& message);
    static void bugs_move(ScriptHost& host, std::string_view note, float radius = 0.0f);
    static void icon(ScriptHost& host, int slot, Icon shown, vec3 pos = {});
    std::string_view variant_node() const;

    // Knoten (0x913), one function per group of notes.
    void late_wave();
    void node_gate(ScriptHost& host, std::string_view note);  // SS11, SS12, SS13
    void node_ss2(ScriptHost& host);
    void node_ss3(ScriptHost& host, bool bishop);
    void bishop_leaves(ScriptHost& host);
    void bishop_returns(ScriptHost& host);
    void node_stb(ScriptHost& host, std::string_view note);  // STB1, STB2

    // Je Bild (Nachricht 8), in the order of the handler.
    void frame_timers(ScriptHost& host, float dt);
    void frame_state(ScriptHost& host, float dt);
    void frame_bridges(ScriptHost& host, float dt);
    void frame_nuke(ScriptHost& host, float dt);
    void frame_waves(ScriptHost& host);

    int state_ = 0;              // +0x110
    int wave_ = 0;               // +0x24
    bool wave_pending_ = false;  // +0x2c8
    double timer_ = 0.0;         // +0x18 (float in the original)
    float join_in_ = -1.0f;      // Zeitgeber 6000 ms
    float nuke_left_ = 15.0f;    // +0x36c
    bool nuke_ = false;          // +0x370
    int nuke_step_ = 0;
    int variant_ = 0;  // +0x1f4
    int mounds_ = 0;   // +0x350
    // einmalige Auslöser
    bool first_gate_ = false;      // +0x40
    bool late_wave_ = false;       // +0x58
    bool ss2_ = false;             // +0x38
    bool bishop_out_ = false;      // +0x48
    bool base_ = false;            // +0x4c
    bool bishop_back_ = false;     // +0x50
    bool defend_started_ = false;  // +0x44
    bool door_again_ = false;      // +0x54
    bool main_closed_ = false;     // +0x1d4
    bool stb1_ = false;            // +0x6c
    bool stb2_ = false;            // +0x70
    bool bishop_dead_ = false;
    std::array<C2Door, 4> doors_{};
    game::units::UnitId bishop_ = game::units::kNoUnit;
    std::array<game::units::UnitId, 3> walls_{};
    std::array<game::units::UnitId, 2> tankers_{};  // +0x26c, +0x270
    std::array<float, 2> bridge_time_{};            // +0x260, +0x264 (je Tanker, solange er lebt)
    std::array<bool, 2> bridge_blocked_{};          // +0x258, +0x25c
    std::array<bool, 2> bridge_melted_{};           // +0x250, +0x254
};

}  // namespace restta::mission::scripts
