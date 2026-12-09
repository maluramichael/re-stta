// Nova-Bombe als System, siehe nova_bomb.h.
#include "game/nova_bomb.h"

#include "core/log.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace restta::game {

using units::Unit;
using units::UnitId;
using units::UnitList;

namespace {

// Platz der Bombe, der den Vorrat selbst zählt (ammo >= 0), sonst nullptr.
units::WeaponState* counted_slot(Unit& u) {
    const auto it = std::find_if(u.weapons.begin(), u.weapons.end(),
                                 [](const units::WeaponState& w) { return w.type == kNovaBombType && w.ammo >= 0; });
    return it == u.weapons.end() ? nullptr : &*it;
}

void push_bomb(EventQueue& events, UnitId owner, vec3 position, int32_t what) {
    GameEvent e;
    e.kind = EventKind::NovaBomb;
    e.unit = owner;
    e.a = kNovaBombType;
    e.b = what;
    e.pos = position;
    events.push(std::move(e));
}

}  // namespace

NovaBombSystem::NovaBombSystem() {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

bool NovaBombSystem::take(Unit& u) {
    auto it = left_.find(u.id);
    if (it == left_.end()) {
        if (units::WeaponState* w = counted_slot(u)) {
            if (w->ammo <= 0) return false;
            --w->ammo;
            return true;
        }
        it = left_.emplace(u.id, nova_bombs_carried(u)).first;
    }
    if (it->second <= 0) return false;
    --it->second;
    return true;
}

bool NovaBombSystem::lay(UnitList& units, EventQueue& events, UnitId unit, uint64_t tick) {
    Unit* u = units.find(unit);
    if (!u || !u->alive() || nova_bombs_carried(*u) <= 0 || !take(*u)) return false;
    ++laid_;
    push_bomb(events, u->id, u->position, kNovaBombLaid);
    if (!held_) pending_.push_back({u->id, u->position, tick + kNovaBombFuseTicks});
    log::info("Nova-Bombe gelegt von Einheit %u bei (%.1f, %.1f, %.1f)%s", u->id, static_cast<double>(u->position.x),
              static_cast<double>(u->position.y), static_cast<double>(u->position.z), held_ ? ", ohne Zünder" : "");
    return true;
}

void NovaBombSystem::use_ordered(UnitList& units, EventQueue& events, uint64_t tick) {
    std::vector<UnitId> users;
    units.for_each([&](const Unit& u) {
        if (u.alive() && u.order.kind == units::OrderKind::Attack && nova_bomb_in_hand(u)) users.push_back(u.id);
    });
    for (const UnitId id : users) {
        (void)lay(units, events, id, tick);
        // Ein Befehl gilt für eine Bombe, auch ohne Vorrat: sonst bliebe er stehen.
        if (Unit* u = units.find(id)) {
            u->order.kind = units::OrderKind::None;
            u->order.target = units::kNoUnit;
        }
    }
}

void NovaBombSystem::detonate(UnitList& units, EventQueue& events, const Pending& bomb, uint64_t tick) {
    std::vector<NovaBombHit> hits;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || u.has(units::UnitHidden)) return;
        const vec3 d = u.position + vec3{0.0f, 0.0f, kNovaBombHeight} - bomb.position;
        const float len = length(d);
        if (len > kNovaBombRadius) return;
        NovaBombHit h;
        h.target = u.id;
        h.owner = bomb.owner;
        h.center = bomb.position;
        h.distance = len;
        if (len > 1e-4f) h.direction = d / len;
        hits.push_back(h);
    });
    // Erst sammeln: der Schadensweg darf Einheiten ändern.
    if (damage_)
        for (const NovaBombHit& h : hits) damage_(units, events, h, tick);
    if (sound_) sound_(kNovaBombSound, bomb.position);
    ++detonated_;
    log::info("Nova-Bombe gezündet bei (%.1f, %.1f, %.1f), Einheiten im Umkreis %zu",
              static_cast<double>(bomb.position.x), static_cast<double>(bomb.position.y),
              static_cast<double>(bomb.position.z), hits.size());
    push_bomb(events, bomb.owner, bomb.position, kNovaBombDetonated);
}

void NovaBombSystem::tick(UnitList& units, EventQueue& events, uint64_t tick) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::ScriptSignal) return;
        if (e.text == kSignalNovaBombHold) held_ = e.a != 0;
        if (e.text == kSignalNovaBombStock) left_[e.unit] = e.a;
    });
    use_ordered(units, events, tick);
    for (size_t i = 0; i < pending_.size();) {
        if (pending_[i].due > tick) {
            ++i;
            continue;
        }
        const Pending bomb = pending_[i];
        pending_.erase(pending_.begin() + static_cast<std::ptrdiff_t>(i));
        detonate(units, events, bomb, tick);
    }
}

std::vector<std::string> NovaBombSystem::debug_lines() const {
    std::vector<std::string> out = {
        "nova_gelegt: " + std::to_string(laid_), "nova_gezündet: " + std::to_string(detonated_),
        std::string("nova_zünder: ") + (held_ ? "aus" : "an"), "nova_offen: " + std::to_string(pending_.size())};
    char buf[160];
    for (const Pending& p : pending_) {
        std::snprintf(buf, sizeof buf, "nova_bombe: träger=%u pos=%.1f,%.1f,%.1f tick=%llu", p.owner,
                      static_cast<double>(p.position.x), static_cast<double>(p.position.y),
                      static_cast<double>(p.position.z), static_cast<unsigned long long>(p.due));
        out.emplace_back(buf);
    }
    for (const auto& [unit, left] : left_) {
        std::snprintf(buf, sizeof buf, "nova_vorrat: einheit=%u bomben=%d", unit, left);
        out.emplace_back(buf);
    }
    return out;
}

void NovaBombSystem::register_debug(debug::Registry& registry) {
    reg_ =
        debug::Registration(registry, registry.add("nova", "nova: gelegte und gezündete Nova-Bomben, Vorrat der Träger",
                                                   [this](const debug::Args&, debug::Output& out) {
                                                       for (const std::string& l : debug_lines()) out.line(l);
                                                       return debug::Outcome::done();
                                                   }));
}

}  // namespace restta::game
