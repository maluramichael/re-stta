// Missionsskript C2M7 (Klasse 21, table_register_21_4bff30: Handler fn_4bffa0 0x4bffa0, Daten 0x3bc Byte; Welt
// "ice": Oberst Holland und das Gehirn). Paket w9-skripte-c2. Gelesen am Dekompilat; Hilfen 0x4c2160 bis 0x4c2d20.
//
// Zustand +0x100, Bits +0x2e8; Zieltexte sind Locale-Zeilen 0x328 bis 0x32b:
//   Zust. | wartet auf                                    | Auslöser (GameEvent)              | danach
//   0     | DropShip zu Ende (Kampfmusik)                 | SequenceEnded                     | 1, nach 8 s 2
//         | Landung: Dialog SS1, Bishop steigt aus        | DropshipLanded                    |
//   2     | alle Zombies tot (je Tod Ziel 0x329)          | UnitKilled Typ 0x87 bis 0x8a      | 7; Ziel 0x328, SS2
//   7     | Soldat an SS3 (alle 65 s Löcher neu wecken)   | node:SS3                          | 8; Karte aufgedeckt
//   8     | 25 s                                          | Zeit                              | 9; Gehege offen, 0x32a
//   9     | Soldat an SCI, 25 s                           | node:SCI, Zeit                    | 5; Boot (FarmerIN)
//         | Boot gelandet: Forscher zum Platz "Drop"      | SequenceEnded, node:DROP          |
//   (4)   | Soldat an SS4 (nach SS3)                      | node:SS4                          | Ziel 0x32b, DS10 kommt
//   (8)   | Bishop höchstens 60 m an "Fight"              | node:fight bzw. Lage je Tick      | SS8: Holland und Gehirn
//         | 25 s: das Gehirn übernimmt Bishop             | Zeit                              |
//         | Holland und Gehirn tot, 10 s: Bishop frei     | UnitKilled, Zeit                  | 0x14; DS10 weg
//         | oder 420 s ohne Kampf: Holland am Flugfeld,   | Zeit, SequenceEnded               | 0x14; Ziel 0x32a,
//         | Xenophon tötet ihn                            |                                   | Rückholzone aktiv
//   0x14  | alle an Bord (Ruf, RetIN davor)               | RetrievalCalled, UnitRetrieved    | 0xf; RetOUT
//   0xf   | 10 s                                          | Zeit                              | Sieg
// Niederlage: Bishop stirbt, bevor Holland tot ist (Locale 0x319), 5 s später 0x924 mit 2.
// Cherry-Bomber an SS5 (oder einer stirbt): Brücke zerstört.
//
// Marken:
//   aus  c2m7_icon     a = 0 SS3, 1 SS4, 2 SS7, 3 Pen2, b = 1 zeigen, 0 entfernen
//        c2m7_zombies  a = 0, 1 Zombies besetzen die nächsten Geschütze (0x27d, 2; game/turrets.h), 1 auch wach
//        c2m7_camera   unit = Ziel der Kamera, value = Dauer s (units_flag_800000_dispatch_4f3840)
//        c2m7_map      Taktikkarte ganz aufgedeckt (send_b27_then_b1c_4f9e80(4, 1))
//        BugholeControl a = Datei-id 2, b = 0x344: alle diese Löcher neu wecken
//        c2m7_lasers   a = 0: Laserzaun c2m7Laser01 bis 27 aus
//        c2m7_boat     a = 1 Boot der Forscher am Platz "Drop", 0 Abflug
//        c2m7_bridge   Brücke zerstört, Bomber explodieren (0x360), Knoten "bNode" gesperrt
//        c2m7_possess  unit, b = 1 vom Gehirn übernommen (0x277, 0x14), 0 frei
//        c2m7_storm    einmal nach 300 bis 479 s (Nachricht 0x161a)
#pragma once

#include "game/turrets.h"
#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/chapter_script.h"

#include <array>

