// Powers of the psychic, see psychic.h.
#include "game/psychic.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

bool within(vec3 a, vec3 b, float range) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz <= range * range;
}

// Alive, on the field and under the player's orders.
bool can_act(const Unit* u) {
    return u && u->side == units::Side::Human && u->alive() && is_psychic(u->type) &&
           !u->has(units::UnitHidden | units::UnitScripted);
}

// Whole seconds like the original's ftol; the store is kept in seconds, so allow for its rounding.
double whole(double seconds) {
    return std::floor(seconds + 1e-6);
}

// The order and the target of the old side are gone (0x321).
void forget_orders(Unit& u) {
    u.order = units::UnitOrder{};
    u.target = units::kNoUnit;
    u.strike = units::kNoUnit;
}

double left_of(const std::map<UnitId, double>& m, UnitId id) {
    const auto it = m.find(id);
    return it == m.end() ? 0.0 : it->second;
}

}  // namespace

PsychicSystem::PsychicSystem(const units::AttrTable& attr, ShieldSystem& shields) : attr_(attr), shields_(shields) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

double PsychicSystem::energy(const Unit& psychic) const {
    return shields_.energy(psychic) / shield_store(psychic.type).seconds * psychic.psi;
}

bool PsychicSystem::shadowing(UnitId psychic) const {
    return std::find(shadows_.begin(), shadows_.end(), psychic) != shadows_.end();
}

double PsychicSystem::control_left(UnitId bug) const {
    return left_of(controlled_, bug);
}

double PsychicSystem::revealed_left(UnitId unit) const {
    return left_of(revealed_, unit);
}

void PsychicSystem::sense(UnitList& units, const Unit& psychic) {
    const double points = energy(psychic);
    int found = 0;
    units.for_each([&](Unit& o) {
        if (!o.alive() || o.has(units::UnitHidden) || !units::hostile(psychic, o)) return;
        if (o.type != kChameleonBugType && o.type != units::kBugholeType) return;
        if (!within(o.position, psychic.position, kSenseRange)) return;
        const double seconds = whole(points - attr_[o.type].stats.psi);
        if (seconds <= 0.0) return;
        double& left = revealed_[o.id];
        left = std::max(left, seconds);
        ++found;
    });
    if (found > 0) flares_.push_back({psychic.id, 0.0});
    play(kSenseSound, psychic.position);
    log::info("psychic: unit %u senses %d bugs", psychic.id, found);
}

void PsychicSystem::control(Unit& psychic, Unit& target) {
    if (!target.alive() || target.has(units::UnitHidden | units::UnitScripted)) return;
    if (resists_control(target.type) || !within(target.position, psychic.position, kControlRange)) return;
    const float cost = attr_[target.type].stats.psi;
    const double rest = energy(psychic) - cost;
    if (rest <= 0.0) {
        log::info("psychic: unit %u has not enough energy for unit %u", psychic.id, target.id);
        return;
    }
    // 0x277(-1) to a soldier: frees one a brain bug holds, costs nothing (0x418ed0, message 0x259).
    if (target.possessed) {
        target.possessed_left = 0.0f;
        flares_.push_back({psychic.id, 0.0});
        play(kControlSound, psychic.position);
        log::info("psychic: unit %u frees unit %u", psychic.id, target.id);
        return;
    }
    if ((attr_[target.type].flags & units::kFlagArachnid) == 0) {
        log::info("psychic: control mind on unit %u without effect", target.id);
        return;
    }
    if (psychic.psi > 0.0f) shields_.spend(psychic, cost / psychic.psi * shield_store(psychic.type).seconds);
    controlled_[target.id] += whole(rest);
    if (!target.controlled) {
        target.controlled = true;
        forget_orders(target);
    }
    psychic.credit.experience += kControlExperience;
    flares_.push_back({psychic.id, 0.0});
    flares_.push_back({target.id, 0.0});
    play(kControlSound, psychic.position);
    log::info("psychic: unit %u controls unit %u for %.0f s", psychic.id, target.id, controlled_[target.id]);
}

