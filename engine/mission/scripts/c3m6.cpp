// Missionsskript C3M6 (Paket w9-skripte-c3). Ablauf und Belege im Kopf von c3m6.h.
#include "mission/scripts/c3m6.h"

#include "core/files.h"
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
void C3m6Script::create(ScriptHost& host) {
    *this = C3m6Script{};
    begin(host);
    const C3m6Values& v = c3m6_values();
    host.play_music(0);  // sound_stream_play_4f5260(0)
    play_sequence(host, kC3m6SeqDrop, c3m6_sequences()[kC3m6SeqDrop]);
    block_node_links(host, kC3m6NodeMajor, true);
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
    signal(host, kSignalC3m6Plasma, 1);
    signal(host, kSignalC3m6Dome, 1);
}

void C3m6Script::destroy(ScriptHost& host) {
    (void)host;
}

void C3m6Script::on_event(ScriptHost& host, const GameEvent& e) {
    const C3m6Values& v = c3m6_values();
    switch (e.kind) {
        case EventKind::ScriptSignal: {
            const std::string_view note = c3m_node_note(e);
            if (note.empty() || phase_ != 2 || mustered_) break;
            const Unit* u = host.units().find(e.unit);
            if (!u || u->side != Side::Human || u->has(game::units::UnitScripted)) break;
            if (files::iequals(note, kC3m6NodeB1) || files::iequals(note, kC3m6NodeB2) ||
                files::iequals(note, kC3m6NodeB3))
                muster(host);
            break;
        }
        case EventKind::SequenceEnded:
            if (!sequence_ended(e)) break;
            if (e.a == kC3m6SeqDrop) {
                host.show_objective(v.drop_line);
                order_left_ = static_cast<float>(v.timer_ms) / 1000.0f;
            }
            if (e.a == kC3m6SeqSs1) {
                host.play_music(v.battle_music);
                countdown_ = v.countdown;
                signal(host, kSignalC3m6Timer, 1, 0, kNoUnit, {}, v.countdown);
            }
            if (e.a == kC3m6SeqSs5) major_speaks(host);
            break;
        case EventKind::SequenceMessage:
            if (e.a == 0x93b) major_speaks(host);
            break;
        case EventKind::DropshipLanded:  // 0x915
            if (landed_) break;
            landed_ = true;
            host.play_music(v.landing_music);
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");
            break;  // 0x56dd54
        case EventKind::DialogueFinished:
            host.log("C3M6: TalkingHead dialogue finished");
            if (e.a == kC3m6Major && spoke_) {
                phase_ = 3;
                finish_once(host, MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
            }
            break;
        case EventKind::UnitKilled:
            if (const Unit* u = host.units().find(e.unit); u && u->side == Side::Computer) on_bug_killed(host, e.a);
            break;
        default:
            break;
    }
}

// 0x91c.
void C3m6Script::on_bug_killed(ScriptHost& host, int type) {
    const C3m6Values& v = c3m6_values();
    if (type == v.tanker_type) {
        --tankers_;
    } else if (type == v.plasma_type) {
        if (plasma_ != 0) --plasma_;
        signal(host, kSignalC3m6Count, type, plasma_);
    } else if (type == v.brain_type) {
        --brains_;
        signal(host, kSignalC3m6Count, type, brains_);
    } else {
        return;
    }
    if (phase_ == 1 && plasma_ == 0 && brains_ <= 0) report(host);
}

// Plasma- und Gehirnbugs sind weg: zur Basis.
void C3m6Script::report(ScriptHost& host) {
    const C3m6Values& v = c3m6_values();
    countdown_ = -1.0;
    signal(host, kSignalC3m6Timer, 0);
    phase_ = 2;
    host.show_objective(v.base_line);
    host.play_music(v.landing_music);
    say(host, c3m6_dialogues(), kC3m6Base);
    signal(host, kSignalC3m6Icon, 1, 0, kNoUnit, host.node_position(kC3m6NodeB2).value_or(vec3{}));
    block_node_links(host, kC3m6NodeMajor, false);
    signal(host, kSignalC3m6Dome, 0);
}

// 0x913 an B1 bis B3: die Soldaten treten an, der Major (erster Soldat) kommt, Sequenz ss5 mit ihm.
void C3m6Script::muster(ScriptHost& host) {
    const C3m6Values& v = c3m6_values();
    mustered_ = true;
    signal(host, kSignalC3m6Icon, 0);
    for (int i = 1; i < kC3m6Soldiers; ++i) order_move(host, soldiers_[static_cast<size_t>(i)], v.muster_at);
    if (Unit* major = host.units().find(soldiers_[0])) major->position = v.muster_at;  // 0x4e4fe0 setzt ihn dorthin
    order_move(host, soldiers_[0], v.major_goal);
    play_sequence(host, kC3m6SeqSs5, c3m6_sequences()[kC3m6SeqSs5], soldiers_[0]);
}

// 0x93b: der Major spricht.
void C3m6Script::major_speaks(ScriptHost& host) {
    if (spoke_ || !mustered_) return;
    spoke_ = true;
    say(host, c3m6_dialogues(), kC3m6Major);
}

void C3m6Script::on_frame(ScriptHost& host, double seconds) {
    const C3m6Values& v = c3m6_values();
    const float dt = static_cast<float>(seconds);
    time_ += dt;
    if (order_left_ >= 0.0f) {
        order_left_ -= dt;
        if (order_left_ < 0.0f) {  // Nachricht 6
            say(host, c3m6_dialogues(), kC3m6Order);
            play_sequence(host, kC3m6SeqSs1, c3m6_sequences()[kC3m6SeqSs1]);
        }
    }
    if (countdown_ >= 0.0 && phase_ == 1) {
        countdown_ -= seconds;
        if (countdown_ < 0.0) {  // 0x929
            host.log("C3M6: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");
            signal(host, kSignalC3m6Timer, 0);
            if (plasma_ != 0 || brains_ != 0 || tankers_ != 0) {
                host.set_result_text(v.fail_line);
                phase_ = 3;
                finish_once(host, MissionOutcome::Lost, "Mission failed");
            }
        }
    }
    // Besatzung der Basis läuft umher (solange noch nicht angetreten).
    if (landed_ && phase_ < 3 && !mustered_ && v.wander_seconds < time_) {
        const int point = host.rng().next() % kC3m6Soldiers;
        const UnitId id = soldiers_[static_cast<size_t>(host.rng().next() % kC3m6Soldiers)];
        if (const Unit* u = host.units().find(id); u && u->alive())
            order_move(host, id, c3m6_soldiers()[static_cast<size_t>(point)].at);
    }
    host.status().objective = phase_;
}

std::string C3m6Script::debug_state() const {
    char buf[192];
    std::snprintf(buf, sizeof buf,
                  "c3m6_phase: %d\nc3m6_plasma: %d\nc3m6_gehirnbugs: %d\nc3m6_tanker: %d\n"
                  "c3m6_countdown: %.1f\nc3m6_angetreten: %s",
                  phase_, plasma_, brains_, tankers_, countdown_, mustered_ ? "ja" : "nein");
    return buf;
}

std::unique_ptr<MissionScript> make_c3m6() {
    return std::make_unique<C3m6Script>();
}

}  // namespace restta::mission::scripts
