// Missionsskript C3M4 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m4.h.
#include "mission/scripts/c3m4.h"

#include "core/files.h"
#include "game/airstrike.h"
#include "mission/scripts/scripts.h"
#include "mission/wake.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::distance_xy;

constexpr float kArrive = 8.0f;  // ABWEICHUNG, siehe Kopf
constexpr uint32_t kAboard =
    game::units::UnitHidden | game::units::UnitAsleep | game::units::UnitNoSelect | game::units::UnitInvulnerable;

// Begleiter Chengs: Label "ChengDS" (0x578a3c) bzw. "SB16" (0x578a00).
bool escort(const Unit& u) {
    return u.side == Side::Human && (files::iequals(u.label, "ChengDS") || files::iequals(u.label, "SB16"));
}

// Zähler um dt weiter; true, wenn er über limit liegt.
bool elapsed(double& t, float dt, float limit) {
    t = float32(t + dt);
    return t > limit;
}

// Map marks of the story events (list_entry_add_4f9b40): SS5 and SS4 take theirs away, the ramp gets one.
void mark_map(ScriptHost& host, uint32_t bit) {
    if (bit == kC3m4Ss5Said) signal(host, kSignalC3m4Marker, {.a = 0});
    if (bit == kC3m4AtRamp) signal(host, kSignalC3m4Marker, {.a = 1, .b = 1, .pos = kC3m4RampMark});
    if (bit == kC3m4Ss4Said) signal(host, kSignalC3m4Marker, {.a = 1});
}

}  // namespace

// Nachricht 1: Bits 0x8000 (Consort-Nachschub), Rückholzone (0, 0), Sequenzen, Cheng, Begleiter und Plasma-Bugs suchen.
void C3m4Script::on_create(ScriptHost& host) {
    host.log("C3M4: Create");
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    const C3m4Values& v = c3m4_values();
    events_ = kC3m4Respawning;
    host.log("C3M4: Set retrieval zone");
    zone(host, RetrievalAction::Create, kC3m4NodeRZone, 0);
    host.log("C3M4: Play dropship music");
    SpawnRequest r;
    r.type = static_cast<game::units::TypeId>(v.cheng_type);
    r.side = Side::Human;
    r.position = host.node_position(kC3m4NodeRZone).value_or(vec3{});
    r.yaw = 1.5707963f;  // Richtung 0x5781d0 (0, 1, 0)
    r.label = "Cheng";
    r.flags = kAboard;
    cheng_ = host.spawn(r);
    host.log("C3M4: Find Special Units");
    host.units().for_each([&](Unit& u) {
        if (u.side == Side::Computer && static_cast<int>(u.type) == v.plasma_type && u.alive()) ++plasma_;
        if (u.id == cheng_ || !escort(u)) return;
        u.flags |= game::units::UnitAsleep;  // 0x228 mit 0
        // DormantActivity 1 der Datendateien: die Begleiter weckt das Skript, nicht die Nähe des Trupps.
        host.events().push(EventKind::UnitControl, u.id, kNoUnit, kUnitControlDormantActivity, 1);
    });
    host.log("C3M4: Special unit Cheng");
    logf(host, "C3M4: Plasma Bugs = %d", plasma_);
    logf(host, "C3M4: Consorts = %d", consorts(host));
    find_battle_nodes(host);
}

void C3m4Script::on_destroy(ScriptHost& host) {
    host.log("C3M4: Destroy");
}

std::vector<UnitId> C3m4Script::living_consorts(ScriptHost& host) {
    std::vector<UnitId> ids;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && static_cast<int>(u.type) == c3m4_values().consort_type && u.alive())
            ids.push_back(u.id);
    });
    return ids;
}

// c3m4_collect_by_name_4de8c0: bis zu acht Knoten "Battle"; ohne Wegnetz die Mitte der Arena.
void C3m4Script::find_battle_nodes(ScriptHost& host) {
    battle_nodes_.clear();
    if (const nav::NavMesh* mesh = host.nav()) {
        mesh->for_each_by_note(kC3m4NodeBattle, [&](nav::NodeIndex n) {
            battle_nodes_.push_back(mesh->node(n).pos);
            return battle_nodes_.size() < 8;
        });
    }
    if (battle_nodes_.empty()) battle_nodes_.push_back(c3m4_values().arena);
}

vec3 C3m4Script::random_battle_node(ScriptHost& host) const {
    return battle_nodes_[static_cast<size_t>(host.rng().next()) % battle_nodes_.size()];
}

