// Missionsskript C3M5 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m5.h.
#include "mission/scripts/c3m5.h"

#include "core/files.h"
#include "game/airstrike.h"
#include "mission/scripts/scripts.h"

#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::distance_xy;

constexpr float kSight = 40.0f;  // ABWEICHUNG, siehe Kopf
constexpr float kArrive = 10.0f;

}  // namespace

// Nachricht 1: Rückholzone (1, 0), Sequenzen, Cheng, Consort und Plasma-Bugs suchen, Rückrufe der Löcher.
void C3m5Script::on_create(ScriptHost& host) {
    host.log("C3M5: Create");
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    const C3m5Values& v = c3m5_values();
    host.log("C3M5: Set retrieval zone");
    zone(host, RetrievalAction::Create, kC3m5NodeRZone, kRetrievalZoneCall);
    host.log("C3M5: Play battle music");
    host.play_music(v.level_music);
    host.log("C3M5: Create in game units");
    SpawnRequest r;
    r.type = static_cast<game::units::TypeId>(v.cheng_type);
    r.side = Side::Human;
    r.position = v.cheng_at;
    r.yaw = std::atan2(v.cheng_facing.y, v.cheng_facing.x);
    r.label = "Cheng";
    r.flags = game::units::UnitAsleep;
    cheng_ = host.spawn(r);
    host.log("C3M5: Special unit Cheng");
    host.units().for_each([&](Unit& u) {
        if (u.side != Side::Computer) return;
        const int type = static_cast<int>(u.type);
        if (type == v.plasma_type && u.alive()) ++plasma_;
        if (type == v.consort_type && files::iequals(u.label, kC3m5Leader)) {
            consort_ = u.id;
            u.flags |= game::units::UnitScripted;  // 0x4e18a0: steht, bis er losgeschickt wird
        }
        if (u.kind == UnitKind::Structure && files::iequals(u.label, kC3m5Lair)) lair_ = u.id;
    });
    if (consort_ != kNoUnit) {
        host.log("C3M5: Special unit Consort");
        host.log("C3M5: Setting consort start state");
    }
    signal(host, kSignalC3m5Stampede, {.a = 1});
}

void C3m5Script::on_destroy(ScriptHost& host) {
    host.log("C3M5: Destroy");
}

void C3m5Script::resurrect(ScriptHost& host) {
    if (Unit* u = host.units().find(consort_); u && u->alive()) {
        u->flags |= game::units::UnitPassable;  // 0x4e2359
        events_ |= kC3m5ConsortRetry;
        retry_time_ = 0.0;
    }
}

void C3m5Script::on_event(ScriptHost& host, const GameEvent& e) {
    if (e.kind == EventKind::UnitAwake)
        if (Unit* u = host.units().find(e.unit)) u->flags &= ~game::units::UnitPassable;  // 0x4e0bef
}

// 0x913: nur Cheng an SS5.
void C3m5Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (is(note, kC3m5NodeSs5) && unit.id == cheng_ && !(events_ & kC3m5Ss5Said))
        talk(host, kC3m5Ss5Said, kC3m5Ss5, "C3M5: Play SS5 dialogue");
}

void C3m5Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC3m5SeqIntro) {
        host.log("C3M5: Deployment sequence ended.");
        if (!(events_ & kC3m5IntroDone)) talk(host, kC3m5IntroDone, kC3m5Ss1, "C3M5: Play SS1 dialogue");
    }
    if (id == kC3m5SeqRetIn && !(events_ & kC3m5BoatDown)) event(host, kC3m5BoatDown);
    if (id == kC3m5SeqRetOut) host.log("C3M5: Final Retrieval sequence ended.");
}

// 0x928
void C3m5Script::on_retrieval_called(ScriptHost& host, bool) {
    host.log("C3M5: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL.");
    if (events_ & kC3m5Called) return;
    event(host, kC3m5Called);
    phase_ = 3;
}

