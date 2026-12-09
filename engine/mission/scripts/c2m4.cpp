// Missionsskript C2M4 (Paket w9-skripte-c2). Zielkette und Marken im Kopf von c2m4.h.
//
// Nachrichten des Handlers entry_12_message_4c52f0: 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten (SS3, camN, HPadN),
// 0x915 Landung, 0x918 Wanzenloch, 0x919 Leutnant tot (Missionssteuerung), 0x91a Terraner tot, 0x927 Terraner wach,
// 0x928 Ruf, 0x92c Ausstieg, 0x937 Tür gesperrt, 0xc13 Sequenz zu Ende, 0xc1c Ausstieg fertig, 0x1413 Ton zu Ende (nur
// Töne und Schirm), 0x1717 Dialog. Ohne Gegenstück: 0x939 (Wiederbelebung nach dem Tod des Leutnants).
// ABWEICHUNG: Baken, Hausknoten und Landeplätze prüft das Skript über den Abstand (Knotenradius); das Original schaltet
// dafür das Auslöserbit der Knoten (c2m4_farm_beacon_toggle_4c89a0, c2m4_farm_trigger_toggle_4c8930).
#include "mission/scripts/c2m4.h"

#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

// Siedler, Munroe und Kameraleute vor ihrem Auftritt (0x225, 0x226, 0x228).
constexpr uint32_t kWaiting =
    game::units::UnitNoSelect | game::units::UnitScripted | game::units::UnitHidden | game::units::UnitInvulnerable;
constexpr uint32_t kBusy = game::units::UnitNoSelect | game::units::UnitScripted;
constexpr float kWakeRadius = 10.0f;  // 0x41c (0xc0000): geweckt von der eigenen Seite höchstens 10 m daneben
constexpr float kNodeRadius = 5.0f;   // ohne Wegnetz bzw. Knoten ohne Radius
constexpr int kWarriorType = 0x1a;    // c2m4_spawn_warriors_4ca2d0
constexpr int kBugholeType = 0x22;

float node_radius(ScriptHost& host, std::string_view note) {
    if (const nav::NavMesh* mesh = host.nav()) {
        const nav::NodeIndex n = mesh->find_by_note(note);
        if (n != nav::kNoIndex && mesh->node(n).radius > 0.0f) return mesh->node(n).radius;
    }
    return kNodeRadius;
}

}  // namespace

void C2m4Script::on_create(ScriptHost& host) {
    const C2m4Values& v = c2m4_values();
    host.log("C2M4: Create");               // 0x572ff4
    host.log("C2M4: Set retrieval zones");  // 0x573478
    zone(host, RetrievalAction::Create, "RDoor", kRetrievalZoneCall);
    zone(host, RetrievalAction::Create, "MDoor");
    host.log("C2M4: Create in game units");  // 0x57338c
    munroe_ = spawn_soldier(host, {v.munroe_type, v.munroe, -0.388f, "Munroe", kWaiting});
    for (size_t i = 0; i < cameramen_.size(); ++i)
        cameramen_[i] =
            spawn_soldier(host, {v.cameraman_type, v.cameramen[i], 1.958f, "Camera" + std::to_string(i + 1), kWaiting});
    start(host, kC2m4SeqInit);  // c2m4_water_drum_create_4c99b0
}

void C2m4Script::on_destroy(ScriptHost& host) {
    host.log("C2M4: Destroy");
}  // 0x573004

void C2m4Script::show(ScriptHost& host, int n) {
    objective(host, c2m4_values().objective_base + 1 + n);
}

void C2m4Script::show_farms(ScriptHost& host) const {
    const C2m4Values& v = c2m4_values();
    objective_count(host, v.objective_base + 1 + 6, kFarms - beacons_, v.farms_line);
}

void C2m4Script::say(ScriptHost& host, int number) {
    play(host, number);
    bits_ |= kC2m4Talking;
}

void C2m4Script::wave(ScriptHost& host, int id) {
    bughole(host, id, {kBugholeWake});
    bughole(host, id, {kBugholeActivate});
}

// 0x915 und 0x92c im Zustand 1: die Landestelle merken (+0x9c).
void C2m4Script::on_landed(ScriptHost& host) {
    host.log("C2M4: Dropship landed");     // 0x572e68
    host.log("C2M4: Dropship disembark");  // 0x572d58
    host.units().for_each([&](const Unit& u) {
        if (u.has(game::units::UnitLeader)) drop_ = u.position;
    });
}

void C2m4Script::begin(ScriptHost& host) {
    host.log("C2M4: Begin mission");  // 0x573014
    host.log("C2M4: Initialising farms");
    for (int i = 0; i < kFarms; ++i) init_farm(host, i, false);
    start(host, kC2m4SeqDropShip);
    state_ = 1;
    show(host, 1);
}

// ---------------------------------------------------------------- Höfe

