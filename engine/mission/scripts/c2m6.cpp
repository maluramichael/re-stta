// Missionsskript C2M6 (Paket w9-skripte-c2). Ablauf und Marken im Kopf von c2m6.h.
//
// Nachrichten des Handlers fn_4b82f0: 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten (SS2, SS4), 0x918 Wanzenloch (nur
// Logzeile), 0x919 Leutnant tot, 0x91a Terraner tot, 0x91c Bug tot (Typ 0x15), 0x927 geweckt, 0x928 Ruf, 0x92c
// Ausstieg, 0x931 Kamerafahrt zu Ende (hier Zeit, die Fahrten sind Marken), 0x93d Dialog aus der Sequenz, 0xc13
// Sequenz zu Ende, 0xc1c Ausstieg fertig, 0x1413 Ton zu Ende, 0x1717 Sprechkopf. Ohne Gegenstück: 0x935 (kein
// Absender gefunden), 0x939 (Wiederbelebung).
#include "mission/scripts/c2m6.h"

#include "game/airstrike.h"
#include "mission/scripts/scripts.h"

#include <cstdio>

namespace restta::mission::scripts {

namespace {

constexpr uint32_t kNotYet = game::units::UnitNoSelect | game::units::UnitScripted;  // vor unit_slot_assign

}  // namespace

// Create: Rückholzone, drei besondere Soldaten, Symbole, Sequenzen (c2m6s3 läuft sofort), Dropship-Musik,
// Plasma-Bugs zählen (c2m6_check_unit_4b9cb0).
void C2m6Script::on_create(ScriptHost& host) {
    const C2m6Values& v = c2m6_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    host.log("C2M6: Create");                      // 0x56fe00
    host.log("C2M6: Set retrieval zone");          // 0x570208
    zone(host, RetrievalAction::Create, "RZone", kRetrievalZoneCall);
    start(host, kC2m6SeqTransports);
    host.log("C2M6: Create in game units");  // 0x5700c4
    bishop_ = spawn_soldier(host, {v.bishop_type, node(host, "SS2"), 0.0f, "Bishop", kNotYet});
    chaplin_ = spawn_soldier(host, {v.chaplin_type, v.chaplin, 1.1948f, "Chaplin", kNotYet});
    kursov_ = spawn_soldier(host, {v.kursov_type, v.kursov, 1.1948f, "Kursov", kNotYet});
    plasma_ = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.side == Side::Computer && u.type == static_cast<game::units::TypeId>(v.plasma_type))
            ++plasma_;
    });
}

void C2m6Script::show(ScriptHost& host) const {
    const C2m6Values& v = c2m6_values();
    const int line = v.objective_base + 1 + state_;  // locale_get_string_offset
    if (state_ == 2)
        objective_count(host, line, plasma_, v.plasma_line);
    else
        objective(host, line);
}

void C2m6Script::say(ScriptHost& host, int number) {
    bits_ |= kC2m6Talking;
    play(host, number);
}

void C2m6Script::trigger(ScriptHost& host, uint32_t b) {
    if (bits_ & b) return;
    bits_ |= b;
    if (b == kC2m6Retrieval || b == kC2m6Boat) {
        trigger_retrieval(host, b);
        return;  // ohne Nullen der Zeit
    }
    if (b < kC2m6Eruption)
        trigger_story(host, b);
    else if (b < kC2m6Chaplin)
        trigger_volcano(host, b);
    else
        trigger_end(host, b);
    timer_ = 0.0;
}

