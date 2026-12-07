// Missionsskript C3M4 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m4.h.
#include "mission/scripts/c3m4.h"

#include "core/files.h"
#include "mission/scripts/scripts.h"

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

constexpr float kArrive = 8.0f;  // ABWEICHUNG, siehe Kopf
constexpr float kWake = 10.0f;   // unit_order_step_41fce0
constexpr uint32_t kAboard =
    game::units::UnitHidden | game::units::UnitAsleep | game::units::UnitNoSelect | game::units::UnitInvulnerable;

// Begleiter Chengs: Label "ChengDS" (0x578a3c) bzw. "SB16" (0x578a00).
bool escort(const Unit& u) {
    return u.side == Side::Human && (files::iequals(u.label, "ChengDS") || files::iequals(u.label, "SB16"));
}

// Zähler um dt weiter; true, wenn er über limit liegt.
bool elapsed(float& t, float dt, float limit) {
    t += dt;
    return t > limit;
}

}  // namespace

// Nachricht 1: Bits 0x8000 (Consort-Nachschub), Rückholzone (0, 0), Sequenzen, Cheng, Begleiter und Plasma-Bugs suchen.
void C3m4Script::create(ScriptHost& host) {
    host.log("C3M4: Create");
    *this = C3m4Script{};
    begin(host);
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
        if (u.id != cheng_ && escort(u)) u.flags |= game::units::UnitAsleep;  // 0x228 mit 0
    });
    host.log("C3M4: Special unit Cheng");
    log_line(host, "C3M4: Plasma Bugs = %d", plasma_);
    log_line(host, "C3M4: Consorts = %d", consorts(host));
}

void C3m4Script::destroy(ScriptHost& host) {
    host.log("C3M4: Destroy");
}

int C3m4Script::consorts(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && static_cast<int>(u.type) == c3m4_values().consort_type && u.alive()) ++n;
    });
    return n;
}

void C3m4Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal: {
            const std::string_view note = c3m_node_note(e);
            // 0x913: nur Cheng an SS3 in Phase 3.
            if (files::iequals(note, kC3m4NodeSs3) && phase_ == 3 && e.unit == cheng_ && !(events_ & kC3m4Ss3Said))
                event(host, kC3m4Ss3Said);
            break;
        }
        case EventKind::SequenceEnded:
            if (!sequence_ended(e)) break;
            if (e.a == kC3m4SeqDropship && !(events_ & kC3m4Clear)) event(host, kC3m4Clear);
            if (e.a == kC3m4SeqChengDrop) {
                // 0x92c Ausstieg: Zone offen, Cheng und Begleiter frei (0x228 mit 1), dann 0xc1c und Ende der Sequenz.
                host.log("C3M4: Col Cheng Dropship disembark");
                zone(host, RetrievalAction::Unlock, kC3m4NodeRZone);
                host.log("C3M4: Enable Col Cheng's DropShip");
                if (Unit* c = host.units().find(cheng_))
                    c->flags &= ~(kAboard & ~static_cast<uint32_t>(game::units::UnitAsleep));
                if (phase_ == 2) {
                    host.log("C3M4: Cheng Disembark complete");
                    events_ |= kC3m4ChengDown;
                    since_ = 0.0f;
                }
                host.log("C3M4: Cheng dropship finished");
                zone(host, RetrievalAction::Deactivate, kC3m4NodeRZone);
            }
            break;
        case EventKind::DialogueFinished:
            on_dialogue_end(host, e.a);
            break;
        case EventKind::UnitAwake:  // 0x927
            if (e.unit == cheng_ && !(events_ & kC3m4Ss5Said)) event(host, kC3m4Ss5Said);
            break;
        case EventKind::RetrievalState:  // 0x937
            if (e.b == static_cast<int32_t>(RetrievalZoneState::Locked) && !(events_ & kC3m4ZoneLocked)) {
                host.log("C3M4: Cheng dropship zone locked");
                events_ |= kC3m4ZoneLocked;
            }
            break;
        case EventKind::UnitKilled:
            on_killed(host, e);
            break;
        default:
            break;
    }
}