void C2m4Script::create_settlers(ScriptHost& host, int i) {
    const C2m4Values& v = c2m4_values();
    Farm& f = farms_[static_cast<size_t>(i)];
    const int count = host.rng().next() % 3 + 3;
    int children = host.rng().next() % (count - 1);
    logf(host, "C2M4: Farm %d creating %d settlers [%d are children]", i + 1, count, children);  // 0x573828
    bool woman = false;  // Hof 3: genau eine vom Typ 0x71
    for (int k = 0; k < count; ++k) {
        int type = v.child_type;
        if (children > 0) {
            --children;
        } else if (i == 2 && !woman) {
            woman = true;
            type = 0x71;
        } else {
            type = v.settlers[static_cast<size_t>(host.rng().next() % 6)];
            if (i == 2 && type == 0x71) type = 0x6f;
        }
        logf(host, "C2M4: creating settler type=%d", type);  // 0x573808
        f.settlers[static_cast<size_t>(k)] =
            spawn_soldier(host, {type, node(host, kC2m4PadNodes[static_cast<size_t>(i)]), 0.0f, "Settler", kWaiting});
    }
    f.count = count;
}

void C2m4Script::init_farm(ScriptHost& host, int i, bool retrieval) {
    Farm& f = farms_[static_cast<size_t>(i)];
    logf(host, "C2M4: Initialising farm %d%s", i + 1, retrieval ? " for retrieval" : "");  // 0x573628
    if (retrieval) {
        f.flags = (f.flags & kFarmDome) | kFarmEnabled;
        f.state = 3;
        f.inside = f.count;
        f.pending = 0;
        signal(host, kSignalC2m4Icon, {2 + i, 1});
        logf(host, "C2M4: Farm %d beacon %s", i + 1, "enabled");  // 0x5737cc
    } else {
        f = Farm{};
        create_settlers(host, i);
        f.pending = f.count;
    }
    f.timer = 0.0f;
    f.next = -1;
    f.arrived = 0;
}

void C2m4Script::farm_event(ScriptHost& host, int i, uint32_t event) {
    Farm& f = farms_[static_cast<size_t>(i)];
    const vec3 pad = node(host, kC2m4PadNodes[static_cast<size_t>(i)]);
    f.flags |= event;
    switch (event) {
        case kFarmBeacon:
            logf(host, "C2M4: Farm %d beacon activated", i + 1);  // 0x573778
            host.play_effect(0x31f, node(host, kC2m4BeaconNodes[static_cast<size_t>(i)]));
            signal(host, kSignalC2m4Icon, {2 + i, 0});
            if (f.state == 3) f.state = 2;
            break;
        case kFarmShipStart:
            logf(host, "C2M4: Farm %d dropship start", i + 1);  // 0x57372c
            logf(host, "C2M4: Play SSFarmIn %d", i + 1);        // 0x573798
            start(host, kC2m4SeqFarmIn + i);
            signal(host, kSignalC2m4Ship, {i, 1, kNoUnit, pad, c2m4_values().ship_yaw[static_cast<size_t>(i)]});
            break;
        case kFarmLanded:
            logf(host, "C2M4: Farm %d dropship landed", i + 1);
            break;  // 0x572bc0
        case kFarmDoor:
            logf(host, "C2M4: Farm %d dropship door open", i + 1);  // 0x573708
            host.play_effect(0x303, pad);
            break;
        case kFarmTakeoff:
            logf(host, "C2M4: Farm %d dropship takeoff", i + 1);  // 0x5736cc
            start(host, kC2m4SeqFarmOut + i);
            signal(host, kSignalC2m4Ship, {i, 0, kNoUnit, pad, c2m4_values().ship_yaw[static_cast<size_t>(i)]});
            break;
        case kFarmSs8:
            host.log("C2M4: Play SS8 dialogue");  // 0x5736ec
            say(host, 7);
            signal(host, kSignalC2m4Camera, {0, 1, munroe_, {}, 30.0f});
            break;
        case kFarmDomeUp:
            logf(host, "C2M4: Farm %d activates dome", i + 1);  // 0x57368c
            f.flags |= kFarmDome;
            signal(host, kSignalC2m4Dome, {i, 1, kNoUnit, c2m4_values().domes[static_cast<size_t>(i)]});
            break;
        case kFarmDomeDown:
            logf(host, "C2M4: Farm %d deactivates dome", i + 1);  // 0x5736ac
            f.dome_down = kC2m4DomeDownSeconds;
            break;
        default:
            break;
    }
    f.timer = 0.0f;
}

void C2m4Script::release(ScriptHost& host, Farm& f, vec3 to, const vec3* from, int& counter) {
    if (f.count == 0) return;
    for (int k = f.next + 1; k < kSettlers; ++k) {
        Unit* u = host.units().find(f.settlers[static_cast<size_t>(k)]);
        if (!u || !u->alive()) continue;
        f.next = k;
        --counter;
        u->flags &=
            ~static_cast<uint32_t>(game::units::UnitHidden | game::units::UnitScripted | game::units::UnitInvulnerable);
        if (from) u->place(*from, u->yaw);
        move(host, u->id, to);
        return;
    }
}

