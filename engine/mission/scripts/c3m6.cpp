// Missionsskript C3M6 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m6.h.
#include "mission/scripts/c3m6.h"

#include "core/files.h"
#include "game/airstrike.h"
#include "mission/scripts/scripts.h"

#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

float yaw_of(vec3 d) {
    return std::atan2(d.y, d.x);
}

}  // namespace

// Nachricht 1: Sequenzen, Arten zählen, Sequenz Drop, Tor "MAJOR" zu, Soldaten, Tanker, Kuppel.
void C3m6Script::on_create(ScriptHost& host) {
    const C3m6Values& v = c3m6_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    host.play_music(0);                            // sound_stream_play_4f5260(0)
    start(host, kC3m6SeqDrop);
    block_node(host, kC3m6NodeMajor, true);
    // 0x135 an UNIMAN: Zahl je Art, vor dem Anlegen der beiden Tanker.
    // ORIGINAL: Die beiden zählen darum nicht mit; wird einer getötet, wird der Zähler negativ (im Original
    // vorzeichenlos, also nicht 0). Das wirkt nur, wenn der Countdown abläuft, und dann leben ohnehin noch andere
    // (Test).
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer || !u.alive()) return;
        const int type = static_cast<int>(u.type);
        if (type == v.plasma_type) ++plasma_;
        if (type == v.brain_type) ++brains_;
        if (type == v.tanker_type) ++tankers_;
    });
    for (int i = 0; i < kC3m6Soldiers; ++i) {
        const C3m6Soldier& s = c3m6_soldiers()[static_cast<size_t>(i)];
        SpawnRequest r;
        r.type = static_cast<game::units::TypeId>(s.type);
        r.side = Side::Human;
        r.position = s.at;
        r.yaw = yaw_of(s.facing);
        r.flags = game::units::UnitScripted | game::units::UnitNoSelect;  // Besatzung der Basis
        soldiers_[static_cast<size_t>(i)] = host.spawn(r);
    }
    for (int i = 0; i < 2; ++i) {
        SpawnRequest r;
        r.type = static_cast<game::units::TypeId>(v.tanker_type);
        r.side = Side::Computer;
        r.position = v.tanker_at[static_cast<size_t>(i)];
        r.yaw = yaw_of(v.tanker_facing[static_cast<size_t>(i)]);
        host.spawn(r);
    }
    signal(host, kSignalC3m6Plasma, {1});
    signal(host, kSignalC3m6Dome, {1});
}

// 0x913 an B1 bis B3.
void C3m6Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (phase_ != 2 || mustered_ || unit.side != Side::Human || unit.has(game::units::UnitScripted)) return;
    if (is(note, kC3m6NodeB1) || is(note, kC3m6NodeB2) || is(note, kC3m6NodeB3)) muster(host);
}

void C3m6Script::on_sequence_end(ScriptHost& host, int id) {
    const C3m6Values& v = c3m6_values();
    if (id == kC3m6SeqDrop) {
        host.show_objective(v.drop_line);
        order_left_ = static_cast<float>(v.timer_ms) / 1000.0f;
    }
    if (id == kC3m6SeqSs1) {
        host.play_music(v.battle_music);
        countdown_start(host, v.countdown, kSignalC3m6Timer);
    }
    if (id == kC3m6SeqSs5) major_speaks(host);
}

// 0x915
void C3m6Script::on_landed(ScriptHost& host) {
    host.play_music(c3m6_values().landing_music);
}

void C3m6Script::on_dialogue_end(ScriptHost& host, int dialogue) {
    host.log("C3M6: TalkingHead dialogue finished");
    if (dialogue != kC3m6Major || !spoke_) return;
    phase_ = 3;
    win(host);  // 0x924 mit 1
}

void C3m6Script::on_event(ScriptHost& host, const GameEvent& e) {
    if (e.kind == EventKind::SequenceMessage && e.a == 0x93b) major_speaks(host);
    if (e.kind == EventKind::DropshipDone) host.log("Dropship complete!");  // 0x56dd54
}

void C3m6Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* u) {
    if (u && u->side == Side::Computer) on_bug_killed(host, e.a);
}

