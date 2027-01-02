// Missionsskript C3M3 (Paket w9-skripte-c3). Ablauf, Phasen und Belege im Kopf von c3m3.h. Mission events in
// c3m3_events.cpp, the students' truck in c3m3_truck.cpp, the zones at the doors in c3m3_doors.cpp.
#include "mission/scripts/c3m3.h"

#include "core/files.h"
#include "mission/scripts/c3m3_doors.h"
#include "mission/scripts/scripts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

constexpr float kHoleRadius = 10.0f;         // 0x55c318: Abstand² <= 100
constexpr float kEggImpact = 1.8f * 0.985f;  // 0x576820, 0x55c858
constexpr float kEggEnd = 6.0f;              // 0x55c4b0
constexpr uint32_t kDormant = game::units::UnitAsleep | game::units::UnitInvulnerable;
constexpr uint32_t kCivilian =
    kDormant | game::units::UnitScripted | game::units::UnitNoSelect | game::units::UnitPassable;

// Log lines of 0x1717 in the order of C3m3Dialogue.
constexpr std::array<const char*, kC3m3DialogueCount> kDialogueEndLogs = {
    "C3M3: End dialog C3M3_Dialogue_SS1 (...)", "C3M3: End dialog C3M3_Dialogue_SS2 ()",
    "C3M3: End dialog C3M3_Dialogue_SS3 ()",    "C3M3: End dialog C3M3_Dialogue_SS4 ()",
    "C3M3: End dialog C3M3_Dialogue_SS5 ()",    "C3M3: End dialog C3M3_Dialogue_SS6 ()",
    "C3M3: End dialog C3M3_Dialogue_SS7 ()",    "C3M3: End dialog C3M3_Dialogue_SS8 ()",
    "C3M3: End dialog C3M3_Dialogue_SS9 ()",    "C3M3: End dialog C3M3_Dialogue_SS10A (...)",
    "C3M3: End dialog C3M3_Dialogue_SS11 ()",   "C3M3: End dialog C3M3_Dialogue_SS12 ()",
    "C3M3: End dialog C3M3_Dialogue_SS13 ()",
};

float yaw_of(vec3 d) {
    return std::atan2(d.y, d.x);
}

template <size_t N>
int index_of(const std::array<UnitId, N>& ids, UnitId id) {
    if (id == kNoUnit) return -1;
    const auto it = std::find(ids.begin(), ids.end(), id);
    return it == ids.end() ? -1 : static_cast<int>(it - ids.begin());
}

// Zähler um dt weiter; true, wenn er über limit liegt. t and dt hold float values; the sum is rounded like the
// original's float addition.
bool elapsed(double& t, double dt, double limit) {
    t = float32(t + dt);
    return t > limit;
}

}  // namespace

// Lebenslauf

// Nachricht 1: Datenblock nullen, drei Rückholzonen, Sequenzen laden, Einheiten anlegen und suchen, Symbole, Schüler
// anhalten (0x262 mit 0), Wanzenlöcher zuordnen.
void C3m3Script::on_create(ScriptHost& host) {
    host.log("C3M3: Create");
    const C3m3Values& v = c3m3_values();
    host.log("C3M3: Set retrieval zones");
    c3m3_door_zone(host, RetrievalAction::Create, kC3m3DoorRetrieval, kRetrievalZoneCall);
    c3m3_door_zone(host, RetrievalAction::Create, kC3m3DoorStudents, kRetrievalZoneSilent);
    c3m3_door_zone(host, RetrievalAction::Create, kC3m3DoorTech, 0);
    host.log("C3M3: Play dropship music");
    create_units(host);
    host.log("C3M3: Find Special Units");
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && static_cast<int>(u.type) == v.rhino_type && u.alive()) ++rhinos_;
        if (u.side != Side::Computer || static_cast<int>(u.type) != v.bughole_type) return;
        for (size_t i = 0; i < 3; ++i) {
            if (student_holes_[i] == kNoUnit && distance(u.position, v.student_holes[i]) <= kHoleRadius) {
                student_holes_[i] = u.id;
                logf(host, "C3M3: Assigned student   bug hole UnitID=%u", u.id);
                return;
            }
        }
        for (size_t i = 0; i < 3; ++i) {
            if (retrieval_holes_[i] == kNoUnit && distance(u.position, v.retrieval_holes[i]) <= kHoleRadius) {
                retrieval_holes_[i] = u.id;
                logf(host, "C3M3: Assigned retrieval bug hole UnitID=%u", u.id);
                return;
            }
        }
    });
    for (const auto* holes : {&student_holes_, &retrieval_holes_})
        for (const UnitId id : *holes)
            if (const Unit* u = host.units().find(id))
                signal(host, kSignalC3m3Hole,
                       {.a = kC3m3HoleReassign, .b = kC3m3HoleReservedId, .unit = id, .pos = u->position});
    host.log("C3M3: Initialise Event icons");
    signal(host, kSignalC3m3Icon, {.a = 0, .b = 1, .pos = host.node_position("SS1").value_or(vec3{})});
}

