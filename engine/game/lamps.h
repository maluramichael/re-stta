// Search lights of the soldiers in the dark levels (card RST-5835, docs/engine/lampen.md).
//
// Read in the original (Nvidia build):
//   Level      entry +0x5c bit 0x80 (mission::LevelEntry::lamps). Only there command_buttons_update_4a98f0 offers
//              COM6 "toggle search light" (0x4a9f6f).
//   Carriers   the squad leaders (HUD slots 0x24, 0x2a, 0x30, that is strike team places 0, 6, 12; a mod's fourth too)
//   and the scout suits
//              (types 104 to 109). The same command switches every other soldier off.
//   State      lights_state_set_408650 on message 0x241.
//   assumption: the lamps burn from the start of a dark level. Videos of C1M2 and C1M7 show it, the code that switches
//              them on was not found.
//   assumption: the command switches all carriers at once. The original toggles a squad leader only with bit 0x400 of
//              his HUD slot, whose meaning is open.
#pragma once

#include "game/events.h"
#include "game/units/equipment_rules.h"
#include "game/units/unit.h"
#include "game_data/platoon_layout.h"

#include <cstdint>

namespace restta::game {

inline constexpr int kLampCommand = 5;  // ui::ingame::StdCommand::Light, the key I

// Does this unit have a lamp at all?
inline bool carries_lamp(const units::Unit& u, int squads = 3) {
    if (u.side != units::Side::Human) return false;
    if (u.type >= 104 && u.type <= 109) return true;  // SUIT_SCOUT_0..2, male and female
    if (u.platoon_slot < 0) return false;
    return units::is_squad_leader_place(game_data::unit_strike_place(u.platoon_slot), squads);
}

class LampSystem {
public:
    // New mission: dark says whether the level has lamps.
    void start(bool dark, int squads = 3) {
        squads_ = squads;
        dark_ = on_ = dark;
        cursor_ = 0;
    }
    // Takes the HUD command that switches the lamps.
    void tick(const EventQueue& events) {
        events.read(cursor_, [&](const GameEvent& e) {
            if (dark_ && e.kind == EventKind::HudCommand && e.a == kLampCommand) on_ = !on_;
        });
    }
    bool dark() const { return dark_; }
    bool lit(const units::Unit& u) const {
        return on_ && u.alive() && !u.has(units::UnitHidden) && carries_lamp(u, squads_);
    }

private:
    bool dark_ = false;
    bool on_ = false;
    int squads_ = 3;
    uint64_t cursor_ = 0;
};

}  // namespace restta::game
