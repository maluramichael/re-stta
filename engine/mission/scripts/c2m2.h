// Missionsskript C2M2 (Klasse 16, table_entry_set_10_4c2d50: Handler entry_10_message_4c2db0 0x4c2db0, Daten 0x384
// Byte; Welt "mars": Bohrtürme). Paket w9-skripte-c2. Gelesen am Nachbau (src/re/game/text_w24_7.cpp) und am
// Dekompilat; Hilfen 0x4c4150 bis 0x4c5250.
//
// Zielkette (Ziel +0x154, Zieltext locale_get_string_offset(0x2dd, Ziel) = Zeile 0x2de + Ziel):
//   Ziel | wartet auf                                    | Auslöser (GameEvent)               | danach
//   0    | Landung                                       | DropshipLanded                     | Zieltext, Musik
//   0    | Pionier (0x74/0x75) an REP1, REP2, REP4, REP3 | node:REPn, je 10 s Reparatur       | "%d %s" (0x2e4), Dialog
//        | oder REP5 (fünf Bohrtürme)                    |                                    |
//   0    | 24 s nach REP4                                | Zeit                               | Sequenz SS1
//   (Atomschlag) 2    | alle Wanzenlöcher zerstört                    | Zählung je Tick                    | 3,
//   Rückholzone aktiv 3    | Rückholung rufen                              | RetrievalCalled                    | 4,
//   RetIN 4    | alle an Bord, 4 s (oder Ende RetOUT)          | UnitRetrieved, Zeit, SequenceEnded | 5; Sieg
// Nebenziel Ölarbeiter: OILW1 betreten (Ziel 1, Boot FarmerIN, Arbeiter laufen zum Boot), jeder Arbeiter (Typ 0x72),
// der OILW2 betritt, ist gerettet. Die Rückholzone wird erst aktiv, wenn keine Arbeiter mehr unterwegs sind.
// Niederlage: der letzte Pionier stirbt, solange ein Turm brennt (Locale 0x2e5), 5 s später 0x924 mit 2.
// Wer eine Brandzone FIREn betritt, bevor Turm n repariert ist, bekommt tödlichen Schaden (Marke c2m2_burn).
//
// Marken (a, b, pos, value):
//   aus  c2m2_burn    unit, value = Schaden 1000 (0x219)
//        c2m2_fire    a = Turm 0..4, b = 0: Feuer und Schwingarm aus (Turm repariert)
//        c2m2_repair  unit = Pionier, a = Turm, b = 1 beginnt (0x272), 0 fertig
//        c2m2_laser   a = 0: Laserzaun aus (c2m2Laser01, Kanten um InFEN offen)
//        c2m2_boat    a = 0 Boot der Arbeiter landet (animiert OilWorkersBoat)
//        c2m2_flash   Blitz des Atomschlags (0x161d) 7 s nach SS1
//        c2m2_icon    a = Turm 0..4, b = 1 zeigen, 0 entfernen, pos
#pragma once

#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// 0: nach SS1 (0x571ef8, fünf Zeilen), 1 bis 5: Turm repariert bei 5, 4, 3, 2, 1 brennenden (0x571f40 ...),
// 6: Arbeiter gefunden bzw. Zaun (0x571fb8), 7: alle Arbeiter gerettet (0x571fd0), 8: keine Arbeiter mehr (0x571fe8).
std::span<const ChapterDialogue> c2m2_dialogues();

enum C2m2Sequence : int {
    kC2m2SeqDropShip,
    kC2m2SeqFarmerIn,
    kC2m2SeqFarmerOut,
    kC2m2SeqNuke,  // c2m2_SS1
    kC2m2SeqRetIn,
    kC2m2SeqRetOut,
    kC2m2SeqInit,
};
std::span<const ChapterSequence> c2m2_sequences();

struct C2m2Values {
    double repair_seconds{};          // 10 (0x41200000)
    float nuke_after{};               // 24 s nach REP4
    float flash_after{};              // 7 s nach SS1
    double landed_seconds{};          // 8 (Ende +0x14c = 1)
    double lose_seconds{};            // 5 (Ende 5)
    double win_seconds{};             // 4 (Ende 6)
    float burn_damage{};              // 1000 (0x219 an Einheit in FIREn)
    int objective_base{};             // 0x2dd
    int derricks_line{};              // 0x2e4 (Nachsatz "%d %s" 0x572150)
    int failure_engineers{};          // 0x2e5
    int victory_music{};              // 8
    int sound_group{};                // 0x2000
    int worker_type{};                // 0x72 ST_UNIT_TYPE_TERRAN_CIVILIAN3
    int fire_sound{};                 // 0xc2 (sechs Brandorte 0x571e80)
    int repaired_sound{};             // 0x192
    int boat_sound{};                 // 0x303
    int battle_music{};               // Leveltabelle C2M2 +0x74
    std::array<vec3, 6> fire_places;  // 0x571e80
};
const C2m2Values& c2m2_values();

