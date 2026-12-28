// Tech items in the slots +0x90/+0x94 of a soldier (message 0x240, one item object per slot). Read on the Nvidia build,
// docs/engine/spielmechanik.md, section Tech items:
//   HUD      0x4a73d0, buttons tech_1/tech_2 (0x2c, 0x2d): a used slot does nothing. Booster 208/209: used at once.
//            Nerve gas 195 and nova bomb 196 arm the pointer, the next click gives the target (command_buttons_update_
//            4a98f0 cases 6 and 0x21 send 0x27a). Pressing again cancels. 204 to 207: no effect.
//   Soldier  0x27a in terran_trooper_message_413930 and terran_combateng_message_40b930: booster heals HP percent of
//            the maximum. Nerve gas takes an open bug hole (type 0x22), walks up to 15 m and throws. Nova bomb walks up
//            to 2 m of the clicked point and is laid where the soldier then stands (game/nova_bomb.h).
//   Gas      nervegas_message_463ba0: grenade from 2.1 m above the thrower, flight time distance / 15 s, gravity 10.
//            On landing the hole gets 0x343 and 0x34f (closed without explosion), sound 0x2b9. From then on every unit
//            within RANGE of the point gets fn_4a5280 with the gas as source, as long as the hole object exists.
//            The row 195 of st_db_attr.txt has ARM +30 and HP +30 (weapons are negative): through that function a unit
//            with armour loses as much health as it has armour, a unit without gains health. Kept as it is.
// 204 to 207 (targeting system ACC +5/+10, field binoculars RANGE +5/+10) have no handler in the original. ABWEICHUNG:
// their table values count here (tech_bonus), so that the items do what their names and the data say.
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/nova_bomb.h"
#include "game/units/attr_table.h"
#include "game/units/soldier.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <span>
#include <utility>
#include <vector>

namespace restta::game {

inline constexpr units::TypeId kNerveGasType = 0xc3;  // ST_UNIT_TYPE_TECH_NERVEGAS (195)
inline constexpr float kNovaPlaceReach = 2.0f;
inline constexpr float kGasReach = 15.0f;
inline constexpr float kGasSpeed = 15.0f;        // 0x55c6d4 = 1/15 s per metre
inline constexpr float kGasLaunchHeight = 2.1f;  // 0x55c35c
inline constexpr float kGasGravity = 10.0f;      // 0x55c558
inline constexpr int kGasSound = 0x2b9;

constexpr bool is_booster(units::TypeId t) {
    return t == 0xd0 || t == 0xd1;  // ST_UNIT_TYPE_TECH_COMBAT_BOOSTER_1/2 (208, 209)
}

// Does the button of this item do anything?
constexpr bool tech_has_use(units::TypeId t) {
    return t == kNovaBombType || t == kNerveGasType || is_booster(t);
}

// Slot 0 or 1 of a unit holds an unused item with a button.
inline bool tech_ready(const units::Unit& u, int slot) {
    if (slot < 0 || slot >= units::kTechSlots) return false;
    const units::TechSlot& t = u.tech[static_cast<size_t>(slot)];
    return !t.used && tech_has_use(t.type);
}

// How close the soldier has to get before he uses the item of a UseTech order.
inline float tech_reach(const units::Unit& u) {
    const int slot = u.order.tech_slot;
    if (!tech_ready(u, slot)) return 0.0f;
    return u.tech[static_cast<size_t>(slot)].type == kNerveGasType ? kGasReach : kNovaPlaceReach;
}

struct TechBonus {
    float acc = 0.0f;
    float range = 0.0f;
};

// ACC and RANGE of the targeting systems and binoculars of two tech slots (see the ABWEICHUNG above).
TechBonus tech_bonus(units::TypeId first, units::TypeId second, const units::AttrTable& attr);
// The same for the device places of a soldier: combat values of the mission and value sheet.
TechBonus tech_bonus(const units::Soldier& s, const units::EquipmentRules* equipment, const units::AttrTable& attr);

class TechSystem {
public:
    struct Hooks {
        std::function<bool(units::UnitId hole)> open_hole;  // a bug hole that takes the gas (0x21c returns 0)
        std::function<void(units::UnitId hole, units::UnitId thrower)> close_hole;  // 0x343 and 0x34f
        NovaBombSystem::Damage damage;
        NovaBombSystem::Sound sound;
    };

    struct Gas {
        units::UnitId owner = units::kNoUnit;
        units::UnitId hole = units::kNoUnit;
        vec3 from;            // start of the grenade
        vec3 velocity;        // m/s, z before gravity
        double time = 0.0;    // s flown
        double flight = 0.0;  // s until it lands
        vec3 position;
        bool landed = false;  // the cloud stands at position
    };

    TechSystem(const units::AttrTable& attr, NovaBombSystem& nova, Hooks hooks)
        : attr_(attr), nova_(nova), hooks_(std::move(hooks)) {}

    // Phase C, before NovaBombSystem::tick: read TechCommand, carry out UseTech orders in reach, fly the grenades and
    // let the clouds act.
    void tick(units::UnitList& units, EventQueue& events, uint64_t tick);

    std::span<const Gas> gas() const { return gas_; }

private:
    void command(units::UnitList& units, EventQueue& events, const GameEvent& e);
    void use_ordered(units::UnitList& units, EventQueue& events, uint64_t tick);
    void act_gas(units::UnitList& units, EventQueue& events, uint64_t tick);
    void throw_gas(const units::Unit& thrower, const units::Unit& hole);

    const units::AttrTable& attr_;
    NovaBombSystem& nova_;
    Hooks hooks_;
    std::vector<Gas> gas_;
    uint64_t cursor_ = 0;
};

}  // namespace restta::game