void C2m4Script::farm_update(ScriptHost& host, int i, float seconds) {
    Farm& f = farms_[static_cast<size_t>(i)];
    f.timer += seconds;
    const vec3 house = node(host, kC2m4HouseNodes[static_cast<size_t>(i)]);
    const vec3 pad = node(host, kC2m4PadNodes[static_cast<size_t>(i)]);
    const auto due = [&](uint32_t bit, uint32_t after, float s) {
        return !(f.flags & bit) && (f.flags & after) && f.timer > s;
    };
    // Der erste Siedler nach 2 s, jeder weitere nach 1 s.
    const auto gap = [&](int counter) { return f.timer > (counter == f.count ? 2.0f : 1.0f); };

    switch (f.state) {
        case 0: {  // Hof 3: Munroe empfängt die Siedler
            const Unit* m = host.units().find(munroe_);
            if (!(f.flags & kFarmMetMunroe) && (f.flags & kFarmLanded) && m &&
                distance(m->position, node(host, kC2m4BeaconNodes[static_cast<size_t>(i)])) <= 20.0f) {
                signal(host, kSignalC2m4Icon, {2 + i, 0});
                farm_event(host, i, kFarmDoor);
                f.flags |= kFarmMetMunroe;
            }
            if (!(f.flags & kFarmGreeted) && f.pending > 0 && (f.flags & kFarmDoor) && gap(f.pending)) {
                const float dx = static_cast<float>(host.rng().next() % 5 - 2);
                const float dy = static_cast<float>(host.rng().next() % 5 - 2);
                const vec3 near = m ? vec3{m->position.x + dx, m->position.y + dy, m->position.z} : pad;
                release(host, f, near, &pad, f.pending);
                f.timer = 0.0f;
            }
            if (!(f.flags & kFarmSs8) && f.pending == 0 && f.timer > 2.0f) farm_event(host, i, kFarmSs8);
            if (f.pending > 0 && (f.flags & kFarmGreeted) && f.timer > 1.0f) {
                release(host, f, house, nullptr, f.pending);
                f.timer = 0.0f;
            }
            break;
        }
        case 1:  // Siedler kommen
        case 2:  // Abholung
            if (due(kFarmShipStart, kFarmBeacon, 10.0f)) farm_event(host, i, kFarmShipStart);
            if (due(kFarmDoor, kFarmLanded, 2.0f)) farm_event(host, i, kFarmDoor);
            if (f.state == 1) {
                if (f.pending > 0 && (f.flags & kFarmDoor) && gap(f.pending)) {
                    release(host, f, house, &pad, f.pending);
                    f.timer = 0.0f;
                }
                break;
            }
            if (due(kFarmDomeDown, kFarmDoor, 2.0f)) farm_event(host, i, kFarmDomeDown);
            if (f.inside > 0 && !(f.flags & kFarmDome) && (f.flags & kFarmDoor) && gap(f.inside)) {
                release(host, f, pad, &house, f.inside);
                f.timer = 0.0f;
            }
            if (!(f.flags & kFarmTakeoff) && f.pending >= f.count && f.timer > 5.0f) {
                farm_event(host, i, kFarmTakeoff);
                f.state = 4;
            }
            return;
        case 4:
            logf(host, "C2M4: Farm %d disabled", i + 1);  // 0x573674
            f.flags &= ~kFarmEnabled;
            return;
        default:
            return;  // 3: wartet auf die Bake (nur Schreie, Ton)
    }
    // Zustände 0 und 1: Start des leeren Schiffs, Schirm, wenn alle im Haus sind.
    if (!(f.flags & kFarmTakeoff) && f.pending == 0 && f.timer > 5.0f) farm_event(host, i, kFarmTakeoff);
    if (!(f.flags & kFarmDomeUp) && f.inside >= f.count && f.timer > 2.0f) {
        if (f.count != 0) farm_event(host, i, kFarmDomeUp);
        f.state = 4;
    }
}