void C3m3Script::create_units(ScriptHost& host) {
    host.log("C3M3: Create in game units");
    const C3m3Values& v = c3m3_values();
    SpawnRequest cheng;
    cheng.type = static_cast<game::units::TypeId>(v.cheng_type);
    cheng.side = Side::Human;
    cheng.position = v.cheng_at;
    cheng.yaw = yaw_of(v.cheng_facing);
    cheng.label = "Cheng";  // Anzeigenamen setzt die Engine (13.10)
    cheng_ = host.spawn(cheng);
    host.log("C3M3: Special unit Cheng");
    for (int i = 0; i < kC3m3Technicians; ++i) {
        SpawnRequest r;
        r.type = static_cast<game::units::TypeId>(v.technician_types[static_cast<size_t>(host.rng().next() % 6)]);
        r.side = Side::Human;
        r.position = v.technician_at[static_cast<size_t>(i)];
        r.flags = kCivilian;
        technicians_[static_cast<size_t>(i)] = host.spawn(r);
    }
    technicians_left_ = technicians_idle_ = kC3m3Technicians;
    for (int i = 0; i < kC3m3Students; ++i) {
        SpawnRequest r;
        r.type = static_cast<game::units::TypeId>(v.student_type | (i & 1));
        r.side = Side::Human;
        r.position = v.student_at[static_cast<size_t>(i)];
        r.flags = kCivilian;
        students_[static_cast<size_t>(i)] = host.spawn(r);
    }
    students_waiting_ = students_idle_ = kC3m3Students;
    SpawnRequest truck;
    truck.type = static_cast<game::units::TypeId>(v.truck_type);
    truck.side = Side::Human;
    truck.position = v.truck_at;
    truck.yaw = yaw_of(v.truck_facing);
    truck.flags = game::units::UnitScripted | game::units::UnitInvulnerable | game::units::UnitPassable;
    truck_ = host.spawn(truck);
}

void C3m3Script::on_destroy(ScriptHost& host) {
    host.log("C3M3: Destroy");
}

// Nachrichten

void C3m3Script::on_landed(ScriptHost& host) {
    logf(host, "C3M3: Dropship landed. Objective=%d", phase_);
}

// 0x928
void C3m3Script::on_retrieval_called(ScriptHost& host, bool) {
    host.log("C3M3: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL.");
    zone_bits_ |= kC3m3Called;
    call_time_ = 0.0;
}

void C3m3Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::UnitAwake:  // 0x4d8309
            if (Unit* u = host.units().find(e.unit)) u->flags &= ~game::units::UnitPassable;
            break;
        case EventKind::RetrievalState:  // 0x937 "RZone locked"
            if (e.b != static_cast<int32_t>(RetrievalZoneState::Locked)) break;
            if (files::iequals(e.text, kC3m3DoorStudents) && !(zone_bits_ & kC3m3StudentZoneLocked)) {
                host.log("C3M3: Student retrieval zone locked.");
                zone_bits_ |= kC3m3StudentZoneLocked;
            }
            if (files::iequals(e.text, kC3m3DoorTech) && !(zone_bits_ & kC3m3TechZoneLocked)) {
                host.log("C3M3: Technician retrieval zone locked.");
                zone_bits_ |= kC3m3TechZoneLocked;
            }
            break;
        case EventKind::UnitRetrieved:  // 0x938
            logf(host, "C3M3: Unit retrieved. Unit ID=%u.", e.unit);
            if (index_of(technicians_, e.unit) >= 0) {
                host.log("C3M3: Technician retrieved");
                host.status().platoon_medals |= kAwardPlatoonHero;  // 0x4b1650
                bits_ |= 0x1;
                --technicians_left_;
            }
            break;
        case EventKind::SpecialCommand:  // 0x92b
            if (e.a != kC3m3SpecialTruck) break;
            logf(host, "C3M3: Truck %s issued", e.b ? "move" : "stop");
            if (sequence_running(kC3m3SeqTruckB)) truck_go_ = e.b == 1;
            break;
        default:
            break;
    }
}

