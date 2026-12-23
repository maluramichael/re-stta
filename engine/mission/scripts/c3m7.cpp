// Missionsskript C3M7 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m7.h.
#include "mission/scripts/c3m7.h"

#include "game/airstrike.h"
#include "game/nova_bomb.h"
#include "mission/scripts/scripts.h"

#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::distance_xy;

float distance_sq(vec3 a, vec3 b) {
    const vec3 d = a - b;
    return dot(d, d);
}

// Is a visible, living Terran within the alarm radius of pos (100 m, grid_visit_collect_4f1610)?
bool humans_near(ScriptHost& host, vec3 pos) {
    const float radius = c3m7_values().alarm_radius;
    bool near = false;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human && u.alive() && !u.has(game::units::UnitHidden) &&
            distance_xy(u.position, pos) <= radius)
            near = true;
    });
    return near;
}

}  // namespace

// Nachricht 1: Sequenzen, Gehirnbugs, Bomben zählen, Rückholzone (1, 1), Musik, Sequenz Intro.
void C3m7Script::on_create(ScriptHost& host) {
    const C3m7Values& v = c3m7_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    growl_wait_ = static_cast<float>(host.rng().next()) / 32767.0f * 2.0f + 3.0f;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer || static_cast<int>(u.type) != v.brain_type) return;
        for (size_t i = 0; i < kC3m7Points; ++i) {
            if (distance_sq(v.brain_points[i], u.position) <= v.point_distance_sq) brains_[i] = u.id;
        }
    });
    count_bombs(host);
    signal(host, game::kSignalNovaBombHold, {.a = 1});
    signal(host, kSignalC3m7Queen, {.a = 0});
    zone(host, RetrievalAction::Create, kC3m7NodeRZone, kRetrievalZoneCall | kRetrievalZoneWalkIn);
    host.play_music(v.level_music);
    start(host, kC3m7SeqIntro);
}

void C3m7Script::count_bombs(ScriptHost& host) {
    UnitId first = kNoUnit;
    bool stocked = false;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Human || !u.alive()) return;
        const int n = game::nova_bombs_carried(u);
        for (const game::units::WeaponState& w : u.weapons)
            if (w.type == game::kNovaBombType && w.ammo >= 0) stocked = true;
        if (n <= 0) return;
        carried_[u.id] = n;
        bombs_ += n;
        if (first == kNoUnit) first = u.id;
    });
    if (first != kNoUnit && !stocked && bombs_ < kC3m7Points) {  // ABWEICHUNG, siehe Kopf
        carried_[first] += kC3m7Points - bombs_;
        bombs_ = kC3m7Points;
        signal(host, game::kSignalNovaBombStock, {.a = carried_[first], .unit = first});
        host.log("C3M7: Pflichtzahl der Nova-Bomben ergänzt");
    }
}

// 0x93a (am Ende der Sequenz Intro): Ziel, Königin, Countdown.
void C3m7Script::begin_hunt(ScriptHost& host) {
    if (started_) return;
    started_ = true;
    const C3m7Values& v = c3m7_values();
    host.show_objective(v.start_line);
    time_ = 0.0;
    state_ = 1;
    start(host, kC3m7SeqInit);
    countdown_start(host, v.countdown, kSignalC3m7Timer);
}

void C3m7Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC3m7SeqIntro) begin_hunt(host);
    if (id != kC3m7SeqSs3) return;
    const C3m7Values& v = c3m7_values();
    for (int i = 0; i < kC3m7Points; ++i)
        if (!planted_[static_cast<size_t>(i)])
            signal(host, kSignalC3m7Marker, {.a = i, .b = 1, .pos = v.bomb_points[static_cast<size_t>(i)]});
}

void C3m7Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::NovaBomb:  // 0x930 beim Legen (0x1c13 -> 1)
            if (e.a != game::kNovaBombType || e.b != game::kNovaBombLaid) break;
            if (const auto it = carried_.find(e.unit); it != carried_.end() && it->second > 0) --it->second;
            on_bomb(host, e.pos);
            break;
        case EventKind::SequenceMessage:
            if (e.a == 0x93a) begin_hunt(host);
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");  // 0x56dd54
            break;
        default:
            break;
    }
}

void C3m7Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* u) {
    for (UnitId& b : brains_)
        if (b != kNoUnit && b == e.unit) b = kNoUnit;  // 0x91c
    if (!u || u->side != Side::Human) return;
    logf(host, "C3M7: Terran unit killed UnitID=%u", e.unit);  // 0x91a
    if (const auto it = carried_.find(e.unit); it != carried_.end()) {
        bombs_ -= it->second;
        carried_.erase(it);
    }
    log_bombs(host);
    check_bombs(host);
}

// 0x913 (Einheiten mit Flag 0x10000).
void C3m7Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (unit.side != Side::Human) return;
    const C3m7Values& v = c3m7_values();
    if (is(note, kC3m7NodeSs2)) {
        if (seen_ss2_) return;
        seen_ss2_ = true;
        play(host, kC3m7Ss2);
        if (const auto p = host.node_position(kC3m7NodeFake))
            signal(host, kSignalC3m7Marker, {.a = 6, .b = 1, .pos = *p});
    } else if (is(note, kC3m7NodeSs3)) {
        if (seen_ss3_ || sequence_running(kC3m7SeqIntro)) return;
        seen_ss3_ = true;
        host.log("Unit entering SS3!");  // 0x56dd6c
        start(host, kC3m7SeqSs3);
        std::optional<vec3> at;
        if (const auto look = host.camera_look()) at = look->eye;
        host.play_effect(v.queen_sound + 2, at);  // 0x2b4
        signal(host, kSignalC3m7Queen, {.a = 1});
        section_ = 1;
        host.show_objective(v.queen_line);
        if (const auto p = host.node_position(kC3m7NodeQueen)) signal(host, kSignalC3m7Swarm, {.a = 0x317, .pos = *p});
    } else if (is(note, kC3m7NodeFake)) {
        if (seen_fake_) return;
        seen_fake_ = true;
        host.log("Unit entering SS5!");  // 0x57a64c
        signal(host, kSignalC3m7Marker, {.a = 6, .b = 0});
    } else if (is(note, kC3m7NodeRZone) && section_ == 2) {
        host.play_effect(v.retrieval_sound, unit.position);
    }
}