// c2m4_farm_find_unit_in_range_4c9e60 (Haus) und 0x913 an HPadN (Landeplatz).
void C2m4Script::farm_arrivals(ScriptHost& host, int i) {
    Farm& f = farms_[static_cast<size_t>(i)];
    if (f.state > 2) return;
    const bool to_pad = f.state == 2;
    const std::string_view note = (to_pad ? kC2m4PadNodes : kC2m4HouseNodes)[static_cast<size_t>(i)];
    const vec3 goal = node(host, note);
    const float radius = node_radius(host, note) * (to_pad ? 1.0f : 1.5f);
    for (int k = 0; k <= f.next; ++k) {
        if (f.arrived & (1u << k)) continue;
        Unit* u = host.units().find(f.settlers[static_cast<size_t>(k)]);
        if (!u || !u->alive() || distance(u->position, goal) > radius) continue;
        f.arrived |= 1u << k;
        halt(host, u->id);
        u->flags |= kBusy;
        int& counter = to_pad ? f.pending : f.inside;
        if (++counter == f.count) f.timer = 0.0f;
        if (to_pad) {
            u->flags |= game::units::UnitHidden;                       // an Bord (vermutet)
            logf(host, "C2M4: Settler for farm %d retrieved", i + 1);  // 0x572e80
        } else {
            logf(host, "C2M4: Settler entered farm %d", i + 1);  // 0x572ea8
        }
    }
}

// ---------------------------------------------------------------- je Bild

void C2m4Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    timer_ += dt;
    if (bits_ & kC2m4DialogueDone) {
        quiet_ += dt;
        if (quiet_ > 2.0f) {
            host.log("C2M4: Dialog timer cleared");  // 0x572ec8
            quiet_ = 0.0f;
            bits_ &= ~(kC2m4Talking | kC2m4DialogueDone);
        }
    }
    update(host, dt);
    for (int i = 0; i < kFarms; ++i) {
        Farm& f = farms_[static_cast<size_t>(i)];
        // Bake: ein Soldat des Strike-Teams am Knoten HPadNe.
        if ((f.flags & kFarmEnabled) && !(f.flags & kFarmBeacon)) {
            const std::string_view note = kC2m4BeaconNodes[static_cast<size_t>(i)];
            const vec3 at = node(host, note);
            const float radius = node_radius(host, note);
            bool reached = false;
            host.units().for_each([&](const Unit& u) {
                if (u.alive() && u.has(game::units::UnitStrikeTeam) && !u.has(game::units::UnitHidden) &&
                    distance(u.position, at) <= radius)
                    reached = true;
            });
            if (reached) {
                farm_event(host, i, kFarmBeacon);
                if (state_ == 7) {
                    ++visits_;
                } else if (++beacons_ == kFarms) {
                    show(host, 0);
                    timer_ = 0.0f;
                } else if (state_ == 6) {
                    show_farms(host);
                }
            }
        }
        if (f.flags & kFarmEnabled) {
            farm_update(host, i, dt);
            farm_arrivals(host, i);
        }
        if (f.dome_down >= 0.0f) {
            f.dome_down -= dt;
            if (f.dome_down < 0.0f) {
                f.flags &= ~kFarmDome;  // Ton 0xf4 zu Ende (clear_entry_by_4c_4c9810)
                signal(host, kSignalC2m4Dome, {i, 0, kNoUnit, c2m4_values().domes[static_cast<size_t>(i)]});
            }
        }
        if ((f.flags & kFarmDome) && (bits_ & kC2m4Wave3)) {
            f.attack += dt;
            if (f.attack > 5.0f) {
                f.attack = 0.0f;
                signal(host, kSignalC2m4DomeAttack, {i, 0, kNoUnit, c2m4_values().domes[static_cast<size_t>(i)]});
            }
        }
    }
}

void C2m4Script::wake_munroe(ScriptHost& host) {
    logf(host, "C2M4: Terran awake UnitID=%u", munroe_);  // 0x572d74
    host.log("C2M4: Play SS2 dialogue");                  // 0x5732f8
    bits_ |= kC2m4Ss2;
    say(host, 1);
    host.log("C2M4: Add camera crew to strike team and HUD");  // 0x5739e0
    for (const UnitId id : {munroe_, cameramen_[0], cameramen_[1], cameramen_[2]}) {
        join_team(host, id);
        if (Unit* u = host.units().find(id)) u->flags &= ~static_cast<uint32_t>(game::units::UnitInvulnerable);
    }
    host.log("C2M4: Camera crew protection OFF");  // 0x57351c
    timer_ = 0.0f;
}

