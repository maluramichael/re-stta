// The ground a flamer or a tanker sets on fire (class 0xb3, 0x4537c0), part of the simulation: what the patches do to
// units and which random numbers they take. game/effects draws them. Findings: docs/engine/effects.md.
#pragma once

#include "core/math.h"
#include "core/random.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/unit.h"

#include <cstdint>
#include <span>
#include <vector>

namespace restta::game {

// PROJECTILE_FLAME_MANAGER, the source of the damage. Its row in st_db_attr.txt has no HP: the fire of the unmodified
// game takes no health.
inline constexpr units::TypeId kBurningGroundType = 79;
inline constexpr double kBurningGroundSeconds = 10.0;
inline constexpr int kMaxPatchesPerWeapon = 10;
inline constexpr float kFlameSpeed = 12.0f;  // m/s, FORCE of the flame weapons

// The flame of a flamer flies up to 3 degrees beside the aim, that of a tanker starts up to 2 m ahead.
enum class FlameSource : uint8_t { Flamer, Tanker };

// One flame leaving a weapon.
struct FlameShot {
    units::UnitId owner = units::kNoUnit;
    units::TypeId weapon = units::kNoType;
    vec3 from;
    vec3 dir;            // unit length
    float range = 0.0f;  // m, RANGE of the weapon
    FlameSource source = FlameSource::Flamer;
};

struct FirePatch {
    uint32_t id = 0;  // counts up over the mission
    units::UnitId owner = units::kNoUnit;
    units::TypeId weapon = units::kNoType;
    vec3 centre;
    float radius = 0.0f;
    double left = 0.0;   // s until it is out
    double delay = 0.0;  // s until the flame that lights it arrives
};

class BurningGround {
public:
    // Sends a flame off and returns where it ends: where ray stops it or after its range. One in five that is stopped
    // leaves fire there.
    vec3 shoot(const FlameShot& shot, MsvcRand& rng, const RayTest& ray);

    // Burns down the patches and hits every soldier and bug inside, own ones too.
    struct Step {
        units::UnitList& units;
        EventQueue& events;
        ProjectileSystem& projectiles;
        double seconds = 0.0;
        uint64_t tick = 0;
    };
    void tick(const Step& step);

    std::span<const FirePatch> patches() const { return patches_; }  // burning
    std::span<const FirePatch> coming() const { return coming_; }    // their flame is still on its way

private:
    void arrive(double seconds);
    static void burn(const Step& step, const FirePatch& patch);

    std::vector<FirePatch> patches_;
    std::vector<FirePatch> coming_;
    uint32_t next_id_ = 1;
};

}  // namespace restta::game
