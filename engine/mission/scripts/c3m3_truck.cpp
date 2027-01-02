// Missionsskript C3M3: the students' truck (sequences, player control, boarding). Ablauf und Belege im Kopf von c3m3.h.
#include "mission/scripts/c3m3.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace restta::mission::scripts {

namespace {

using game::units::distance_xy;

constexpr float kBoardRadius = 3.0f;  // ABWEICHUNG, siehe Kopf von c3m3.h

}  // namespace

void C3m3Script::truck_event(ScriptHost& host, uint32_t bit) {
    const C3m3Values& v = c3m3_values();
    truck_bits_ |= bit;
    since_ = 0.0;
    const auto rate = [&](int id, float r) {
        GameEvent e;
        e.kind = EventKind::SequenceRate;
        e.a = id;
        e.value = r;
        host.events().push(std::move(e));
    };
    if (bit == kC3m3TruckSent) {
        host.log("C3M3: Truck sent to pickup students");
        start(host, kC3m3SeqTruckA);
        rate(kC3m3SeqTruckA, v.truck_a_rate);
        attach_truck(host, kC3m3SeqTruckA);
        truck_mode(host, TruckControl::Off);
    } else if (bit == kC3m3TruckReady) {
        host.log("C3M3: Truck ready to pickup students");
        detach_truck(host, kC3m3SeqTruckA);
        host.log("C3M3: Enable truck to take passengers");
        // Einsteigepunkt: Lage - Blick · Hüllkreis (0x4dc7d0, +0x1e0).
        if (const Unit* t = host.units().find(truck_))
            pickup_ = t->position - vec3{std::cos(t->yaw), std::sin(t->yaw), 0.0f} * std::max(t->radius, 2.0f);
    } else if (bit == kC3m3TruckToZone) {
        host.log("C3M3: Truck sent to student retrieval zone");
        start(host, kC3m3SeqTruckB);
        rate(kC3m3SeqTruckB, 0.0f);
        truck_rate_ = 0.0f;
        truck_go_ = false;
        attach_truck(host, kC3m3SeqTruckB);
        truck_mode(host, TruckControl::On);
    }
}

// 0x4dc540: Steuerung des Lastwagens durch den Spieler.
void C3m3Script::truck_mode(ScriptHost& host, TruckControl control) {
    const bool on = control == TruckControl::On;
    logf(host, "C3M3: Enable Truck (user control %s)", on ? "on" : "off");
    if (on) {
        truck_bits_ |= kC3m3TruckUser;
        if (Unit* t = host.units().find(truck_))
            t->flags &= ~(game::units::UnitInvulnerable | game::units::UnitPassable);
    } else {
        truck_bits_ &= ~static_cast<uint32_t>(kC3m3TruckUser);
        if (Unit* t = host.units().find(truck_)) t->flags |= game::units::UnitPassable;
    }
    // owner_set_mode_f70_4ade10: der Knopf gilt für das ganze Strike-Team, nicht für den Lastwagen.
    host.events().push(EventKind::HudSpecialMode, kNoUnit, kNoUnit, kC3m3SpecialTruck, on ? 1 : 0);
}

void C3m3Script::attach_truck(ScriptHost& host, int sequence) const {
    host.events().push(EventKind::SequenceAttach, truck_, kNoUnit, sequence, kC3m3TruckEntry);
}

void C3m3Script::detach_truck(ScriptHost& host, int sequence) const {
    host.events().push(EventKind::SequenceDetach, truck_, kNoUnit, sequence, kC3m3TruckEntry);
}

// dt is the frame time rounded to float; the rate is computed in float like the original.
void C3m3Script::truck_ramp(ScriptHost& host, double dt) {
    if (!sequence_running(kC3m3SeqTruckB)) return;
    const float top = c3m3_values().truck_top_rate;
    const float before = truck_rate_;
    if (truck_go_ && truck_rate_ < top)
        truck_rate_ = std::min(top, static_cast<float>(truck_rate_ + dt));
    else if (!truck_go_ && 0.0f < truck_rate_)
        truck_rate_ = std::max(0.0f, static_cast<float>(truck_rate_ - dt));
    if (truck_rate_ == before) return;
    GameEvent e;
    e.kind = EventKind::SequenceRate;
    e.a = kC3m3SeqTruckB;
    e.value = truck_rate_;
    host.events().push(std::move(e));
}

// 0x92a: Schüler am Heck steigen ein.
void C3m3Script::board_students(ScriptHost& host) {
    if (!(truck_bits_ & kC3m3TruckReady) || (truck_bits_ & (kC3m3AllAboard | kC3m3TruckDead))) return;
    for (int i = students_idle_; i < kC3m3Students; ++i) {
        const UnitId id = students_[static_cast<size_t>(i)];
        const Unit* u = host.units().find(id);
        if (!u || !u->alive() || distance_xy(u->position, pickup_) > kBoardRadius) continue;
        logf(host, "C3M3: Passenger picked up (ID=%u) by vehicle (ID=%u).", id, truck_);
        host.remove(id);
        if (--students_waiting_ == 0) {
            truck_bits_ |= kC3m3AllAboard;
            host.log("C3M3: All students picked up");
        }
    }
}

}  // namespace restta::mission::scripts
