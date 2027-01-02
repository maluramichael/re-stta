// Mission script C2M4: the six farms (settlers, ships, domes, beacons); the flow of a farm is in the head of c2m4.h.
// Höfe c2m4_farm_update_4c7f90 und c2m4_farm_event_4c83f0.
// ABWEICHUNG: Baken, Hausknoten und Landeplätze prüft das Skript über den Abstand (Knotenradius); das Original schaltet
// dafür das Auslöserbit der Knoten (c2m4_farm_beacon_toggle_4c89a0, c2m4_farm_trigger_toggle_4c8930).
#include "mission/scripts/c2m4.h"

#include "nav/nav_mesh.h"

#include <algorithm>

namespace restta::mission::scripts {

namespace {

constexpr float kNodeRadius = 5.0f;  // ohne Wegnetz bzw. Knoten ohne Radius

float node_radius(ScriptHost& host, std::string_view note) {
    if (const nav::NavMesh* mesh = host.nav()) {
        const nav::NodeIndex n = mesh->find_by_note(note);
        if (n != nav::kNoIndex && mesh->node(n).radius > 0.0f) return mesh->node(n).radius;
    }
    return kNodeRadius;
}

// The farm event bit is not set yet, its precondition after is, and the farm timer is past s.
bool due(const C2m4Script::Farm& f, uint32_t bit, uint32_t after, float s) {
    return !(f.flags & bit) && (f.flags & after) && f.timer > s;
}

// Der erste Siedler nach 2 s, jeder weitere nach 1 s.
bool gap(const C2m4Script::Farm& f, int counter) {
    return f.timer > (counter == f.count ? 2.0f : 1.0f);
}

}  // namespace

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

void C2m4Script::init_farm(ScriptHost& host, int i, FarmInit init) {
    Farm& f = farms_[static_cast<size_t>(i)];
    const bool retrieval = init == FarmInit::Retrieval;
    logf(host, "C2M4: Initialising farm %d%s", i + 1, retrieval ? " for retrieval" : "");  // 0x573628
    if (retrieval) {
        f.flags = (f.flags & kFarmDome) | kFarmEnabled;
        f.state = 3;
        f.inside = f.count;
        f.pending = 0;
        signal(host, kSignalC2m4Icon, {.a = 2 + i, .b = 1});
        logf(host, "C2M4: Farm %d beacon %s", i + 1, "enabled");  // 0x5737cc
    } else {
        f = Farm{};
        create_settlers(host, i);
        f.pending = f.count;
    }
    f.timer = 0.0;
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
            signal(host, kSignalC2m4Icon, {.a = 2 + i, .b = 0});
            if (f.state == 3) f.state = 2;
            break;
        case kFarmShipStart:
            logf(host, "C2M4: Farm %d dropship start", i + 1);  // 0x57372c
            logf(host, "C2M4: Play SSFarmIn %d", i + 1);        // 0x573798
            start(host, kC2m4SeqFarmIn + i);
            signal(host, kSignalC2m4Ship,
                   {.a = i, .b = 1, .pos = pad, .value = c2m4_values().ship_yaw[static_cast<size_t>(i)]});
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
            signal(host, kSignalC2m4Ship,
                   {.a = i, .b = 0, .pos = pad, .value = c2m4_values().ship_yaw[static_cast<size_t>(i)]});
            break;
        case kFarmSs8:
            host.log("C2M4: Play SS8 dialogue");  // 0x5736ec
            say(host, 7);
            signal(host, kSignalC2m4Camera, {.a = 0, .b = 1, .unit = munroe_, .value = 30.0f});
            break;
        case kFarmDomeUp:
            logf(host, "C2M4: Farm %d activates dome", i + 1);  // 0x57368c
            f.flags |= kFarmDome;
            signal(host, kSignalC2m4Dome, {.a = i, .b = 1, .pos = c2m4_values().domes[static_cast<size_t>(i)]});
            break;
        case kFarmDomeDown:
            logf(host, "C2M4: Farm %d deactivates dome", i + 1);  // 0x5736ac
            f.dome_down = kC2m4DomeDownSeconds;
            break;
        default:
            break;
    }
    f.timer = 0.0;
}