inline constexpr std::string_view kSignalC2m2Burn = "c2m2_burn";
inline constexpr std::string_view kSignalC2m2Fire = "c2m2_fire";
inline constexpr std::string_view kSignalC2m2Repair = "c2m2_repair";
inline constexpr std::string_view kSignalC2m2Laser = "c2m2_laser";
inline constexpr std::string_view kSignalC2m2Boat = "c2m2_boat";
inline constexpr std::string_view kSignalC2m2Flash = "c2m2_flash";
inline constexpr std::string_view kSignalC2m2Icon = "c2m2_icon";

// Knoten der Türme in der Reihenfolge der Plätze +0x158 (REP4 vor REP3).
inline constexpr std::array<std::string_view, 5> kC2m2RepairNodes = {"REP1", "REP2", "REP4", "REP3", "REP5"};
// Brandzonen in der Reihenfolge der Plätze (Zeigertabelle 0x571e6c).
inline constexpr std::array<std::string_view, 5> kC2m2FireNodes = {"FIRE1", "FIRE2", "FIRE3", "FIRE4", "FIRE5"};

// Bits +0x1b4.
enum C2m2Bit : uint32_t {
    kC2m2WorkersFound = 0x1,
    kC2m2WorkersDone = 0x2,
    kC2m2NukeArmed = 0x4,  // REP4 begonnen
    kC2m2LaserOff = 0x8,
    kC2m2DerricksDone = 0x10,
    kC2m2HolesDone = 0x20,
    kC2m2RetrievalOpen = 0x40,
    kC2m2WorkersMoving = 0x100,
};

class C2m2Script final : public ChapterScript {
public:
    std::string_view name() const override { return "C2M2"; }

    int objective_index() const { return objective_; }
    int end_state() const { return end_; }
    uint32_t bits() const { return bits_; }
    int derricks_left() const { return derricks_left_; }
    int engineers() const { return engineers_; }
    game::units::UnitId worker(int i) const { return workers_[static_cast<size_t>(i)]; }
    int workers_gone() const;

private:
    struct Derrick {
        bool repaired = false;
        bool repairing = false;
        float left = 0.0f;
        game::units::UnitId engineer = game::units::kNoUnit;
    };

    std::span<const ChapterDialogue> dialogue_table() const override { return c2m2_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m2_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_frame(ScriptHost& host, double seconds) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_dialogue_end(ScriptHost& host, int number) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    std::string state_lines() const override;

    // Knoten (0x913) of a human mobile unit; false when the unit is gone (a worker boarded at OILW2).
    bool mobile_node(ScriptHost& host, game::units::Unit& unit, std::string_view note);
    void workers_found(ScriptHost& host, const game::units::Unit& unit);                      // OILW1
    void worker_boards(ScriptHost& host, game::units::UnitId id);                             // OILW2
    void burn(ScriptHost& host, const game::units::Unit& unit, std::string_view note) const;  // FIREn
    void check_retrieval(ScriptHost& host);
    void frame_end(ScriptHost& host);
    void start_repair(ScriptHost& host, int slot, game::units::Unit& engineer);
    void repaired(ScriptHost& host, int slot);  // c2m4_derrick_timers_tick_4c43a0
    void open_fence(ScriptHost& host);          // c2m2_laser01_flag4_4c4ee0, Dialog 6
    void worker_gone(game::units::UnitId id);
    static void show(ScriptHost& host, int objective_index);

    int objective_ = 0;      // +0x154
    int end_ = 0;            // +0x14c
    double timer_ = 0.0;     // +0x04 (float in the original)
    uint32_t bits_ = 0;      // +0x1b4
    int derricks_left_ = 5;  // +0x1b0
    int engineers_ = 0;      // +0x318
    bool nuke_ = false;      // +0x1a8
    bool flash_ = false;     // +0x1ac
    std::array<Derrick, 5> derricks_{};
    std::array<game::units::UnitId, 4> workers_{};  // +0x1c0, kNoUnit = weg (-1)
};

}  // namespace restta::mission::scripts