void PsychicSystem::turn_shadow(const Unit& psychic) {
    if (std::erase(shadows_, psychic.id) > 0) return;
    shadows_.push_back(psychic.id);
    flares_.push_back({psychic.id, 0.0});
    play(kShadowSound, psychic.position);
    log::info("psychic: shadow of unit %u on", psychic.id);
}

void PsychicSystem::take_commands(UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0) return;
        if (e.a == kSpecialControlMind) {
            Unit* psychic = units.find(e.unit);
            Unit* target = units.find(e.other);
            if (can_act(psychic) && target) control(*psychic, *target);
            return;
        }
        if (e.a != kSpecialSenseBug && e.a != kSpecialPsychicShadow) return;
        // The whole selection gets it; the button belongs to e.unit.
        std::vector<UnitId> actors = units.selected();
        if (e.unit != units::kNoUnit && std::find(actors.begin(), actors.end(), e.unit) == actors.end())
            actors = {e.unit};
        for (const UnitId id : actors) {
            const Unit* u = units.find(id);
            if (!can_act(u)) continue;
            if (e.a == kSpecialSenseBug)
                sense(units, *u);
            else
                turn_shadow(*u);
        }
    });
}

void PsychicSystem::run_control(UnitList& units, double seconds) {
    std::erase_if(controlled_, [&](auto& entry) {
        Unit* u = units.find(entry.first);
        entry.second -= seconds;
        if (u && u->alive() && entry.second > 0.0) return false;
        if (u) {
            u->controlled = false;
            forget_orders(*u);
        }
        return true;
    });
    std::erase_if(revealed_, [&](auto& entry) {
        const Unit* u = units.find(entry.first);
        entry.second -= seconds;
        return !u || !u->alive() || entry.second <= 0.0;
    });
}

void PsychicSystem::run_shadow(UnitList& units, double seconds) {
    std::erase_if(shadows_, [&](UnitId id) {
        const Unit* u = units.find(id);
        if (!u || !u->alive()) return true;
        shields_.spend(*u, seconds);
        return shields_.energy(*u) <= 0.0;
    });
    units.for_each([&](Unit& o) {
        o.shadowed = o.alive() && o.kind == units::UnitKind::Soldier && !o.has(units::UnitHidden) &&
                     std::any_of(shadows_.begin(), shadows_.end(), [&](UnitId id) {
                         const Unit* by = units.find(id);
                         return by && by->side == o.side && within(o.position, by->position, kShadowRange);
                     });
    });
}

void PsychicSystem::tick(UnitList& units, const EventQueue& events, double seconds) {
    for (Flare& f : flares_) f.age += seconds;
    std::erase_if(flares_, [](const Flare& f) { return f.age >= kFlareSeconds; });
    run_control(units, seconds);
    take_commands(units, events);
    run_shadow(units, seconds);
}

std::vector<std::string> PsychicSystem::debug_lines() const {
    std::vector<std::string> out;
    const auto add = [&out](const char* format, UnitId id, double seconds) {
        char line[64];
        (void)std::snprintf(line, sizeof line, format, id, seconds);
        out.emplace_back(line);
    };
    for (const UnitId id : shadows_) {
        char line[64];
        (void)std::snprintf(line, sizeof line, "unit %u: shadow on", id);
        out.emplace_back(line);
    }
    for (const auto& [id, s] : controlled_) add("unit %u: controlled, %.1f s left", id, s);
    for (const auto& [id, s] : revealed_) add("unit %u: sensed, %.1f s left", id, s);
    if (out.empty()) out.emplace_back("no psychic power at work");
    return out;
}

void PsychicSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(registry,
                               registry.add("psychic", "psychic: shadows, controlled and sensed bugs (read only)",
                                            [this](const debug::Args&, debug::Output& out) {
                                                for (const std::string& l : debug_lines()) out.line(l);
                                                return debug::Outcome::done();
                                            }));
}

}  // namespace restta::game