void C3m5Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit*) {
    const C3m5Values& v = c3m5_values();
    if (cheng_ != kNoUnit && e.unit == cheng_) {
        host.log("C3M5: Cheng killed");
        fail(host, v.cheng_dead_line);
        return;
    }
    if (consort_ != kNoUnit && e.unit == consort_) {
        host.log("C3M5: Consort killed");
        if (events_ & kC3m5Ss6Said) {
            events_ |= kC3m5ConsortDown;
            since_ = 0.0f;
        } else {
            events_ |= kC3m5ConsortLost;
            fail(host, v.consort_dead_line);
        }
    }
    if (e.a == v.plasma_type) {
        --plasma_;
        logf(host, "C3M5: Plasma bug killed ID=%u, %d left", e.unit, plasma_);
        if (plasma_ == 0) {
            host.log("C3M5: Air services restored");
            signal(host, kSignalC3m5Air, {.a = 1});
            game::push_air_support(host.events(), true);  // dispatch_738_then_723_4ae120(1)
        }
    }
}

void C3m5Script::on_dialogue_end(ScriptHost& host, int dialogue) {
    const C3m5Values& v = c3m5_values();
    switch (dialogue) {
        case kC3m5Ss1:
            host.log("C3M5: End dialog C3M5_Dialogue_SS1 (...)");
            if (!(events_ & kC3m5ConsortMoves)) event(host, kC3m5ConsortMoves);
            phase_ = 1;
            host.show_objective(v.objective_base + 1 + 1);
            break;
        case kC3m5Ss2:
            host.log("C3M5: End dialog C3M5_Dialogue_SS2 (...)");
            break;
        case kC3m5Ss3:
            host.log("C3M5: End dialog C3M5_Dialogue_SS3 ()");
            break;
        case kC3m5Ss4:
            host.log("C3M5: End dialog C3M5_Dialogue_SS4 ()");
            break;
        case kC3m5Ss5:
            host.log("C3M5: End dialog C3M5_Dialogue_SS5 ()");
            break;
        case kC3m5Ss6:
            host.log("C3M5: End dialog C3M5_Dialogue_SS6 ()");
            host.show_objective(v.lair_line);
            break;
        case kC3m5Ss7:
            host.log("C3M5: End dialog C3M5_Dialogue_SS7 ()");
            if (!(events_ & kC3m5Cleared)) event(host, kC3m5Cleared);
            phase_ = 2;
            host.show_objective(v.objective_base + 1 + 2);
            break;
        default:
            return;
    }
    events_ |= kC3m5TalkDone;
    talk_time_ = 0.0;
}

void C3m5Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    since_ += dt;
    if (events_ & kC3m5TalkDone) {
        talk_time_ = float32(talk_time_ + dt);
        if (2.0f < talk_time_) {
            host.log("C3M5: Dialog timer cleared");
            events_ &= ~static_cast<uint32_t>(kC3m5TalkDone | 0x1);
        }
    }
    update(host);
    if (events_ & kC3m5ConsortRetry) {
        retry_time_ = float32(retry_time_ + dt);
        if (retry_time_ > 10.0) {  // 0x4e0995
            if (Unit* u = host.units().find(consort_)) u->flags &= ~game::units::UnitPassable;
            events_ &= ~kC3m5ConsortRetry;
        }
    }
    host.status().objective = phase_;
}

void C3m5Script::update(ScriptHost& host) {
    const C3m5Values& v = c3m5_values();
    switch (phase_) {
        case 0:
            host.log("C3M5: Begin mission");
            host.log("C3M5: Dropship landed");  // 0x915 an sich selbst: Cheng wacht auf
            if (Unit* c = host.units().find(cheng_)) c->flags &= ~(game::units::UnitAsleep | game::units::UnitPassable);
            start(host, kC3m5SeqIntro);
            host.show_objective(v.objective_base + 1);
            phase_ = 1;
            break;
        case 1:
            update_stampede(host);
            update_consort(host);
            break;
        case 2:
            phase_ = 3;
            break;
        case 3:
            if (!(events_ & kC3m5BoatOff) && (events_ & kC3m5BoatDown) && team_in_field(host) == 0)
                event(host, kC3m5BoatOff);
            if (!(events_ & kC3m5Complete) && (events_ & kC3m5BoatOff) && 8.0f < since_) event(host, kC3m5Complete);
            break;
        default:
            break;
    }
}

