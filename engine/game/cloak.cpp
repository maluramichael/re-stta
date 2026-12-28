// The cloak of the MISt, see cloak.h.
#include "game/cloak.h"

#include "core/log.h"

#include <algorithm>
#include <cstdio>

namespace restta::game {

using units::Cloak;
using units::Unit;
using units::UnitId;

CloakSystem::CloakSystem() {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

void CloakSystem::set(Unit& u, Cloak to) {
    const bool on = to == Cloak::On;
    if (!cloaks(u.type) || !u.alive() || u.cloaked == on) return;
    State& s = states_.try_emplace(u.id, State{full_}).first->second;
    s.on = on;
    s.behaviour = u.behaviour;
    u.cloaked = u.unseen = on;
    if (sound_) sound_(on ? kCloakOnSound : kCloakOffSound, u.position);
    log::info("cloak: unit %u %s, %.1f s left", u.id, on ? "on" : "off", s.energy);
}

double CloakSystem::energy(UnitId id) const {
    const auto it = states_.find(id);
    return it == states_.end() ? full_ : it->second.energy;
}

void CloakSystem::take_commands(units::UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0 || e.a != kSpecialCloak) return;
        // send_125_49ab80 reaches the whole selection; the button belongs to e.unit.
        std::vector<UnitId> actors = units.selected();
        if (e.unit != units::kNoUnit && std::find(actors.begin(), actors.end(), e.unit) == actors.end())
            actors = {e.unit};
        for (const UnitId id : actors) {
            Unit* u = units.find(id);
            if (u && u->side == units::Side::Human && !u->has(units::UnitScripted))
                set(*u, u->cloaked ? Cloak::Off : Cloak::On);
        }
    });
}

void CloakSystem::advance(Unit& u, double seconds) {
    if (const auto it = states_.find(u.id); it != states_.end()) {
        State& s = it->second;
        if (!u.alive()) {  // the body is solid again (field1b8_one_42a400)
            u.cloaked = u.unseen = s.on = false;
        } else if (s.on) {
            if (u.behaviour != s.behaviour) u.unseen = false;  // 0x21e
            s.behaviour = u.behaviour;
            s.energy -= seconds;
            if (s.energy < 0.0) set(u, Cloak::Off);
        } else {
            s.energy = std::min(s.energy + seconds * recharge_, full_);
        }
    }
    // The opacity of everybody: the psychic's shadow fades the same way.
    float goal = u.shadowed ? kShadowOpacity : 1.0f;
    if (u.cloaked) goal = kCloakOpacity;
    const float step = static_cast<float>(seconds * kCloakOpacityPerSecond);
    u.opacity = u.opacity > goal ? std::max(u.opacity - step, goal) : std::min(u.opacity + step, goal);
}

void CloakSystem::tick(units::UnitList& units, const EventQueue& events, double seconds) {
    take_commands(units, events);
    units.for_each([&](Unit& u) { advance(u, seconds); });
}

std::vector<std::string> CloakSystem::debug_lines() const {
    std::vector<std::string> out;
    for (const auto& [id, s] : states_) {
        char line[64];
        (void)std::snprintf(line, sizeof line, "unit %u: %s, %.1f s left", id, s.on ? "cloaked" : "visible", s.energy);
        out.emplace_back(line);
    }
    std::sort(out.begin(), out.end());
    if (out.empty()) out.emplace_back("no cloak used");
    return out;
}

void CloakSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("cloaks", "cloaks: MISt soldiers who used the cloak and the seconds left (read only)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game