// 0x913: nur Einheiten des Spielers.
void C3m3Script::on_node(ScriptHost& host, Unit& u, std::string_view note) {
    if (u.side != Side::Human) return;
    if (u.id == cheng_) {
        cheng_at_node(host, note);
        return;
    }
    squad_at_node(host, u, note);
}

// Cheng himself at the nodes SS2, SS3, SS5, SS6 and SS8.
void C3m3Script::cheng_at_node(ScriptHost& host, std::string_view note) {
    if (files::iequals(note, "SS2")) {
        if (!(events_ & kC3m3Unmask)) event(host, kC3m3Unmask);
    } else if (files::iequals(note, "SS3")) {
        if (events_ & kC3m3Rhinos) return;
        if (rhinos_ == 0) {
            events_ |= kC3m3Rhinos;
            signal(host, kSignalC3m3Icon, {.a = 1, .b = 1});
        } else {
            event(host, kC3m3Rhinos);
        }
    } else if (files::iequals(note, "SS5")) {
        if (!(events_ & kC3m3Danger)) event(host, kC3m3Danger);
    } else if (files::iequals(note, "SS6")) {
        if (phase_ == 3 && !(events_ & kC3m3Ss6Said)) event(host, kC3m3Ss6Said);
    } else if (files::iequals(note, "SS8")) {
        if (phase_ == 4 && !(events_ & kC3m3Academy) && (events_ & kC3m3Ss7Said)) event(host, kC3m3Academy);
    }
}

// Any other unit of the player at SS1 (Cheng found) or SS11 (technicians found).
void C3m3Script::squad_at_node(ScriptHost& host, const Unit& u, std::string_view note) {
    if (files::iequals(note, "SS1")) {
        if (!(events_ & kC3m3FoundCheng)) event(host, kC3m3FoundCheng);
    } else if (files::iequals(note, "SS11")) {
        // Typ 0x6e (Zivilist) löst nicht aus.
        if ((events_ & kC3m3Talking) || static_cast<int>(u.type) == c3m3_values().technician_types[0]) return;
        if (!(events_ & kC3m3Techs) && (events_ & kC3m3Rhinos)) event(host, kC3m3Techs);
    }
}

// 0x91a, 0x91b, 0x91c, 0x918, 0x919.
void C3m3Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* u) {
    const C3m3Values& v = c3m3_values();
    if (e.a == v.bughole_type) host.log("C3M3: Bug hole destroyed");
    if (e.a == v.egg_type) {
        logf(host, "C3M3: Feature object killed. Type=%d", e.a);
        if (phase_ == 1 || phase_ == 2) {
            bits_ |= 0x4;
            since_ = 0.0;
        }
    }
    if (e.a == v.rhino_type && rhinos_ != 0) {
        --rhinos_;
        if (rhinos_ == 0) host.log("C3M3: All rhino bugs killed");
    }
    if (u && u->has(game::units::UnitLeader)) {
        host.log("C3M3: Lieutenant killed.");
        host.log("C3M3: Halt mission");
        phase_ = 8;
    }
    const int line = loss_line(host, e, u);
    if (line < 0) return;
    host.set_result_text(line);
    host.log("C3M3: Mission failed - special character killed.");
    finish_once(host, MissionOutcome::Lost, "Mission failed - special character killed.");
    host.log("C3M3: Halt mission");
    phase_ = 8;
}

