// Shield domes, see shield.h.
#include "game/shield.h"

#include "core/log.h"

#include <algorithm>
#include <cstdio>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

bool within(vec3 a, vec3 b, float radius) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz < radius * radius;
}

void release(UnitList& units, const ShieldSystem::Member& m) {
    Unit* u = units.find(m.id);
    if (u && u->shields > 0) --u->shields;
}

// A bearer that died, boarded or is driven by a script drops his dome.
bool can_hold(const Unit* u) {
    return u && u->alive() && !u->has(units::UnitHidden | units::UnitScripted);
}

}  // namespace

ShieldSystem::ShieldSystem() {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

bool ShieldSystem::raised(UnitId bearer) const {
    return std::any_of(domes_.begin(), domes_.end(), [&](const Dome& d) { return d.owner == bearer && !d.falling; });
}

double ShieldSystem::energy(const Unit& bearer) const {
    const auto it = energy_.find(bearer.id);
    return it == energy_.end() ? shield_store(bearer.type).seconds : it->second.left;
}

void ShieldSystem::spend(const Unit& bearer, double seconds) {
    const ShieldStore store = shield_store(bearer.type);
    Energy& e = energy_.try_emplace(bearer.id, Energy{store, store.seconds}).first->second;
    e.left = std::max(e.left - seconds, 0.0);
    spent_.push_back(bearer.id);
}

void ShieldSystem::lower(UnitList& units, UnitId bearer, uint64_t tick) {
    for (Dome& d : domes_)
        if (d.owner == bearer && !d.falling) drop(units, d, tick);
}

void ShieldSystem::raise(UnitList& units, UnitId bearer, uint64_t tick) {
    Unit* u = units.find(bearer);
    if (!u || raised(bearer)) return;
    const bool force = raises_force_shield(u->type);
    if ((!force && !raises_power_shield(u->type)) || !can_hold(u)) return;
    // A dome still falling here gives way to the new one.
    std::erase_if(domes_, [&](const Dome& d) { return d.owner == bearer; });
    Dome dome;
    dome.owner = bearer;
    dome.kind = force ? ShieldKind::Force : ShieldKind::Power;
    dome.position = u->position;
    dome.since = tick;
    const ShieldStore store = shield_store(u->type);
    energy_.try_emplace(bearer, Energy{store, store.seconds});
    units.for_each([&](Unit& o) {
        if (!o.alive() || o.side != u->side || o.has(units::UnitHidden)) return;
        if (!within(o.position, dome.position, kShieldRadius)) return;
        ++o.shields;
        // reset_state_424f30: the order ends, he stands where he is.
        o.order = units::UnitOrder{};
        o.velocity = vec3{};
        if (o.anim == units::UnitAnim::Walk || o.anim == units::UnitAnim::Run) o.set_anim(units::UnitAnim::Idle, tick);
        if (o.state == units::UnitState::Moving) o.state = units::UnitState::Idle;
        dome.members.push_back({o.id, o.has(units::UnitScripted)});
    });
    if (hooks_.block) dome.net = hooks_.block(dome.position, kShieldNetRadius);
    if (hooks_.sound) hooks_.sound(force ? kForceShieldOnSound : kPowerShieldOnSound, dome.position);
    log::info("shield: unit %u raises his dome over %zu", bearer, dome.members.size());
    domes_.push_back(std::move(dome));
}

void ShieldSystem::drop(UnitList& units, Dome& dome, uint64_t tick) {
    for (const Member& m : dome.members) release(units, m);
    dome.members.clear();
    if (hooks_.unblock && dome.net) hooks_.unblock(*dome.net);
    dome.net.reset();
    if (hooks_.loop) dome.channel = hooks_.loop(dome.channel, kShieldLoopSound, nullptr);
    if (hooks_.sound) hooks_.sound(kShieldOffSound, dome.position);
    dome.falling = true;
    dome.since = tick;
    log::info("shield: dome of unit %u off", dome.owner);
}

void ShieldSystem::take_commands(UnitList& units, const EventQueue& events, uint64_t tick) {
    // One press of Q sends both commands of the original, so every bearer turns over once however many arrive.
    std::vector<UnitId> actors;
    const auto add = [&](UnitId id) {
        if (std::find(actors.begin(), actors.end(), id) == actors.end()) actors.push_back(id);
    };
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0) return;
        if (e.a != kSpecialPowerShield && e.a != kSpecialForceShield) return;
        // The whole selection gets it; the button belongs to e.unit.
        const std::vector<UnitId> selected = units.selected();
        if (e.unit != units::kNoUnit && std::find(selected.begin(), selected.end(), e.unit) == selected.end()) {
            add(e.unit);
            return;
        }
        for (const UnitId id : selected) add(id);
    });
    for (const UnitId id : actors) {
        const Unit* u = units.find(id);
        if (!u || u->side != units::Side::Human) continue;
        if (raised(id))
            lower(units, id, tick);
        else
            raise(units, id, tick);
    }
}

void ShieldSystem::tick(UnitList& units, const EventQueue& events, double seconds, uint64_t tick) {
    take_commands(units, events, tick);
    for (auto& [id, e] : energy_) {
        if (!raised(id)) {
            if (std::find(spent_.begin(), spent_.end(), id) != spent_.end()) continue;
            e.left = std::min(e.left + seconds * e.store.recharge, e.store.seconds);
            continue;
        }
        e.left -= seconds;
        if (e.left >= 0.0) continue;
        e.left = 0.0;
        lower(units, id, tick);
    }
    spent_.clear();
    for (Dome& d : domes_) {
        if (d.falling) continue;
        if (!can_hold(units.find(d.owner))) {
            drop(units, d, tick);
            continue;
        }
        std::erase_if(d.members, [&](const Member& m) {
            const Unit* u = units.find(m.id);
            const bool gone =
                !u || !u->alive() || u->has(units::UnitHidden) || (!m.scripted && u->has(units::UnitScripted));
            if (gone) release(units, m);
            return gone;
        });
        if (hooks_.loop) d.channel = hooks_.loop(d.channel, kShieldLoopSound, &d.position);
    }
    std::erase_if(domes_, [&](const Dome& d) { return d.falling && tick >= d.since + kDomeSteps; });
}

std::vector<std::string> ShieldSystem::debug_lines() const {
    std::vector<std::string> out;
    for (const Dome& d : domes_) {
        char line[96];
        (void)std::snprintf(line, sizeof line, "unit %u: %s shield%s over %zu", d.owner,
                            d.kind == ShieldKind::Force ? "force" : "power", d.falling ? " falling" : "",
                            d.members.size());
        out.emplace_back(line);
    }
    for (const auto& [id, e] : energy_) {
        char line[64];
        (void)std::snprintf(line, sizeof line, "unit %u: %.1f s of shield left", id, e.left);
        out.emplace_back(line);
    }
    std::sort(out.begin(), out.end());
    if (out.empty()) out.emplace_back("no shield used");
    return out;
}

void ShieldSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("shields", "shields: raised domes and the seconds of shield left (read only)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game
