// Missionsskript C3M3 (Paket w9-skripte-c3). Ablauf, Phasen und Belege im Kopf von c3m3.h.
#include "mission/scripts/c3m3.h"

#include "core/files.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::distance_xy;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

constexpr float kHoleRadius = 10.0f;         // 0x55c318: Abstand² <= 100
constexpr float kBoardRadius = 3.0f;         // ABWEICHUNG, siehe Kopf
constexpr float kEggImpact = 1.8f * 0.985f;  // 0x576820, 0x55c858
constexpr float kEggEnd = 6.0f;              // 0x55c4b0
// Zustand der noch nicht geweckten Zivilisten (0x225 mit 1, Flags &= ~0x10600000).
constexpr uint32_t kDormant = game::units::UnitAsleep | game::units::UnitInvulnerable;

float yaw_of(vec3 d) {
    return std::atan2(d.y, d.x);
}

template <size_t N>
int index_of(const std::array<UnitId, N>& ids, UnitId id) {
    if (id == kNoUnit) return -1;
    const auto it = std::find(ids.begin(), ids.end(), id);
    return it == ids.end() ? -1 : static_cast<int>(it - ids.begin());
}

// Zähler um dt weiter; true, wenn er über limit liegt.
bool elapsed(float& t, float dt, float limit) {
    t += dt;
    return t > limit;
}

// Erster Nachbarknoten mit Notiz "RZone" (0x56ddcc) der Tür; kNoIndex ohne.
nav::NodeIndex door_rzone(const nav::NavMesh& mesh, std::string_view door) {
    const nav::NodeIndex n = mesh.find_by_note(door);
    if (n == nav::kNoIndex) return nav::kNoIndex;
    for (const nav::LinkIndex l : mesh.node(n).links) {
        const nav::NodeIndex o = mesh.link(l).other(n);
        if (o != nav::kNoIndex && files::iequals(mesh.node(o).note, "RZone")) return o;
    }
    return nav::kNoIndex;
}

// Zonen an einer Tür ("RDoor", "SDoor", "TDoor"): Name der Zone ist die Notiz der Tür, ihre Lage der erste
// Nachbarknoten "RZone" (node_find_rzone_4b8230); ohne Wegnetz die Lage der Tür.
vec3 door_position(ScriptHost& host, std::string_view door) {
    if (const nav::NavMesh* mesh = host.nav()) {
        const nav::NodeIndex z = door_rzone(*mesh, door);
        if (z != nav::kNoIndex) return mesh->node(z).pos;
    }
    return host.node_position(door).value_or(vec3{});
}

void door_zone(ScriptHost& host, RetrievalAction action, std::string_view door, int32_t flags = 0) {
    (void)mission::retrieval_zone(host.events(), action, door, door_position(host, door), flags);
}

// Kostenklasse der Kanten des Zonenknotens außer zur "RWall" (link_bits22_except_rwall_4c79c0).
void door_link_class(ScriptHost& host, std::string_view door, int cost_class) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex z = door_rzone(*mesh, door);
    if (z == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(z).links;
    for (const nav::LinkIndex l : links) {
        const nav::NodeIndex o = mesh->link(l).other(z);
        if (o != nav::kNoIndex && files::iequals(mesh->node(o).note, "RWall")) continue;  // 0x56ed5c
        mesh->set_link_class(l, cost_class);
    }
}

}  // namespace

// ---------------------------------------------------------------- Lebenslauf

