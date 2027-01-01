// Klappziele (Klasse 0xf7, Rückruf 0x473b10) und die Ereignisse, die das Waffensystem je Tick liest (Kopf in
// game/weapons.h, Belege im Kopf von weapons.cpp).
#include "game/weapons.h"

#include "core/log.h"

#include <string>
#include <utility>

namespace restta::game {

using namespace units;

namespace {

enum class Pose { Down, Up };

Pose pose_of(bool up) {
    return up ? Pose::Up : Pose::Down;
}

void set_raised(Unit& u, PopTarget& p, Pose pose, uint64_t tick) {
    const bool up = pose == Pose::Up;
    p.raised = up;  // flag_toggle_4739f0: +0x38 Bit 0 und Objektflag 0x400000
    // Zeichnen (game/units/unit_draw): Idle = aufgeklappt, Special = abgeklappt (Spuren +0x0c bzw. +0x10 des Modells).
    if (u.alive()) u.set_anim(up ? UnitAnim::Idle : UnitAnim::Special, tick);
    p.anim_set = true;
}

}  // namespace

PopTarget& WeaponSystem::pop(const Unit& u) {
    // Nachricht 1 (0x473b10): +0x38 = 0 (freigegeben, abgeklappt), Zeitzähler 30.0 (0x41f00000) mit Balken: im ersten
    // Tick klappt es ab und blendet den Balken aus. Hier gleich dieser Zustand.
    return pops_[u.id];
}

bool WeaponSystem::terran_near(const UnitList& units, const Unit& target) const {
    // grid_visit_dist_check_474650: Rasterabfrage mit Maske 0x10000 (Terraner), dist_check_cb_474690: Antwort auf 0x255
    // ungleich 0 und Abstand² <= 900 (grünes Ziel 3600). 0x255 liefert den Verhaltensmodus: C1M1A vergleicht die
    // Antwort mit 0, 2 und 3 für Tarnung, Angriffslust, Berserker (send_255_equals_4e88e0 aus c1m1a_update_4e7680);
    // ungleich 0 heißt also nicht getarnt (die Antwortstelle im Klassencode ist nicht gefunden). Vermutet: nur
    // Einheiten der Partei Mensch.
    const float limit = target.type == 43 ? kPopTargetGreenRadiusSq : kPopTargetRadiusSq;
    bool near = false;
    units.for_each([&](const Unit& u) {
        if (near || !u.alive() || u.side != Side::Human || original_mode(u.behaviour) == 0) return;
        if ((attr_[u.type].flags & kFlagTerran) == 0) return;
        const vec3 d = u.position - target.position;
        if (dot(d, d) <= limit) near = true;
    });
    return near;
}

int WeaponSystem::raise_targets(UnitList& units, TypeId type, bool up, uint64_t tick) {
    int n = 0;
    units.for_each([&](Unit& u) {
        if (u.type != type || u.side != Side::Computer || !u.alive() || !is_pop_target(u)) return;
        PopTarget& p = pop(u);
        set_raised(u, p, pose_of(up), tick);
        if (!up) {  // 0x23b mit 0: Zeitzähler 0, Balken aus
            p.timer = 0.0;
            p.timer_running = false;
        }
        ++n;
    });
    return n;
}

int WeaponSystem::enable_targets(UnitList& units, TypeId type, bool on) {
    int n = 0;
    units.for_each([&](Unit& u) {
        if (u.type != type || u.side != Side::Computer || !is_pop_target(u)) return;
        pop(u).enabled = on;  // 0x241: 1 löscht Bit 0x10, sonst setzt es
        ++n;
    });
    return n;
}

int WeaponSystem::scale_targets(UnitList& units, TypeId type, float factor) const {
    int n = 0;
    units.for_each([&](Unit& u) {
        if (u.type != type || u.side != Side::Computer || !is_pop_target(u)) return;
        u.health *= factor;
        u.max_health *= factor;
        ++n;
    });
    return n;
}

void WeaponSystem::on_pop_target_hit(EventQueue& events, Unit& target, UnitId shooter, TypeId weapon) {
    // 0x219 an das Klappziel (0x473b10): passt die Waffe nicht zum Ziel, Nachricht 0x932 an die Mission. Blau (42) und
    // Rot (44) nehmen Leicht- und Smart-Gewehre (0xa7, 0xa8, 0xbe, 0xbf), Grün (43) die Raketen 0x53, 0x54. weapon ist
    // der Geschosstyp nach 0x473b10: der Typ der Waffe, deren Kennung die Quelle des Schadens ist (Suche in den
    // Waffenlisten +0xd0 aller Einheiten über 0x11b und list_find_by_id_423880), sonst 0x53 (Geschoss).
    // ORIGINAL: Der Schaden gilt auch bei falscher Waffe (fn_4a5280 wendet ihn vor 0x219 an); das Ziel fällt also auch
    // dann, die Mission bekommt nur zusätzlich 0x932. Test in test_weapons_combat.cpp.
    bool ok = true;
    if (target.type == 42 || target.type == 44)
        ok = weapon == 167 || weapon == 168 || weapon == 190 || weapon == 191;
    else if (target.type == 43)
        ok = weapon == 83 || weapon == 84;
    if (!ok) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = target.id;
        e.other = shooter;
        e.a = 0x932;
        e.b = weapon;
        e.text = std::string(kSignalPopWrongWeapon);
        events.push(std::move(e));
    }
    PopTarget& p = pop(target);
    if (target.alive()) {
        if (!p.timer_running) p.timer_running = true;  // 0x23f: Balken ein, der Zeitzähler läuft
    } else {
        p.raised = false;  // Gesundheit <= 0: abklappen (0x23e an die Mission = UnitKilled)
        p.timer_running = false;
    }
}