int C3m3Script::loss_line(ScriptHost& host, const GameEvent& e, const Unit* u) {
    const C3m3Values& v = c3m3_values();
    int line = -1;
    if (e.unit == cheng_ && cheng_ != kNoUnit) {
        host.log("C3M3: Col Cheng killed.");
        line = v.cheng_dead_line;
    } else if (e.unit == truck_ && truck_ != kNoUnit) {
        host.log("C3M3: Students' truck destroyed.");
        if (!(truck_bits_ & kC3m3TruckDead)) {
            truck_bits_ |= kC3m3TruckDead;
            truck_mode(host, TruckControl::Off);
            if (u) host.play_effect(v.truck_lost_sound, u->position);
            detach_truck(host, kC3m3SeqTruckB);  // c3m3_truck_unit_reset_4dc640
        }
        line = v.students_dead_line;
    } else if (index_of(students_, e.unit) >= 0) {
        host.log("C3M3: Student killed.");
        --students_waiting_;
        if (++students_dead_ != kC3m3Students) return -1;
        host.log("C3M3: All students killed.");
        line = v.students_dead_line;
    } else if (index_of(technicians_, e.unit) >= 0) {
        host.log("C3M3: Technician killed.");
        --technicians_left_;
        if (++technicians_dead_ == kC3m3Technicians) host.log("C3M3: All Technicians killed.");
        return -1;
    }
    return line;
}

// 0xc13.
void C3m3Script::on_sequence_end(ScriptHost& host, int id) {
    switch (id) {
        case kC3m3SeqDropship:
            if (!(events_ & kC3m3Clear)) event(host, kC3m3Clear);
            break;
        case kC3m3SeqTechIn:
            if (!(events_ & kC3m3TechBoatDown)) event(host, kC3m3TechBoatDown);
            break;
        case kC3m3SeqTechOut:
            host.log("C3M3: Disable technician retrieval zone");
            events_ |= kC3m3TechGone;
            c3m3_door_zone(host, RetrievalAction::Deactivate, kC3m3DoorTech);
            c3m3_door_link_class(host, kC3m3DoorTech, 1);
            break;
        case kC3m3SeqStudentsIn:
            if (!(events_ & kC3m3StudentBoatDown)) event(host, kC3m3StudentBoatDown);
            break;
        case kC3m3SeqStudentsOut:
            events_ |= kC3m3StudentsGone;
            call_time_ = 0.0;
            host.log("C3M3: Disable student retrieval zone");
            c3m3_door_zone(host, RetrievalAction::Deactivate, kC3m3DoorStudents);
            c3m3_door_link_class(host, kC3m3DoorStudents, 1);
            phase_ = 7;
            host.show_objective(c3m3_values().final_line);
            break;
        case kC3m3SeqRetIn:
            if (!(events_ & kC3m3BoatDown)) event(host, kC3m3BoatDown);
            break;
        case kC3m3SeqRetOut:
            host.log("C3M3: Final Retrieval sequence ended.");
            break;
        case kC3m3SeqTruckA:
            host.log("C3M3: Truck reached pickup point.");
            if (!(truck_bits_ & kC3m3TruckReady)) truck_event(host, kC3m3TruckReady);
            break;
        case kC3m3SeqTruckB:
            host.log("C3M3: Truck reached retrieval zone.");
            detach_truck(host, kC3m3SeqTruckB);
            host.log("C3M3: Student truck retrieved");  // 0x4dac10
            truck_bits_ |= kC3m3TruckGone;
            if (truck_ != kNoUnit && host.units().find(truck_)) host.remove(truck_);
            truck_ = kNoUnit;
            truck_mode(host, TruckControl::Off);
            break;
        default:
            break;
    }
}

// 0x1717.
void C3m3Script::on_dialogue_end(ScriptHost& host, int dialogue) {
    if (dialogue < kC3m3Ss1 || dialogue > kC3m3Ss13) return;
    host.log(kDialogueEndLogs[static_cast<size_t>(dialogue)]);
    dialogue_effect(host, dialogue);
    if (dialogue == kC3m3Ss1 || dialogue == kC3m3Ss4 || dialogue == kC3m3Ss8) since_ = 0.0;
    events_ |= kC3m3TalkDone;
    talk_time_ = 0.0;
}