int C3m4Script::fighting_count() const {
    return static_cast<int>(std::count_if(fighting_.begin(), fighting_.end(), [](UnitId id) { return id != kNoUnit; }));
}

// Platz eines Kämpfers in fighting_, mit kNoUnit der erste freie; nullptr, wenn es keinen gibt.
UnitId* C3m4Script::fighting_slot(UnitId id) {
    for (UnitId& slot : fighting_)
        if (slot == id) return &slot;
    return nullptr;
}

// 0x317 (Knoten) und 0x332 mit 1.
void C3m4Script::join_battle(ScriptHost& host, UnitId id, vec3 node) {
    Unit* u = host.units().find(id);
    UnitId* const slot = fighting_slot(kNoUnit);
    if (!u || !slot) return;
    *slot = id;
    u->targets_consorts = true;
    u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
    move(host, id, node);
}

// c3m4_consort_killed_4dea70: Nach dem Tod eines Kämpfers füllt die nächste Welle aus den Zuschauern auf.
void C3m4Script::refill_battle(ScriptHost& host, int left) {
    int wanted = std::min(left, c3m4_values().wave[wave_]) - fighting_count();
    for (const UnitId id : living_consorts(host)) {
        if (wanted <= 0) break;
        if (std::find(fighting_.begin(), fighting_.end(), id) != fighting_.end()) continue;
        join_battle(host, id, random_battle_node(host));
        --wanted;
    }
    wave_ = (wave_ + 1) % c3m4_values().wave.size();
}

// Nachricht 8 im Kampf: neue Knoten (c3m4_update_battle_nodes_4ded30), sonst Abstand zur Mitte
// (send_332_by_distance_4dedd0).
void C3m4Script::run_battle(ScriptHost& host, double seconds) {
    const C3m4Values& v = c3m4_values();
    node_time_ += seconds;
    const bool relocate = v.node_seconds < node_time_;
    if (relocate) node_time_ = 0.0;
    for (const UnitId id : fighting_) {
        Unit* u = host.units().find(id);
        if (!u || !u->alive()) continue;
        if (relocate) {
            move(host, id, random_battle_node(host));
        } else if (v.arena_seconds < node_time_) {
            const vec3 d = u->position - v.arena;
            u->targets_consorts = dot(d, d) <= v.arena_radius_sq;
        }
    }
}

void C3m4Script::disembark_escort(ScriptHost& host) {
    host.log("C3M4: Issue disembark orders");
    signal(host, kSignalC3m4Escort, {.a = 1});
    if (const auto* mesh = host.nav())
        mesh->for_each_by_note("Repair", [&](nav::NodeIndex n) {
            repairs_.push_back({n, kNoUnit});
            return repairs_.size() < 8;  // 0x4de8c0
        });
    host.units().for_each([&](Unit& u) {
        if (!escort(u)) return;
        u.flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        if ((u.type == 0x74 || u.type == 0x75) && files::iequals(u.label, "ChengDS")) assign_repair(u.id);
    });
}

// 0x4df700 takes the first free slot before 0x4df860 frees the old one.
void C3m4Script::assign_repair(UnitId id) {
    for (auto& slot : repairs_) {
        if (slot.engineer != kNoUnit) continue;
        slot.engineer = id;
        return;
    }
}

void C3m4Script::change_repair(ScriptHost& host) {
    if (repairs_.empty()) return;
    const auto start = static_cast<size_t>(host.rng().next()) % repairs_.size();
    for (size_t i = 0; i < repairs_.size(); ++i) {
        auto& slot = repairs_[(start + i) % repairs_.size()];
        if (slot.engineer == kNoUnit) continue;
        if (Unit* u = host.units().find(slot.engineer)) {
            u->flags &= ~game::units::UnitPassable;  // 0x4df9df
            assign_repair(u->id);
        }
        slot.engineer = kNoUnit;
        return;
    }
}

// 0x913: Cheng at SS3 or an engineer at its assigned repair node (0x4dfbe0).
void C3m4Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (is(note, kC3m4NodeSs3) && phase_ == 3 && unit.id == cheng_ && !(events_ & kC3m4Ss3Said))
        event(host, kC3m4Ss3Said);
    if (!is(note, "Repair") || repairs_.empty()) return;
    const auto* mesh = host.nav();
    if (!mesh) return;
    const auto region = mesh->region_at(unit.position);
    if (!region) return;
    for (const auto& slot : repairs_)
        if (slot.engineer == unit.id && slot.node == mesh->region(*region).node)
            unit.flags |= game::units::UnitPassable;  // 0x4df99f
}

