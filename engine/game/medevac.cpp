// Medevac of the medic and the time limit of the fallen, see medevac.h.
#include "game/medevac.h"

#include "core/log.h"

#include <algorithm>
#include <cstdio>

namespace restta::game {

using units::Unit;
using units::UnitId;

namespace {

// Places 54..56 of the platoon (0x36..0x38 in 0x496f30), the last three of the strike team.
constexpr int32_t kMedicFirstSlot = 54;
constexpr int32_t kMedicLastSlot = 56;

bool of_platoon(const Unit& u) {
    return u.side == units::Side::Human && u.platoon_slot >= 0;
}

bool medic_there(const units::UnitList& units) {
    bool found = false;
    units.for_each([&](const Unit& u) {
        found = found || (of_platoon(u) && u.alive() && calls_medevac(u.type) && u.platoon_slot >= kMedicFirstSlot &&
                          u.platoon_slot <= kMedicLastSlot);
    });
    return found;
}

const char* fate_name(Fate f) {
    switch (f) {
        case Fate::Waiting:
            return "waiting";
        case Fate::Evacuated:
            return "evacuated";
        case Fate::Lost:
            return "lost";
    }
    return "?";
}

}  // namespace

MedevacSystem::MedevacSystem(int supply) : supply_(supply) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

bool MedevacSystem::call(units::UnitList& units, UnitId body) {
    UnitId medic = units::kNoUnit;
    units.for_each([&](const Unit& u) {
        if (medic == units::kNoUnit && of_platoon(u) && u.alive() && calls_medevac(u.type)) medic = u.id;
    });
    return medic != units::kNoUnit && supply_ > 0 && order(units, medic, body);
}

bool MedevacSystem::order(units::UnitList& units, UnitId medic, UnitId body) {
    if (supply_ < 1) {
        say(kMedevacVoiceNone);
        return false;
    }
    const auto it = fallen_.find(body);
    Unit* u = units.find(body);
    if (!u || it == fallen_.end() || it->second.fate != Fate::Waiting) return false;
    --supply_;
    it->second.fate = Fate::Evacuated;
    it->second.boat = boat_;
    u->credit.evacuated = true;
    if (Unit* m = units.find(medic); m && calls_medevac(m->type)) m->credit.experience += kMedevacExperience;
    say(kMedevacVoiceComing);
    log::info("medevac: unit %u, boat in %.0f s, only %d left", body, boat_, supply_);
    return true;
}

void MedevacSystem::pick_up(units::UnitList& units, vec3 at) {
    Unit* nearest = nullptr;
    for (const auto& [id, f] : fallen_) {
        Unit* u = f.in_flight ? units.find(id) : nullptr;
        if (u && (!nearest || units::distance_xy(u->position, at) < units::distance_xy(nearest->position, at)))
            nearest = u;
    }
    if (!nearest) return;
    fallen_[nearest->id].in_flight = false;
    nearest->flags |= units::UnitHidden;
    log::info("medevac: unit %u taken in", nearest->id);
}

void MedevacSystem::read_events(units::UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind == EventKind::SpecialCommand && e.a == kSpecialMedevac && e.b != 0) order(units, e.unit, e.other);
        if (e.kind == EventKind::SequenceMessage && e.a == kMedevacPickupMessage) pick_up(units, e.pos);
    });
}

void MedevacSystem::find_fallen(const units::UnitList& units) {
    units.for_each([&](const Unit& u) {
        if (of_platoon(u) && !u.alive()) fallen_.try_emplace(u.id, Fallen{Fate::Waiting, wait_});
    });
}

void MedevacSystem::tick(units::UnitList& units, EventQueue& events, double seconds) {
    find_fallen(units);
    read_events(units, events);
    const bool hope = supply_ > 0 && medic_there(units);
    for (auto& [id, f] : fallen_) {
        if (f.fate == Fate::Waiting) {
            f.left = hope ? f.left - seconds : 0.0;
            if (f.left <= 0.0) f.fate = Fate::Lost;
        }
        if (f.boat < 0.0) continue;
        f.boat -= seconds;
        const Unit* u = f.boat < 0.0 ? units.find(id) : nullptr;
        if (!u) continue;
        GameEvent e;
        e.kind = EventKind::SequenceStart;
        e.text = std::string(kMedevacSequencePath);
        e.a = kMedevacSequenceBase + static_cast<int32_t>(id);
        e.unit = id;
        e.pos = u->position;
        events.push(std::move(e));
        f.in_flight = true;
    }
}

std::vector<std::string> MedevacSystem::debug_lines() const {
    std::vector<std::string> out{"supply: " + std::to_string(supply_)};
    for (const auto& [id, f] : fallen_) {
        char line[96];
        (void)std::snprintf(line, sizeof line, "unit %u: %s, %.1f s left, boat %.1f", id, fate_name(f.fate), f.left,
                            f.boat);
        out.emplace_back(line);
    }
    return out;
}

void MedevacSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("medevac", "medevac: boats left, the fallen and their time limit (read only)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game
