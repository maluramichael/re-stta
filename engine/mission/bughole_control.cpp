// Nachrichten der Missionsskripte an die Wanzenlöcher: BugholeControl, die Marken je Level und die Nachrichten 0x341
// bis 0x35e (entry_b5_message_439d20). Belege im Kopf von bugholes.cpp und bugholes.h.
#include "mission/bugholes.h"

#include "core/log.h"
#include "mission/commands.h"

#include <cmath>

namespace restta::mission {

using game::units::kNoType;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;

void Bugholes::order_move(UnitId unit, vec3 point, UnitList& units, game::EventQueue& events) {
    Command cmd;
    cmd.kind = CommandKind::Move;
    cmd.units = {unit};  // nie leer: apply_command nähme sonst die Auswahl des Spielers
    cmd.point = point;
    cmd.from_player = false;
    (void)apply_command(units, cmd, order_serial_, &events);
}

void Bugholes::unit_at_hole(const Bughole& h, int32_t number, UnitList& units, game::EventQueue& events) {
    // c1m6_change_state (L_4e3124): UNIMAN 0x113 mit Typ value an der Lage des Lochs, Blick zum Punkt +0xfc.
    // ORIGINAL: +0xfc bis +0x104 sind 0, die Einheit blickt also zum Ursprung der Karte.
    BugSpawnRequest r;
    r.type = static_cast<TypeId>(number);
    r.position = h.position;
    r.yaw = std::atan2(-h.position.y, -h.position.x);
    if (const Unit* hu = units.find(h.unit)) r.side = hu->side;
    if (number > 0) make_bug(r, units, events);
}

void Bugholes::set_immune(Bughole& h, int32_t number, UnitList& units) const {
    if (number != 0)
        h.flags |= kHoleImmune;
    else
        h.flags &= ~static_cast<uint32_t>(kHoleImmune);
    if (Unit* u = units.find(h.unit)) sync_shield(h, *u);
}

void Bugholes::retreat(const Bughole& h, UnitList& units, game::EventQueue& events) {
    // send_32c_to_targets_43b310(p, 1, 1, 1): jedes Kind bekommt 0x32c(1). Vermutet "zurück ins Loch"
    // (dieselbe Nachricht geht an Arbeiter alarmierter Löcher und an alle Kinder, wenn der Spieler fern ist).
    // ABWEICHUNG: Die Bugs laufen zum Loch und bleiben dort; ob sie im Original verschwinden, ist nicht
    // gelesen.
    for (const BugholeChild& c : h.children) order_move(c.unit, h.position, units, events);
}

bool Bugholes::apply_message(Bughole& h, const HoleMessage& message, UnitList& units, game::EventQueue& events) {
    const int32_t what = message.what;
    if (what >= 0 && what <= static_cast<int32_t>(HoleMode::Special)) {
        switch_mode(h, static_cast<HoleMode>(what));
        return true;
    }
    const int32_t number = static_cast<int32_t>(message.value);
    switch (what) {
        case kHoleMsgUnitAtHole:
            unit_at_hole(h, number, units, events);
            return true;
        case kHoleMsgSpawn:
            spawn_bug(h, number > 0 ? static_cast<TypeId>(number) : kNoType, units, events);
            return true;
        case kHoleMsgActivate:
            h.flags &= ~static_cast<uint32_t>(kBugholeInactive);
            return true;
        case kHoleMsgDeactivate:
            h.flags |= kBugholeInactive;
            return true;
        case kHoleMsgWake:
            wake(h.unit);
            return true;
        case kHoleMsgTime:
            h.mode_time_ms[static_cast<size_t>(HoleMode::Special)] = number;
            if (h.mode == HoleMode::Special) restart_spawn_timer(h);
            return true;
        case kHoleMsgCount:
            h.mode_count[static_cast<size_t>(HoleMode::Special)] = number;
            return true;
        case kHoleMsgDestroy:
            cleanup(h);
            return true;
        case kHoleMsgMode:
            if (number < 0 || number > static_cast<int32_t>(HoleMode::Special)) return false;
            switch_mode(h, static_cast<HoleMode>(number));
            return true;
        case kHoleMsgDormant:
            set_dormant(h.unit, number != 0);
            return true;
        case kHoleMsgImmune:
            set_immune(h, number, units);
            return true;
        case kHoleMsgRetreat:
            retreat(h, units, events);
            return true;
        case kHoleMsgTankerTo:
            // c2m1: Antwort auf 0x35e (+0x1f8) bekommt 0x266 (Bewegungsbefehl) mit der Lage des Knotens SS13.
            if (const Unit* t = units.find(h.tanker); t && t->alive()) order_move(h.tanker, message.pos, units, events);
            return true;
        default:
            return false;
    }
}

int Bugholes::control(int32_t id, const HoleMessage& message, UnitList& units, game::EventQueue& events) {
    const int32_t what = message.what;
    const int32_t number = what & ~(kHoleOnlyFirst | kHoleOnlyLast);
    const Bughole* last = nullptr;
    if (what & kHoleOnlyLast)
        for (const Bughole& h : holes_)
            if (h.id == id) last = &h;
    int n = 0;
    for (Bughole& h : holes_) {
        if (h.id != id || h.state == HoleState::Destroyed || (last && &h != last)) continue;
        if (!apply_message(h, {number, message.value, message.pos}, units, events)) break;
        ++n;
        if (what & kHoleOnlyFirst) break;
    }
    ++controls_;
    last_control_ = what;
    last_control_id_ = id;
    last_control_holes_ = n;
    log::info("[BUGHOLE] Steuerung id=%d nachricht=0x%x wert=%g: %d Löcher", id, static_cast<unsigned>(what),
              static_cast<double>(message.value), n);
    return n;
}

bool Bugholes::read_level_mark(const game::GameEvent& e, UnitList& units, game::EventQueue& events) {
    // Marken je Level aus Welle 7 bis 9, Felder je Skript (Köpfe von mission/scripts/c*.h). Sie entfallen mit der
    // Integration von Welle 10 (13.73); bis dahin versteht Bugholes beide Wege.
    const std::string_view t = e.text;
    const auto send = [&](int32_t id, int32_t what) { control(id, {what, e.value, e.pos}, units, events); };
    if (t == "c1m4_bugholes" || t == "c1m5_bugholes") {
        send(e.b, e.a);  // a = Nachricht, b = Datei-id
    } else if (t == "c3m1_bugholes") {
        send(e.b, e.a | kHoleOnlyFirst);
    } else if (t == "c1m6_bugholes") {
        if (e.b == 1) {  // 0x93a bis 0x93c: a = Datei-id 2, 3 oder 4
            send(e.a, kHoleMsgWake);
            send(e.a, kHoleMsgActivate);
            if (e.a == 4) control(e.a, {kHoleMsgUnitAtHole, kTankerBugType, e.pos}, units, events);
        } else if (e.b == 2) {  // 0x93b: Löcher mit der Datei-id 0 oder 1
            send(0, kHoleMsgRetreat);
            send(1, kHoleMsgRetreat);
        }
    } else if (t == "c2m1_bughole") {
        send(e.a, e.b | kHoleOnlyLast);  // a = Datei-id, b = Nachricht; ein Loch je Datei-id
    } else if (t == "c2m3_bughole" || t == "c2m4_bughole") {
        send(e.a, e.b);  // a = Datei-id, b = Nachricht; alle Löcher (handles_notify_49b700)
    } else if (t == "c2m7_bughole") {
        send(2, e.a);  // alle Löcher mit der Datei-id 2
    } else if (t == "c3m2_bugholes") {
        send(0, e.a);  // das eine Loch von C3M2 hat keine Zeile "id"
    } else if (t == "c3m3_hole") {
        single_hole_message(e, units, events);
    } else if (t == "c3m4_consort_spawn") {
        spawn_consort(units, events);
    } else {
        return false;
    }
    return true;
}

void Bugholes::single_hole_message(const game::GameEvent& e, UnitList& units, game::EventQueue& events) {
    Bughole* h = find_mut(e.unit);
    if (!h || h->state == HoleState::Destroyed) return;
    if (e.a == 0) {
        // c3m3_assign_bug_holes_4dc8b0 schreibt die neue Datei-id (b) in die Liste 0x5b8374, aus der die Nachrichten
        // nach Datei-id gehen.
        h->id = e.b;
    } else if (e.a == kHoleMsgSpawn) {
        // repeat_341: b-mal 0x341 mit dem Typ value an ein Loch, das noch lebt.
        const TypeId type = static_cast<TypeId>(static_cast<int32_t>(e.value));
        for (int32_t i = 0; i < e.b && i < kBugholeMaxChildren; ++i)
            if (!spawn_bug(*h, type, units, events)) break;
    } else if (e.a == kHoleMsgActivate) {
        apply_message(*h, {kHoleMsgActivate, 0.0f, e.pos}, units, events);
        apply_message(*h, {kHoleMsgWake, 0.0f, e.pos}, units, events);
    }
}

void Bugholes::spawn_consort(UnitList& units, game::EventQueue& events) {
    // c3m4_consort_bug_holes_4dfc30 merkt die ersten drei Löcher mit der Datei-id 5 (Reihenfolge der Liste wie beim
    // Anlegen vermutet), c3m4_send_341_random_consort_4dfcd0 schickt einem davon (rand() % Anzahl) 0x341 mit 0x12.
    // ABWEICHUNG: ohne ein solches Loch geschieht nichts (das Original teilt durch 0).
    std::array<Bughole*, kConsortHoles> pick{};
    size_t n = 0;
    for (Bughole& h : holes_)
        if (h.id == kConsortHoleId && n < pick.size()) pick[n++] = &h;
    if (n == 0) return;
    Bughole& h = *pick[static_cast<uint32_t>(rand_.next()) % static_cast<uint32_t>(n)];
    if (h.state != HoleState::Destroyed) spawn_bug(h, kConsortBugType, units, events);
}

bool Bugholes::spawn(UnitId hole, TypeId type, UnitList& units, game::EventQueue& events) {
    Bughole* h = find_mut(hole);
    if (!h || h->state == HoleState::Destroyed) return false;
    return spawn_bug(*h, type, units, events);
}
bool Bugholes::set_active(UnitId hole, bool active) {
    Bughole* h = find_mut(hole);
    if (!h) return false;
    if (active)
        h->flags &= ~static_cast<uint32_t>(kBugholeInactive);
    else
        h->flags |= kBugholeInactive;
    return true;
}
bool Bugholes::wake(UnitId hole) {
    // Nachricht 0x344: Schlaf aus, Modus speziell (timer_restart_slot_43b390(p, 2)), erupt_start_43afc0(p, x, 0).
    Bughole* h = find_mut(hole);
    if (!h || h->state == HoleState::Destroyed) return false;
    h->flags &= ~static_cast<uint32_t>(kBugholeDormant);
    switch_mode(*h, HoleMode::Special);
    erupt(*h, EruptStart::Animated);
    return true;
}
bool Bugholes::set_mode(UnitId hole, HoleMode mode) {
    Bughole* h = find_mut(hole);
    if (!h || h->state == HoleState::Destroyed) return false;
    switch_mode(*h, mode);
    return true;
}
int Bugholes::set_mode_by_id(int32_t id, HoleMode mode) {
    int n = 0;
    for (Bughole& h : holes_)
        if (h.id == id && h.state != HoleState::Destroyed) {
            switch_mode(h, mode);
            ++n;
        }
    return n;
}
bool Bugholes::set_dormant(UnitId hole, bool on) {
    Bughole* h = find_mut(hole);
    if (!h) return false;
    if (on)
        h->flags |= kBugholeDormant;
    else
        h->flags &= ~static_cast<uint32_t>(kBugholeDormant);
    return true;
}
bool Bugholes::destroy(UnitId hole) {
    Bughole* h = find_mut(hole);
    if (!h) return false;
    if (h->state != HoleState::Destroyed) cleanup(*h);
    return true;
}

}  // namespace restta::mission