void C3m4Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC3m4SeqDropship && !(events_ & kC3m4Clear)) event(host, kC3m4Clear);
    if (id != kC3m4SeqChengDrop) return;
    // 0x92c Ausstieg: Zone offen, Cheng und Begleiter frei (0x228 mit 1), dann 0xc1c und Ende der Sequenz.
    host.log("C3M4: Col Cheng Dropship disembark");
    zone(host, RetrievalAction::Unlock, kC3m4NodeRZone);
    host.log("C3M4: Enable Col Cheng's DropShip");
    if (Unit* c = host.units().find(cheng_)) c->flags &= ~(kAboard & ~static_cast<uint32_t>(game::units::UnitAsleep));
    if (phase_ == 2) {
        host.log("C3M4: Cheng Disembark complete");
        events_ |= kC3m4ChengDown;
        since_ = 0.0f;
    }
    host.log("C3M4: Cheng dropship finished");
    zone(host, RetrievalAction::Deactivate, kC3m4NodeRZone);
}

void C3m4Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::UnitAwake:                                                            // 0x927
            if (Unit* u = host.units().find(e.unit)) u->flags &= ~game::units::UnitPassable;  // 0x4dd4f9
            if (e.unit == cheng_ && !(events_ & kC3m4Ss5Said)) event(host, kC3m4Ss5Said);
            break;
        case EventKind::RetrievalState:  // 0x937
            if (e.b == static_cast<int32_t>(RetrievalZoneState::Locked) && !(events_ & kC3m4ZoneLocked)) {
                host.log("C3M4: Cheng dropship zone locked");
                events_ |= kC3m4ZoneLocked;
            }
            break;
        default:
            break;
    }
}

void C3m4Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit*) {
    const C3m4Values& v = c3m4_values();
    if (cheng_ != kNoUnit && e.unit == cheng_) {
        host.log("C3M4: Cheng killed");
        fail(host, v.cheng_dead_line);
        return;
    }
    if (e.a == v.plasma_type) {
        --plasma_;
        logf(host, "C3M4: Plasma bug killed, %d left", plasma_);
        if (plasma_ == 0) {
            host.log("C3M4: All plasma bugs killed");
            show_phase(host, phase_);
        } else {
            objective_count(host, v.objective_base + 1 + phase_, plasma_, v.plasma_line);  // 0x56e440
        }
        return;
    }
    if (e.a != v.consort_type) return;
    host.log("C3M4: Consort killed");
    const int left = consorts(host);
    if (e.unit == victor_ && victor_ != kNoUnit) victor_ = kNoUnit;
    UnitId* const slot = fighting_slot(e.unit);
    const bool fought = e.unit != kNoUnit && slot;
    if (fought) *slot = kNoUnit;
    if (!(events_ & kC3m4Battle)) return;
    logf(host, "C3M4: %d consorts left", left);
    if (left == 0) {
        host.log("C3M4: Victorious consort killed");
        events_ |= kC3m4Failed;
        fail(host, v.consorts_dead_line);
    } else if (left == 1 && !(events_ & kC3m4Victor)) {
        host.log("C3M4: End Consort Battle");
        send_victor(host);
        host.show_objective(v.ramp_line);
    } else if (fought && !(events_ & kC3m4Victor)) {
        refill_battle(host, left);
    }
}

void C3m4Script::on_dialogue_end(ScriptHost& host, int dialogue) {
    const C3m4Values& v = c3m4_values();
    switch (dialogue) {
        case kC3m4Ss1:
            host.log("C3M4: End dialog C3M4_Dialogue_SS1 (...)");
            phase_ = 1;
            objective_count(host, v.objective_base + 1 + phase_, plasma_, v.plasma_line);  // 0x56e440
            break;
        case kC3m4Ss2:
            host.log("C3M4: End dialog C3M4_Dialogue_SS2 (...)");
            zone(host, RetrievalAction::Activate, kC3m4NodeRZone);
            signal(host, kSignalC3m4Marker, {.a = 0, .b = 1, .pos = node(host, kC3m4NodeSs5)});
            phase_ = 2;
            show_phase(host, phase_);
            break;
        case kC3m4Ss3:
            host.log("C3M4: End dialog C3M4_Dialogue_SS3 ()");
            host.show_objective(v.battle_line);
            break;
        case kC3m4Ss4:
            host.log("C3M4: End dialog C3M4_Dialogue_SS4 ()");
            if (!(events_ & kC3m4Pan)) event(host, kC3m4Pan);
            phase_ = 5;
            break;
        case kC3m4Ss5:
            host.log("C3M4: End dialog C3M4_Dialogue_SS5 ()");
            phase_ = 3;
            show_phase(host, phase_);
            break;
        default:
            return;
    }
    events_ |= kC3m4TalkDone;
    talk_time_ = 0.0;
}