// What the end of a dialogue does besides its log line.
void C3m3Script::dialogue_effect(ScriptHost& host, int dialogue) {
    switch (dialogue) {
        case kC3m3Ss1:
            phase_ = 2;
            show_phase(host, 2);
            break;
        case kC3m3Ss2:
            signal(host, kSignalC3m3Psi, {.a = 0x25a, .b = 0, .unit = cheng_});
            break;
        case kC3m3Ss3:
            signal(host, kSignalC3m3Icon, {.a = 1, .b = 1});
            break;
        case kC3m3Ss4:
            phase_ = 3;
            show_phase(host, 3);
            break;
        case kC3m3Ss6:
            if (!(events_ & kC3m3Eggfall)) event(host, kC3m3Eggfall);
            break;
        case kC3m3Ss7:
            host.log("C3M3: Enable students");  // 0x4dab40
            // 0x4dab7d clears the grid bit again. Walking to the truck only restores avoidance (0x4dad46).
            for (const UnitId id : students_)
                if (Unit* u = host.units().find(id)) u->flags = (u->flags & ~kDormant) | game::units::UnitPassable;
            signal(host, kSignalC3m3Icon, {.a = 2, .b = 1});
            signal(host, kSignalC3m3Icon, {.a = 3, .b = 1});
            phase_ = 4;
            show_phase(host, 4);
            break;
        case kC3m3Ss8:
            phase_ = 5;
            host.show_objective(c3m3_values().final_line);
            break;
        case kC3m3Ss9:
            zone_bits_ |= kC3m3StudentZone;
            c3m3_door_zone(host, RetrievalAction::Activate, kC3m3DoorStudents);
            signal(host, kSignalC3m3Icon, {.a = 4, .b = 1});
            show_phase(host, phase_);
            break;
        case kC3m3Ss10a:
            if (!(events_ & kC3m3Cleared)) event(host, kC3m3Cleared);
            break;
        default:
            break;
    }
}

// je Bild (Nachricht 8)

void C3m3Script::on_frame(ScriptHost& host, double seconds) {
    const double dt = float32(seconds);  // the original counts every timer in float
    since_ = float32(since_ + dt);
    if (events_ & kC3m3TalkDone) {
        talk_time_ = float32(talk_time_ + dt);
        if (2.0f < talk_time_) {  // 0x55c358
            host.log("C3M3: Dialog timer cleared");
            talk_time_ = 0.0;
            events_ &= ~static_cast<uint32_t>(kC3m3Talking | kC3m3TalkDone);
        }
    }
    update(host, dt);
    // Techniker einzeln wecken, Schüler einzeln zum Lastwagen schicken (je 1 s, 0x55c30c).
    if ((events_ & kC3m3Techs) && technicians_idle_ != 0) {
        tech_step_ = float32(tech_step_ + dt);
        if (1.0f < tech_step_) {
            tech_step_ = 0.0;
            logf(host, "C3M3: Enable technician %d", technicians_idle_);
            const auto i = static_cast<size_t>(--technicians_idle_);
            if (Unit* u = host.units().find(technicians_[i])) {
                u->flags &= ~(kDormant | game::units::UnitScripted | game::units::UnitPassable);  // 0x4daaa5
                move(host, u->id, c3m3_values().technician_goal[i]);                              // 0x266
            }
        }
    }
    if ((truck_bits_ & kC3m3TruckReady) && students_idle_ != 0) {
        student_step_ = float32(student_step_ + dt);
        if (1.0f < student_step_) {
            student_step_ = 0.0;
            logf(host, "C3M3: Send student %d to truck", students_idle_);
            const auto i = static_cast<size_t>(--students_idle_);
            if (host.units().find(students_[i])) move(host, students_[i], pickup_);
        }
    }
    if (!(events_ & kC3m3Talking)) {
        if (!(events_ & kC3m3Ss12Said) && (events_ & kC3m3TechGone) && (bits_ & 0x1)) event(host, kC3m3Ss12Said);
        if (!(events_ & kC3m3Ss13Said) && technicians_dead_ == kC3m3Technicians) event(host, kC3m3Ss13Said);
    }
    board_students(host);
    if (truck_bits_ & kC3m3TruckUser) truck_ramp(host, dt);
    nova(host);
    host.status().objective = phase_;
}

void C3m3Script::update(ScriptHost& host, double dt) {
    switch (phase_) {
        case 0:
            host.log("C3M3: Begin mission");  // 0x4d9510
            start(host, kC3m3SeqDropship);
            phase_ = 1;
            show_phase(host, 1);
            break;
        case 2:
            if (!(events_ & kC3m3EggDown) && (bits_ & 0x4) && 6.0f < since_) event(host, kC3m3EggDown);
            break;
        case 3:
            phase_eggfall(host, dt);
            break;
        case 5:
            phase_students(host, dt);
            break;
        case 6:
            phase_ = 7;
            break;
        case 7:
            phase_retrieval(host, dt);
            break;
        default:
            break;
    }
    technician_retrieval(host, dt);
}