// Nachricht 1: Datenblock nullen, drei Rückholzonen, Sequenzen laden, Einheiten anlegen und suchen, Symbole, Schüler
// anhalten (0x262 mit 0), Wanzenlöcher zuordnen.
void C3m3Script::on_create(ScriptHost& host) {
    host.log("C3M3: Create");
    const C3m3Values& v = c3m3_values();
    host.log("C3M3: Set retrieval zones");
    door_zone(host, RetrievalAction::Create, kC3m3DoorRetrieval, kRetrievalZoneCall);
    door_zone(host, RetrievalAction::Create, kC3m3DoorStudents, kRetrievalZoneSilent);
    door_zone(host, RetrievalAction::Create, kC3m3DoorTech, 0);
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
                signal(host, kSignalC3m3Hole, {kC3m3HoleReassign, kC3m3HoleReservedId, id, u->position});
    host.log("C3M3: Initialise Event icons");
    signal(host, kSignalC3m3Icon, {0, 1, kNoUnit, host.node_position("SS1").value_or(vec3{})});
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
        r.flags = kDormant | game::units::UnitScripted | game::units::UnitNoSelect;
        technicians_[static_cast<size_t>(i)] = host.spawn(r);
    }
    technicians_left_ = technicians_idle_ = kC3m3Technicians;
    for (int i = 0; i < kC3m3Students; ++i) {
        SpawnRequest r;
        r.type = static_cast<game::units::TypeId>(v.student_type | (i & 1));
        r.side = Side::Human;
        r.position = v.student_at[static_cast<size_t>(i)];
        r.flags = kDormant | game::units::UnitScripted | game::units::UnitNoSelect;
        students_[static_cast<size_t>(i)] = host.spawn(r);
    }
    students_waiting_ = students_idle_ = kC3m3Students;
    SpawnRequest truck;
    truck.type = static_cast<game::units::TypeId>(v.truck_type);
    truck.side = Side::Human;
    truck.position = v.truck_at;
    truck.yaw = yaw_of(v.truck_facing);
    truck.flags = game::units::UnitScripted;
    truck_ = host.spawn(truck);
    // Flags +0x18 &= ~0x400000 (nicht im Objektraster): kein Ziel, bis der Lastwagen losfährt.
    if (Unit* u = host.units().find(truck_)) u->flags |= game::units::UnitInvulnerable;
}

void C3m3Script::on_destroy(ScriptHost& host) {
    host.log("C3M3: Destroy");
}

// ---------------------------------------------------------------- Nachrichten

void C3m3Script::on_landed(ScriptHost& host) {
    logf(host, "C3M3: Dropship landed. Objective=%d", phase_);
}

// 0x928
void C3m3Script::on_retrieval_called(ScriptHost& host, bool) {
    host.log("C3M3: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL.");
    zone_bits_ |= kC3m3Called;
    call_time_ = 0.0f;
}

