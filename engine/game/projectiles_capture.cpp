// Fang der Geschosse (seit Welle 8): Netz am Bug, Fangzustand, Abholung durch das Fangschiff (Kopf in
// game/projectiles.h, Flug des Netzes in projectiles.cpp step_homing).
#include "game/credit.h"
#include "game/projectiles.h"
#include "game/weapon_table.h"

#include <algorithm>

namespace restta::game {

using namespace units;

void ProjectileSystem::capture(EventQueue& events, Projectile& p, Unit& bug, uint64_t tick) {
    // 0x4526a0: Netz an den Bug (Bit 1, Lage des Bugs), Gesundheit = HP des Geschosstyps; 0x230 an den Bug: der setzt
    // +0xe4 = Netz und meldet 0x91d (bug_message_431da0) an die Mission.
    p.holds = bug.id;
    p.position = bug.position;
    p.draw_position.store(tick, p.position);
    p.net_health = attr_[p.type].stats.hp;
    if (!(p.net_health > 0.0f)) p.net_health = kNetDecayFactor;  // ABWEICHUNG: ohne HP hielte das Netz keinen Tick
    ++counters_.projectile_hits;
    CaptureState c;
    c.bug = bug.id;
    c.bug_type = bug.type;
    c.shooter = p.owner;
    c.net = p.id;
    c.captured_tick = tick;
    captures_.push_back(c);
    // Vermutet: Der gefangene Bug handelt nicht mehr (Antwort 1 auf 0x2f mit +0xe4, cmd_allowed_for_type_429d40 lässt
    // ihn als Ziel aus). Die Engine hält ihn über UnitScripted aus der KI (ai/bug_ai) und den Befehlen des Spielers,
    // beendet Auftrag und Bewegung; die Waffen feuern nicht mehr (WeaponSystem).
    bug.flags |= UnitScripted;
    bug.order = UnitOrder{};
    bug.velocity = {};
    bug.target = kNoUnit;
    if (bug.state != UnitState::Dying && bug.state != UnitState::Dead) bug.state = UnitState::Idle;
    bug.set_anim(UnitAnim::Idle, tick);
    GameEvent e;
    e.kind = EventKind::BugCaptured;
    e.unit = bug.id;
    e.other = p.owner;
    e.a = bug.type;
    e.pos = bug.position;
    events.push(std::move(e));
}

CaptureState* ProjectileSystem::capture_mut(UnitId bug) {
    for (CaptureState& c : captures_)
        if (c.bug == bug) return &c;
    return nullptr;
}

const CaptureState* ProjectileSystem::capture_of(UnitId bug) const {
    const auto it =
        std::find_if(captures_.begin(), captures_.end(), [bug](const CaptureState& c) { return c.bug == bug; });
    return it != captures_.end() ? &*it : nullptr;
}

bool ProjectileSystem::captured(UnitId bug) const {
    const CaptureState* c = capture_of(bug);
    return c && !c->collected;
}

bool ProjectileSystem::collect(UnitList& units, EventQueue& events, UnitId bug, uint64_t tick) {
    CaptureState* c = capture_mut(bug);
    if (!c || c->collected || !c->net_alive) return false;
    Unit* u = units.find(bug);
    if (!u) return false;
    credit_capture(units, *c);  // Weg ohne Anforderung (Skript)
    c->collected = true;
    c->net_alive = false;
    // Netz weg: 0x50de30 Befehl 3 schickt 0x426 und 0x429 an das Netz, das Schiff trägt den Bug (Bit 1 in +0x1c).
    std::erase_if(projectiles_, [&](const Projectile& p) { return p.id == c->net; });
    // Vermutet: Der Bug verschwindet mit dem Schiff (Nachricht 2 der Klasse 0xba: 0x114 an den Bug). Hier sofort
    // verborgen; die Einheit bleibt in der Liste (Zählungen, Skripte), lebend.
    u->flags |= UnitHidden | UnitNoSelect;
    u->set_anim(UnitAnim::Idle, tick);
    GameEvent e;
    e.kind = EventKind::CaptureCollected;
    e.unit = bug;
    e.a = c->bug_type;
    e.b = 1;  // 0x91f mit 1 (abgeholt)
    e.pos = u->position;
    events.push(std::move(e));
    return true;
}

// Angefordert: Hier schickt das Original 0x428 (entry_e1_message_493700), nicht schon beim Netztreffer.
void ProjectileSystem::mark_pickup(UnitList& units, UnitId bug, int32_t sequence) {
    if (CaptureState* c = capture_mut(bug)) {
        credit_capture(units, *c);
        c->pickup_requested = true;
        c->sequence = sequence;
    }
}

void ProjectileSystem::clear_pickup(UnitId bug) {
    if (CaptureState* c = capture_mut(bug)) c->pickup_requested = false;
}

}  // namespace restta::game
