// Twin50 and Twin80 gun turrets (class 0xf0, twin50_message_4759f0) and the soldiers who man them.
//
//   Man      a soldier of the Mobile Infantry (122, 123, active zombies 135, 136: id_in_set_41fb90) with the order Man
//            takes a free turret (0x1c15), walks to its seat (3 m, 0x55c404) and stays there. Any other order, or his
//            death, releases it (target_release_1c15_416590).
//   Twin50   the soldier stands behind it, aims and fires himself (unit_aim_nearest_42ad40, 0x1c1c, 0x1c1a): yaw
//            40 degrees either way at 1 rad/s, pitch 80 degrees at 0.5 rad/s, window 1 degree.
//   Twin80   the soldier sits inside (hidden) and the turret searches for his side (aim_track_target_477f50): within
//            the RANGE of its row, 120 degrees either way, pitch 60 degrees, both at 0.5 rad/s, window 2 degrees.
//            Empty, it turns back to rest. Those of the map start locked (0x4f0d40 sends 0x1c1f); C2M1 frees them.
//   Damage   the attribute row of the turret (198, 199) through ProjectileSystem, credited to the soldier (a tenth).
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "core/random.h"
#include "game/units/unit.h"
#include "game/units/unit_defs.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game {

class EventQueue;
class ProjectileSystem;

// ScriptSignal of C2M1: unit = the Twin80 to free (0x1c1e, c2m1_message_4caaa0).
inline constexpr std::string_view kSignalC2m1Turret = "c2m1_turret";
// ScriptSignal of C2M7: the zombies man the nearest turrets (0x27d, 2: c2m7_message_4bffa0 on creation).
inline constexpr std::string_view kSignalC2m7Zombies = "c2m7_zombies";

inline constexpr units::TypeId kTwin50Type = 198;
inline constexpr units::TypeId kTwin80Type = 199;

constexpr bool is_turret(units::TypeId t) {
    return t == kTwin50Type || t == kTwin80Type;
}
constexpr bool mans_turrets(units::TypeId t) {
    return t == 122 || t == 123 || t == 135 || t == 136;
}

inline constexpr float kTurretSearchRange = 20.0f;  // nearest free turret without a named one (0x55c3b8 = 400 m²)
inline constexpr float kTurretArrive = 3.0f;        // 0x55c404 = 9 m²

// Nodes of the models, unscaled .pdo values times the scale of the structure (test: turrets against the models).
inline constexpr float kTwin50Lift = 0.84f;        // 0x55c748: pivot ("swivel") above the map object
inline constexpr float kTwin50Seat = 1.718f;       // node "hold" behind the pivot
inline constexpr float kTwin50Muzzle = 2.01f;      // node "g" in front of it
inline constexpr float kTwin80Lift = 1.2f;         // 0x55c398
inline constexpr float kTwin80Seat = 4.0f;         // 0x55c744: behind the canopy
inline constexpr float kTwin80GunSide = 1.39f;     // canopy nodes "PL" / "PR": left and right,
inline constexpr float kTwin80GunForward = 1.10f;  // forward
inline constexpr float kTwin80GunDown = 0.57f;     // and below
inline constexpr float kTwin80Muzzle = 3.80f;      // node "ga" of the gun in front of its mount

inline constexpr int kTwin50Sound = 0x2df;  // to 0x2e2, one of four, on every second shot
inline constexpr int kTwin80Sound = 0x2c3;  // or 0x2c4, on every second double shot

// Values of the attribute rows 198 and 199, the defaults are those of the game.
struct TurretSpecs {
    float interval50 = 0.1f;  // 1 / SPD
    float interval80 = 0.1f;
    float range80 = 100.0f;  // RANGE
};

class TurretSystem {
public:
    struct Hooks {
        // Is the line of fire from the muzzle blocked (world or a unit other than the turret and the target)?
        std::function<bool(const units::UnitList&, const vec3& from, const vec3& to, units::UnitId turret,
                           units::UnitId target)>
            blocked;
        std::function<void(int effect, const vec3& at)> sound;
    };
    struct Step {
        units::UnitList& units;
        EventQueue& events;
        double seconds;
        uint64_t tick;
    };
    struct Turret {
        float base = 0.0f;  // heading of the map object; yaw is the turn away from it
        float yaw = 0.0f;
        float pitch = 0.0f;  // elevation, up is positive
        float reload = 0.0f;
        bool locked = false;  // flag 4
        bool seated = false;  // the operator has arrived
        units::UnitId operator_id = units::kNoUnit;
        units::UnitId target = units::kNoUnit;  // last target, debug and tests
        uint32_t shots = 0;
    };

    TurretSystem(ProjectileSystem& projectiles, const TurretSpecs& specs, Hooks hooks);
    TurretSystem(const TurretSystem&) = delete;
    TurretSystem& operator=(const TurretSystem&) = delete;
    TurretSystem(TurretSystem&&) = delete;
    TurretSystem& operator=(TurretSystem&&) = delete;
    ~TurretSystem() = default;

    void tick(const Step& step);
    // Elevation of the guns for the drawing, 0 for any other unit.
    float pitch(units::UnitId id) const;
    const Turret* find(units::UnitId id) const;
    std::vector<std::string> debug_lines() const;
    void register_debug(debug::Registry& registry);  // "turrets"

private:
    struct Shot {
        units::Unit& target;
        vec3 muzzle;
    };
    void discover(units::UnitList& units);
    void read_signals(const Step& step);
    void man_nearest(units::UnitList& units, units::Unit& soldier);
    void claim(units::UnitList& units);
    void run(const Step& step, units::Unit& turret, Turret& t);
    void serve(const Step& step, units::Unit& turret, Turret& t);
    void gunner(const Step& step, units::Unit& turret, Turret& t, units::Unit& soldier);     // Twin50
    void automatic(const Step& step, units::Unit& turret, Turret& t, units::Unit& soldier);  // Twin80
    void shoot(const Step& step, units::Unit& turret, Turret& t, const Shot& shot);

    ProjectileSystem& projectiles_;
    TurretSpecs specs_;
    Hooks hooks_;
    std::map<units::UnitId, Turret> turrets_;
    MsvcRand rng_{1};  // own generator: the shot sounds must not shift the mission's random numbers
    uint64_t cursor_ = 0;
    debug::Registration reg_;
};

// Where the soldier stands (Twin50) or gets in and out (Twin80), on the ground plane.
vec3 turret_seat(units::TypeId type, const vec3& position, float base, float yaw);

}  // namespace restta::game