// c2m4_update_4c6760.
void C2m4Script::update(ScriptHost& host, float seconds) {
    const C2m4Values& v = c2m4_values();
    const auto once = [&](uint32_t bit, const char* line) {
        bits_ |= bit;
        host.log(line);
        timer_ = 0.0f;
    };
    switch (state_) {
        case 0:
            begin(host);
            return;
        case 1: {
            if ((bits_ & kC2m4Ss1) || !(bits_ & kC2m4Airstrip) || !(bits_ & kC2m4DropClear) || timer_ <= 5.0f) return;
            bool bugs = false;
            host.units().for_each([&](const Unit& u) {
                if (u.alive() && u.kind == UnitKind::Bug && distance(u.position, drop_) <= 40.0f) bugs = true;
            });
            if (bugs) return;
            once(kC2m4Ss1, "C2M4: Play SS1 dialogue");  // 0x573348
            say(host, 0);
            return;
        }
        case 2: {
            if (!(bits_ & kC2m4MunroeShip) && (bits_ & kC2m4ZoneLocked) && timer_ > 30.0f) {
                once(kC2m4MunroeShip, "C2M4: Play Munroe dropship sequence");  // 0x573364
                start(host, kC2m4SeqCrewDrop);
            }
            const Unit* m = host.units().find(munroe_);
            if (!crew_here_ || (bits_ & kC2m4Ss2) || !m) return;
            bool near = false;
            host.units().for_each([&](const Unit& u) {
                if (u.alive() && u.has(game::units::UnitStrikeTeam) && !u.has(game::units::UnitHidden) &&
                    distance(u.position, m->position) <= kWakeRadius)
                    near = true;
            });
            if (near) wake_munroe(host);
            return;
        }
        case 3:
            if (!(bits_ & kC2m4Repaired) && (bits_ & kC2m4Repairing) && timer_ > 10.0f) {
                once(kC2m4Repaired, "C2M4: Hydro-generator Repairs complete");  // 0x5732d0
                if (Unit* u = host.units().find(engineer_)) {
                    u->flags &= ~kBusy;
                    host.play_effect(0x192, u->position);
                }
                signal(host, kSignalC2m4Repair, {0, 0, engineer_});
                engineer_ = kNoUnit;
            }
            if (!(bits_ & kC2m4Ss3) && (bits_ & kC2m4Repaired) && timer_ > 8.0f) {
                once(kC2m4Ss3, "C2M4: Play SS3 dialogue");  // 0x57324c
                say(host, 2);
            }
            return;
        case 4: {
            // ORIGINAL: Maske 0xc00 (Bit 0x800 setzt niemand).
            if (!(bits_ & kC2m4Water) && (bits_ & kC2m4Repaired) && timer_ > 4.0f) {
                bits_ |= kC2m4Water;
                host.log("C2M4: Start Hydro-generator water");  // 0x573284
                signal(host, kSignalC2m4Water, {1});
            }
            if (!(bits_ & kC2m4Ss4) && timer_ > 20.0f) {
                once(kC2m4Ss4, "C2M4: Play SS4 dialogue");  // 0x573268
                say(host, 3);
                wave(host, 1);
            }
            Unit* m = host.units().find(munroe_);
            if (!(bits_ & kC2m4Ss5) && (bits_ & kC2m4Repaired) && m && distance(m->position, v.comms) <= 10.0f) {
                once(kC2m4Ss5, "C2M4: Play SS5 dialogue");  // 0x573230
                say(host, 4);
                signal(host, kSignalC2m4Icon, {1, 0});
            }
            if (!(bits_ & kC2m4Ss6a) && (bits_ & kC2m4InComms) && timer_ > 60.0f) {
                once(kC2m4Ss6a, "C2M4: Play SS6a dialogue");  // 0x573214
                say(host, 5);
                wave(host, 2);
            }
            if (!(bits_ & kC2m4Talking) && !(bits_ & kC2m4Ss6b) && (bits_ & kC2m4Ss6a) && timer_ > 5.0f) {
                once(kC2m4Ss6b, "C2M4: Play SS6b dialogue");  // 0x5731cc
                say(host, 6);
            }
            // obj_120_toggle_20000_4ca4e0: in der Station (x < 714) ist Munroe nicht wählbar.
            if (m && (bits_ & kC2m4InComms) && !(bits_ & kC2m4CommsDone)) {
                if (m->position.x < 714.0f)
                    m->flags |= game::units::UnitNoSelect;
                else
                    m->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect);
            }
            return;
        }
        case 5:
            if (!(bits_ & kC2m4FirstFarm) && timer_ > 20.0f) {
                once(kC2m4FirstFarm, "C2M4: First settlers dropship start");  // 0x573188
                Farm& f = farms_[2];
                f.flags |= kFarmEnabled;
                f.state = 0;
                farm_event(host, 2, kFarmBeacon);
                farm_event(host, 2, kFarmShipStart);
                ++beacons_;
                signal(host, kSignalC2m4Icon, {4, 1});
            }
            return;
        case 6:
            if (!(bits_ & kC2m4Wave3) && beacons_ == kFarms && timer_ > 5.0f) {
                once(kC2m4Wave3, "C2M4: Trigger 3rd wave bug holes");  // 0x57312c
                wave(host, 3);
            }
            if (!(bits_ & kC2m4Ss9) && (bits_ & kC2m4Wave3) && timer_ > 20.0f) {
                once(kC2m4Ss9, "C2M4: Play SS9 dialogue");  // 0x573150
                say(host, 8);
            }
            if (!(bits_ & kC2m4Talking) && !(bits_ & kC2m4Ss9b) && (bits_ & kC2m4Ss9) && timer_ > 5.0f) {
                once(kC2m4Ss9b, "C2M4: Play SS9B dialogue");  // 0x5731b0
                say(host, 9);
            }
            return;
        case 7:
        case 9:
            if (!(bits_ & kC2m4FarmRetrieval) && std::none_of(farms_.begin(), farms_.end(), [](const Farm& f) {
                    return (f.flags & kFarmEnabled) != 0;
                })) {
                bits_ |= kC2m4FarmRetrieval;
                host.log("C2M4: Farm retrieval start");  // 0x57316c
                for (int i = 0; i < kFarms; ++i)
                    if (farms_[static_cast<size_t>(i)].count != 0) init_farm(host, i, true);
            }
            if (visits_ != 0) {
                complaint_ += seconds;
                if (!(bits_ & kC2m4Talking) && complaint_ > 45.0f) {
                    host.log("C2M4: Play Munroe complaint");  // 0x57310c
                    host.play_effect(0xed + complaints_);
                    complaints_ = (complaints_ + 1) % 3;
                    complaint_ = 0.0f;
                }
            }
            if (!(bits_ & kC2m4Out) && (bits_ & kC2m4Boat) && team_in_field(host) == 0) {
                once(kC2m4Out, "C2M4: Play retrieval out");  // 0x573048
                start(host, kC2m4SeqRetOut);
                host.log("C2M4: Play victory music");  // 0x57302c
                host.play_music(v.victory_music);
            }
            if (!(bits_ & kC2m4Done) && (bits_ & kC2m4Out) && timer_ > 7.0f) {
                once(kC2m4Done, "C2M4: Mission completed");  // 0x573064
                state_ = 10;
                win(host);
            }
            return;
        default:
            return;
    }
}