void C3m4Script::resurrect(ScriptHost& host) {
    if (Unit* u = host.units().find(victor_); u && u->alive()) {
        u->flags |= game::units::UnitPassable;  // 0x4dffdf
        events_ |= kC3m4VictorRetry;
        retry_time_ = 0.0;
    }
}

void C3m4Script::on_frame(ScriptHost& host, double seconds) {
    const C3m4Values& v = c3m4_values();
    const float dt = static_cast<float>(seconds);
    since_ += dt;
    if (events_ & kC3m4TalkDone) {
        talk_time_ = float32(talk_time_ + dt);
        if (2.0f < talk_time_) {
            host.log("C3M4: Dialog timer cleared");
            events_ &= ~static_cast<uint32_t>(kC3m4TalkDone | 0x1);
        }
    }
    update(host);
    if (elapsed(repair_time_, dt, 15.0f)) {  // 0x4dd242
        repair_time_ = 0.0;
        change_repair(host);
    }
    if ((events_ & kC3m4Battle) && !(events_ & kC3m4Victor)) run_battle(host, seconds);
    if (events_ & kC3m4Respawning) {
        if (consorts(host) < v.consort_max) {
            respawn_time_ = float32(respawn_time_ + dt);
            if (v.consort_seconds < respawn_time_) {
                respawn_time_ = 0.0;
                signal(host, kSignalC3m4ConsortSpawn);
            }
        }
        if ((events_ & kC3m4Ss3Said) && 5 < consorts(host)) events_ &= ~static_cast<uint32_t>(kC3m4Respawning);
    }
    if (events_ & kC3m4Victor) update_victor(host, dt);
    host.status().objective = phase_;
}

void C3m4Script::update_victor(ScriptHost& host, float dt) {
    Unit* u = host.units().find(victor_);
    // The retry timer keeps ticking even after the victor reaches the ramp (0x4dd359).
    if ((events_ & kC3m4VictorRetry) && elapsed(retry_time_, dt, 10.0f)) {
        if (u) u->flags &= ~game::units::UnitPassable;
        events_ &= ~kC3m4VictorRetry;
    }
    if ((events_ & kC3m4AtRamp) || !u || !u->alive()) return;
    const auto ramp = c3m4_values().ramp;
    if (distance_xy(u->position, ramp) <= kArrive) {
        event(host, kC3m4AtRamp);
    } else if (elapsed(resend_time_, dt, 10.0f)) {
        resend_time_ = 0.0;
        move(host, victor_, ramp);
    }
}

void C3m4Script::update(ScriptHost& host) {
    const C3m4Values& v = c3m4_values();
    switch (phase_) {
        case 0:
            host.log("C3M4: Begin mission");
            start(host, kC3m4SeqDropship);
            phase_ = 1;
            show_phase(host, 1);
            break;
        case 1:
            if (!(events_ & kC3m4Ss1Said) && (events_ & kC3m4Clear) && 5.0f < since_) event(host, kC3m4Ss1Said);
            if (!(events_ & kC3m4Ss2Said) && plasma_ == 0 && 3.0f < since_) event(host, kC3m4Ss2Said);
            break;
        case 2:
            if (!(events_ & kC3m4ChengShip) && (events_ & kC3m4Ss2Said) && 3.0f < since_) event(host, kC3m4ChengShip);
            if (!(events_ & kC3m4Orders) && (events_ & kC3m4ChengDown) && 1.5f < since_) event(host, kC3m4Orders);
            break;
        case 3: {
            const Unit* c = host.units().find(cheng_);
            if (!(events_ & kC3m4Ss4Said) && (events_ & kC3m4AtRamp) && c) {
                const vec3 d = c->position - v.ramp;
                if (dot(d, d) <= v.ramp_distance) event(host, kC3m4Ss4Said);
            }
            break;
        }
        case 4:
            phase_ = 5;
            break;
        case 5:
            if (!(events_ & kC3m4Complete) && (events_ & kC3m4Pan) && 8.0f < since_) event(host, kC3m4Complete);
            break;
        default:
            break;
    }
}

void C3m4Script::show_phase(ScriptHost& host, int phase) {
    host.show_objective(c3m4_values().objective_base + 1 + phase);
}

