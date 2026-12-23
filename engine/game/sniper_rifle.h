// The rifle in the sniper scope (class 0xec, sniper_message_469b30): the line of the shot, its interval and the rounds
// in the slots of WeaponSystem. The scope itself is game/sniper.h.
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "game/weapons.h"

#include <cstdint>

namespace restta::game {

class SniperRifle {
public:
    explicit SniperRifle(WeaponSystem& weapons) : weapons_(weapons) {}

    // What a straight line from -> to meets first: the world, a unit or nothing (then its end).
    struct Hit {
        vec3 at;
        units::UnitId unit = units::kNoUnit;
        bool head = false;  // a part of the model with "head" in its name
    };
    struct Line {
        units::UnitId shooter = units::kNoUnit;
        vec3 from;
        vec3 to;
    };
    Hit first_hit(const units::UnitList& units, const Line& line) const;
    // Slot of the rifle, -1 without.
    static int slot(const units::Unit& u);
    // While a unit looks through the scope it neither chooses targets nor changes the weapon (flag 0x8000 of
    // terran_mist_message_416810). kNoUnit: nobody.
    void set_user(units::UnitId id) { weapons_.scope_user_ = id; }
    // 1 / SPD since the last shot is over and the clip has a round.
    bool ready(const units::Unit& u) const;
    struct Clip {
        int rounds = 0;  // left
        int size = 0;    // of a full clip
    };
    Clip clip(const units::Unit& u) const;
    // One shot: takes the round, starts the interval, reports WeaponFired.
    void spend_round(units::Unit& u, EventQueue& events, vec3 muzzle, uint64_t tick);

private:
    WeaponSystem& weapons_;
};

}  // namespace restta::game
