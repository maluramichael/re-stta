// The rhino's charge: weapon class 0xa7 (type 150 ST_UNIT_TYPE_WEAPON_BUG_RHINOCHARGE, linked to the rhino after its
// claw in st_db_attr.txt). Nvidia build, base 0x400000.
//
//   Start    rule "has a target" (condition 8) starts command 9, target_state_step_4361e0: farther than 30 m
//            (900 = 0x55c438) the rhino runs at the target at 4 times its speed (0x55c3b0) and twice its force and
//            sends 0x21b with 2 every tick, which the rhino passes to its second weapon as message 0x23b
//            (0x44a700). It stops charging within both sizes + 10 m (0x55c3ec), or once it has passed the target.
//   Strike   weapon_rhinocharge_message_45b580: every target in the corridor ahead (point_visible_45b250: not behind,
//            less than the rhino's SIZE to either side, at most RANGE away) takes one hit of row 150.
//   Memory   a unit hit once is not hit again for 3 s (0x55c340, timers_age_45b500).
//
// ABWEICHUNG: the original walks the rhino's own target list; here every hostile unit counts.
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"

#include <cstdint>
#include <vector>

namespace restta::game {

inline constexpr units::TypeId kRhinoType = 0x16;
inline constexpr int32_t kRhinoChargeClass = 0xa7;
inline constexpr float kChargeSpeedFactor = 4.0f;    // 0x55c3b0
inline constexpr float kChargeForceFactor = 2.0f;    // +0x40 = 2 * unit +0xa0 (0x4361e0, state 2)
inline constexpr float kChargeMemorySeconds = 3.0f;  // 0x55c340

// Corridor ahead of a unit at from with yaw: forward, less than half_width to either side, at most range away.
struct ChargeCorridor {
    vec3 from;
    float yaw = 0.0f;
    float half_width = 0.0f;
    float range = 0.0f;
};
bool in_charge_corridor(const ChargeCorridor& c, vec3 point);

class RhinoCharge {
public:
    struct Context {
        units::UnitList& units;
        EventQueue& events;
        const units::AttrTable& attr;
        const units::TypeCatalog& catalog;
        ProjectileSystem& projectiles;
        float dt;
        uint64_t tick;
    };
    // Ages the memory and strikes for every living unit with Unit::charging.
    void tick(const Context& c);

private:
    struct Hit {
        units::UnitId by;
        units::UnitId victim;
        float age;
    };
    void strike(const Context& c, const units::Unit& rhino);
    std::vector<Hit> hits_;
};

}  // namespace restta::game