// Phase 1, first part: dialogues SS2 to SS4 and the Nova strike while the bugs stampede.
void C3m5Script::update_stampede(ScriptHost& host) {
    const C3m5Values& v = c3m5_values();
    if (!(events_ & kC3m5Ss2Said) && (events_ & kC3m5ConsortMoves) && (v.perceive_seconds < since_ || perceives(host)))
        talk(host, kC3m5Ss2Said, kC3m5Ss2, "C3M5: Play SS2 dialogue");
    if (!(events_ & kC3m5Ss3Said) && (events_ & kC3m5Ss2Said) && v.ss3_seconds < since_)
        talk(host, kC3m5Ss3Said, kC3m5Ss3, "C3M5: Play SS3 dialogue");
    if (!(events_ & kC3m5Ss4Said) && (events_ & kC3m5Ss3Said) && v.ss4_seconds < since_)
        talk(host, kC3m5Ss4Said, kC3m5Ss4, "C3M5: Play SS4 dialogue");
    if (!(events_ & kC3m5Nova) && (events_ & kC3m5Ss4Said) && v.nova_seconds < since_) event(host, kC3m5Nova);
    if (!(events_ & kC3m5NovaOver) && (events_ & kC3m5Nova) && 5.0f < since_) event(host, kC3m5NovaOver);
}

// Phase 1, second part: the consort at the lair, SS6, its attack and SS7 after its death.
void C3m5Script::update_consort(ScriptHost& host) {
    const C3m5Values& v = c3m5_values();
    const Unit* c = host.units().find(cheng_);
    const Unit* k = host.units().find(consort_);
    // 0x93b: der Consort ist am Bau.
    if ((events_ & kC3m5ConsortMoves) && !(events_ & kC3m5AtLair) && k && k->alive()) {
        const Unit* lair = host.units().find(lair_);
        if (lair && distance_xy(k->position, lair->position) <= kArrive) event(host, kC3m5AtLair);
    }
    if (!(events_ & kC3m5Ss6Said) && (events_ & kC3m5AtLair) && c && k) {
        const vec3 d = c->position - k->position;
        if (dot(d, d) <= v.lair_distance) talk(host, kC3m5Ss6Said, kC3m5Ss6, "C3M5: Play SS6 dialogue");
    }
    if (!(events_ & kC3m5Attack) && (events_ & kC3m5Ss6Said) && v.attack_seconds < since_) event(host, kC3m5Attack);
    if (!(events_ & kC3m5Ss7Said) && (events_ & kC3m5ConsortDown) && 5.0f < since_) event(host, kC3m5Ss7Said);
}

void C3m5Script::talk(ScriptHost& host, uint32_t bit, int dialogue, const char* line) {
    host.log(line);
    events_ |= bit;
    play(host, dialogue);
    since_ = 0.0f;
}

void C3m5Script::event(ScriptHost& host, uint32_t bit) {
    events_ |= bit;
    if (stampede_event(host, bit) == SinceTimer::Reset) since_ = 0.0f;
}