namespace restta::mission::scripts {

// 0: SS1 (0x571448), 1: SS2, 2: SS3, 3: SS4, 4: SS7, 5: SS8, 6: Holland tot, 7: Forscher, 8: SCI, 9: Forscher weg.
std::span<const ChapterDialogue> c2m7_dialogues();

enum C2m7Sequence : int {
    kC2m7SeqDropShip,
    kC2m7SeqSs6,  // geladen, nie gestartet
    kC2m7SeqSs7,
    kC2m7SeqRetIn,
    kC2m7SeqRetOut,
    kC2m7SeqBoatIn,   // c2m4_FarmerIN
    kC2m7SeqBoatOut,  // c2m4_FarmerOUT
    kC2m7SeqDs10In,
    kC2m7SeqDs10Out,
    kC2m7SeqSs8,
};
std::span<const ChapterSequence> c2m7_sequences();

struct C2m7Values {
    std::array<vec3, 5> bombers;     // mission_setup_computer_bishop_4c2160
    vec3 bridge;                     // ebenda
    std::array<vec3, 4> chameleons;  // 10 s nach SS8
    float fight_radius{};            // 60
    double holland_seconds{};        // 420
    int bomber_type{};               // 0x11
    int bridge_type{};               // 0x44
    int chameleon_type{};            // 0x0f
    int holland_type{};              // 0x0e
    int brain_type{};                // 0x0d
    int bishop_type{};               // 0x80
    int larva_type{};                // 0x14
    int objective_holland{};         // 0x328
    int objective_zombies{};         // 0x329
    int objective_scientists{};      // 0x32a
    int objective_airstrip{};        // 0x32b
    int failure_bishop{};            // 0x319
    int battle_music{};              // Leveltabelle C2M7 +0x74
    int victory_music{};             // 8
};
const C2m7Values& c2m7_values();

inline constexpr std::string_view kSignalC2m7Icon = "c2m7_icon";
inline constexpr std::string_view kSignalC2m7Zombies = game::kSignalC2m7Zombies;
inline constexpr std::string_view kSignalC2m7Camera = "c2m7_camera";
inline constexpr std::string_view kSignalC2m7Map = "c2m7_map";
inline constexpr std::string_view kSignalC2m7Lasers = "c2m7_lasers";
inline constexpr std::string_view kSignalC2m7Boat = "c2m7_boat";
inline constexpr std::string_view kSignalC2m7Bridge = "c2m7_bridge";
inline constexpr std::string_view kSignalC2m7Possess = "c2m7_possess";
inline constexpr std::string_view kSignalC2m7Storm = "c2m7_storm";

// Bits +0x2e8.
inline constexpr uint32_t kC2m7Landed = 0x1, kC2m7ZombiesDead = 0x2, kC2m7Ss3 = 0x4, kC2m7Ss4 = 0x8, kC2m7Bridge = 0x10,
                          kC2m7Hoppers = 0x20, kC2m7Fight = 0x40, kC2m7Possessed = 0x80, kC2m7HollandDead = 0x100,
                          kC2m7Cleared = 0x200, kC2m7PensOpen = 0x800, kC2m7Sci = 0x1000, kC2m7BoatLanded = 0x2000,
                          kC2m7ScientistsGone = 0x4000, kC2m7BishopDead = 0x8000, kC2m7Airstrip = 0x10000,
                          kC2m7FightSaid = 0x20000, kC2m7BishopTaken = 0x40000, kC2m7CameraBishop = 0x80000,
                          kC2m7BrainDead = 0x100000, kC2m7Free = 0x200000, kC2m7FreeDone = 0x400000,
                          kC2m7Ds10 = 0x800000, kC2m7Saved = 0x1000000, kC2m7Ss8Over = 0x2000000,
                          kC2m7Chameleons = 0x4000000;

class C2m7Script final : public ChapterScript {
public:
    static constexpr int kScientists = 5;

    std::string_view name() const override { return "C2M7"; }

    int state() const { return state_; }
    bool bit(uint32_t b) const { return (bits_ & b) != 0; }
    int zombies_left() const { return zombies_; }
    game::units::UnitId bishop() const { return bishop_; }
    game::units::UnitId holland() const { return holland_; }
    game::units::UnitId brain() const { return brain_; }
    game::units::UnitId scientist(int i) const { return scientists_[static_cast<size_t>(i)]; }
    game::units::UnitId bomber(int i) const { return bombers_[static_cast<size_t>(i)]; }

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return c2m7_dialogues(); }
    std::span<const ChapterSequence> sequence_table() const override { return c2m7_sequences(); }
    void on_create(ScriptHost& host) override;
    void on_destroy(ScriptHost& host) override;
    void on_frame(ScriptHost& host, double seconds) override;
    void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) override;
    void on_landed(ScriptHost& host) override;
    void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) override;
    void on_sequence_end(ScriptHost& host, int id) override;
    void on_retrieval_called(ScriptHost& host, bool first) override;
    std::string state_lines() const override;

    // A bug of the script (side Computer).
    struct BugSpec {
        int type = 0;
        vec3 at;
        std::string_view label;
        uint32_t flags = 0;
    };
    // The brain controls Bishop or lets him go.
    enum class Control : uint8_t { Released, Possessed };
    // How a scientist leaves the pen: at "Drop" (saved) or dead.
    enum class Gone : uint8_t { Killed, Saved };

    static game::units::UnitId spawn_bug(ScriptHost& host, const BugSpec& spec);
    static void icon(ScriptHost& host, int which, Icon shown) {
        signal(host, kSignalC2m7Icon, {.a = which, .b = shown == Icon::Show ? 1 : 0});
    }
    static void follow(ScriptHost& host, game::units::UnitId unit, double seconds);  // Kamera auf die Einheit
    void blow_bridge(ScriptHost& host);
    void start_fight(ScriptHost& host);               // node "fight" bzw. 60 m
    void possess(ScriptHost& host, Control control);  // c2m7_possess_bishop_4c2aa0
    void scientist_gone(ScriptHost& host, game::units::UnitId id, Gone how);
    void boat_leaves(ScriptHost& host);     // scientists_boat_create_4c2bc0
    void frame_fight(ScriptHost& host);     // storm, Holland's fight at 60 m, chameleons
    void frame_bishop(ScriptHost& host);    // camera on Bishop, Bishop free, Holland at the airstrip
    void advance_state(ScriptHost& host);   // state +0x100
    void open_pens(ScriptHost& host);       // state 8 -> 9
    void boat_in(ScriptHost& host);         // state 9 -> 5
    void fight_dialogue(ScriptHost& host);  // after the start of SS8

    uint32_t bits_ = 0;      // +0x2e8
    int state_ = 0;          // +0x100
    double timer_ = 0.0;     // +0x004
    float total_ = 0.0f;     // +0x3a8
    float storm_at_ = 0.0f;  // +0x3a0
    bool storm_ = false;
    bool camera_back_ = false;                                   // +0x3b4 == 1
    bool ret_out_ = false;                                       // +0x010
    int zombies_ = 0;                                            // +0x108
    game::units::UnitId bishop_ = game::units::kNoUnit;          // +0x124
    game::units::UnitId holland_ = game::units::kNoUnit;         // +0x128
    game::units::UnitId brain_ = game::units::kNoUnit;           // +0x130
    game::units::UnitId rippon_ = game::units::kNoUnit;          // +0x134
    std::array<game::units::UnitId, kScientists> scientists_{};  // +0x10c, kNoUnit = weg (-1)
    std::array<game::units::UnitId, 5> bombers_{};               // +0x150
};

}  // namespace restta::mission::scripts