// ---------------------------------------------------------------- Ereignisse

void C2m4Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!human_mobile(unit)) return;
    if (is(note, "SS3")) {
        if (state_ != 3 || (bits_ & kC2m4Repairing) || !c2m_engineer(unit) || !unit.has(game::units::UnitStrikeTeam))
            return;
        engineer_ = unit.id;
        bits_ |= kC2m4Repairing;
        host.log("C2M4: Start Hydro-generator repairs");  // 0x5732a8
        halt(host, unit.id);
        unit.flags |= kBusy;
        signal(host, kSignalC2m4Repair, {0, 1, unit.id});
        signal(host, kSignalC2m4Icon, {0, 0});
        timer_ = 0.0f;
        return;
    }
    // c2m4_camera_comment_4ca150: ein Kameramann an "cam1" bis "cam9", je Ort einmal.
    if (unit.type != static_cast<TypeId>(c2m4_values().cameraman_type) || note.size() != 4 ||
        !is(note.substr(0, 3), "cam"))
        return;
    const int n = note[3] - '1';
    if (n < 0 || n > 8 || (cameras_seen_ & (1u << n))) return;
    cameras_seen_ |= 1u << n;
    if (bits_ & kC2m4Talking) return;
    host.play_effect(0xe6 + comments_);
    comments_ = (comments_ + 1) % 4;
}

void C2m4Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m4Values& v = c2m4_values();
    if (e.a == kBugholeType) {
        logf(host, "C2M4: Bug hole destroyed wave=%u", e.unit);  // 0x572dd4
        if (unit && is(unit->label, v.airstrip_note)) {
            host.log("C2M4: Air-strip bug hole destroyed");  // 0x572db0
            bits_ |= kC2m4Airstrip;
            timer_ = 0.0f;
        }
        return;
    }
    if (!unit || unit->side != Side::Human) return;
    logf(host, "C2M4: Terran unit killed UnitID=%u", e.unit);  // 0x572e44
    if (e.unit == munroe_) {
        host.log("C2M4: Munroe killed");  // 0x572e2c
        state_ = 10;
        lose(host, v.failure_munroe, "Mission failed - Munroe killed");
        return;
    }
    if (std::find(cameramen_.begin(), cameramen_.end(), e.unit) != cameramen_.end()) {
        host.log("C2M4: Camera man killed");  // 0x572e10
        if (!(bits_ & kC2m4Talking)) {
            host.play_effect(0xea + death_comments_);
            death_comments_ = (death_comments_ + 1) % 4;
        }
        if (++cameramen_dead_ == static_cast<int>(cameramen_.size())) {
            host.log("C2M4: Hide all camera icons");  // 0x573a80
            signal(host, kSignalC2m4Icon, {8, 0});
        }
        return;
    }
    for (int i = 0; i < kFarms; ++i) {
        Farm& f = farms_[static_cast<size_t>(i)];
        const auto it = std::find(f.settlers.begin(), f.settlers.end(), e.unit);
        if (it == f.settlers.end()) continue;
        logf(host, "C2M4: Settler killed for farm %d", i + 1);  // 0x573888
        *it = kNoUnit;
        // ORIGINAL: Nur die Zahl der Siedler sinkt (c2m4_settler_killed_4c91b0), die Zähler nicht; stirbt einer im Haus
        // oder im Schiff, werden die Bedingungen "== Zahl" bzw. "== 0" nie wahr. ABWEICHUNG: ">=" statt "==", und wer
        // noch nicht losgeschickt war, zählt auch in den Zählern nicht mehr.
        if (static_cast<int>(it - f.settlers.begin()) > f.next) {
            int& waiting = f.state >= 2 ? f.inside : f.pending;
            if (waiting > 0) --waiting;
        }
        if (--f.count == 0) logf(host, "C2M4: All settlers killed for farm %d", i + 1);  // 0x573860
        return;
    }
    if (!c2m_engineer(*unit)) return;
    host.log("C2M4: Engineer killed");  // 0x572df8
    if (bits_ & kC2m4Repaired) return;
    bool left = false;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.side == Side::Human && c2m_engineer(u)) left = true;
    });
    if (left) return;
    state_ = 10;
    lose(host, v.failure_engineers, "Mission failed - engineers killed");
}

