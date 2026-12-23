// Missionsskript C3M1 (Paket w9-skripte-c3). Ablauf, Zielkette und Belege im Kopf von c3m1.h.
#include "mission/scripts/c3m1.h"

#include "core/files.h"
#include "game/airstrike.h"
#include "game/nova_bomb.h"
#include "mission/scripts/scripts.h"

#include <cstdio>

namespace restta::mission::scripts {

namespace {

bool zombie(const Unit& u) {
    const C3m1Values& v = c3m1_values();
    return static_cast<int>(u.type) >= v.zombie_first && static_cast<int>(u.type) <= v.zombie_last;
}

// Flag 0x10000 (Terraner), das die Knotenauslöser 0x913 verlangen.
bool terran(const Unit& u) {
    return u.side == Side::Human && u.alive();
}

}  // namespace

// Nachricht 1: Datenblock nullen, Sequenzen laden, Tongruppe 0x80000, Kanten um "Hill" sperren, "Horizontal Gate"
// verbergen, 0x93a an sich selbst (Zustand 1), Symbole an Blast und SgtPea, Rückholzone zum Betreten (1, 1).
void C3m1Script::on_create(ScriptHost& host) {
    const C3m1Values& v = c3m1_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    set_node_links(host, kC3m1NodeHill, Links::Blocked);
    signal(host, kSignalC3m1Object, {.a = 0, .b = 1, .pos = v.gate_point});
    // Zombies sind bis zum Wecken nicht im Objektraster (Flag 0x400000 kommt erst mit 0x4d4c90): kein Ziel, tun nichts.
    // ABWEICHUNG: in der Engine als schlafend und unverwundbar (vermutet gleiche Wirkung).
    host.units().for_each([](Unit& u) {
        if (zombie(u)) u.flags |= game::units::UnitAsleep | game::units::UnitInvulnerable;
    });
    zone(host, RetrievalAction::Create, kC3m1NodeRZone, kRetrievalZoneCall | kRetrievalZoneWalkIn);
    if (const auto p = host.node_position(kC3m1NodeBlast))
        signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerBlast, .b = 1, .pos = *p});
    if (const auto p = host.node_position(kC3m1NodeSergeant))
        signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerSergeant, .b = 1, .pos = *p});
    state_bits_ = 2;
    state_ = next_state_ = 1;  // 0x93a
    run_states(host);
}

void C3m1Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::NovaBomb:  // 0x930, erst nach der Zündung
            if (e.a == game::kNovaBombType && e.b == game::kNovaBombDetonated) on_blast(host, e.pos);
            break;
        case EventKind::SequenceMessage:
            if (e.a == 0x93b) bits_ |= kC3m1BitIntroDone;
            if (e.a == 0x940) sergeant_talks(host);
            if (e.a == 0x93d && e.unit != kNoUnit) sergeant_joins(host, e.unit);
            break;
        default:
            break;
    }
}

void C3m1Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC3m1SeqIntro) on_intro_end(host);
    if (id == kC3m1SeqPeatree) on_peatree_end(host);
}

// 0x913 (nur Einheiten mit Flag 0x10000).
void C3m1Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!terran(unit)) return;
    if (is(note, kC3m1NodeSergeant)) {
        bits_ |= kC3m1BitSergeantNode;
        trigger_ = unit.id;
    }
    if (is(note, kC3m1NodeSs3) && !(state_bits_ & kC3m1SergeantDead) && state_ == 9 && !(state_bits_ & kC3m1Ss3Said)) {
        play(host, 2);
        state_bits_ |= kC3m1Ss3Said;
    }
}