void C3m4Script::on_killed(ScriptHost& host, const GameEvent& e) {
    const C3m4Values& v = c3m4_values();
    if (cheng_ != kNoUnit && e.unit == cheng_) {
        host.log("C3M4: Cheng killed");
        fail(host, v.cheng_dead_line);
        return;
    }
    if (e.a == v.plasma_type) {
        --plasma_;
        log_line(host, "C3M4: Plasma bug killed, %d left", plasma_);
        if (plasma_ == 0) {
            host.log("C3M4: All plasma bugs killed");
            objective(host, phase_);
        } else {
            show_count(host, v.objective_base + 1 + phase_, plasma_, v.plasma_line);
        }
        return;
    }
    if (e.a != v.consort_type) return;
    host.log("C3M4: Consort killed");
    const int left = consorts(host);
    if (e.unit == victor_ && victor_ != kNoUnit) victor_ = kNoUnit;
    if (!(events_ & kC3m4Battle)) return;
    log_line(host, "C3M4: %d consorts left", left);
    if (left == 0) {
        host.log("C3M4: Victorious consort killed");
        events_ |= kC3m4Failed;
        fail(host, v.consorts_dead_line);
    } else if (left == 1 && !(events_ & kC3m4Victor)) {
        host.log("C3M4: End Consort Battle");
        send_victor(host);
        host.show_objective(v.ramp_line);
    }
}

void C3m4Script::on_dialogue_end(ScriptHost& host, int dialogue) {
    const C3m4Values& v = c3m4_values();
    switch (dialogue) {
        case kC3m4Ss1:
            host.log("C3M4: End dialog C3M4_Dialogue_SS1 (...)");
            phase_ = 1;
            show_count(host, v.objective_base + 1 + phase_, plasma_, v.plasma_line);
            break;
        case kC3m4Ss2:
            host.log("C3M4: End dialog C3M4_Dialogue_SS2 (...)");
            zone(host, RetrievalAction::Activate, kC3m4NodeRZone);
            phase_ = 2;
            objective(host, phase_);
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
            objective(host, phase_);
            break;
        default:
            return;
    }
    events_ |= kC3m4TalkDone;
    talk_time_ = 0.0f;
}

void C3m4Script::on_frame(ScriptHost& host, double seconds) {
    const C3m4Values& v = c3m4_values();
    const float dt = static_cast<float>(seconds);
    since_ += dt;
    if (events_ & kC3m4TalkDone) {
        talk_time_ += dt;
        if (2.0f < talk_time_) {
            host.log("C3M4: Dialog timer cleared");
            events_ &= ~static_cast<uint32_t>(kC3m4TalkDone | 0x1);
        }
    }
    // 0x927: der Trupp weckt Cheng nach der Landung.
    if (Unit* c = host.units().find(cheng_);
        c && c->alive() && (events_ & kC3m4ChengDown) && c->has(game::units::UnitAsleep)) {
        bool near = false;
        host.units().for_each([&](const Unit& u) {
            if (c3m_team_member(u) && !u.has(game::units::UnitHidden) && distance_xy(u.position, c->position) <= kWake)
                near = true;
        });
        if (near) {
            c->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
            host.events().push(EventKind::UnitAwake, cheng_);
        }
    }
    update(host);
    if (events_ & kC3m4Respawning) {
        if (consorts(host) < v.consort_max) {
            respawn_time_ += dt;
            if (v.consort_seconds < respawn_time_) {
                respawn_time_ = 0.0f;
                signal(host, kSignalC3m4ConsortSpawn);
            }
        }
        if ((events_ & kC3m4Ss3Said) && 5 < consorts(host)) events_ &= ~static_cast<uint32_t>(kC3m4Respawning);
    }
    // Sieger zur Rampe: alle 10 s neu schicken (0x4df050), am Ziel 0x93a.
    if ((events_ & kC3m4Victor) && !(events_ & kC3m4AtRamp)) {
        const Unit* u = host.units().find(victor_);
        if (u && u->alive()) {
            if (distance_xy(u->position, v.ramp) <= kArrive) {
                event(host, kC3m4AtRamp);
            } else if (elapsed(resend_time_, dt, 10.0f)) {
                resend_time_ = 0.0f;
                order_move(host, victor_, v.ramp);
            }
        }
    }
    host.status().objective = phase_;
}