void C2m4Script::release(ScriptHost& host, Farm& f, Walk walk, int& counter) {
    if (f.count == 0) return;
    for (int k = f.next + 1; k < kSettlers; ++k) {
        Unit* u = host.units().find(f.settlers[static_cast<size_t>(k)]);
        if (!u || !u->alive()) continue;
        f.next = k;
        --counter;
        u->flags &=
            ~static_cast<uint32_t>(game::units::UnitHidden | game::units::UnitScripted | game::units::UnitInvulnerable);
        if (walk.passable) u->flags |= game::units::UnitPassable;
        if (walk.from) u->place(*walk.from, u->yaw);
        move(host, u->id, walk.to);
        return;
    }
}

void C2m4Script::farm_update(ScriptHost& host, int i, double seconds) {
    Farm& f = farms_[static_cast<size_t>(i)];
    f.timer = float32(f.timer + seconds);
    switch (f.state) {
        case 0:  // Hof 3: Munroe empfängt die Siedler
            farm_reception(host, i);
            break;
        case 1:  // Siedler kommen
        case 2:  // Abholung
            farm_ship(host, i);
            if (f.state != 1) {
                farm_pickup(host, i);
                return;
            }
            farm_unload(host, i);
            break;
        case 4:
            logf(host, "C2M4: Farm %d disabled", i + 1);  // 0x573674
            f.flags &= ~kFarmEnabled;
            return;
        default:
            return;  // 3: wartet auf die Bake (nur Schreie, Ton)
    }
    farm_settled(host, i);
}

void C2m4Script::farm_reception(ScriptHost& host, int i) {
    Farm& f = farms_[static_cast<size_t>(i)];
    const vec3 house = node(host, kC2m4HouseNodes[static_cast<size_t>(i)]);
    const vec3 pad = node(host, kC2m4PadNodes[static_cast<size_t>(i)]);
    const Unit* m = host.units().find(munroe_);
    if (!(f.flags & kFarmMetMunroe) && (f.flags & kFarmLanded) && m &&
        distance(m->position, node(host, kC2m4BeaconNodes[static_cast<size_t>(i)])) <= 20.0f) {
        signal(host, kSignalC2m4Icon, {.a = 2 + i, .b = 0});
        farm_event(host, i, kFarmDoor);
        f.flags |= kFarmMetMunroe;
    }
    if (!(f.flags & kFarmGreeted) && f.pending > 0 && (f.flags & kFarmDoor) && gap(f, f.pending)) {
        const float dx = static_cast<float>(host.rng().next() % 5 - 2);
        const float dy = static_cast<float>(host.rng().next() % 5 - 2);
        const vec3 near = m ? vec3{m->position.x + dx, m->position.y + dy, m->position.z} : pad;
        release(host, f, {.to = near, .from = &pad, .passable = true}, f.pending);
        f.timer = 0.0;
    }
    if (!(f.flags & kFarmSs8) && f.pending == 0 && f.timer > 2.0f) farm_event(host, i, kFarmSs8);
    if (f.pending > 0 && (f.flags & kFarmGreeted) && f.timer > 1.0f) {
        release(host, f, {house, nullptr}, f.pending);
        f.timer = 0.0;
    }
}

void C2m4Script::farm_ship(ScriptHost& host, int i) {
    const Farm& f = farms_[static_cast<size_t>(i)];
    if (due(f, kFarmShipStart, kFarmBeacon, 10.0f)) farm_event(host, i, kFarmShipStart);
    if (due(f, kFarmDoor, kFarmLanded, 2.0f)) farm_event(host, i, kFarmDoor);
}

void C2m4Script::farm_unload(ScriptHost& host, int i) {
    Farm& f = farms_[static_cast<size_t>(i)];
    if (f.pending > 0 && (f.flags & kFarmDoor) && gap(f, f.pending)) {
        const vec3 house = node(host, kC2m4HouseNodes[static_cast<size_t>(i)]);
        const vec3 pad = node(host, kC2m4PadNodes[static_cast<size_t>(i)]);
        release(host, f, {house, &pad}, f.pending);
        f.timer = 0.0;
    }
}

void C2m4Script::farm_pickup(ScriptHost& host, int i) {
    Farm& f = farms_[static_cast<size_t>(i)];
    if (due(f, kFarmDomeDown, kFarmDoor, 2.0f)) farm_event(host, i, kFarmDomeDown);
    if (f.inside > 0 && !(f.flags & kFarmDome) && (f.flags & kFarmDoor) && gap(f, f.inside)) {
        const vec3 house = node(host, kC2m4HouseNodes[static_cast<size_t>(i)]);
        const vec3 pad = node(host, kC2m4PadNodes[static_cast<size_t>(i)]);
        release(host, f, {pad, &house}, f.inside);
        f.timer = 0.0;
    }
    if (!(f.flags & kFarmTakeoff) && f.pending >= f.count && f.timer > 5.0f) {
        farm_event(host, i, kFarmTakeoff);
        f.state = 4;
    }
}