void C2m4Script::on_dialogue_end(ScriptHost& host, int number) {
    log_dialogue_end(host, number);
    switch (number) {
        case 0:
            host.log("C2M4: End dialog C2M4_Dialogue_SS1 (bugs clear)");  // 0x572b24
            zone(host, RetrievalAction::Activate, "MDoor");
            state_ = 2;
            show(host, 2);
            break;
        case 1:
            host.log("C2M4: End dialog C2M4_Dialogue_SS2 (Munroe greeting)");  // 0x572aec
            signal(host, kSignalC2m4Icon, {0, 1});
            host.log("C2M4: Show all camera icons");  // 0x573a60
            signal(host, kSignalC2m4Icon, {8, 1});
            state_ = 3;
            show(host, 3);
            break;
        case 2:
            host.log("C2M4: End dialog C2M4_Dialogue_SS3 (Munroe go to comms)");  // 0x572ab0
            signal(host, kSignalC2m4Icon, {1, 1});
            state_ = 4;
            show(host, 4);
            break;
        case 3:
            host.log("C2M4: End dialog C2M4_Dialogue_SS4 (Increased bug action (1st wave bug-holes))");
            break;
        case 4:
            host.log("C2M4: End dialog C2M4_Dialogue_SS5 (Munroe to enter comms)");  // 0x572a24
            if (!(bits_ & kC2m4InComms) && (bits_ & kC2m4Ss5)) {
                bits_ |= kC2m4InComms;
                host.log("C2M4: Munroe enters Comms station (SS5)");  // 0x5731e8
                start(host, kC2m4SeqSs5, munroe_);
                timer_ = 0.0f;
            }
            break;
        case 5:
            host.log("C2M4: End dialog C2M4_Dialogue_SS6A (Settlers are coming (2nd wave bug-holes))");  // 0x5729d4
            break;
        case 6:
            host.log("C2M4: End dialog C2M4_Dialogue_SS6B (Munroe apology)");  // 0x57299c
            signal(host, kSignalC2m4Icon, {4, 1});
            state_ = 5;
            show(host, 5);
            timer_ = 0.0f;
            break;
        case 7: {
            host.log("C2M4: End dialog C2M4_Dialogue_SS8 (Munroe greets settlers)");  // 0x57295c
            signal(host, kSignalC2m4Camera, {0, 0, munroe_});
            Farm& first = farms_[2];
            first.flags |= kFarmGreeted;
            first.pending = first.count;
            first.next = -1;
            for (int i = 0; i < kFarms; ++i) {
                if (i == 2) continue;
                logf(host, "C2M4: Enabling farm %d", i + 1);  // 0x572944
                farms_[static_cast<size_t>(i)].flags |= kFarmEnabled;
                signal(host, kSignalC2m4Icon, {2 + i, 1});
            }
            state_ = 6;
            show_farms(host);
            timer_ = 0.0f;
            break;
        }
        case 8:
            host.log("C2M4: End dialog C2M4_Dialogue_SS9 (Barrie clears for retrieval)");  // 0x572900
            if (!(bits_ & kC2m4Cleared)) {
                bits_ |= kC2m4Cleared;
                host.log("C2M4: Cleared for retrieval");  // 0x5730a0
                zone(host, RetrievalAction::Activate, "RDoor");
            }
            timer_ = 0.0f;
            break;
        case 9:
            host.log("C2M4: End dialog C2M4_Dialogue_SS9B (Munroe demands retrieval)");  // 0x5728c0
            state_ = 7;
            show(host, 7);
            break;
        default:
            break;
    }
    bits_ |= kC2m4DialogueDone;
    quiet_ = 0.0f;
}

