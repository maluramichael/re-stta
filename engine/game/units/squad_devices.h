// Devices with squad_radius (tables/equipment.ini): what the living soldiers of a squad share with the mates near them.
// Not in the original.
#pragma once

#include "game/units/soldier.h"
#include "game/units/unit.h"

#include <vector>

namespace restta::game::units {

// The devices that reach u from the other soldiers of its squad. Empty without such a device in rules.
std::vector<TypeId> devices_from_squad(const UnitList& units, const Unit& u, const PlatoonSoldiers& soldiers,
                                       const EquipmentRules* rules);

}  // namespace restta::game::units