// Ein Tick der Klappziele: Ereignisse lesen (auch Fang und Cherrybomber), dann die Zeitzähler.
struct WeaponSystem::PopTick {
    WeaponSystem& ws;
    UnitList& units;
    EventQueue& events;
    float dt;
    uint64_t tick;

    void on_script_signal(const GameEvent& e) const {
        if (e.text == kSignalPopRaise) ws.raise_targets(units, static_cast<TypeId>(e.a), e.b != 0, tick);
        if (e.text == kSignalPopEnable) ws.enable_targets(units, static_cast<TypeId>(e.a), e.b != 0);
        if (e.text == kSignalPopTarget242) {
            const int n = ws.scale_targets(units, static_cast<TypeId>(e.a), e.value);
            log::info("Klappziele Typ %d Gesundheit mal %.3f: %d", e.a, static_cast<double>(e.value), n);
        }
    }

    // Sequenz des Fangschiffs zu Ende ohne Abholen: neu anforderbar.
    void on_sequence_ended(const GameEvent& e) const {
        auto it = ws.pending_.find(e.a);
        if (it != ws.pending_.end()) {
            ws.projectiles_.clear_pickup(it->second);
            ws.pending_.erase(it);
        }
    }

    void on_cherrybomber_killed(const GameEvent& e) const {
        if (ws.rng_.next() % kBurstRoll < kBurstFrom) return;
        if (const Unit* b = units.find(e.unit))
            ws.bursts_.push_back({b->id, ws.clip_length(*b, "attack2", kBurstSeconds)});
    }

    void on_damaged(const GameEvent& e) const {
        Unit* t = units.find(e.unit);
        if (!t || !ws.is_pop_target(*t)) return;
        // Seit Welle 8: Typ der Quelle aus dem Ereignis (ProjectileSystem::apply_damage, a = Typ, b = 1 Geschoss).
        TypeId weapon = kNoType;
        if (e.b != 0)
            weapon = kPopTargetProjectileType;
        else if (e.a > 0)
            weapon = static_cast<TypeId>(e.a);
        else if (const Unit* s = units.find(e.other))
            weapon = active_weapon(*s);  // Ereignis ohne Quelle (anderer Erzeuger): erste Waffe des Schützen
        ws.on_pop_target_hit(events, *t, e.other, weapon);
    }

    void on_event(const GameEvent& e) const {
        if (e.kind == EventKind::ScriptSignal) {
            on_script_signal(e);
            return;
        }
        if (e.kind == EventKind::SequenceMessage) {
            ws.on_sequence_message(units, events, e, tick);
            return;
        }
        if (e.kind == EventKind::SequenceEnded) {
            on_sequence_ended(e);
            return;
        }
        if (e.kind == EventKind::UnitKilled && e.a == kCherrybomberType) {
            on_cherrybomber_killed(e);
            return;
        }
        if (e.kind == EventKind::UnitDamaged) on_damaged(e);
    }

    void update_target(Unit& u) const {
        if (!u.alive() || !ws.is_pop_target(u)) return;
        PopTarget& p = ws.pop(u);
        // 0x213: freigegeben und ein Terraner in der Nähe: Balken ein, aufklappen, Zeitzähler 0.
        if (p.enabled && ws.terran_near(units, u)) {
            p.timer_running = true;
            if (!p.raised) set_raised(u, p, Pose::Up, tick);
            p.timer = 0.0;
        }
        // Läuft der Zähler 30 s ohne Nähe, klappt das Ziel ab und der Balken geht aus.
        if (p.timer_running) {
            p.timer += dt;
            if (!(p.timer < kPopTargetHoldSeconds)) {
                p.timer = 0.0;
                p.timer_running = false;
                set_raised(u, p, Pose::Down, tick);
            }
        }
        if (!p.anim_set || (u.anim != UnitAnim::Idle && u.anim != UnitAnim::Special)) {
            set_raised(u, p, pose_of(p.raised), tick);
            p.anim_set = true;
        }
    }
};

void WeaponSystem::tick_pop_targets(UnitList& units, EventQueue& events, float dt, uint64_t tick) {
    const PopTick step{*this, units, events, dt, tick};
    events.read(event_cursor_, [&](const GameEvent& e) { step.on_event(e); });
    units.for_each([&](Unit& u) { step.update_target(u); });
}

}  // namespace restta::game