// 0x92c im Zustand 2 und 0xc1c. ABWEICHUNG: Die Engine meldet nur die erste Landung (13.27 c); Munroe und die
// Kameraleute erscheinen mit dem Ende der Sequenz ihres Schiffs.
void C2m4Script::bring_crew(ScriptHost& host) {
    host.log("C2M4: Dropship disembark");  // 0x572d58
    zone(host, RetrievalAction::Unlock, "MDoor");
    host.log("C2M4: Enable camera crew");  // 0x5734d8
    for (const UnitId id : {munroe_, cameramen_[0], cameramen_[1], cameramen_[2]})
        if (Unit* u = host.units().find(id))
            u->flags &= ~static_cast<uint32_t>(game::units::UnitHidden | game::units::UnitScripted);
    crew_here_ = true;
    host.log("C2M4: Disembark complete");        // 0x572844
    host.log("C2M4: Munroe dropship finished");  // 0x572c28
    zone(host, RetrievalAction::Deactivate, "MDoor");
}

void C2m4Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC2m4SeqDropShip) {
        bits_ |= kC2m4DropClear;
        host.log("C2M4: Dropship clear");     // 0x573330
        host.log("C2M4: Play battle music");  // 0x573314
        host.play_music(c2m4_values().battle_music);
        host.log("C2M4: Spawn warriors");  // 0x573aa0
        for (int i = 0; i < 2; ++i) bughole(host, 5, {kBugholeSpawn, static_cast<float>(kWarriorType)});
        timer_ = 0.0f;
    } else if (id == kC2m4SeqCrewDrop) {
        bring_crew(host);
    } else if (id == kC2m4SeqSs5) {
        bits_ |= kC2m4CommsDone;
        if (Unit* m = host.units().find(munroe_)) m->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect);
        host.log("C2M4: Play Comms station sound");  // 0x572c08
        host.play_effect(0xf6, node(host, "SS5"));
        show(host, 0);
        timer_ = 0.0f;
    } else if (id == kC2m4SeqRetIn) {
        bits_ |= kC2m4Boat;
        host.log("C2M4: Retrieval boat landed");  // 0x573080
        zone(host, RetrievalAction::Unlock, "RDoor");
        state_ = 9;
        show(host, 9);
        timer_ = 0.0f;
    } else if (id == kC2m4SeqRetOut) {
        host.log("C2M4: Final Retrieval sequence ended.");  // 0x572be0
    } else if (id >= kC2m4SeqFarmIn && id < kC2m4SeqFarmIn + kFarms) {
        const int i = id - kC2m4SeqFarmIn;
        if ((farms_[static_cast<size_t>(i)].flags & kFarmEnabled) &&
            !(farms_[static_cast<size_t>(i)].flags & kFarmLanded))
            farm_event(host, i, kFarmLanded);
    } else if (id >= kC2m4SeqFarmOut) {
        logf(host, "C2M4: Farm %d dropship has left", id - kC2m4SeqFarmOut + 1);  // 0x572b9c
    }
}

void C2m4Script::on_retrieval_called(ScriptHost& host, bool first) {
    host.log("C2M4: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL.");  // 0x572d28
    logf(host, "C2M4:   SGF_C2M4_RETRIEVAL_START %s.", (bits_ & kC2m4Retrieval) ? "set" : "cleared");
    logf(host, "C2M4:   SGF_C2M4_CLEARED_FOR_RETRIEVAL %s.", (bits_ & kC2m4Cleared) ? "set" : "cleared");
    bits_ |= kC2m4Retrieval;
    if (!first) return;
    host.log("C2M4: Start retrieval sequence");  // 0x5730c0
    start(host, kC2m4SeqRetIn);
}

// 0x937: Die Tür vor Munroes Landeplatz ist frei und gesperrt (RetrievalState Locked).
void C2m4Script::on_event(ScriptHost& host, const GameEvent& e) {
    if (e.kind != game::EventKind::RetrievalState || !is(e.text, "MDoor") ||
        e.b != static_cast<int32_t>(RetrievalZoneState::Locked) || state_ != 2 || (bits_ & kC2m4ZoneLocked))
        return;
    host.log("C2M4: RZone locked.");                 // 0x572cbc
    host.log("C2M4: Munroe dropship zone locked.");  // 0x572c98
    bits_ |= kC2m4ZoneLocked;
    zone(host, RetrievalAction::Deactivate, "MDoor");
}

std::string C2m4Script::state_lines() const {
    char buf[160];
    std::snprintf(buf, sizeof buf,
                  "c2m4_zustand: %d\nc2m4_bits: 0x%08x\nc2m4_zeit: %.1f\nc2m4_baken: %d\nc2m4_höfe:", state_, bits_,
                  static_cast<double>(timer_), beacons_);
    std::string out = buf;
    for (const Farm& f : farms_)
        out += " " + std::to_string(f.state) + ":" + std::to_string(f.inside) + "/" + std::to_string(f.count);
    return out + "\n";
}

std::unique_ptr<MissionScript> make_c2m4() {
    return std::make_unique<C2m4Script>();
}

}  // namespace restta::mission::scripts
