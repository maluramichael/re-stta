#include "game/specialists.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

using units::OrderKind;
using units::Unit;
using units::UnitAnim;
using units::UnitId;

namespace {

// Nach der Behandlung die Haltung zurückgeben; Bewegung und Waffen wählen wieder selbst.
void end_pose(Unit& u, uint64_t tick) {
    if (u.anim == UnitAnim::Treat) u.set_anim(UnitAnim::Idle, tick);
}

}  // namespace

std::optional<OrderKind> treatment_of(units::TypeId type) {
    switch (type) {
        case 116:  // ST_UNIT_TYPE_TERRAN_COMBATENG
        case 117:  // _FEM
            return OrderKind::Repair;
        case 120:  // ST_UNIT_TYPE_TERRAN_MEDIC
        case 121:  // _FEM
            return OrderKind::Heal;
        default:
            return std::nullopt;
    }
}

bool SpecialistSystem::needs(const Unit& healer, const Unit& target, OrderKind kind) const {
    // Vermutet: Der Zeiger healno bzw. repair_cant (mode_select_47e220) sperrt fremde Ziele; Gebäude, Objekte und
    // Bugs behandelt hier niemand.
    if (!target.alive() || target.has(units::UnitHidden) || target.side != healer.side) return false;
    if (target.kind != units::UnitKind::Soldier && target.kind != units::UnitKind::Vehicle) return false;
    if (kind == OrderKind::Heal) return target.health < target.max_health;
    const units::Vitals v = armor_.vitals(target);
    return v.armor < v.armor_max;
}

int SpecialistSystem::command(units::UnitList& units, OrderKind kind, const std::vector<UnitId>& actors,
                              UnitId target) {
    const Unit* t = units.find(target);
    if (!t) return 0;
    ++serial_;
    int n = 0;
    for (const UnitId id : actors) {
        Unit* u = units.find(id);
        if (!u || !u->alive() || u->side != units::Side::Human || u->has(units::UnitScripted)) continue;
        if (treatment_of(u->type) != kind || !needs(*u, *t, kind)) continue;
        std::vector<UnitId>& queue = queues_[id];
        ++n;
        if (u->order.kind == kind && !queue.empty()) {
            if (std::find(queue.begin(), queue.end(), target) == queue.end()) queue.push_back(target);
            continue;
        }
        queue = {target};
        units::UnitOrder o;
        o.kind = kind;
        o.target = target;
        o.point = t->position;
        o.serial = serial_;
        u->order = o;
        u->target = units::kNoUnit;
    }
    return n;
}

void SpecialistSystem::take_commands(units::UnitList& units, const EventQueue& events) {
    events.read(cursor_, [&](const GameEvent& e) {
        if (e.kind != EventKind::SpecialCommand || e.b == 0) return;
        if (e.a != kSpecialHeal && e.a != kSpecialRepair) return;
        const OrderKind kind = e.a == kSpecialHeal ? OrderKind::Heal : OrderKind::Repair;
        // send_125_49ab80 gibt den Befehl an die Auswahl; der Knopf gehört zu e.unit.
        std::vector<UnitId> actors = units.selected();
        if (e.unit != units::kNoUnit && std::find(actors.begin(), actors.end(), e.unit) == actors.end())
            actors = {e.unit};
        const int n = command(units, kind, actors, e.other);
        log::info("%s auf Einheit %u: %d Einheiten", kind == OrderKind::Heal ? "Heilen" : "Reparatur",
                  static_cast<unsigned>(e.other), n);
    });
}

void SpecialistSystem::tick(units::UnitList& units, EventQueue& events, double seconds, uint64_t tick) {
    take_commands(units, events);
    units.for_each([&](Unit& u) { advance(units, u, {seconds, tick}, events); });
}

void SpecialistSystem::report(UnitId healer, EventQueue& events) {
    const auto it = treating_.find(healer);
    if (it == treating_.end()) return;
    const Treatment& done = it->second;
    if (done.points > 0.0f) {
        GameEvent e;
        e.kind = done.kind == OrderKind::Heal ? EventKind::UnitHealed : EventKind::UnitRepaired;
        e.unit = done.patient;
        e.other = healer;
        e.value = done.points;
        events.push(std::move(e));
    }
    treating_.erase(it);
}

void SpecialistSystem::advance(units::UnitList& units, Unit& u, const Step& step, EventQueue& events) {
    const uint64_t tick = step.tick;
    const auto it = queues_.find(u.id);
    if (it == queues_.end()) return;
    std::vector<UnitId>& queue = it->second;
    const OrderKind kind = u.order.kind;
    if (!u.alive() || treatment_of(u.type) != kind) {  // ein anderer Befehl oder Tod beendet die Behandlung
        report(u.id, events);
        end_pose(u, tick);
        queues_.erase(it);
        return;
    }
    Unit* t = nullptr;
    while (!queue.empty()) {
        t = units.find(queue.front());
        if (t && needs(u, *t, kind)) break;
        queue.erase(queue.begin());
    }
    if (queue.empty()) {
        u.order = units::UnitOrder{};
        report(u.id, events);
        end_pose(u, tick);
        queues_.erase(it);
        return;
    }
    u.order.target = t->id;
    if (const auto open = treating_.find(u.id);
        open != treating_.end() && (open->second.patient != t->id || open->second.kind != kind))
        report(u.id, events);
    if (units::distance_xy(u.position, t->position) >= kTreatRange) return end_pose(u, tick);
    treat(u, *t, kind, step);
    if (!needs(u, *t, kind)) report(u.id, events);
}

void SpecialistSystem::treat(Unit& u, Unit& t, OrderKind kind, const Step& step) {
    const double seconds = step.seconds;
    const uint64_t tick = step.tick;
    Treatment& open = treating_[u.id];
    open.patient = t.id;
    open.kind = kind;
    if (kind == OrderKind::Heal) {
        const float before = t.health;
        t.health = std::min(before + static_cast<float>(seconds * kHealPerSecond), t.max_health);
        open.points += t.health - before;
    } else {
        const units::Vitals v = armor_.vitals(t);
        const float armor = std::min(v.armor + static_cast<float>(seconds * kRepairPerSecond), v.armor_max);
        armor_.set(t, armor);
        open.points += armor - v.armor;
    }
    // Nachricht 0x1f: zum Ziel drehen; Zustände 0x13 und 0x12 zeigen Animation 37 "medicheal" (0x4213a0).
    const float dx = t.position.x - u.position.x, dy = t.position.y - u.position.y;
    if (dx * dx + dy * dy > 1e-4f) {
        u.yaw = std::atan2(dy, dx);
        u.draw_yaw.store(tick, units::Heading{u.yaw});
    }
    if (u.anim == UnitAnim::Idle || u.anim == UnitAnim::Walk || u.anim == UnitAnim::Run)
        u.set_anim(UnitAnim::Treat, tick);
}

}  // namespace restta::game