void C3m4Script::update(ScriptHost& host) {
    const C3m4Values& v = c3m4_values();
    switch (phase_) {
        case 0:
            host.log("C3M4: Begin mission");
            play_sequence(host, kC3m4SeqDropship, c3m4_sequences()[kC3m4SeqDropship]);
            phase_ = 1;
            objective(host, 1);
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

void C3m4Script::objective(ScriptHost& host, int phase) {
    host.show_objective(c3m4_values().objective_base + 1 + phase);
}

void C3m4Script::event(ScriptHost& host, uint32_t bit) {
    events_ |= bit;
    switch (bit) {
        case kC3m4Clear:
            host.log("C3M4: Dropship clear");
            host.log("C3M4: Play battle music");
            host.play_music(c3m4_values().level_music);
            break;
        case kC3m4Ss1Said:
            host.log("C3M4: Play SS1 dialogue");
            say(host, c3m4_dialogues(), kC3m4Ss1);
            break;
        case kC3m4Ss2Said:
            host.log("C3M4: Play SS2 dialogue");
            say(host, c3m4_dialogues(), kC3m4Ss2);
            break;
        case kC3m4ChengShip:
            host.log("C3M4: Play Col Cheng's dropship sequence");
            play_sequence(host, kC3m4SeqChengDrop, c3m4_sequences()[kC3m4SeqChengDrop]);
            break;
        case kC3m4Orders:
            host.log("C3M4: Issue disembark orders");
            signal(host, kSignalC3m4Escort, 1);
            host.units().for_each([](Unit& u) {
                if (escort(u)) u.flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
            });
            break;
        case kC3m4Ss5Said:
            host.log("C3M4: Play SS5 dialogue");
            say(host, c3m4_dialogues(), kC3m4Ss5);
            break;
        case kC3m4Ss3Said:
            host.log("C3M4: Play SS3 dialogue");
            say(host, c3m4_dialogues(), kC3m4Ss3);
            start_battle(host);
            break;
        case kC3m4AtRamp:
            host.log("C3M4: Consort reached ramp");
            return;
        case kC3m4Ss4Said:
            host.log("C3M4: Play SS4 dialogue");
            say(host, c3m4_dialogues(), kC3m4Ss4);
            break;
        case kC3m4Pan:
            host.log("C3M4: Play camera pan");
            play_sequence(host, kC3m4SeqExit, c3m4_sequences()[kC3m4SeqExit]);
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
    log_line(host, "C3M4: %d consorts ready for battle", ready);
    events_ |= kC3m4Battle;
    for (int i = ready; i < v.consort_target; ++i) signal(host, kSignalC3m4ConsortSpawn);
    int fighting = 0;
    host.units().for_each([&](const Unit& u) {
        if (fighting >= v.wave[0] || u.side != Side::Computer || static_cast<int>(u.type) != v.consort_type ||
            !u.alive())
            return;
        ++fighting;
        signal(host, kSignalC3m4Consort, 1, 0, u.id);
    });
    // ABWEICHUNG: Ist beim Beginn schon nur noch einer da, ist er der Sieger (sonst käme kein Tod mehr).
    if (ready == 1) send_victor(host);
}

void C3m4Script::send_victor(ScriptHost& host) {
    UnitId found = kNoUnit;
    host.units().for_each([&](const Unit& u) {
        if (found == kNoUnit && u.side == Side::Computer && static_cast<int>(u.type) == c3m4_values().consort_type &&
            u.alive())
            found = u.id;
    });
    if (found == kNoUnit) return;
    host.log("C3M4: Found victorious consort");
    host.log("C3M4: Send consort to ramp");
    victor_ = found;
    events_ |= kC3m4Victor;
    signal(host, kSignalC3m4Consort, 2, 0, victor_);
    order_move(host, victor_, c3m4_values().ramp);
}

void C3m4Script::fail(ScriptHost& host, int line) {
    host.set_result_text(line);
    finish_once(host, MissionOutcome::Lost, "Mission failed");
    phase_ = 6;
}

std::string C3m4Script::debug_state() const {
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