// Events of the stampede and the consort; the others go on to retrieval_event.
C3m5Script::SinceTimer C3m5Script::stampede_event(ScriptHost& host, uint32_t bit) {
    const C3m5Values& v = c3m5_values();
    switch (bit) {
        case kC3m5ConsortMoves:
            host.log("C3M5: Start consort moving.");
            if (const Unit* lair = host.units().find(lair_)) move(host, consort_, lair->position);
            return SinceTimer::Keep;
        case kC3m5Nova: {
            host.log("C3M5: Start Nova strike");
            std::optional<vec3> at;
            if (const auto look = host.camera_look()) at = look->eye;
            host.play_effect(v.nova_sound, at);
            signal(host, kSignalC3m5Nova, {.a = 1});
            return SinceTimer::Reset;
        }
        case kC3m5NovaOver:
            host.log("C3M5: End stampede.");
            signal(host, kSignalC3m5Nova, {.a = 0});
            signal(host, kSignalC3m5Stampede, {.a = 0});
            return SinceTimer::Reset;
        case kC3m5AtLair:
            host.log("C3M5: Consort reached hole.");
            host.log("C3M5: Open enterance to Queen's lair");
            signal(host, kSignalC3m5Lair, {.a = 0x341, .b = v.royal_type, .unit = lair_});
            return SinceTimer::Reset;
        case kC3m5Attack:
            host.log("C3M5: Consort attack");
            if (Unit* k = host.units().find(consort_)) {
                k->flags &= ~static_cast<uint32_t>(game::units::UnitScripted);
                if (const Unit* c = host.units().find(cheng_)) move(host, consort_, c->position);  // 0x266
            }
            return SinceTimer::Reset;
        default:
            return retrieval_event(host, bit);
    }
}

// Events from SS7 to the end of the mission.
C3m5Script::SinceTimer C3m5Script::retrieval_event(ScriptHost& host, uint32_t bit) {
    const C3m5Values& v = c3m5_values();
    switch (bit) {
        case kC3m5Ss7Said:
            talk(host, kC3m5Ss7Said, kC3m5Ss7, "C3M5: Play SS7 dialogue");
            host.log("C3M5: Starting homing beacon");
            host.play_effect(v.beacon_sound, host.node_position(kC3m5NodeRDoor));
            return SinceTimer::Keep;
        case kC3m5Cleared:
            host.log("C3M5: Cleared for retrieval");
            zone(host, RetrievalAction::Activate, kC3m5NodeRZone);
            return SinceTimer::Reset;
        case kC3m5Called:
            host.log("C3M5: Start retrieval sequence");
            start(host, kC3m5SeqRetIn);
            return SinceTimer::Keep;
        case kC3m5BoatDown:
            host.log("C3M5: Retrieval boat landed");
            zone(host, RetrievalAction::Unlock, kC3m5NodeRZone);
            return SinceTimer::Keep;
        case kC3m5BoatOff:
            host.log("C3M5: Play retrieval out");
            start(host, kC3m5SeqRetOut);
            host.log("C3M5: Play victory music");
            host.play_music(v.victory_music);
            return SinceTimer::Reset;
        case kC3m5Complete:
            host.log("C3M5: Mission completed");
            finish_once(host, MissionOutcome::Won, "Mission completed");  // 0x924 mit 1 und 5
            phase_ = 4;
            return SinceTimer::Reset;
        default:
            return SinceTimer::Keep;
    }
}

bool C3m5Script::perceives(ScriptHost& host) const {
    const Unit* c = host.units().find(cheng_);
    if (!c) return false;
    bool seen = false;
    host.units().for_each([&](const Unit& u) {
        if (!seen && u.alive() && u.side == Side::Computer && u.kind == UnitKind::Bug &&
            static_cast<int>(u.type) != c3m5_values().consort_type && !u.has(game::units::UnitHidden) &&
            distance_xy(u.position, c->position) <= kSight) {
            seen = true;
            logf(host, "C3M5: Cheng perceives stampeding bug type=%d", static_cast<int>(u.type));
        }
    });
    return seen;
}

void C3m5Script::fail(ScriptHost& host, int line) {
    host.set_result_text(line);
    finish_once(host, MissionOutcome::Lost, "Mission failed");
    phase_ = 4;
}

std::string C3m5Script::state_lines() const {
    char buf[192];
    std::snprintf(buf, sizeof buf,
                  "c3m5_phase: %d\nc3m5_ereignisse: 0x%07x\nc3m5_plasma: %d\nc3m5_cheng: %u\n"
                  "c3m5_consort: %u\nc3m5_bau: %u",
                  phase_, events_, plasma_, cheng_, consort_, lair_);
    return buf;
}

std::unique_ptr<MissionScript> make_c3m5() {
    return std::make_unique<C3m5Script>();
}

}  // namespace restta::mission::scripts