// Zustände 0 und 1: Start des leeren Schiffs, Schirm, wenn alle im Haus sind.
void C2m4Script::farm_settled(ScriptHost& host, int i) {
    Farm& f = farms_[static_cast<size_t>(i)];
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
        if (++counter == f.count) f.timer = 0.0;
        if (to_pad) {
            u->flags |= game::units::UnitHidden;                       // an Bord (vermutet)
            logf(host, "C2M4: Settler for farm %d retrieved", i + 1);  // 0x572e80
            host.status().platoon_medals |= kAwardPlatoonHero;         // 0x4b1650
        } else {
            logf(host, "C2M4: Settler entered farm %d", i + 1);  // 0x572ea8
        }
    }
}

void C2m4Script::farm_frame(ScriptHost& host, int i, float dt) {
    const Farm& f = farms_[static_cast<size_t>(i)];
    if ((f.flags & kFarmEnabled) && !(f.flags & kFarmBeacon)) check_beacon(host, i);
    if (f.flags & kFarmEnabled) {
        farm_update(host, i, dt);
        farm_arrivals(host, i);
    }
    dome_timers(host, i, dt);
}

// Bake: ein Soldat des Strike-Teams am Knoten HPadNe.
void C2m4Script::check_beacon(ScriptHost& host, int i) {
    const std::string_view note = kC2m4BeaconNodes[static_cast<size_t>(i)];
    const vec3 at = node(host, note);
    const float radius = node_radius(host, note);
    bool reached = false;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.has(game::units::UnitStrikeTeam) && !u.has(game::units::UnitHidden) &&
            distance(u.position, at) <= radius)
            reached = true;
    });
    if (!reached) return;
    farm_event(host, i, kFarmBeacon);
    if (state_ == 7) {
        ++visits_;
    } else if (++beacons_ == kFarms) {
        show(host, 0);
        timer_ = 0.0;
    } else if (state_ == 6) {
        show_farms(host);
    }
}

void C2m4Script::dome_timers(ScriptHost& host, int i, float dt) {
    Farm& f = farms_[static_cast<size_t>(i)];
    if (f.dome_down >= 0.0f) {
        f.dome_down -= dt;
        if (f.dome_down < 0.0f) {
            f.flags &= ~kFarmDome;  // Ton 0xf4 zu Ende (clear_entry_by_4c_4c9810)
            signal(host, kSignalC2m4Dome, {.a = i, .b = 0, .pos = c2m4_values().domes[static_cast<size_t>(i)]});
        }
    }
    if ((f.flags & kFarmDome) && (bits_ & kC2m4Wave3)) {
        f.attack += dt;
        if (f.attack > 5.0f) {
            f.attack = 0.0f;
            signal(host, kSignalC2m4DomeAttack, {.a = i, .b = 0, .pos = c2m4_values().domes[static_cast<size_t>(i)]});
        }
    }
}

bool C2m4Script::settler_killed(ScriptHost& host, UnitId id) {
    for (int i = 0; i < kFarms; ++i) {
        Farm& f = farms_[static_cast<size_t>(i)];
        const auto k = std::distance(f.settlers.begin(), std::find(f.settlers.begin(), f.settlers.end(), id));
        if (k == kSettlers) continue;
        logf(host, "C2M4: Settler killed for farm %d", i + 1);  // 0x573888
        f.settlers[static_cast<size_t>(k)] = kNoUnit;
        // ORIGINAL: Nur die Zahl der Siedler sinkt (c2m4_settler_killed_4c91b0), die Zähler nicht; stirbt einer im Haus
        // oder im Schiff, werden die Bedingungen "== Zahl" bzw. "== 0" nie wahr. ABWEICHUNG: ">=" statt "==", und wer
        // noch nicht losgeschickt war, zählt auch in den Zählern nicht mehr.
        if (k > f.next) {
            int& waiting = f.state >= 2 ? f.inside : f.pending;
            if (waiting > 0) --waiting;
        }
        if (--f.count == 0) logf(host, "C2M4: All settlers killed for farm %d", i + 1);  // 0x573860
        return true;
    }
    return false;
}

}  // namespace restta::mission::scripts
