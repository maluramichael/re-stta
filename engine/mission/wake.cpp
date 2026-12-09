// Regel, Belege (unit_order_step_41fce0) und Abweichungen stehen im Kopf von mission/wake.h.
#include "mission/wake.h"

#include "core/log.h"
#include "mission/scripts/c1m7.h"

namespace restta::mission {

using game::units::Unit;
using game::units::UnitId;

namespace {

// Darf diese Einheit durch Nähe erwachen? (DormantActivity prüft der Aufrufer, sie steht nicht in Unit.)
bool can_be_woken(const Unit& u) {
    return u.alive() && u.has(game::units::UnitAsleep) && u.kind == game::units::UnitKind::Soldier &&
           !u.has(game::units::UnitHidden | game::units::UnitInvulnerable | game::units::UnitScripted);
}

// Nachricht 0x226 an eine Einheit: UnitControl, bis zum Ende von Welle 10 auch die alte Marke, mit der C1M7 DeSilva
// festhält (13.73: Leser verstehen beide; die Marke und diese Zeile entfallen dann).
bool sets_dormant_activity(const game::GameEvent& e) {
    const bool old_mark = e.kind == game::EventKind::ScriptSignal && e.text == scripts::kSignalC1m7UnitMessage;
    return (e.kind == game::EventKind::UnitControl || old_mark) && e.a == kUnitControlDormantActivity;
}

}  // namespace

WakeSystem::Memory& WakeSystem::memory(UnitId id) {
    if (id >= memory_.size()) memory_.resize(static_cast<size_t>(id) + 1);
    return memory_[id];
}

WakeSystem::Memory WakeSystem::recall(UnitId id) const {
    return id < memory_.size() ? memory_[id] : Memory{};
}

bool WakeSystem::may_wake(const Unit& waker, const Unit& sleeper) const {
    if (waker.id == sleeper.id || waker.side != sleeper.side || !waker.alive()) return false;
    if (waker.kind == game::units::UnitKind::Object) return false;  // ohne Typ, im Original nicht in der Liste
    if (waker.has(game::units::UnitAsleep | game::units::UnitHidden)) return false;
    if (!waker.has(game::units::UnitStrikeTeam) && (rules_.strike_team_only || recall(waker.id).slept)) return false;
    const vec3 d = waker.position - sleeper.position;
    const float distance_sq = rules_.planar ? d.x * d.x + d.y * d.y : dot(d, d);
    return distance_sq <= rules_.distance_sq;
}

int WakeSystem::update(game::units::UnitList& units, game::EventQueue& events, uint64_t tick) {
    (void)tick;  // den Tick der Meldung setzt die Warteschlange
    events.read(cursor_, [&](const game::GameEvent& e) {
        if (!sets_dormant_activity(e)) return;
        if (e.unit != game::units::kNoUnit && e.unit < units.id_limit()) memory(e.unit).held = e.b != 0;
    });
    // Erst alle Schläfer merken, damit die Reihenfolge der Kennungen nicht entscheidet, wer wecken darf.
    units.for_each([&](const Unit& u) {
        if (u.has(game::units::UnitAsleep)) memory(u.id).slept = true;
    });

    int woken = 0;
    units.for_each([&](Unit& sleeper) {
        if (!can_be_woken(sleeper) || recall(sleeper.id).held) return;
        UnitId waker = game::units::kNoUnit;
        units.for_each([&](const Unit& u) {
            if (waker == game::units::kNoUnit && may_wake(u, sleeper)) waker = u.id;
        });
        if (waker == game::units::kNoUnit) return;
        sleeper.flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);  // 0x225 mit 0
        events.push(game::EventKind::UnitAwake, sleeper.id, waker);        // 0x927
        log::info("Wecken: Einheit %u von Einheit %u geweckt", sleeper.id, waker);
        ++woken;
    });
    return woken;
}

}  // namespace restta::mission