// Phase 3: danger, SS6, ice fall, SS7.
void C3m3Script::phase_eggfall(ScriptHost& host, double dt) {
    if (!(events_ & kC3m3Danger) && (events_ & kC3m3EggDown) && 330.0f < since_) event(host, kC3m3Danger);
    if (!(events_ & kC3m3Ss6Said) && (events_ & kC3m3Danger) && 30.0f < since_) event(host, kC3m3Ss6Said);
    if ((events_ & kC3m3Eggfall) && !egg_done_) eggfall(host, dt);
    if (!(events_ & kC3m3Ss7Said) && egg_done_ && 5.0f < since_) event(host, kC3m3Ss7Said);
}

// Phase 5: the truck takes the students to their zone, waves at their holes, the boat takes off.
void C3m3Script::phase_students(ScriptHost& host, double dt) {
    if (!(truck_bits_ & kC3m3TruckSent) && (events_ & kC3m3Academy) && 1.0f < since_) truck_event(host, kC3m3TruckSent);
    if (!(events_ & kC3m3Ss9Said) && (truck_bits_ & kC3m3TruckReady) && 5.0f < since_) event(host, kC3m3Ss9Said);
    if (!(truck_bits_ & kC3m3TruckToZone) && (truck_bits_ & kC3m3AllAboard) && (zone_bits_ & kC3m3StudentZoneLocked))
        truck_event(host, kC3m3TruckToZone);
    if (truck_bits_ & kC3m3TruckToZone) student_waves(host, dt);
    if ((events_ & kC3m3StudentBoatDown) && !(events_ & kC3m3StudentBoatOff) && (truck_bits_ & kC3m3TruckGone))
        event(host, kC3m3StudentBoatOff);
}

// Wellen an den Löchern der Schüler (Bits 0x40, 0x2000, 0x80 von +0x04).
void C3m3Script::student_waves(ScriptHost& host, double dt) {
    const int w = 0x1a, b = 0x11;  // Krieger, Cherrybomber
    if (!(bits_ & 0x40) && (bits_ & 0x8) && elapsed(wave_time_, dt, 5.0f)) {
        wave_time_ = 0.0;
        bits_ |= 0x40;
        hole_spawn(host, student_holes_[0], 2, w);
        hole_spawn(host, student_holes_[1], 2, w);
        hole_spawn(host, student_holes_[1], 1, b);
        hole_spawn(host, student_holes_[2], 1, w);
        hole_spawn(host, student_holes_[2], 2, b);
    }
    if (!(bits_ & 0x2000) && (bits_ & 0x40) && elapsed(wave_time_, dt, 4.0f)) {
        wave_time_ = 0.0;
        bits_ |= 0x2000;
        wave(host, 3);
    }
    if (!(bits_ & 0x80) && (bits_ & 0x2000) && elapsed(wave_time_, dt, 5.0f)) {
        wave_time_ = 0.0;
        bits_ |= 0x80;
        hole_spawn(host, student_holes_[1], 2, w);
        hole_spawn(host, student_holes_[2], 1, w);
        hole_spawn(host, student_holes_[2], 2, b);
    }
}

// Phase 7: SS10A, Nova countdown after the call, take-off, victory.
void C3m3Script::phase_retrieval(ScriptHost& host, double dt) {
    if (!(nova_bits_ & 0x1) && (events_ & kC3m3StudentsGone)) {
        host.log("C3M3: Play SS10A dialogue");
        nova_bits_ |= 0x1;
        talk(host, kC3m3Ss10a);
        call_time_ = 0.0;
    }
    if ((nova_bits_ & 0x1) && (zone_bits_ & kC3m3Called)) {
        call_time_ = float32(call_time_ + dt);
        if (!(nova_bits_ & 0x2) && 9.0f < call_time_) {  // 0x55c404
            host.log("C3M3: Nova countdown commenced 2 minutes 5 secs..,");
            nova_bits_ |= 0x2;
            host.log("C3M3: Play chase music");
            host.play_music(c3m3_values().chase_music);
            countdown_start(host, c3m3_values().nova_seconds, kSignalC3m3Nova);
            call_time_ = 0.0;
        }
    }
    if (!(events_ & kC3m3BoatOff) && (events_ & kC3m3BoatDown) && team_in_field(host) == 0) event(host, kC3m3BoatOff);
    if (!(events_ & kC3m3Complete) && (events_ & kC3m3BoatOff) && 8.0f < since_) event(host, kC3m3Complete);
}