void C3m3Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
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
        if (files::iequals(note, "SS2")) {
            if (!(events_ & kC3m3Unmask)) event(host, kC3m3Unmask);
        } else if (files::iequals(note, "SS3")) {
            if (events_ & kC3m3Rhinos) return;
            if (rhinos_ == 0) {
                events_ |= kC3m3Rhinos;
                signal(host, kSignalC3m3Icon, {1, 1});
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
        return;
    }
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
            since_ = 0.0f;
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
        if (++students_dead_ != kC3m3Students) return;
        host.log("C3M3: All students killed.");
        line = v.students_dead_line;
    } else if (index_of(technicians_, e.unit) >= 0) {
        host.log("C3M3: Technician killed.");
        --technicians_left_;
        if (++technicians_dead_ == kC3m3Technicians) host.log("C3M3: All Technicians killed.");
        return;
    }
    if (line < 0) return;
    host.set_result_text(line);
    host.log("C3M3: Mission failed - special character killed.");
    finish_once(host, MissionOutcome::Lost, "Mission failed - special character killed.");
    host.log("C3M3: Halt mission");
    phase_ = 8;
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
            door_zone(host, RetrievalAction::Deactivate, kC3m3DoorTech);
            door_link_class(host, kC3m3DoorTech, 1);
            break;
        case kC3m3SeqStudentsIn:
            if (!(events_ & kC3m3StudentBoatDown)) event(host, kC3m3StudentBoatDown);
            break;
        case kC3m3SeqStudentsOut:
            events_ |= kC3m3StudentsGone;
            call_time_ = 0.0f;
            host.log("C3M3: Disable student retrieval zone");
            door_zone(host, RetrievalAction::Deactivate, kC3m3DoorStudents);
            door_link_class(host, kC3m3DoorStudents, 1);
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
    switch (dialogue) {
        case kC3m3Ss1:
            host.log("C3M3: End dialog C3M3_Dialogue_SS1 (...)");
            phase_ = 2;
            show_phase(host, 2);
            break;
        case kC3m3Ss2:
            host.log("C3M3: End dialog C3M3_Dialogue_SS2 ()");
            signal(host, kSignalC3m3Psi, {0x25a, 0, cheng_});
            break;
        case kC3m3Ss3:
            host.log("C3M3: End dialog C3M3_Dialogue_SS3 ()");
            signal(host, kSignalC3m3Icon, {1, 1});
            break;
        case kC3m3Ss4:
            host.log("C3M3: End dialog C3M3_Dialogue_SS4 ()");
            phase_ = 3;
            show_phase(host, 3);
            break;
        case kC3m3Ss5:
            host.log("C3M3: End dialog C3M3_Dialogue_SS5 ()");
            break;
        case kC3m3Ss6:
            host.log("C3M3: End dialog C3M3_Dialogue_SS6 ()");
            if (!(events_ & kC3m3Eggfall)) event(host, kC3m3Eggfall);
            break;
        case kC3m3Ss7:
            host.log("C3M3: End dialog C3M3_Dialogue_SS7 ()");
            host.log("C3M3: Enable students");  // 0x4dab40
            for (const UnitId id : students_)
                if (Unit* u = host.units().find(id)) u->flags &= ~kDormant;
            signal(host, kSignalC3m3Icon, {2, 1});
            signal(host, kSignalC3m3Icon, {3, 1});
            phase_ = 4;
            show_phase(host, 4);
            break;
        case kC3m3Ss8:
            host.log("C3M3: End dialog C3M3_Dialogue_SS8 ()");
            phase_ = 5;
            host.show_objective(c3m3_values().final_line);
            break;
        case kC3m3Ss9:
            host.log("C3M3: End dialog C3M3_Dialogue_SS9 ()");
            zone_bits_ |= kC3m3StudentZone;
            door_zone(host, RetrievalAction::Activate, kC3m3DoorStudents);
            signal(host, kSignalC3m3Icon, {4, 1});
            show_phase(host, phase_);
            events_ |= kC3m3TalkDone;
            talk_time_ = 0.0f;
            return;
        case kC3m3Ss10a:
            host.log("C3M3: End dialog C3M3_Dialogue_SS10A (...)");
            if (!(events_ & kC3m3Cleared)) event(host, kC3m3Cleared);
            break;
        case kC3m3Ss11:
            host.log("C3M3: End dialog C3M3_Dialogue_SS11 ()");
            break;
        case kC3m3Ss12:
            host.log("C3M3: End dialog C3M3_Dialogue_SS12 ()");
            break;
        case kC3m3Ss13:
            host.log("C3M3: End dialog C3M3_Dialogue_SS13 ()");
            break;
        default:
            return;
    }
    if (dialogue == kC3m3Ss1 || dialogue == kC3m3Ss4 || dialogue == kC3m3Ss8) since_ = 0.0f;
    events_ |= kC3m3TalkDone;
    talk_time_ = 0.0f;
}

// ---------------------------------------------------------------- je Bild (Nachricht 8)

