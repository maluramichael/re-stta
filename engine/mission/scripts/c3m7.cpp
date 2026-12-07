// Missionsskript C3M7 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m7.h.
#include "mission/scripts/c3m7.h"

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

// Mitgeführte Nova-Bomben nach Munition (im Original ein Inventareintrag je Bombe, 0x4e6910); -1 = unbegrenzt.
int carried_bombs(const Unit& u) {
    int n = 0;
    for (const game::units::WeaponState& w : u.weapons) {
        if (static_cast<int32_t>(w.type) != kC3mNovaBombType) continue;
        if (w.ammo < 0) return -1;
        n += w.ammo;
    }
    return n;
}

float distance_sq(vec3 a, vec3 b) {
    const vec3 d = a - b;
    return dot(d, d);
}

}  // namespace

// Nachricht 1: Sequenzen, Gehirnbugs, Bomben zählen, Rückholzone (1, 1), Musik, Sequenz Intro.
void C3m7Script::create(ScriptHost& host) {
    *this = C3m7Script{};
    begin(host);
    const C3m7Values& v = c3m7_values();
    growl_wait_ = static_cast<float>(host.rng().next()) / 32767.0f * 2.0f + 3.0f;
    int bombs = 0;
    bool unlimited = false;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human) {
            const int n = carried_bombs(u);
            if (n < 0)
                unlimited = true;
            else
                bombs += n;
        }
        if (u.side != Side::Computer || static_cast<int>(u.type) != v.brain_type) return;
        for (size_t i = 0; i < kC3m7Points; ++i) {
            if (distance_sq(v.brain_points[i], u.position) <= v.point_distance_sq) brains_[i] = u.id;
        }
    });
    bombs_ = !unlimited && bombs > 0 ? bombs : -1;
    signal(host, kSignalC3m7Queen, 0);
    zone(host, RetrievalAction::Create, kC3m7NodeRZone, kRetrievalZoneCall | kRetrievalZoneWalkIn);
    host.play_music(v.level_music);
    play_sequence(host, kC3m7SeqIntro, c3m7_sequences()[kC3m7SeqIntro]);
}

void C3m7Script::destroy(ScriptHost& host) {
    (void)host;
}

// 0x93a (am Ende der Sequenz Intro): Ziel, Königin, Countdown.
void C3m7Script::start(ScriptHost& host) {
    if (started_) return;
    started_ = true;
    const C3m7Values& v = c3m7_values();
    host.show_objective(v.start_line);
    time_ = 0.0f;
    state_ = 1;
    play_sequence(host, kC3m7SeqInit, c3m7_sequences()[kC3m7SeqInit]);
    countdown_ = v.countdown;
    signal(host, kSignalC3m7Timer, 1, 0, kNoUnit, {}, v.countdown);
}

void C3m7Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (const std::string_view note = c3m_node_note(e); !note.empty())
                on_node(host, e.unit, note);
            else if (e.text == kSignalC3mNovaBomb && e.a == kC3mNovaBombType)
                on_bomb(host, e.pos);
            break;
        case EventKind::SequenceEnded:
            if (!sequence_ended(e)) break;
            if (e.a == kC3m7SeqIntro) start(host);
            if (e.a == kC3m7SeqSs3) {
                const C3m7Values& v = c3m7_values();
                for (int i = 0; i < kC3m7Points; ++i)
                    if (!planted_[static_cast<size_t>(i)])
                        signal(host, kSignalC3m7Marker, i, 1, kNoUnit, v.bomb_points[static_cast<size_t>(i)]);
            }
            break;
        case EventKind::SequenceMessage:
            if (e.a == 0x93a) start(host);
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");
            break;  // 0x56dd54
        case EventKind::UnitKilled: {
            for (UnitId& b : brains_)
                if (b != kNoUnit && b == e.unit) b = kNoUnit;  // 0x91c
            const Unit* u = host.units().find(e.unit);
            if (!u || u->side != Side::Human) break;
            log_line(host, "C3M7: Terran unit killed UnitID=%u", e.unit);  // 0x91a
            if (bombs_ >= 0) bombs_ -= carried_bombs(*u);
            log_bombs(host);
            check_bombs(host);
            break;
        }
        default:
            break;
    }
}