// 0x918 (Wanzenloch) und 0x91a (Terraner tot).
void C3m1Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* u) {
    const C3m1Values& v = c3m1_values();
    if (e.a == v.bughole_type) bits_ |= kC3m1BitBughole;
    if (u && zombie(*u)) {
        host.log("C3M1: Zombie Killed");  // 0x575cac
        const int32_t index = static_cast<int32_t>(tags_.size());
        tags_.push_back({u->position, false});
        signal(host, kSignalC3m1Marker,
               {.a = kC3m1MarkerTag + index,
                .b = 1,
                .unit = e.unit,
                .pos = {u->position.x, u->position.y, u->position.z + v.tag_icon_height}});
    }
    if (sergeant_ != kNoUnit && e.unit == sergeant_) {
        state_bits_ |= kC3m1SergeantDead;
        host.set_result_text(v.sergeant_dead_line);  // set_string_copy_4f25b0
        finish_once(host, MissionOutcome::Lost, "Mission failed");
    }
}

// 0x930 mit a = 0xc4: weiter als 30 m von SS1 verliert der Spieler, näher sprengt die Bombe nach dem Intro.
void C3m1Script::on_blast(ScriptHost& host, vec3 where) {
    if (bits_ & kC3m1BitBlown) return;
    const C3m1Values& v = c3m1_values();
    const vec3 ss1 = host.node_position(kC3m1NodeSs1).value_or(vec3{});
    if (!(distance(where, ss1) < v.blast_radius)) {
        host.set_result_text(v.wrong_blast_line);
        finish_once(host, MissionOutcome::Lost, "Mission failed");
        return;
    }
    if (!(bits_ & kC3m1BitIntroDone)) return;
    signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerBlast, .b = 0});
    host.show_objective(v.objective_base + 1 + 4);  // locale_get_string_offset(0x32f, 4)
    bits_ |= kC3m1BitBlown;
}

// 0xc13 mit der Instanz des Intros (+0x0c); das Sequenzobjekt SSC3M1SS1 schickt dazu 0x93b.
void C3m1Script::on_intro_end(ScriptHost& host) {
    bits_ |= kC3m1BitIntroDone;
    host.play_music(c3m1_values().level_music);  // sound_stream_close_then_play_field_74_4f2330
}

// 0xc13 mit der Sequenz Peatree (+0x14): 0x27b an die Einheit an SgtPea, Zombies wecken; das Sequenzobjekt legt beim
// Ende den Sergeant an (0x50ad10, Nachricht 2).
void C3m1Script::on_peatree_end(ScriptHost& host) {
    if (!talked_) sergeant_talks(host);  // ohne Klasse SSC3M1SS2 im Abspieler kommt 0x940 nicht
    host.units().for_each([&](Unit& u) {
        if (!zombie(u) || !u.alive()) return;
        u.flags &= ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitInvulnerable);
        signal(host, kSignalC3m1ZombieActive, {.a = 0, .b = 0, .unit = u.id});
        host.log("C3M1: Activating Zombies");  // 0x575d2c
        ++zombies_open_;
    });
    if (sergeant_ != kNoUnit) return;  // 0x93d kam schon vom Abspieler
    // ABWEICHUNG: Das Original legt ihn im Sequenzobjekt an der letzten Lage von Sgt_Peatree an; hier am Knoten SgtPea.
    SpawnRequest req;
    req.type = static_cast<game::units::TypeId>(c3m1_values().sergeant_type);
    req.side = Side::Human;
    req.position = host.node_position(kC3m1NodeSergeant).value_or(vec3{});
    req.label = std::string(kC3m1Sergeant);
    req.flags = game::units::UnitStrikeTeam;  // fn_4f2740 mit param_8 = 1: Platz im Strike-Team
    sergeant_joins(host, host.spawn(req));
}

// 0x93d
void C3m1Script::sergeant_joins(ScriptHost& host, UnitId unit) {
    (void)host;
    sergeant_ = unit;
    bits_ |= kC3m1BitSergeantHere;
}

// 0x940 (Befehl "Talk" der Sequenz Peatree).
void C3m1Script::sergeant_talks(ScriptHost& host) {
    talked_ = true;
    play(host, 1);
}