void C3m3Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    since_ += dt;
    if (events_ & kC3m3TalkDone) {
        talk_time_ += dt;
        if (2.0f < talk_time_) {  // 0x55c358
            host.log("C3M3: Dialog timer cleared");
            talk_time_ = 0.0f;
            events_ &= ~static_cast<uint32_t>(kC3m3Talking | kC3m3TalkDone);
        }
    }
    update(host, dt);
    // Techniker einzeln wecken, Schüler einzeln zum Lastwagen schicken (je 1 s, 0x55c30c).
    if ((events_ & kC3m3Techs) && technicians_idle_ != 0) {
        tech_step_ += dt;
        if (1.0f < tech_step_) {
            tech_step_ = 0.0f;
            logf(host, "C3M3: Enable technician %d", technicians_idle_);
            const auto i = static_cast<size_t>(--technicians_idle_);
            if (Unit* u = host.units().find(technicians_[i])) {
                u->flags &= ~(kDormant | game::units::UnitScripted);
                move(host, u->id, c3m3_values().technician_goal[i]);  // 0x266
            }
        }
    }
    if ((truck_bits_ & kC3m3TruckReady) && students_idle_ != 0) {
        student_step_ += dt;
        if (1.0f < student_step_) {
            student_step_ = 0.0f;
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

void C3m3Script::update(ScriptHost& host, float dt) {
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
            if (!(events_ & kC3m3Danger) && (events_ & kC3m3EggDown) && 330.0f < since_) event(host, kC3m3Danger);
            if (!(events_ & kC3m3Ss6Said) && (events_ & kC3m3Danger) && 30.0f < since_) event(host, kC3m3Ss6Said);
            if ((events_ & kC3m3Eggfall) && !egg_done_) eggfall(host, dt);
            if (!(events_ & kC3m3Ss7Said) && egg_done_ && 5.0f < since_) event(host, kC3m3Ss7Said);
            break;
        case 5: {
            if (!(truck_bits_ & kC3m3TruckSent) && (events_ & kC3m3Academy) && 1.0f < since_)
                truck_event(host, kC3m3TruckSent);
            if (!(events_ & kC3m3Ss9Said) && (truck_bits_ & kC3m3TruckReady) && 5.0f < since_)
                event(host, kC3m3Ss9Said);
            if (!(truck_bits_ & kC3m3TruckToZone) && (truck_bits_ & kC3m3AllAboard) &&
                (zone_bits_ & kC3m3StudentZoneLocked))
                truck_event(host, kC3m3TruckToZone);
            if (truck_bits_ & kC3m3TruckToZone) {
                // Wellen an den Löchern der Schüler (Bits 0x40, 0x2000, 0x80 von +0x04).
                const int w = 0x1a, b = 0x11;  // Krieger, Cherrybomber
                if (!(bits_ & 0x40) && (bits_ & 0x8) && elapsed(wave_time_, dt, 5.0f)) {
                    wave_time_ = 0.0f;
                    bits_ |= 0x40;
                    hole_spawn(host, student_holes_[0], 2, w);
                    hole_spawn(host, student_holes_[1], 2, w);
                    hole_spawn(host, student_holes_[1], 1, b);
                    hole_spawn(host, student_holes_[2], 1, w);
                    hole_spawn(host, student_holes_[2], 2, b);
                }
                if (!(bits_ & 0x2000) && (bits_ & 0x40) && elapsed(wave_time_, dt, 4.0f)) {
                    wave_time_ = 0.0f;
                    bits_ |= 0x2000;
                    wave(host, 3);
                }
                if (!(bits_ & 0x80) && (bits_ & 0x2000) && elapsed(wave_time_, dt, 5.0f)) {
                    wave_time_ = 0.0f;
                    bits_ |= 0x80;
                    hole_spawn(host, student_holes_[1], 2, w);
                    hole_spawn(host, student_holes_[2], 1, w);
                    hole_spawn(host, student_holes_[2], 2, b);
                }
            }
            if ((events_ & kC3m3StudentBoatDown) && !(events_ & kC3m3StudentBoatOff) && (truck_bits_ & kC3m3TruckGone))
                event(host, kC3m3StudentBoatOff);
            break;
        }
        case 6:
            phase_ = 7;
            break;
        case 7:
            if (!(nova_bits_ & 0x1) && (events_ & kC3m3StudentsGone)) {
                host.log("C3M3: Play SS10A dialogue");
                nova_bits_ |= 0x1;
                talk(host, kC3m3Ss10a);
                call_time_ = 0.0f;
            }
            if ((nova_bits_ & 0x1) && (zone_bits_ & kC3m3Called)) {
                call_time_ += dt;
                if (!(nova_bits_ & 0x2) && 9.0f < call_time_) {  // 0x55c404
                    host.log("C3M3: Nova countdown commenced 2 minutes 5 secs..,");
                    nova_bits_ |= 0x2;
                    host.log("C3M3: Play chase music");
                    host.play_music(c3m3_values().chase_music);
                    countdown_start(host, c3m3_values().nova_seconds, kSignalC3m3Nova);
                    call_time_ = 0.0f;
                }
            }
            if (!(events_ & kC3m3BoatOff) && (events_ & kC3m3BoatDown) && team_in_field(host) == 0)
                event(host, kC3m3BoatOff);
            if (!(events_ & kC3m3Complete) && (events_ & kC3m3BoatOff) && 8.0f < since_) event(host, kC3m3Complete);
            break;
        default:
            break;
    }
    // Rückholung der Techniker (unabhängig von der Phase).
    if (!(zone_bits_ & kC3m3TechZone) && (events_ & kC3m3Techs)) {
        tech_time_ += dt;
        if (80.0f < tech_time_) {  // 0x55c66c
            tech_time_ = 0.0f;
            host.log("C3M3: Technician retrieval zone enabled");
            zone_bits_ |= kC3m3TechZone;
            door_zone(host, RetrievalAction::Activate, kC3m3DoorTech);
        }
        if (!(events_ & kC3m3Wave4) && 40.0f < tech_time_) event(host, kC3m3Wave4);
    }
    if (!(events_ & kC3m3TechBoat) && (zone_bits_ & kC3m3TechZoneLocked)) event(host, kC3m3TechBoat);
    if (technicians_left_ == 0 && (events_ & kC3m3TechBoatDown)) {
        tech_time_ += dt;
        if (2.0f < tech_time_) {
            tech_time_ = 0.0f;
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

void C3m3Script::event(ScriptHost& host, uint32_t bit) {
    const C3m3Values& v = c3m3_values();
    events_ |= bit;
    switch (bit) {
        case kC3m3Clear:
            host.log("C3M3: Dropship clear");
            host.log("C3M3: Play battle music");
            host.play_music(v.level_music);
            since_ = 0.0f;
            return;
        case kC3m3FoundCheng:
            host.log("C3M3: Found Col Cheng (SS1)");
            host.log("C3M3: Play SS1 dialogue");
            talk(host, kC3m3Ss1);
            host.log("C3M3: Col Cheng deactivates his psychic shield");
            signal(host, kSignalC3m3Psi, {0x25b, 0, cheng_});
            signal(host, kSignalC3m3Icon, {0, 0});
            since_ = 0.0f;
            return;
        case kC3m3Unmask:
            host.log("C3M3: Col Cheng unmasks the Chamelons (SS2)");
            host.log("C3M3: Play SS2 dialogue");
            talk(host, kC3m3Ss2);
            since_ = 0.0f;
            return;
        case kC3m3Rhinos:
            host.log("C3M3: Col Cheng perceives rhinos (SS3)");
            host.log("C3M3: Play SS3 dialogue");
            talk(host, kC3m3Ss3);
            since_ = 0.0f;
            return;
        case kC3m3EggDown:
            host.log("C3M3: Egg-cluster destroyed (SS4)");
            host.log("C3M3: Play SS4 dialogue");
            talk(host, kC3m3Ss4);
            since_ = 0.0f;
            return;
        case kC3m3Danger:
            host.log("C3M3: Cheng perceives danger (SS5)");
            host.log("C3M3: Play SS5 dialogue");
            talk(host, kC3m3Ss5);
            since_ = 0.0f;
            return;
        case kC3m3Ss6Said:
            host.log("C3M3: Play SS6 dialogue");
            talk(host, kC3m3Ss6);
            since_ = 0.0f;
            return;
        case kC3m3Eggfall:
            host.log("C3M3: Egg Fall (SS6)");
            egg_time_ = 0.0f;
            host.play_effect(v.eggfall_sound, v.eggfall_point);
            signal(host, kSignalC3m3Eggfall, {0, 0, kNoUnit, v.eggfall_point});
            since_ = 0.0f;
            return;
        case kC3m3Ss7Said:
            host.log("C3M3: Play SS7 dialogue");
            talk(host, kC3m3Ss7);
            host.log("C3M3: 2nd wave bugholes triggered");
            wave(host, 2);
            since_ = 0.0f;
            return;
        case kC3m3Academy:
            host.log("C3M3: Arrive at Psychic Academy (SS8)");
            host.log("C3M3: Play SS8 dialogue");
            talk(host, kC3m3Ss8);
            signal(host, kSignalC3m3Icon, {2, 0});
            signal(host, kSignalC3m3Icon, {3, 0});
            since_ = 0.0f;
            return;
        case kC3m3Ss9Said:
            host.log("C3M3: Play SS9 dialogue");
            talk(host, kC3m3Ss9);
            for (int i = 0; i < 3; ++i) {
                bits_ |= 0x8u << i;
                hole_open(host, student_holes_[static_cast<size_t>(i)]);
            }
            since_ = 0.0f;
            return;
        case kC3m3Techs:
            host.log("C3M3: Found Technicians (SS11)");
            host.log("C3M3: Play SS11 dialogue");
            talk(host, kC3m3Ss11);
            signal(host, kSignalC3m3Icon, {1, 0});
            tech_time_ = 0.0f;
            return;
        case kC3m3Ss12Said:
            host.log("C3M3: Play SS12 dialogue");
            talk(host, kC3m3Ss12);
            return;
        case kC3m3Ss13Said:
            host.log("C3M3: Play SS13 dialogue");
            talk(host, kC3m3Ss13);
            return;
        case kC3m3StudentBoat:
            host.log("C3M3: Start student retrieval sequence");
            start(host, kC3m3SeqStudentsIn);
            return;
        case kC3m3StudentBoatDown:
            host.log("C3M3: Student Retrieval boat landed.");
            host.log("C3M3: Student retrieval zone unlocked.");
            door_zone(host, RetrievalAction::Unlock, kC3m3DoorStudents);
            door_link_class(host, kC3m3DoorStudents, 5);
            return;
        case kC3m3StudentBoatOff:
            host.log("C3M3: Student retrieval boat take-off");
            signal(host, kSignalC3m3Icon, {4, 0});
            start(host, kC3m3SeqStudentsOut);
            return;
        case kC3m3TechBoat:
            host.log("C3M3: Start Technician Retrieval sequence");
            start(host, kC3m3SeqTechIn);
            return;
        case kC3m3TechBoatDown: {
            host.log("C3M3: Technician Retrieval boat landed.");
            host.log("C3M3: Technician retrieval zone unlocked.");
            door_zone(host, RetrievalAction::Unlock, kC3m3DoorTech);
            door_link_class(host, kC3m3DoorTech, 5);
            host.log("C3M3: Send technicians to retrieval zone");  // 0x4dac70
            const vec3 goal = door_position(host, kC3m3DoorTech);
            for (const UnitId id : technicians_)
                if (host.units().find(id)) move(host, id, goal);
            tech_time_ = 0.0f;
            return;
        }
        case kC3m3TechBoatOff:
            host.log("C3M3: Technician retrieval boat take-off");
            start(host, kC3m3SeqTechOut);
            return;
        case kC3m3Wave4:
            host.log("C3M3: 4th wave bugholes triggered (for technicians)");
            wave(host, 4);
            return;
        case kC3m3Cleared:
            host.log("C3M3: Cleared for retrieval");
            door_zone(host, RetrievalAction::Activate, kC3m3DoorRetrieval);
            since_ = 0.0f;
            return;
        case kC3m3Boat:
            host.log("C3M3: Start retrieval sequence");
            start(host, kC3m3SeqRetIn);
            return;
        case kC3m3BoatDown:
            host.log("C3M3: Retrieval boat landed");
            door_zone(host, RetrievalAction::Unlock, kC3m3DoorRetrieval);
            return;
        case kC3m3BoatOff:
            host.log("C3M3: Play retrieval out");
            start(host, kC3m3SeqRetOut);
            host.log("C3M3: Play victory music");
            host.play_music(v.victory_music);
            since_ = 0.0f;
            return;
        case kC3m3Complete:
            host.log("C3M3: Mission completed");
            finish_once(host, MissionOutcome::Won, "Mission completed");  // 0x924 mit 1 und 5
            phase_ = 8;
            since_ = 0.0f;
            return;
        default:
            return;
    }
}

// ---------------------------------------------------------------- Lastwagen

void C3m3Script::truck_event(ScriptHost& host, uint32_t bit) {
    const C3m3Values& v = c3m3_values();
    truck_bits_ |= bit;
    since_ = 0.0f;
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
        if (Unit* t = host.units().find(truck_)) t->flags &= ~static_cast<uint32_t>(game::units::UnitInvulnerable);
    } else {
        truck_bits_ &= ~static_cast<uint32_t>(kC3m3TruckUser);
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

void C3m3Script::truck_ramp(ScriptHost& host, float dt) {
    if (!sequence_running(kC3m3SeqTruckB)) return;
    const float top = c3m3_values().truck_top_rate;
    const float before = truck_rate_;
    if (truck_go_ && truck_rate_ < top)
        truck_rate_ = std::min(top, truck_rate_ + dt);
    else if (!truck_go_ && 0.0f < truck_rate_)
        truck_rate_ = std::max(0.0f, truck_rate_ - dt);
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

// ---------------------------------------------------------------- Nova und Eisturz

// Ansagen und Wellen nach der Restzeit der Uhr.
void C3m3Script::nova(ScriptHost& host) {
    if (!(nova_bits_ & 0x2) || countdown() < 0.0f || phase_ == 8) return;
    const float nova_left = static_cast<float>(countdown());
    const auto say_at = [&](float left, uint32_t bit, const char* minute, const char* play, int speech) {
        if ((nova_bits_ & bit) || nova_left > left) return;
        host.log(minute);
        nova_bits_ |= bit;
        host.log(play);
        signal(host, "c3m3_speech", {speech});  // sound_play_dialogue_4f4c30 ohne Sprechkopf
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
        signal(host, kSignalC3m3Nova, {2});
    }
    if (events_ & kC3m3BoatOff) return;
    host.log("C3M3: Mission failed - time elapsed.");
    host.set_result_text(c3m3_values().time_up_line);
    finish_once(host, MissionOutcome::Lost, "Mission failed - time elapsed.");
    host.log("C3M3: Halt mission");
    phase_ = 8;
}

void C3m3Script::eggfall(ScriptHost& host, float dt) {
    egg_time_ += dt;
    if (!egg_hit_ && egg_time_ > kEggImpact) {
        egg_hit_ = true;
        host.log("C3M3: Egg fall impact");
        signal(host, kSignalC3m3Eggfall, {1, 0, kNoUnit, c3m3_values().eggfall_point});
    }
    if (egg_time_ > kEggEnd) {
        egg_done_ = true;
        host.camera_release();  // camera_control_end_4f1bc0
        signal(host, kSignalC3m3Eggfall, {2});
        since_ = 0.0f;
    }
}

// ---------------------------------------------------------------- Wanzenlöcher

void C3m3Script::hole_spawn(ScriptHost& host, UnitId hole, int count, int type) const {
    const Unit* u = host.units().find(hole);
    if (u && u->alive()) signal(host, kSignalC3m3Hole, {0x341, count, hole, u->position, static_cast<float>(type)});
}

void C3m3Script::hole_open(ScriptHost& host, UnitId hole) const {
    const Unit* u = host.units().find(hole);
    if (u) signal(host, kSignalC3m3Hole, {0x342, 0, hole, u->position});
}

// handles_notify_5b8374_4f1880(Datei-id): jedes Loch mit dieser id bekommt 0x344 und 0x342. Die Sekunden, die die
// Aufrufer mitgeben, liest die Funktion nicht (handles_notify_49b700 hat nur Tabelle und Schlüssel).
void C3m3Script::wave(ScriptHost& host, int number) const {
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