// 0x913 (Einheiten mit Flag 0x10000).
void C3m7Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || u->side != Side::Human) return;
    const C3m7Values& v = c3m7_values();
    if (files::iequals(note, kC3m7NodeSs2)) {
        if (seen_ss2_) return;
        seen_ss2_ = true;
        say(host, c3m7_dialogues(), kC3m7Ss2);
        if (const auto p = host.node_position(kC3m7NodeFake)) signal(host, kSignalC3m7Marker, 6, 1, kNoUnit, *p);
    } else if (files::iequals(note, kC3m7NodeSs3)) {
        if (seen_ss3_ || sequence_running(kC3m7SeqIntro)) return;
        seen_ss3_ = true;
        host.log("Unit entering SS3!");  // 0x56dd6c
        play_sequence(host, kC3m7SeqSs3, c3m7_sequences()[kC3m7SeqSs3]);
        std::optional<vec3> at;
        if (const auto look = host.camera_look()) at = look->eye;
        host.play_effect(v.queen_sound + 2, at);  // 0x2b4
        signal(host, kSignalC3m7Queen, 1);
        section_ = 1;
        host.show_objective(v.queen_line);
        if (const auto p = host.node_position(kC3m7NodeQueen)) signal(host, kSignalC3m7Swarm, 0x317, 0, kNoUnit, *p);
    } else if (files::iequals(note, kC3m7NodeFake)) {
        if (seen_fake_) return;
        seen_fake_ = true;
        host.log("Unit entering SS5!");  // 0x57a64c
        signal(host, kSignalC3m7Marker, 6, 0);
    } else if (files::iequals(note, kC3m7NodeRZone) && section_ == 2) {
        host.play_effect(v.retrieval_sound, u->position);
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
        if (bombs_ > 0) --bombs_;
        signal(host, kSignalC3m7Marker, i, 0);
        if (needed_ == 0) {
            section_ = 2;
            zone(host, RetrievalAction::Activate, kC3m7NodeRZone);
            signal(host, kSignalC3m7Marker, 6, 0);
            say(host, c3m7_dialogues(), kC3m7AllPlanted);
            host.show_objective(v.planted_line);
        } else if (needed_ == 1) {
            host.show_objective(v.last_line);
        } else {
            show_count(host, v.left_before_line, needed_, v.left_after_line);
        }
    }
    if (!hit && bombs_ > 0) --bombs_;
    log_bombs(host);
    check_bombs(host);
}

void C3m7Script::log_bombs(ScriptHost& host) const {
    log_line(host, "Bombs left = %d", bombs_);                    // 0x57a614
    log_line(host, "Bombs planted = %d", kC3m7Points - needed_);  // 0x57a600
}

void C3m7Script::check_bombs(ScriptHost& host) {
    if (bombs_ >= 0 && bombs_ < needed_) fail(host, c3m7_values().no_bombs_line);
}

void C3m7Script::on_frame(ScriptHost& host, double seconds) {
    const C3m7Values& v = c3m7_values();
    const float dt = static_cast<float>(seconds);
    time_ += dt;
    growl_time_ += dt;
    alarm_time_ += dt;
    if (countdown_ >= 0.0 && state_ < 4) {
        countdown_ -= seconds;
        if (countdown_ < 0.0) {  // 0x929
            host.log("C3M7: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");
            fail(host, v.time_up_line);
        }
    }
    if (section_ == 2 && state_ < 4 && team_in_field(host) == 0) state_ = 5;
    switch (state_) {
        case 1:
            if (5.0f < time_) {
                state_ = 2;
                say(host, c3m7_dialogues(), kC3m7Start);
            }
            break;
        case 2: {
            // Ein Gehirnbug mit Terranern im Umkreis von 100 m weckt seine Löcher, höchstens einer je 45 s.
            for (int i = 0; i < kC3m7Points; ++i) {
                UnitId& b = brains_[static_cast<size_t>(i)];
                const Unit* brain = host.units().find(b);
                if (!brain || !(v.alarm_seconds < alarm_time_)) continue;
                bool near = false;
                host.units().for_each([&](const Unit& u) {
                    if (u.side == Side::Human && u.alive() && !u.has(game::units::UnitHidden) &&
                        distance_xy(u.position, brain->position) <= v.alarm_radius)
                        near = true;
                });
                if (!near) continue;
                signal(host, kSignalC3m7Alarm, i + 1, 0, b, brain->position);
                b = kNoUnit;
                alarm_time_ = 0.0f;
            }
            if (growl_wait_ < growl_time_) {
                host.play_effect(v.queen_sound + host.rng().next() % 3, host.node_position(kC3m7NodeQueen));
                growl_time_ = 0.0f;
                growl_wait_ = static_cast<float>(host.rng().next()) / 32767.0f * 4.0f + 3.0f;
            }
            break;
        }
        case 5:
            finish_once(host, MissionOutcome::Won, "Mission completed");
            break;  // 0x924 mit 1
        default:
            break;
    }
    host.status().objective = state_;
}

void C3m7Script::fail(ScriptHost& host, int line) {
    if (finished()) return;
    state_ = 4;
    countdown_ = -1.0;
    host.set_result_text(line);
    finish_once(host, MissionOutcome::Lost, "Mission failed");  // 0x924 mit 2
}

std::string C3m7Script::debug_state() const {
    char buf[160];
    std::snprintf(buf, sizeof buf,
                  "c3m7_zustand: %d\nc3m7_abschnitt: %d\nc3m7_punkte_offen: %d\nc3m7_bomben: %d\n"
                  "c3m7_countdown: %.1f",
                  state_, section_, needed_, bombs_, countdown_);
    return buf;
}

std::unique_ptr<MissionScript> make_c3m7() {
    return std::make_unique<C3m7Script>();
}

}  // namespace restta::mission::scripts
