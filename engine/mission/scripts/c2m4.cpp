// Missionsskript C2M4 (Paket w9-skripte-c2). Zielkette und Marken im Kopf von c2m4.h.
//
// Nachrichten des Handlers entry_12_message_4c52f0: 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten (SS3, camN, HPadN),
// 0x915 Landung, 0x918 Wanzenloch, 0x919 Leutnant tot (Missionssteuerung), 0x91a Terraner tot, 0x927 Terraner wach,
// 0x928 Ruf, 0x92c Ausstieg, 0x937 Tür gesperrt, 0xc13 Sequenz zu Ende, 0xc1c Ausstieg fertig, 0x1413 Ton zu Ende (nur
// Töne und Schirm), 0x1717 Dialog. Ohne Gegenstück: 0x939 (Wiederbelebung nach dem Tod des Leutnants).
// The farms (settlers, ships, domes, beacons) are in c2m4_farms.cpp.
#include "mission/scripts/c2m4.h"

#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/scripts.h"

#include <algorithm>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::TypeId;

constexpr float kWakeRadius = 10.0f;  // 0x41c (0xc0000): geweckt von der eigenen Seite höchstens 10 m daneben
constexpr int kWarriorType = 0x1a;    // c2m4_spawn_warriors_4ca2d0
constexpr int kBugholeType = 0x22;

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
    for (int i = 0; i < kFarms; ++i) init_farm(host, i, FarmInit::Arrival);
    start(host, kC2m4SeqDropShip);
    state_ = 1;
    show(host, 1);
}

// je Bild

void C2m4Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    timer_ = float32(timer_ + dt);
    if (bits_ & kC2m4DialogueDone) {
        quiet_ += dt;
        if (quiet_ > 2.0f) {
            host.log("C2M4: Dialog timer cleared");  // 0x572ec8
            quiet_ = 0.0f;
            bits_ &= ~(kC2m4Talking | kC2m4DialogueDone);
        }
    }
    update(host, dt);
    for (int i = 0; i < kFarms; ++i) farm_frame(host, i, dt);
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
    timer_ = 0.0;
}

void C2m4Script::once(ScriptHost& host, uint32_t b, const char* line) {
    bits_ |= b;
    host.log(line);
    timer_ = 0.0;
}

// c2m4_update_4c6760.
void C2m4Script::update(ScriptHost& host, double seconds) {
    switch (state_) {
        case 0:
            begin(host);
            break;
        case 1:
            update_landing(host);
            break;
        case 2:
            update_crew(host);
            break;
        case 3:
            update_repair(host);
            break;
        case 4:
            update_comms(host);
            break;
        case 5:
            update_first_farm(host);
            break;
        case 6:
            update_wave3(host);
            break;
        case 7:
        case 9:
            update_retrieval(host, seconds);
            break;
        default:
            break;
    }
}

void C2m4Script::update_landing(ScriptHost& host) {
    if ((bits_ & kC2m4Ss1) || !(bits_ & kC2m4Airstrip) || !(bits_ & kC2m4DropClear) || timer_ <= 5.0f) return;
    bool bugs = false;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.kind == UnitKind::Bug && distance(u.position, drop_) <= 40.0f) bugs = true;
    });
    if (bugs) return;
    once(host, kC2m4Ss1, "C2M4: Play SS1 dialogue");  // 0x573348
    say(host, 0);
}