// Nachricht 6 (Zeitgeber) und 8 (je Bild).
void C3m1Script::on_frame(ScriptHost& host, double seconds) {
    const C3m1Values& v = c3m1_values();
    if (phase_left_ > 0.0) {
        phase_left_ -= seconds;
        if (phase_left_ <= 1e-9) {  // 0x4d4b70: verzögerter Wechsel, ohne Zieltext
            phase_left_ = 0.0;
            state_ = next_state_;
            state_bits_ = v.state_bits[static_cast<size_t>(next_state_)];
        }
    }
    if (failing_ && fail_left_ > 0.0) {
        fail_left_ -= seconds;
        if (fail_left_ <= 1e-9) finish_once(host, MissionOutcome::Lost, "Mission failed");
    }
    flash_time_ = float32(flash_time_ + float32(seconds));
    run_states(host);
    count_team(host);
    if (bits_ & kC3m1BitSergeantNode) collect_tags(host);
    if (team_ == 0 && state_ != 12 && !failing_) {
        failing_ = true;
        fail_left_ = v.fail_ms / 1000.0;
    }
    host.status().objective = state_;
}

void C3m1Script::run_states(ScriptHost& host) {
    for (int guard = 0; guard < kC3m1StateCount && step(host); ++guard) {
    }
}

bool C3m1Script::step(ScriptHost& host) {
    if (state_bits_ & kC3m1Waiting) return false;
    if (state_ <= 4) return step_opening(host);
    if (state_ <= 8) return step_sergeant(host);
    return step_closing(host);
}

bool C3m1Script::step_opening(ScriptHost& host) {
    switch (state_) {
        case 1:
            start(host, kC3m1SeqIntro);
            enter(host, 2);
            return true;
        case 2:
            if (!(bits_ & kC3m1BitIntroDone)) return false;
            if (const auto p = host.node_position(kC3m1NodeBlast))
                signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerBlast, .b = 2, .pos = *p});
            enter(host, 3);
            return true;
        case 3:
            if (!(bits_ & kC3m1BitBlown)) return false;
            blow_up(host);
            enter(host, 4);
            return true;
        case 4:
            if (!(bits_ & kC3m1BitBughole)) return false;
            enter(host, 5);
            return true;
        default:
            return false;
    }
}

bool C3m1Script::step_sergeant(ScriptHost& host) {
    switch (state_) {
        case 5:
            host.show_objective(c3m1_values().objective_base + 1 + 5);
            play(host, 0);
            if (const auto p = host.node_position(kC3m1NodeSergeant))
                signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerSergeant, .b = 2, .pos = *p});
            enter(host, 6);
            return true;
        case 6:
            if (!(bits_ & kC3m1BitSergeantNode)) return false;
            signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerSergeant, .b = 0});
            start(host, kC3m1SeqPeatree, trigger_);
            enter(host, 7);
            return true;
        case 7:
            if (!(bits_ & kC3m1BitSergeantHere)) return false;
            enter(host, 8);
            return true;
        case 8:
            enter(host, 9);
            return true;
        default:
            return false;
    }
}

bool C3m1Script::step_closing(ScriptHost& host) {
    switch (state_) {
        case 9:
            if (flash_time_ > flash_interval_) {
                flash_time_ = 0.0;
                toggle_flash(host);
            }
            if (!(bits_ & kC3m1BitTagsDone)) return false;
            play(host, 3);
            enter(host, 10);
            return true;
        case 10:
            zone(host, RetrievalAction::Activate, kC3m1NodeRZone);
            enter(host, 11);
            return true;
        case 11:
            count_team(host);
            if (!(bits_ & kC3m1BitTeamGone)) return false;
            host.play_music(c3m1_values().victory_music);
            enter(host, 12);
            return true;
        case 12:
            // 0x924 mit 1 und 10 (zweiter Wert, vermutet Verzögerung der Blende).
            finish_once(host, MissionOutcome::Won, "Mission completed");
            return false;
        default:
            return false;
    }
}