// 0x930 mit 0xc4: jede Detonation kostet eine Bombe; nahe einem Punkt zählt sie.
void C3m7Script::on_bomb(ScriptHost& host, vec3 where) {
    const C3m7Values& v = c3m7_values();
    host.play_effect(v.bomb_sound, where);
    bool hit = false;
    for (int i = 0; i < kC3m7Points; ++i) {
        const auto k = static_cast<size_t>(i);
        if (planted_[k] || !(distance_sq(v.bomb_points[k], where) <= v.point_distance_sq)) continue;
        planted_[k] = true;
        hit = true;
        --needed_;
        --bombs_;
        signal(host, kSignalC3m7Marker, {.a = i, .b = 0});
        if (needed_ == 0) {
            section_ = 2;
            zone(host, RetrievalAction::Activate, kC3m7NodeRZone);
            signal(host, kSignalC3m7Marker, {.a = 6, .b = 0});
            play(host, kC3m7AllPlanted);
            host.show_objective(v.planted_line);
        } else if (needed_ == 1) {
            host.show_objective(v.last_line);
        } else {
            show_left(host);
        }
    }
    if (!hit) --bombs_;
    log_bombs(host);
    check_bombs(host);
}

void C3m7Script::log_bombs(ScriptHost& host) const {
    logf(host, "Bombs left = %d", bombs_);                    // 0x57a614
    logf(host, "Bombs planted = %d", kC3m7Points - needed_);  // 0x57a600
}

void C3m7Script::check_bombs(ScriptHost& host) {
    if (bombs_ < needed_) fail(host, c3m7_values().no_bombs_line);
}

void C3m7Script::show_left(ScriptHost& host) const {
    const C3m7Values& v = c3m7_values();
    host.show_objective_text(host.locale_text(v.left_before_line) + " " + std::to_string(needed_) + " " +
                             host.locale_text(v.left_after_line));
}

void C3m7Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    time_ = float32(time_ + dt);
    growl_time_ = float32(growl_time_ + dt);
    alarm_time_ = float32(alarm_time_ + dt);
    if (section_ == 2 && state_ < 4 && team_in_field(host) == 0) state_ = 5;
    switch (state_) {
        case 1:
            if (5.0f < time_) {
                state_ = 2;
                play(host, kC3m7Start);
            }
            break;
        case 2:
            alarm_brains(host);
            growl(host);
            break;
        case 5:
            finish_once(host, MissionOutcome::Won, "Mission completed");
            break;  // 0x924 mit 1
        default:
            break;
    }
    host.status().objective = state_;
}

// Ein Gehirnbug mit Terranern im Umkreis von 100 m weckt seine Löcher, höchstens einer je 45 s.
void C3m7Script::alarm_brains(ScriptHost& host) {
    const C3m7Values& v = c3m7_values();
    for (int i = 0; i < kC3m7Points; ++i) {
        UnitId& b = brains_[static_cast<size_t>(i)];
        const Unit* brain = host.units().find(b);
        if (!brain || !(v.alarm_seconds < alarm_time_)) continue;
        if (!humans_near(host, brain->position)) continue;
        bughole(host, i + 1, {kBugholeWake});  // die Löcher mit Datei-id i + 1
        bughole(host, i + 1, {kBugholeActivate});
        b = kNoUnit;
        alarm_time_ = 0.0;
    }
}

// The queen growls when the random wait is over and draws the next wait (3 to 7 s).
void C3m7Script::growl(ScriptHost& host) {
    if (!(growl_wait_ < growl_time_)) return;
    const C3m7Values& v = c3m7_values();
    host.play_effect(v.queen_sound + host.rng().next() % 3, host.node_position(kC3m7NodeQueen));
    growl_time_ = 0.0;
    growl_wait_ = static_cast<float>(host.rng().next()) / 32767.0f * 4.0f + 3.0f;
}

// 0x929: Uhr abgelaufen.
void C3m7Script::on_countdown(ScriptHost& host) {
    if (state_ >= 4) return;
    host.log("C3M7: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");
    fail(host, c3m7_values().time_up_line);
}

void C3m7Script::fail(ScriptHost& host, int line) {
    if (finished()) return;
    state_ = 4;
    countdown_stop(host, kSignalC3m7Timer);
    lose(host, line, "Mission failed");  // 0x924 mit 2
}

std::string C3m7Script::state_lines() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "c3m7_zustand: %d\nc3m7_abschnitt: %d\nc3m7_punkte_offen: %d\nc3m7_bomben: %d",
                  state_, section_, needed_, bombs_);
    return buf;
}

std::unique_ptr<MissionScript> make_c3m7() {
    return std::make_unique<C3m7Script>();
}

}  // namespace restta::mission::scripts