void C2m4Script::update_crew(ScriptHost& host) {
    if (!(bits_ & kC2m4MunroeShip) && (bits_ & kC2m4ZoneLocked) && timer_ > 30.0f) {
        once(host, kC2m4MunroeShip, "C2M4: Play Munroe dropship sequence");  // 0x573364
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
}

void C2m4Script::update_repair(ScriptHost& host) {
    if (!(bits_ & kC2m4Repaired) && (bits_ & kC2m4Repairing) && timer_ > 10.0f) {
        once(host, kC2m4Repaired, "C2M4: Hydro-generator Repairs complete");  // 0x5732d0
        if (Unit* u = host.units().find(engineer_)) {
            u->flags &= ~(kBusy | game::units::UnitPassable);  // 0x4c6df5
            host.play_effect(0x192, u->position);
        }
        signal(host, kSignalC2m4Repair, {.a = 0, .b = 0, .unit = engineer_});
        engineer_ = kNoUnit;
    }
    if (!(bits_ & kC2m4Ss3) && (bits_ & kC2m4Repaired) && timer_ > 8.0f) {
        once(host, kC2m4Ss3, "C2M4: Play SS3 dialogue");  // 0x57324c
        say(host, 2);
    }
}

void C2m4Script::update_comms(ScriptHost& host) {
    // ORIGINAL: Maske 0xc00 (Bit 0x800 setzt niemand).
    if (!(bits_ & kC2m4Water) && (bits_ & kC2m4Repaired) && timer_ > 4.0f) {
        bits_ |= kC2m4Water;
        host.log("C2M4: Start Hydro-generator water");  // 0x573284
        signal(host, kSignalC2m4Water, {.a = 1});
    }
    if (!(bits_ & kC2m4Ss4) && timer_ > 20.0f) {
        once(host, kC2m4Ss4, "C2M4: Play SS4 dialogue");  // 0x573268
        say(host, 3);
        wave(host, 1);
    }
    Unit* m = host.units().find(munroe_);
    if (!(bits_ & kC2m4Ss5) && (bits_ & kC2m4Repaired) && m && distance(m->position, c2m4_values().comms) <= 10.0f) {
        once(host, kC2m4Ss5, "C2M4: Play SS5 dialogue");  // 0x573230
        say(host, 4);
        signal(host, kSignalC2m4Icon, {.a = 1, .b = 0});
    }
    if (!(bits_ & kC2m4Ss6a) && (bits_ & kC2m4InComms) && timer_ > 60.0f) {
        once(host, kC2m4Ss6a, "C2M4: Play SS6a dialogue");  // 0x573214
        say(host, 5);
        wave(host, 2);
    }
    if (!(bits_ & kC2m4Talking) && !(bits_ & kC2m4Ss6b) && (bits_ & kC2m4Ss6a) && timer_ > 5.0f) {
        once(host, kC2m4Ss6b, "C2M4: Play SS6b dialogue");  // 0x5731cc
        say(host, 6);
    }
    // obj_120_toggle_20000_4ca4e0: in der Station (x < 714) ist Munroe nicht wählbar.
    if (m && (bits_ & kC2m4InComms) && !(bits_ & kC2m4CommsDone)) {
        if (m->position.x < 714.0f)
            m->flags |= game::units::UnitNoSelect;
        else
            m->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect);
    }
}

void C2m4Script::update_first_farm(ScriptHost& host) {
    if (!(bits_ & kC2m4FirstFarm) && timer_ > 20.0f) {
        once(host, kC2m4FirstFarm, "C2M4: First settlers dropship start");  // 0x573188
        Farm& f = farms_[2];
        f.flags |= kFarmEnabled;
        f.state = 0;
        farm_event(host, 2, kFarmBeacon);
        farm_event(host, 2, kFarmShipStart);
        ++beacons_;
        signal(host, kSignalC2m4Icon, {.a = 4, .b = 1});
    }
}

void C2m4Script::update_wave3(ScriptHost& host) {
    if (!(bits_ & kC2m4Wave3) && beacons_ == kFarms && timer_ > 5.0f) {
        once(host, kC2m4Wave3, "C2M4: Trigger 3rd wave bug holes");  // 0x57312c
        wave(host, 3);
    }
    if (!(bits_ & kC2m4Ss9) && (bits_ & kC2m4Wave3) && timer_ > 20.0f) {
        once(host, kC2m4Ss9, "C2M4: Play SS9 dialogue");  // 0x573150
        say(host, 8);
    }
    if (!(bits_ & kC2m4Talking) && !(bits_ & kC2m4Ss9b) && (bits_ & kC2m4Ss9) && timer_ > 5.0f) {
        once(host, kC2m4Ss9b, "C2M4: Play SS9B dialogue");  // 0x5731b0
        say(host, 9);
    }
}