void C2m6Script::trigger_story(ScriptHost& host, uint32_t b) {
    switch (b) {
        case kC2m6DropClear:
            host.log("C2M6: Dropship clear");     // 0x5700ac
            host.log("C2M6: Play battle music");  // 0x570090
            host.play_music(c2m6_values().battle_music);
            break;
        case kC2m6Ss1:
            host.log("C2M6: Play SS1 dialogue");  // 0x570074
            say(host, 0);
            break;
        case kC2m6Ss2:
            host.log("C2M6: Play SS2 dialogue");  // 0x570058
            say(host, 1);
            break;
        case kC2m6Ss3:
            host.log("C2M6: Play SS3 dialogue");  // 0x57003c
            say(host, 2);
            signal(host, kSignalC2m6Hud, {.a = 1});
            game::push_air_support(host.events(), true);  // dispatch_738_then_723_4ae120(1)
            break;
        case kC2m6Transport:
            host.log("C2M6: Play transports leave script");  // 0x570004
            signal(host, kSignalC2m6Transports, {.a = 1});
            break;
        case kC2m6Crash:
            host.log("C2M6: Crash site revealed");  // 0x56ffd8
            signal(host, kSignalC2m6Icon, {.a = 0, .b = 1, .pos = node(host, "SS4")});
            break;
        case kC2m6Kursov:
            host.log("C2M6: Kursov found - Mist uncloaks");  // 0x56ffa0
            host.log("C2M6: Play SS4A dialogue");            // 0x56ff84
            say(host, 3);
            signal(host, kSignalC2m6Icon, {.a = 0, .b = 0});
            break;
        default:
            break;
    }
}

void C2m6Script::trigger_volcano(ScriptHost& host, uint32_t b) {
    switch (b) {
        case kC2m6Eruption:
            host.log("C2M6: Begin volcano erruption");  // 0x570274
            host.play_effect(0x115);
            signal(host, kSignalC2m6Volcano, {.a = 0});
            // c2m6_volcano_rumble_4b9fe0
            host.show({.kind = ScriptVisual::Kind::Shake, .strength = 1.0f, .seconds = 3.0f, .radius = 500.0f});
            signal(host, kSignalC2m6Camera, {.a = 0, .value = c2m6_values().camera_first});
            camera_ = 0.0f;
            camera_step_ = 1;
            break;
        case kC2m6Erupts:
            host.log("C2M6: Volcano errupts");  // 0x5702c4
            host.play_effect(0x116);
            signal(host, kSignalC2m6Volcano, {.a = 1});
            break;
        case kC2m6VolcanoOver:
            signal(host, kSignalC2m6Volcano, {.a = 2});
            host.camera_release();
            break;
        case kC2m6Ss4b:
            host.log("C2M6: Play SS4B dialogue");  // 0x56ff30
            say(host, 4);
            break;
        default:
            break;
    }
}

void C2m6Script::trigger_end(ScriptHost& host, uint32_t b) {
    switch (b) {
        case kC2m6Chaplin:
            host.log("C2M6: Chaplin found - play SS5");  // 0x56ff10
            signal(host, kSignalC2m6Camera, {.a = 3, .value = 15.0f});
            signal(host, kSignalC2m6Icon, {.a = 1, .b = 0});
            stage_ = 0.0f;
            stage_step_ = 0;
            break;
        case kC2m6Ss5:
            host.log("C2M6: Play SS5 dialogue");  // 0x56fef4
            say(host, 5);
            break;
        case kC2m6Cleared:
            host.log("C2M6: Cleared for retrieval");  // 0x56fed4
            zone(host, RetrievalAction::Activate, "RZone");
            break;
        case kC2m6Out:
            host.log("C2M6: Play retrieval out");  // 0x56fe78
            start(host, kC2m6SeqRetOut);
            host.log("C2M6: Play victory music");  // 0x56fe5c
            host.play_music(c2m6_values().victory_music);
            break;
        case kC2m6Done:
            host.log("C2M6: Mission completed");  // 0x56fe40
            state_ = 7;
            win(host);
            break;
        default:
            break;
    }
}

void C2m6Script::trigger_retrieval(ScriptHost& host, uint32_t b) {
    if (b == kC2m6Retrieval) {
        host.log("C2M6: Start retrieval sequence");  // 0x56fe94
        start(host, kC2m6SeqRetIn);
    } else {
        host.log("C2M6: Retrieval boat landed");  // 0x56feb4
        zone(host, RetrievalAction::Unlock, "RZone");
    }
}