// Rückholung der Techniker (unabhängig von der Phase).
void C3m3Script::technician_retrieval(ScriptHost& host, double dt) {
    if (!(zone_bits_ & kC3m3TechZone) && (events_ & kC3m3Techs)) {
        tech_time_ = float32(tech_time_ + dt);
        if (80.0f < tech_time_) {  // 0x55c66c
            tech_time_ = 0.0;
            host.log("C3M3: Technician retrieval zone enabled");
            zone_bits_ |= kC3m3TechZone;
            c3m3_door_zone(host, RetrievalAction::Activate, kC3m3DoorTech);
        }
        if (!(events_ & kC3m3Wave4) && 40.0f < tech_time_) event(host, kC3m3Wave4);
    }
    if (!(events_ & kC3m3TechBoat) && (zone_bits_ & kC3m3TechZoneLocked)) event(host, kC3m3TechBoat);
    if (technicians_left_ == 0 && (events_ & kC3m3TechBoatDown)) {
        tech_time_ = float32(tech_time_ + dt);
        if (2.0f < tech_time_) {
            tech_time_ = 0.0;
            if (!(events_ & kC3m3TechBoatOff)) event(host, kC3m3TechBoatOff);
        }
    }
    if (!(events_ & kC3m3StudentBoat) && (zone_bits_ & kC3m3StudentZoneLocked)) event(host, kC3m3StudentBoat);
}

void C3m3Script::talk(ScriptHost& host, int dialogue) {
    events_ |= kC3m3Talking;
    play(host, dialogue);
}

void C3m3Script::show_phase(ScriptHost& host, int phase) {
    host.show_objective(c3m3_values().objective_base + 1 + phase);
}

// Nova und Eisturz

// Ansagen und Wellen nach der Restzeit der Uhr.
void C3m3Script::nova(ScriptHost& host) {
    if (!(nova_bits_ & 0x2) || countdown() < 0.0f || phase_ == 8) return;
    const float nova_left = static_cast<float>(countdown());
    const auto say_at = [&](float left, uint32_t bit, const char* minute, const char* play, int speech) {
        if ((nova_bits_ & bit) || nova_left > left) return;
        host.log(minute);
        nova_bits_ |= bit;
        host.log(play);
        signal(host, "c3m3_speech", {.a = speech});  // sound_play_dialogue_4f4c30 ohne Sprechkopf
    };
    say_at(120.0f, 0x4, "C3M3: 2 minutes..,", "C3M3: Play SS10B dialogue", 0x160);
    if (!(bits_ & 0x400) && nova_left <= 110.0f) {
        bits_ |= 0x400;
        hole_open(host, retrieval_holes_[2]);
    }
    if (!(bits_ & 0x100) && nova_left <= 110.0f) {
        bits_ |= 0x100;
        hole_open(host, retrieval_holes_[0]);
    }
    if (!(bits_ & 0x800) && nova_left <= 105.0f) {
        bits_ |= 0x800;
        hole_spawn(host, retrieval_holes_[0], 2, 0x1a);
        hole_spawn(host, retrieval_holes_[0], 2, 0x11);
        hole_spawn(host, retrieval_holes_[2], 2, 0x1a);
        hole_spawn(host, retrieval_holes_[2], 1, 0x11);
    }
    say_at(90.0f, 0x8, "C3M3: 1 minute 30 seconds..,", "C3M3: Play SS10C dialogue", 0x161);
    say_at(60.0f, 0x10, "C3M3: 1 minute..,", "C3M3: Play SS10D dialogue", 0x162);
    if (!(bits_ & 0x200) && nova_left <= 45.0f) {
        bits_ |= 0x200;
        hole_open(host, retrieval_holes_[1]);
    }
    if (!(events_ & kC3m3Boat) && nova_left <= 40.0f) event(host, kC3m3Boat);
    if (!(bits_ & 0x1000) && nova_left <= 39.0f) {
        bits_ |= 0x1000;
        hole_spawn(host, retrieval_holes_[0], 2, 0x1a);
        hole_spawn(host, retrieval_holes_[0], 1, 0x11);
        hole_spawn(host, retrieval_holes_[1], 2, 0x1a);
        hole_spawn(host, retrieval_holes_[1], 1, 0x11);
        hole_spawn(host, retrieval_holes_[2], 2, 0x1a);
    }
    say_at(30.0f, 0x20, "C3M3: 30 seconds..,", "C3M3: Play SS10E dialogue", 0x163);
}