void C3m4Script::event(ScriptHost& host, uint32_t bit) {
    events_ |= bit;
    mark_map(host, bit);
    switch (bit) {
        case kC3m4Clear:
            host.log("C3M4: Dropship clear");
            host.log("C3M4: Play battle music");
            host.play_music(c3m4_values().level_music);
            break;
        case kC3m4Ss1Said:
            host.log("C3M4: Play SS1 dialogue");
            play(host, kC3m4Ss1);
            break;
        case kC3m4Ss2Said:
            host.log("C3M4: Play SS2 dialogue");
            play(host, kC3m4Ss2);
            game::push_air_support(host.events(), true);  // dispatch_738_then_723_4ae120(1)
            break;
        case kC3m4ChengShip:
            host.log("C3M4: Play Col Cheng's dropship sequence");
            start(host, kC3m4SeqChengDrop);
            break;
        case kC3m4Orders:
            disembark_escort(host);
            break;
        case kC3m4Ss5Said:
            host.log("C3M4: Play SS5 dialogue");
            play(host, kC3m4Ss5);
            break;
        case kC3m4Ss3Said:
            host.log("C3M4: Play SS3 dialogue");
            play(host, kC3m4Ss3);
            start_battle(host);
            break;
        case kC3m4AtRamp:
            host.log("C3M4: Consort reached ramp");
            return;
        case kC3m4Ss4Said:
            host.log("C3M4: Play SS4 dialogue");
            play(host, kC3m4Ss4);
            break;
        case kC3m4Pan:
            host.log("C3M4: Play camera pan");
            start(host, kC3m4SeqExit);
            host.log("C3M4: Play victory music");
            host.play_music(c3m4_values().victory_music);
            break;
        case kC3m4Complete:
            host.log("C3M4: Mission completed");
            finish_once(host, MissionOutcome::Won, "Mission completed");  // 0x924 mit 1 und 5
            phase_ = 6;
            break;
        default:
            return;
    }
    since_ = 0.0f;
}

// c3m4_start_consort_battle_4df120: fehlende Consorts aus den Löchern, die erste Welle kämpft.
void C3m4Script::start_battle(ScriptHost& host) {
    const C3m4Values& v = c3m4_values();
    host.log("C3M4: Start Consort Battle");
    const int ready = consorts(host);
    logf(host, "C3M4: %d consorts ready for battle", ready);
    events_ |= kC3m4Battle;
    for (int i = ready; i < v.consort_target; ++i) signal(host, kSignalC3m4ConsortSpawn);
    size_t node = 0;
    for (const UnitId id : living_consorts(host)) {
        if (fighting_count() >= v.wave[wave_]) break;
        join_battle(host, id, battle_nodes_[node++ % battle_nodes_.size()]);
    }
    if (fighting_count() >= v.wave[wave_]) wave_ = (wave_ + 1) % v.wave.size();
    // ABWEICHUNG: Ist beim Beginn schon nur noch einer da, ist er der Sieger (sonst käme kein Tod mehr).
    if (ready == 1) send_victor(host);
}

// c3m4_send_victor_consort_4dee50: der erste Kämpfer, der noch lebt; der Kampf endet.
void C3m4Script::send_victor(ScriptHost& host) {
    const std::vector<UnitId> alive = living_consorts(host);
    if (alive.empty()) return;
    UnitId found = alive.front();
    for (const UnitId id : fighting_) {
        if (std::find(alive.begin(), alive.end(), id) != alive.end()) {
            found = id;
            break;
        }
    }
    for (const UnitId id : alive) {
        if (Unit* u = host.units().find(id)) u->targets_consorts = false;
    }
    fighting_.fill(kNoUnit);
    host.log("C3M4: Found victorious consort");
    host.log("C3M4: Send consort to ramp");
    victor_ = found;
    events_ |= kC3m4Victor;
    move(host, victor_, c3m4_values().ramp);
}

void C3m4Script::fail(ScriptHost& host, int line) {
    host.set_result_text(line);
    finish_once(host, MissionOutcome::Lost, "Mission failed");
    phase_ = 6;
}

std::string C3m4Script::state_lines() const {
    char buf[192];
    std::snprintf(buf, sizeof buf,
                  "c3m4_phase: %d\nc3m4_ereignisse: 0x%07x\nc3m4_plasma: %d\nc3m4_cheng: %u\n"
                  "c3m4_sieger: %u",
                  phase_, events_, plasma_, cheng_, victor_);
    return buf;
}

std::unique_ptr<MissionScript> make_c3m4() {
    return std::make_unique<C3m4Script>();
}

}  // namespace restta::mission::scripts