// Nachrichten

// 0x92c: Bishop steigt aus und gehört zum Trupp; 0xc1c: Ausstieg fertig.
void C2m6Script::on_landed(ScriptHost& host) {
    host.log("C2M6: Dropship disembark");  // 0x56fa34
    place_by_leader(host, bishop_);
    join_team(host, bishop_);
    host.log("C2M6: Disembark complete");  // 0x56f9cc
    bits_ |= kC2m6Disembark;
}

void C2m6Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!human_mobile(unit)) return;
    if (is(note, "SS2")) {
        if (bits_ & kC2m6Left) return;
        host.log("C2M6: Left dropzone");  // 0x56fc50
        bits_ |= kC2m6Left;
    } else if (is(note, "SS4")) {
        if (unit.id == kursov_ || (bits_ & kC2m6Kursov) || !(bits_ & kC2m6Crash)) return;
        start(host, kC2m6SeqSs4, unit.id, kursov_);
        trigger(host, kC2m6Kursov);
    }
}

void C2m6Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m6Values& v = c2m6_values();
    const int type = unit ? unit->type : e.a;
    if (unit && unit->type == 0x22 && unit->side == Side::Computer) {
        logf(host, "C2M6: Bug hole destroyed wave=%u", e.unit);  // 0x56fc24 (0x918)
        return;
    }
    if (type == v.plasma_type && (!unit || unit->side == Side::Computer)) {  // 0x91c
        --plasma_;
        logf(host, "C2M6: Plasma bug killed (%d left)", plasma_);  // 0x56fb10
        if (plasma_ != 0) {
            if (state_ == 2) show(host);
            return;
        }
        host.log("C2M6: All plasma bugs killed");  // 0x56faf0
        trigger(host, kC2m6Ss3);
        show(host);
        return;
    }
    if (unit && unit->has(game::units::UnitLeader)) {  // 0x919
        host.log("C2M6: Lieutenant killed.");          // 0x56fad4
        host.log("C2M6: Halt mission");                // 0x570458
        state_ = 7;
    }
    if (e.unit == kNoUnit || (e.unit != bishop_ && e.unit != chaplin_ && e.unit != kursov_)) return;
    host.log("C2M6: Mission failed - special character killed.");  // 0x56fbac
    int line = v.failure_bishop;
    const char* reason = "Mission failed - Bishop killed";
    if (e.unit == chaplin_) {
        line = v.failure_chaplin;
        reason = "Mission failed - Chaplin killed";
    } else if (e.unit == kursov_) {
        line = v.failure_kursov;
        reason = "Mission failed - Kursov killed";
    }
    logf(host, "C2M6: %s.", reason);  // 0x56fb84, 0x56fb5c, 0x56fb34
    state_ = 7;
    lose(host, line, reason);
}

void C2m6Script::on_dialogue_end(ScriptHost& host, int number) {
    log_dialogue_end(host, number);
    switch (number) {
        case 0:
            host.log("C2M6: End dialog C2M6_Dialogue_SS1 (...)");  // 0x56f838
            state_ = 1;
            show(host);
            break;
        case 1:
            host.log("C2M6: End dialog C2M6_Dialogue_SS2 (...)");  // 0x56f7ec
            state_ = 2;
            show(host);
            break;
        case 2:
            host.log("C2M6: End dialog C2M6_Dialogue_SS3 (...)");  // 0x56f7a4
            trigger(host, kC2m6Transport);
            trigger(host, kC2m6Crash);
            state_ = 3;
            show(host);
            break;
        case 3:
            host.log("C2M6: End dialog C2M6_Dialogue_SS4A (...)");  // 0x56f76c
            bits_ |= kC2m6KursovSaid;
            timer_ = 0.0;
            break;
        case 4:
            host.log("C2M6: End dialog C2M6_Dialogue_SS4B (...)");  // 0x56f728
            signal(host, kSignalC2m6Icon, {.a = 1, .b = 1, .pos = node(host, "SS5")});
            state_ = 4;
            show(host);
            timer_ = 0.0;
            break;
        case 5:
            host.log("C2M6: End dialog C2M6_Dialogue_SS5 (...)");  // 0x56f6ec
            stage_step_ = -1;
            host.camera_release();
            join_team(host, chaplin_);
            trigger(host, kC2m6Cleared);
            state_ = 6;
            show(host);
            timer_ = 0.0;
            break;
        default:
            break;
    }
    quiet_ = 0.0f;
    bits_ |= kC2m6DialogueDone;
}