void C2m4Script::update_retrieval(ScriptHost& host, double seconds) {
    if (!(bits_ & kC2m4FarmRetrieval) &&
        std::none_of(farms_.begin(), farms_.end(), [](const Farm& f) { return (f.flags & kFarmEnabled) != 0; }))
        start_farm_retrieval(host);
    if (visits_ != 0) munroe_complaint(host, seconds);
    if (!(bits_ & kC2m4Out) && (bits_ & kC2m4Boat) && team_in_field(host) == 0) {
        once(host, kC2m4Out, "C2M4: Play retrieval out");  // 0x573048
        start(host, kC2m4SeqRetOut);
        host.log("C2M4: Play victory music");  // 0x57302c
        host.play_music(c2m4_values().victory_music);
    }
    if (!(bits_ & kC2m4Done) && (bits_ & kC2m4Out) && timer_ > 7.0f) {
        once(host, kC2m4Done, "C2M4: Mission completed");  // 0x573064
        state_ = 10;
        win(host);
    }
}

void C2m4Script::start_farm_retrieval(ScriptHost& host) {
    bits_ |= kC2m4FarmRetrieval;
    host.log("C2M4: Farm retrieval start");  // 0x57316c
    for (int i = 0; i < kFarms; ++i)
        if (farms_[static_cast<size_t>(i)].count != 0) init_farm(host, i, FarmInit::Retrieval);
}

void C2m4Script::munroe_complaint(ScriptHost& host, double seconds) {
    complaint_ += static_cast<float>(seconds);
    if (!(bits_ & kC2m4Talking) && complaint_ > 45.0f) {
        host.log("C2M4: Play Munroe complaint");  // 0x57310c
        host.play_effect(0xed + complaints_);
        complaints_ = (complaints_ + 1) % 3;
        complaint_ = 0.0f;
    }
}

// Ereignisse

void C2m4Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!human_mobile(unit)) return;
    if (is(note, "SS3")) {
        if (state_ != 3 || (bits_ & kC2m4Repairing) || !c2m_engineer(unit) || !unit.has(game::units::UnitStrikeTeam))
            return;
        engineer_ = unit.id;
        bits_ |= kC2m4Repairing;
        host.log("C2M4: Start Hydro-generator repairs");  // 0x5732a8
        halt(host, unit.id);
        unit.flags |= kBusy | game::units::UnitPassable;  // 0x4c6e81
        signal(host, kSignalC2m4Repair, {.a = 0, .b = 1, .unit = unit.id});
        signal(host, kSignalC2m4Icon, {.a = 0, .b = 0});
        timer_ = 0.0;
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
        hole_killed(host, e, unit);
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
        cameraman_killed(host);
        return;
    }
    if (settler_killed(host, e.unit)) return;
    engineer_killed(host, *unit);
}

void C2m4Script::hole_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    logf(host, "C2M4: Bug hole destroyed wave=%u", e.unit);  // 0x572dd4
    if (unit && is(unit->label, c2m4_values().airstrip_note)) {
        host.log("C2M4: Air-strip bug hole destroyed");  // 0x572db0
        bits_ |= kC2m4Airstrip;
        timer_ = 0.0;
    }
}

void C2m4Script::cameraman_killed(ScriptHost& host) {
    host.log("C2M4: Camera man killed");  // 0x572e10
    if (!(bits_ & kC2m4Talking)) {
        host.play_effect(0xea + death_comments_);
        death_comments_ = (death_comments_ + 1) % 4;
    }
    if (++cameramen_dead_ == static_cast<int>(cameramen_.size())) {
        host.log("C2M4: Hide all camera icons");  // 0x573a80
        signal(host, kSignalC2m4Icon, {.a = 8, .b = 0});
    }
}