void C3m1Script::enter(ScriptHost& host, int state) {
    const C3m1Values& v = c3m1_values();
    next_state_ = state;
    const int delay = v.state_delay_ms[static_cast<size_t>(state)];
    if (delay != 0) {
        state_bits_ |= kC3m1Waiting;
        phase_left_ = delay / 1000.0;
        return;
    }
    state_ = state;
    state_bits_ = v.state_bits[static_cast<size_t>(state)];
    host.status().objective = state_;
    host.show_objective(v.objective_base + 1 + state);
}

void C3m1Script::count_team(ScriptHost& host) {
    team_ = team_in_field(host);
    if (team_ == 0) bits_ |= kC3m1BitTeamGone;
}

// Jede Einheit des Spielers höchstens 3 m (im Raum) von einer Marke sammelt sie ein; bei 0 offenen Zombies ist das Ziel
// erfüllt.
void C3m1Script::collect_tags(ScriptHost& host) {
    const C3m1Values& v = c3m1_values();
    host.units().for_each([&](const Unit& u) {
        if (!terran(u) || u.has(game::units::UnitHidden)) return;
        for (size_t i = 0; i < tags_.size(); ++i) {
            Tag& t = tags_[i];
            if (t.collected || !(distance(t.pos, u.position) < v.tag_radius)) continue;
            t.collected = true;
            signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerTag + static_cast<int32_t>(i), .b = 0});
            --zombies_open_;
            objective_count(host, v.tags_before_line, zombies_open_, v.tags_after_line);  // "%s (%d %s)" 0x56e440
            if (zombies_open_ < 1) bits_ |= kC3m1BitTagsDone;
        }
    });
}

void C3m1Script::toggle_flash(ScriptHost& host) {
    flash_on_ = !flash_on_;
    signal(host, kSignalC3m1Flash, {.a = flash_on_ ? 1 : 0});
    if (flash_on_) {
        host.units().for_each([&](const Unit& u) {
            if (!zombie(u) || !u.alive()) return;
            host.log("C3M1: Flashing Zombies on Tact Map");  // 0x575d48
            signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerFlash, .b = 1, .unit = u.id, .pos = u.position});
        });
        for (const auto& t : tags_)
            if (!t.collected) signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerFlash, .b = 1, .pos = t.pos});
    } else {
        signal(host, kSignalC3m1Marker, {.a = kC3m1MarkerFlash});
    }
    flash_interval_ = flash_on_ ? 1.0f : 4.0f;
}

// Zustand 3: Explosionen und Ton an Blast, Gebäude weg, Tor sichtbar, Kanten um "Hill" offen, Wanzenloch alarmieren.
void C3m1Script::blow_up(ScriptHost& host) {
    const C3m1Values& v = c3m1_values();
    const vec3 blast = host.node_position(kC3m1NodeBlast).value_or(vec3{});
    host.play_effect(v.blast_effect, blast);
    signal(host, kSignalC3m1Blast, {.a = 0, .b = 0, .pos = blast});
    signal(host, kSignalC3m1Object, {.a = 1, .b = 1, .pos = v.gate_point});
    signal(host, kSignalC3m1Object, {.a = 0, .b = 0, .pos = v.gate_point});
    set_node_links(host, kC3m1NodeHill, Links::Open);
    // computer_spawn_markers_4d48f0: das erste Loch mit Datei-id 2 (in c3m1 das einzige).
    bughole(host, 2, {kBugholeActivate | kBugholeOnlyFirst});
    bughole(host, 2, {kBugholeWake | kBugholeOnlyFirst});
}

std::string C3m1Script::state_lines() const {
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "c3m1_zustand: %d (nach %d, %.2f s)\nc3m1_bits: 0x%02x/0x%03x\nc3m1_feld: %d\n"
                  "c3m1_zombies_offen: %d\nc3m1_marken: %d\nc3m1_sergeant: %u",
                  state_, next_state_, phase_left_, bits_, state_bits_, team_, zombies_open_,
                  static_cast<int>(tags_.size()), sergeant_);
    return buf;
}

std::unique_ptr<MissionScript> make_c3m1() {
    return std::make_unique<C3m1Script>();
}

}  // namespace restta::mission::scripts