void C2m6Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC2m6SeqDropShip) {
        trigger(host, kC2m6DropClear);
    } else if (id == kC2m6SeqSs4) {
        join_team(host, kursov_);
    } else if (id == kC2m6SeqRetIn) {
        trigger(host, kC2m6Boat);
        state_ = 6;
        show(host);
    } else if (id == kC2m6SeqRetOut) {
        host.log("C2M6: Final Retrieval sequence ended.");  // 0x56f968
    }
}

void C2m6Script::on_retrieval_called(ScriptHost& host, bool first) {
    host.log("C2M6: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL.");  // 0x56faa4
    logf(host, "C2M6:   SGF_C2M6_RETRIEVAL_START %s.", (bits_ & kC2m6Retrieval) ? "set" : "cleared");
    logf(host, "C2M6:   SGF_C2M6_CLEARED_FOR_RETRIEVAL %s.", (bits_ & kC2m6Cleared) ? "set" : "cleared");
    if (!first) return;
    trigger(host, kC2m6Retrieval);
    state_ = 6;
}

void C2m6Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case game::EventKind::UnitAwake:                         // 0x927
            logf(host, "C2M6: Terran awake UnitID=%u", e.unit);  // 0x56fc04
            signal(host, kSignalC2m6Awake, {.a = 0, .b = 0, .unit = e.unit});
            break;
        case game::EventKind::SoundFinished:  // 0x1413: der Grollton 0x115 endet mit der Eruption
            if (e.b == 0x115) trigger(host, kC2m6Erupts);
            break;
        case game::EventKind::SequenceMessage:
            if (e.a == 0x93d) trigger(host, kC2m6Ss5);
            break;
        default:
            break;
    }
}

// Je Bild

void C2m6Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    timer_ = float32(timer_ + dt);
    dialogue_lock(host, dt);
    advance_state(host, dt);
    camera_ride(host, dt);
    meet_stages(host, dt);
}

void C2m6Script::dialogue_lock(ScriptHost& host, float dt) {
    if (!(bits_ & kC2m6DialogueDone)) return;  // Dialogsperre 2 s
    quiet_ += dt;
    if (quiet_ > 2.0f) {
        host.log("C2M6: Dialog timer cleared");  // 0x56fc68
        quiet_ = 0.0f;
        bits_ &= ~(kC2m6Talking | kC2m6DialogueDone);
    }
}

void C2m6Script::advance_state(ScriptHost& host, float dt) {
    const C2m6Values& v = c2m6_values();
    switch (state_) {
        case 0:
            begin_mission(host);
            break;
        case 1:
            wait_ss2(host, dt);
            break;
        case 3:
            if ((bits_ & kC2m6KursovSaid) && timer_ > v.eruption_after) trigger(host, kC2m6Eruption);
            if ((bits_ & kC2m6VolcanoOver) && timer_ > v.dialogue_after) trigger(host, kC2m6Ss4b);
            break;
        case 4:
            meet_at_ss5(host);
            break;
        case 5:
            state_ = 6;
            break;
        case 6:
            if ((bits_ & kC2m6Boat) && !(bits_ & kC2m6Out) && team_in_field(host) == 0) trigger(host, kC2m6Out);
            if ((bits_ & kC2m6Out) && !(bits_ & kC2m6Done) && timer_ > v.rout_seconds) trigger(host, kC2m6Done);
            break;
        default:
            break;
    }
}

