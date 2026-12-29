#include "game/units/squad_devices.h"

#include <algorithm>

namespace restta::game::units {

std::vector<TypeId> devices_from_squad(const UnitList& units, const Unit& u, const PlatoonSoldiers& soldiers,
                                       const EquipmentRules* rules) {
    std::vector<TypeId> out;
    const int squad = rules ? squad_of(u.platoon_slot, rules->squads) : -1;
    if (squad < 0 ||
        std::none_of(
            rules->devices.begin(), rules->devices.end(), [](const ModDevice& d) { return d.squad_radius > 0.0f; }))
        return out;
    // ponytail: walks all units per call; keep the squads' unit ids if a mod makes that show.
    units.for_each([&](const Unit& mate) {
        if (mate.id == u.id || squad_of(mate.platoon_slot, rules->squads) != squad || !mate.alive() ||
            mate.has(UnitHidden))
            return;
        const std::optional<Soldier>& s = soldiers[static_cast<size_t>(mate.platoon_slot)];
        if (!s) return;
        const float dx = mate.position.x - u.position.x, dy = mate.position.y - u.position.y,
                    dz = mate.position.z - u.position.z;
        const float distance2 = dx * dx + dy * dy + dz * dz;
        for (const ModDevice* d : acting_devices(*s, *rules))
            if (distance2 <= d->squad_radius * d->squad_radius) out.push_back(d->id);
    });
    return out;
}

}  // namespace restta::game::units
