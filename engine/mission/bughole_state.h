// Zustand eines Wanzenlochs (mission::Bugholes, Belege in mission/bugholes.h): Art, Zustand, Modus, Bits und der
// Datensatz je Loch mit den Offsets des Originals.
#pragma once

#include "core/math.h"
#include "game/units/unit_types.h"
#include "mission/bughole_file.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace restta::mission {

enum class HoleKind : uint8_t { Feature = 0, Dynamic = 1, SpawningPoint = 2 };         // +0x10
enum class HoleState : uint8_t { Closed = 0, Erupting = 1, Open = 2, Destroyed = 3 };  // +0xc
enum class HoleMode : uint8_t { Passive = 0, Alert = 1, Special = 2 };                 // +0x90

// Bits in +0x18 zusätzlich zu BugholeFlag (mission/bughole_file.h).
enum BugholeStateFlag : uint32_t {
    kHoleFixedType = 0x200,         // Nachricht 0x350: fester Typ +0x74 statt der Verteilung
    kHoleHit = 0x10000,             // Nachricht 0x219: getroffen, Einfluss + 5 (0x55c344) beim nächsten Zeitgeber
    kHoleNoDirection = 0x100000,    // kein Richtungsknoten (bughole_init_43ca20, "Creating Hopper Bughole")
    kHoleImmune = 0x400000,         // Nachricht 0x35b: nimmt keinen Schaden
    kHoleFar = 0x1000000,           // Spieler fern (near_check_toggle_43ac00): nur Arbeiter-Bugs
    kHoleCage = 0x2000000,          // Bezeichner cage
    kHoleHopperCage = 0x4000000,    // hopper_cage
    kHoleTrainingCage = 0x8000000,  // training_cage
    kHoleQueen = 0x10000000,        // queen
    kHoleWall = 0x20000000,         // wall
};

// Takt des Einflusses +0x24 (bughole_init_43cba0: timer_ms_add_e0_537530(target, 2000, ...)).
inline constexpr uint32_t kBugholeInfluencePeriodMs = 2000;

const char* hole_kind_name(HoleKind k);
const char* hole_state_name(HoleState s);
const char* hole_mode_name(HoleMode m);

struct BugholeChild {
    game::units::UnitId unit = game::units::kNoUnit;
    game::units::TypeId type = game::units::kNoType;
};

struct Bughole {
    game::units::UnitId unit = game::units::kNoUnit;
    std::string note;
    int32_t id = 0;  // +0x04 (Datei: id)
    HoleKind kind = HoleKind::Dynamic;
    HoleState state = HoleState::Closed;
    HoleMode mode = HoleMode::Passive;
    uint32_t flags = 0;  // +0x18: BugholeFlag und BugholeStateFlag
    vec3 position;
    vec3 direction{0.0f, 0.0f, 1.0f};     // +0x58
    vec3 direction_node;                  // +0x64
    bool in_region = true;                // +0x70
    float radius = 60.0f;                 // +0x88 der Einheit: 150 Feature (link_pair_43ce60), 60 dynamisch (0x43ce30)
    std::array<int32_t, 3> mode_count{};  // +0x134: Bugs je Modus (Nachricht 0x346)
    std::array<int32_t, 3> mode_time_ms{};  // +0x1e8: Takt je Modus (Nachricht 0x345)
    std::array<int32_t, 15> weights{};      // +0xe0: Anteile je Typname (Nachricht 0x34b)
    int32_t weight_sum = 0;                 // +0x11c
    int32_t workers_alive = 0;              // +0x120
    int32_t num_workers = 0;                // +0x124
    int32_t centre_alive = 0;               // +0x128
    int32_t centre_room = 0;                // +0x12c (Summe der Zone, tree_sum_9c_43f780; hier centre_bugs, vermutet)
    int32_t mode_alive = 0;                 // +0x130
    int32_t total_left = 0;                 // +0x140 (-1 unbegrenzt)
    int32_t centre_bugs = 1;                // +0x1f4
    game::units::TypeId fixed_type = 0x1b;  // +0x74
    float threshold = 1.0f;                 // +0xc0
    float influence = 0.0f;                 // +0xb0
    float alarm = 0.0f;                     // +0xb4
    float alarm_hold = 0.0f;                // +0xb8
    int32_t burst = 0;                      // +0xc4 (limit_scale_439c20)
    bool spawn_timer = false;               // +0x20 läuft
    uint32_t spawn_left_ms = 0;
    uint32_t influence_left_ms = kBugholeInfluencePeriodMs;  // +0x24
    double near_time = 0.0;                                  // +0xdc
    float erupt_left = 0.0f;                                 // Rest des Ausbruchs (ABWEICHUNG, siehe BugholeParams)
    float age = 0.0f;                                        // +0xa4 (höchstens 900 s)
    bool zone_alert = false;                                 // Bit 0 in +0x20 der Zone
    float zone_quiet = 0.0f;                                 // Zeit der Zone seit dem letzten Alarm (+0x38)
    std::vector<BugholeChild> children;                      // +0x148
    int32_t max_children = 0x28;                             // 40; more only through a mod's nest counts
    int32_t spawned = 0;                                     // erzeugte Bugs (Debug)
    game::units::UnitId tanker = game::units::kNoUnit;       // +0x1f8: Antwort auf 0x35e
    bool tanker_due = false;                                 // Ausbruch eines Tanker-Lochs, Tanker folgt im Tick
    bool shielded = false;                                   // UnitInvulnerable der Einheit stammt von hier

    bool active() const { return (flags & kBugholeInactive) == 0; }
    bool dormant() const { return (flags & kBugholeDormant) != 0; }
};

// Antwort auf 0x21a wie L_43a59e: true = das Loch nimmt keinen Schaden. Nur ein offenes Loch ohne 0x35b, das weder
// Erzeugungspunkt noch Königin ist, ist verwundbar.
inline bool hole_immune(const Bughole& h) {
    return (h.flags & (kHoleImmune | kHoleQueen)) != 0 || h.state != HoleState::Open ||
           h.kind == HoleKind::SpawningPoint;
}

}  // namespace restta::mission