// 0x929: Countdown abgelaufen.
void C3m3Script::on_countdown(ScriptHost& host) {
    if (phase_ == 8) return;
    host.log("C3M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");
    // Die Explosion zeigt das Original nur nach dem Abflug (oder ohne verbleibende Wiederholungen, global_5b7e90
    // +0x77c, beim Start 2); davor folgt unmittelbar die Niederlage.
    if ((events_ & kC3m3BoatOff) && !(nova_bits_ & 0x40)) {
        host.log("C3M3: Nova explosion");
        nova_bits_ |= 0x40;
        std::optional<vec3> at;
        if (const auto look = host.camera_look()) at = look->eye;
        host.play_effect(c3m3_values().nova_sound, at);
        signal(host, kSignalC3m3Nova, {.a = 2});
    }
    if (events_ & kC3m3BoatOff) return;
    host.log("C3M3: Mission failed - time elapsed.");
    host.set_result_text(c3m3_values().time_up_line);
    finish_once(host, MissionOutcome::Lost, "Mission failed - time elapsed.");
    host.log("C3M3: Halt mission");
    phase_ = 8;
}

void C3m3Script::eggfall(ScriptHost& host, double dt) {
    egg_time_ = float32(egg_time_ + dt);
    if (!egg_hit_ && egg_time_ > kEggImpact) {
        egg_hit_ = true;
        host.log("C3M3: Egg fall impact");
        signal(host, kSignalC3m3Eggfall, {.a = 1, .b = 0, .pos = c3m3_values().eggfall_point});
    }
    if (egg_time_ > kEggEnd) {
        egg_done_ = true;
        host.camera_release();  // camera_control_end_4f1bc0
        signal(host, kSignalC3m3Eggfall, {.a = 2});
        since_ = 0.0;
    }
}

// Wanzenlöcher

void C3m3Script::hole_spawn(ScriptHost& host, UnitId hole, int count, int type) {
    const Unit* u = host.units().find(hole);
    if (u && u->alive())
        signal(host, kSignalC3m3Hole,
               {.a = 0x341, .b = count, .unit = hole, .pos = u->position, .value = static_cast<float>(type)});
}

void C3m3Script::hole_open(ScriptHost& host, UnitId hole) {
    const Unit* u = host.units().find(hole);
    if (u) signal(host, kSignalC3m3Hole, {.a = 0x342, .b = 0, .unit = hole, .pos = u->position});
}

// handles_notify_5b8374_4f1880(Datei-id): jedes Loch mit dieser id bekommt 0x344 und 0x342. Die Sekunden, die die
// Aufrufer mitgeben, liest die Funktion nicht (handles_notify_49b700 hat nur Tabelle und Schlüssel).
void C3m3Script::wave(ScriptHost& host, int number) {
    bughole(host, number, {kBugholeWake});
    bughole(host, number, {kBugholeActivate});
}

std::string C3m3Script::state_lines() const {
    char buf[384];
    std::snprintf(buf, sizeof buf,
                  "c3m3_phase: %d\nc3m3_ereignisse: 0x%08x\nc3m3_bits: 0x%04x nova 0x%02x lkw 0x%02x zonen 0x%02x\n"
                  "c3m3_cheng: %u\nc3m3_schüler: wartend %d tot %d\nc3m3_techniker: übrig %d tot %d\n"
                  "c3m3_nashörner: %d\nc3m3_lastwagen: %s",
                  phase_, events_, bits_, nova_bits_, truck_bits_, zone_bits_, cheng_, students_waiting_,
                  students_dead_, technicians_left_, technicians_dead_, rhinos_, truck_go_ ? "fährt" : "steht");
    return buf;
}

std::unique_ptr<MissionScript> make_c3m3() {
    return std::make_unique<C3m3Script>();
}

}  // namespace restta::mission::scripts