void C2m6Script::begin_mission(ScriptHost& host) {
    host.log("C2M6: Begin mission");  // 0x56fe28
    set_node_links(host, "br_03", Links::Open);
    start(host, kC2m6SeqDropShip);
    for (const vec3& p : c2m6_values().rumble) host.play_effect(0x119, p);
    state_ = 1;
    show(host);
    timer_ = 0.0;
}

void C2m6Script::wait_ss2(ScriptHost& host, float dt) {
    const C2m6Values& v = c2m6_values();
    if (!(bits_ & kC2m6Ss1) && timer_ > v.ss1_seconds) trigger(host, kC2m6Ss1);
    if (!(bits_ & kC2m6Left) && (bits_ & kC2m6Disembark)) {
        left_ += dt;
        if (left_ > v.left_seconds) bits_ |= kC2m6Left;
    }
    if (!(bits_ & (kC2m6Ss2 | kC2m6Talking)) && (bits_ & kC2m6Left) && (bits_ & kC2m6Ss1) && timer_ > 1.0f)
        trigger(host, kC2m6Ss2);
}

// zone_targets_near_4ba690: Bishop und Kursov höchstens 15 m vom Knoten SS5.
void C2m6Script::meet_at_ss5(ScriptHost& host) {
    const C2m6Values& v = c2m6_values();
    const auto near = [&](UnitId id) {
        const Unit* u = host.units().find(id);
        const auto ss5 = host.node_position("SS5");
        return u && u->alive() && ss5 && distance(u->position, *ss5) <= v.meet_radius;
    };
    if (!(bits_ & kC2m6Chaplin) && near(bishop_) && near(kursov_)) {
        trigger(host, kC2m6Chaplin);
        trigger(host, kC2m6Ss5);
    }
}

// Kamera des Ausbruchs: zwei Fahrten, danach 0x4000.
void C2m6Script::camera_ride(ScriptHost& host, float dt) {
    if (camera_step_ <= 0) return;
    const C2m6Values& v = c2m6_values();
    camera_ += dt;
    if (camera_step_ == 1 && camera_ > v.camera_first) {
        camera_step_ = 2;
        camera_ = 0.0f;
        signal(host, kSignalC2m6Camera, {.a = 1, .value = static_cast<float>(v.camera_second)});
    } else if (camera_step_ == 2 && camera_ > v.camera_second) {
        camera_step_ = 0;
        trigger(host, kC2m6VolcanoOver);
    }
}

// c2m6_timer_stages_4bad10: Bishop, Chaplin und Kursov treten zusammen.
void C2m6Script::meet_stages(ScriptHost& host, float dt) {
    if (stage_step_ < 0 || stage_step_ >= 3) return;
    stage_ += dt;
    constexpr std::array<float, 3> kAt = {2.0f, 5.5f, 7.0f};
    if (stage_ > kAt[static_cast<size_t>(stage_step_)]) {
        const std::array<UnitId, 3> who = {bishop_, chaplin_, kursov_};
        move(host, who[static_cast<size_t>(stage_step_)], c2m6_values().meet[static_cast<size_t>(stage_step_)]);
        ++stage_step_;
    }
}

std::string C2m6Script::state_lines() const {
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "c2m6_zustand: %d\nc2m6_bits: 0x%07x\nc2m6_zeit: %.1f\nc2m6_plasma: %d\n"
                  "c2m6_besondere: %u %u %u\n",
                  state_, bits_, timer_, plasma_, bishop_, chaplin_, kursov_);
    return buf;
}

std::unique_ptr<MissionScript> make_c2m6() {
    return std::make_unique<C2m6Script>();
}

}  // namespace restta::mission::scripts
