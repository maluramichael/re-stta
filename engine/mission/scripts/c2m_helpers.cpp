// Was nur Skripte von Kapitel 2 brauchen, siehe c2m_helpers.h.
#include "mission/scripts/c2m_helpers.h"

#include "mission/scripts/script_support.h"

#include <algorithm>

namespace restta::mission::scripts {

using game::units::TypeId;

bool C2Door::command(DoorMove move, double seconds) {
    if (state == State::Destroyed) return false;
    const bool open = move == DoorMove::Open;
    const bool opening = state == State::Open || state == State::Opening;
    if (opening == open) return false;
    state = open ? State::Opening : State::Closing;
    left = seconds;
    return true;
}

std::optional<bool> C2Door::step(double seconds) {
    if (state != State::Opening && state != State::Closing) return std::nullopt;
    left -= seconds;
    if (left > 0.0) return std::nullopt;
    const bool open = state == State::Opening;
    state = open ? State::Open : State::Closed;
    return open;
}

bool c2m_team_has_weapon(ScriptHost& host, TypeId first, TypeId last) {
    bool found = false;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        for (const game::units::WeaponState& w : u.weapons)
            if (w.type >= first && w.type <= last) found = true;
    });
    return found;
}

bool c2m_engineer(const Unit& u) {
    const auto role = [](TypeId t) { return t == 0x74 || t == 0x75; };  // ST_UNIT_TYPE_TERRAN_COMBATENG(_FEM)
    return role(u.type) || std::any_of(u.weapons.begin(), u.weapons.end(),
                                       [&](const game::units::WeaponState& w) { return role(w.type); });
}

}  // namespace restta::mission::scripts