// 0x929: Uhr abgelaufen (sie läuft nur während der Jagd, report() hält sie an).
void C3m6Script::on_countdown(ScriptHost& host) {
    host.log("C3M6: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");
    if (plasma_ == 0 && brains_ == 0 && tankers_ == 0) return;
    phase_ = 3;
    lose(host, c3m6_values().fail_line, "Mission failed");
}

// 0x91c.
void C3m6Script::on_bug_killed(ScriptHost& host, int type) {
    const C3m6Values& v = c3m6_values();
    if (type == v.tanker_type) {
        --tankers_;
    } else if (type == v.plasma_type) {
        if (plasma_ != 0) --plasma_;
        if (plasma_ == 0) game::push_air_support(host.events(), true);  // dispatch_738_then_723_4ae120(1)
        signal(host, kSignalC3m6Count, {type, plasma_});
    } else if (type == v.brain_type) {
        --brains_;
        signal(host, kSignalC3m6Count, {type, brains_});
    } else {
        return;
    }
    if (phase_ == 1 && plasma_ == 0 && brains_ <= 0) report(host);
}

// Plasma- und Gehirnbugs sind weg: zur Basis.
void C3m6Script::report(ScriptHost& host) {
    const C3m6Values& v = c3m6_values();
    countdown_stop(host, kSignalC3m6Timer);
    phase_ = 2;
    host.show_objective(v.base_line);
    host.play_music(v.landing_music);
    play(host, kC3m6Base);
    signal(host, kSignalC3m6Icon, {1, 0, kNoUnit, host.node_position(kC3m6NodeB2).value_or(vec3{})});
    block_node(host, kC3m6NodeMajor, false);
    signal(host, kSignalC3m6Dome, {0});
}

// 0x913 an B1 bis B3: die Soldaten treten an, der Major (erster Soldat) kommt, Sequenz ss5 mit ihm.
void C3m6Script::muster(ScriptHost& host) {
    const C3m6Values& v = c3m6_values();
    mustered_ = true;
    signal(host, kSignalC3m6Icon, {0});
    for (int i = 1; i < kC3m6Soldiers; ++i) move(host, soldiers_[static_cast<size_t>(i)], v.muster_at);
    if (Unit* major = host.units().find(soldiers_[0])) major->position = v.muster_at;  // 0x4e4fe0 setzt ihn dorthin
    move(host, soldiers_[0], v.major_goal);
    start(host, kC3m6SeqSs5, soldiers_[0]);
}

// 0x93b: der Major spricht.
void C3m6Script::major_speaks(ScriptHost& host) {
    if (spoke_ || !mustered_) return;
    spoke_ = true;
    play(host, kC3m6Major);
}

void C3m6Script::on_frame(ScriptHost& host, double seconds) {
    const C3m6Values& v = c3m6_values();
    const float dt = static_cast<float>(seconds);
    time_ += dt;
    if (order_left_ >= 0.0f) {
        order_left_ -= dt;
        if (order_left_ < 0.0f) {  // Nachricht 6
            play(host, kC3m6Order);
            start(host, kC3m6SeqSs1);
        }
    }
    // Besatzung der Basis läuft umher (solange noch nicht angetreten).
    if (landed() && phase_ < 3 && !mustered_ && v.wander_seconds < time_) {
        const int point = host.rng().next() % kC3m6Soldiers;
        const UnitId id = soldiers_[static_cast<size_t>(host.rng().next() % kC3m6Soldiers)];
        if (const Unit* u = host.units().find(id); u && u->alive())
            move(host, id, c3m6_soldiers()[static_cast<size_t>(point)].at);
    }
    host.status().objective = phase_;
}

std::string C3m6Script::state_lines() const {
    char buf[192];
    std::snprintf(buf, sizeof buf,
                  "c3m6_phase: %d\nc3m6_plasma: %d\nc3m6_gehirnbugs: %d\nc3m6_tanker: %d\n"
                  "c3m6_angetreten: %s",
                  phase_, plasma_, brains_, tankers_, mustered_ ? "ja" : "nein");
    return buf;
}

std::unique_ptr<MissionScript> make_c3m6() {
    return std::make_unique<C3m6Script>();
}

}  // namespace restta::mission::scripts