void C2m4Script::engineer_killed(ScriptHost& host, const Unit& unit) {
    if (!c2m_engineer(unit)) return;
    host.log("C2M4: Engineer killed");  // 0x572df8
    if (bits_ & kC2m4Repaired) return;
    bool left = false;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.side == Side::Human && c2m_engineer(u)) left = true;
    });
    if (left) return;
    state_ = 10;
    lose(host, c2m4_values().failure_engineers, "Mission failed - engineers killed");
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
            signal(host, kSignalC2m4Icon, {.a = 0, .b = 1});
            host.log("C2M4: Show all camera icons");  // 0x573a60
            signal(host, kSignalC2m4Icon, {.a = 8, .b = 1});
            state_ = 3;
            show(host, 3);
            break;
        case 2:
            host.log("C2M4: End dialog C2M4_Dialogue_SS3 (Munroe go to comms)");  // 0x572ab0
            signal(host, kSignalC2m4Icon, {.a = 1, .b = 1});
            state_ = 4;
            show(host, 4);
            break;
        case 3:
            host.log("C2M4: End dialog C2M4_Dialogue_SS4 (Increased bug action (1st wave bug-holes))");
            break;
        case 4:
            host.log("C2M4: End dialog C2M4_Dialogue_SS5 (Munroe to enter comms)");  // 0x572a24
            if (!(bits_ & kC2m4InComms) && (bits_ & kC2m4Ss5)) enter_comms(host);
            break;
        case 5:
            host.log("C2M4: End dialog C2M4_Dialogue_SS6A (Settlers are coming (2nd wave bug-holes))");  // 0x5729d4
            break;
        case 6:
            host.log("C2M4: End dialog C2M4_Dialogue_SS6B (Munroe apology)");  // 0x57299c
            signal(host, kSignalC2m4Icon, {.a = 4, .b = 1});
            signal(host, kSignalC2m4Icon, {.a = 9, .b = 1});  // tactical map mark at HPad3e (+0x100)
            state_ = 5;
            show(host, 5);
            timer_ = 0.0;
            break;
        case 7:
            host.log("C2M4: End dialog C2M4_Dialogue_SS8 (Munroe greets settlers)");  // 0x57295c
            greet_settlers(host);
            break;
        case 8:
            host.log("C2M4: End dialog C2M4_Dialogue_SS9 (Barrie clears for retrieval)");  // 0x572900
            if (!(bits_ & kC2m4Cleared)) clear_for_retrieval(host);
            timer_ = 0.0;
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

void C2m4Script::enter_comms(ScriptHost& host) {
    bits_ |= kC2m4InComms;
    host.log("C2M4: Munroe enters Comms station (SS5)");  // 0x5731e8
    start(host, kC2m4SeqSs5, munroe_);
    timer_ = 0.0;
}

void C2m4Script::clear_for_retrieval(ScriptHost& host) {
    bits_ |= kC2m4Cleared;
    host.log("C2M4: Cleared for retrieval");  // 0x5730a0
    zone(host, RetrievalAction::Activate, "RDoor");
}

// End of SS8: Munroe has received the settlers of farm 3, the other farms are enabled.
void C2m4Script::greet_settlers(ScriptHost& host) {
    signal(host, kSignalC2m4Camera, {.a = 0, .b = 0, .unit = munroe_});
    Farm& first = farms_[2];
    first.flags |= kFarmGreeted;
    first.pending = first.count;
    first.next = -1;
    for (int i = 0; i < kFarms; ++i) {
        if (i == 2) continue;
        logf(host, "C2M4: Enabling farm %d", i + 1);  // 0x572944
        farms_[static_cast<size_t>(i)].flags |= kFarmEnabled;
        signal(host, kSignalC2m4Icon, {.a = 2 + i, .b = 1});
    }
    state_ = 6;
    show_farms(host);
    timer_ = 0.0;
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
        timer_ = 0.0;
    } else if (id == kC2m4SeqCrewDrop) {
        bring_crew(host);
    } else if (id == kC2m4SeqSs5) {
        bits_ |= kC2m4CommsDone;
        if (Unit* m = host.units().find(munroe_)) m->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect);
        host.log("C2M4: Play Comms station sound");  // 0x572c08
        host.play_effect(0xf6, node(host, "SS5"));
        show(host, 0);
        timer_ = 0.0;
    } else if (id == kC2m4SeqRetIn) {
        bits_ |= kC2m4Boat;
        host.log("C2M4: Retrieval boat landed");  // 0x573080
        zone(host, RetrievalAction::Unlock, "RDoor");
        state_ = 9;
        show(host, 9);
        timer_ = 0.0;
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
                  timer_, beacons_);
    std::string out = buf;
    for (const Farm& f : farms_)
        out += " " + std::to_string(f.state) + ":" + std::to_string(f.inside) + "/" + std::to_string(f.count);
    return out + "\n";
}

std::unique_ptr<MissionScript> make_c2m4() {
    return std::make_unique<C2m4Script>();
}

}  // namespace restta::mission::scripts
