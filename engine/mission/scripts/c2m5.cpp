// Missionsskript C2M5 (Paket w9-skripte-c2). Zielkette und Marken im Kopf von c2m5.h.
//
// Nachrichten des Handlers fn_4bdc00: 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten, 0x915 Landung, 0x916 nur
// Logzeile, 0x91a Terraner tot, 0x91c Bug tot (Plasma), 0x928 Ruf, 0x92c Ausstieg (Engine), 0x93e Ton aus der
// Sequenz, 0x940 Freiwilliger, 0x941 Dialog aus der Sequenz, 0xc13 Sequenz zu Ende. Ohne Gegenstück: 0x918 (zählt
// Wanzenlöcher, die Zahl wirkt nicht), 0x935 (kein Absender gefunden), 0x939, 0x93a bis 0x93d und 0x93f (Kennungen
// zwischen Sequenz und Skript). Das Feuerwerk am Himmel (alle 20 bis 30 s, Blitze und Flak um die Kamera) ist reiner
// Effekt und fehlt.
#include "mission/scripts/c2m5.h"

#include "game/airstrike.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"

#include <cstdio>
#include <vector>

namespace restta::mission::scripts {

namespace {

// Flags &= 0xef9fffff at spawn (0x4bf7d3), 0xef1fffff for whoever goes into the lab (0x4bed5b, 0x4bedfe).
constexpr uint32_t kNotYet = game::units::UnitNoSelect | game::units::UnitScripted | game::units::UnitPassable;

}  // namespace

// Create: Bishop mit Nixon und vier Soldaten (noch nicht im Trupp), Oberst Schmidt und die Figur der Sequenzen,
// Sequenzen init (mit Schmidt) und DropShip, Zieltext 0, Symbole an SS3 bis SS5, Rückholzone.
void C2m5Script::on_create(ScriptHost& host) {
    const C2m5Values& v = c2m5_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    group_[0] = spawn_soldier(host, {v.bishop_type, v.bishop, 0.0f, "Bishop", kNotYet});
    for (size_t i = 0; i < v.offsets.size(); ++i) {
        const int type = i == 0 ? v.nixon_type : v.trooper_type;
        group_[i + 1] = spawn_soldier(host, {type, v.bishop + v.offsets[i], 0.0f, i == 0 ? "Nixon" : "", kNotYet});
    }
    // Schmidt und die Figur für den Freiwilligen setzt das Original 100 m unter die Karte; die Sequenzen stellen sie.
    const vec3 ss4 = node(host, "SS4");
    schmidt_ = spawn_soldier(host, {v.schmidt_type, ss4, 0.0f, "Schmidt", kNotYet});
    extra_ = spawn_soldier(host, {v.volunteer_type, node(host, "SS5"), 0.0f, "", kNotYet | game::units::UnitHidden});
    start(host, kC2m5SeqInit, schmidt_);
    show(host, 0);
    start(host, kC2m5SeqDropShip);
    icon(host, 0, Icon::Show, "SS3");
    zone(host, RetrievalAction::Create, "RZone", kRetrievalZoneCall);
}

void C2m5Script::on_destroy(ScriptHost& host) {
    for (const UnitId id : group_)
        if (host.units().find(id)) host.remove(id);
    for (const UnitId id : {schmidt_, extra_})
        if (host.units().find(id)) host.remove(id);
}

// locale_get_string_offset(0x30a, state)
void C2m5Script::show(ScriptHost& host, int state) {
    objective(host, c2m5_values().objective_base + 1 + state);
}

void C2m5Script::icon(ScriptHost& host, int slot, Icon shown, std::string_view note) {
    signal(host, kSignalC2m5Icon,
           {.a = slot, .b = shown == Icon::Show ? 1 : 0, .pos = note.empty() ? vec3{} : node(host, note)});
}

void C2m5Script::on_landed(ScriptHost& host) {
    if (landed_music_) return;
    landed_music_ = true;
    host.play_music(c2m5_values().battle_music);
    end_ = 1;
    timer_ = 0.0;
}

bool C2m5Script::bugs_near(ScriptHost& host, UnitId unit, float radius) {
    const Unit* c = host.units().find(unit);
    if (!c) return false;
    for (const UnitId id : host.units().within_xy(c->position, radius, game::units::side_mask(Side::Computer))) {
        const Unit* u = host.units().find(id);
        if (u && u->kind == UnitKind::Bug && !u->has(game::units::UnitHidden)) return true;
    }
    return false;
}

// Flags |= 0x10e00000
void C2m5Script::bishop_back(ScriptHost& host, UnitId bishop) {
    join_team(host, bishop);
}

// Knoten

void C2m5Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!human_mobile(unit)) return;
    if (is(note, "SS2")) {
        if (ss2_) return;
        ss2_ = true;
        start(host, kC2m5SeqSs2);
        show(host, state_);
        host.log("[c2m5 ss2] bridge destruction");  // 0x571178
    } else if (is(note, "SS3")) {
        if (state_ != 0) return;
        state_ = 1;
        show(host, 1);
    } else if (is(note, "SS4")) {
        if (state_ != 2 || unit.id != bishop()) return;
        state_ = 3;
        show(host, 3);
        host.log("[c2m5] Bishop arrive base");  // 0x57115c
    } else if (is(note, "SS5")) {
        if (state_ == 4 && unit.id == bishop()) {
            state_ = 5;
            timer_ = 0.0;
            icon(host, 2, Icon::Hide);
            play(host, 3);
            start(host, kC2m5SeqSs5, bishop());
            unit.flags &= ~static_cast<uint32_t>(game::units::UnitStrikeTeam | game::units::UnitSelected);
            unit.flags |= kNotYet;
            host.log("[c2m5 ss5] Bishop and his group go into the lab");  // 0x571128
        } else if (state_ == 9 && volunteered_ && unit.id == candidate_) {
            state_ = 10;
            zone(host, RetrievalAction::Activate, "RZone");
            host.log("hide selected volunteer trooper");  // 0x571104
            // Der Soldat geht ins Labor: verborgen, aus dem Trupp und tödlich getroffen (0x219).
            unit.flags &= ~static_cast<uint32_t>(game::units::UnitStrikeTeam | game::units::UnitSelected);
            unit.flags |= kNotYet | game::units::UnitHidden;
            start(host, kC2m5SeqSs6b, bishop(), extra_);
            show(host, state_);
            host.log("[c2m5] volunteer arrive the lab door");  // 0x5710dc
        }
    }
}

// Tote

void C2m5Script::fail(ScriptHost& host, int line, float elapsed) {
    failure_line_ = line;
    host.set_result_text(line);
    end_ = 0xe;
    timer_ = elapsed;
}

void C2m5Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m5Values& v = c2m5_values();
    if ((unit ? unit->type : e.a) == v.plasma_type && (!unit || unit->side == Side::Computer)) {  // 0x91c
        // ORIGINAL: Der Zähler beginnt bei 0 und erreicht darum nie wieder 0.
        if (--plasma_ == 0) {
            signal(host, kSignalC2m5Hud, {.a = 1});
            game::push_air_support(host.events(), true);  // dispatch_738_then_723_4ae120(1)
        }
        return;
    }
    if (!unit || unit->side != Side::Human) return;  // 0x91a
    if (state_ == 9 && candidate_ != kNoUnit) {
        play(host, 9);
        state_ = 7;
        candidate_ = kNoUnit;
        volunteered_ = false;
        bishop_back(host, bishop());
        show(host, state_);
    }
    if (e.unit == bishop()) fail(host, v.failure_bishop, 10.0f);
    if (joined_ && state_ < 10 && team_in_field(host) < 3) fail(host, v.failure_squad, 5.0f);
}

// Freiwilliger

void C2m5Script::request_volunteer(ScriptHost& host) {
    std::vector<UnitId> chosen;
    UnitId leader = kNoUnit;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Human || !u.alive()) return;
        if (u.selected()) chosen.push_back(u.id);
        if (u.has(game::units::UnitLeader)) leader = u.id;
    });
    if (state_ == 7) {
        if (chosen.size() != 2) return;
        const bool with_bishop = chosen[0] == bishop() || chosen[1] == bishop();
        if (!with_bishop) return;
        candidate_ = chosen[0] == bishop() ? chosen[1] : chosen[0];
        state_ = 8;
        show(host, 8);
        play(host, 7);
        host.units().clear_selection();
        host.log("stC2M5_RequestSelectedVolunteer() call");  // 0x571420
        return;
    }
    if (chosen.size() != 1) return;
    if (chosen[0] == candidate_) {
        if (candidate_ == leader) {
            play(host, 8);
        } else {
            const Unit* c = host.units().find(candidate_);
            if (c && c->alive()) {
                accept_volunteer(host);
                return;
            }
            play(host, 9);
            volunteered_ = false;
            bishop_back(host, bishop());
        }
    }
    state_ = 7;
    candidate_ = kNoUnit;
    show(host, 7);
    host.log("stC2M5_RequestSelectedVolunteer() call");
}

void C2m5Script::accept_volunteer(ScriptHost& host) {
    play(host, 5);
    state_ = 9;
    show(host, 9);
    volunteered_ = true;
    signal(host, kSignalC2m5Unit, {.a = 0, .b = 0x244, .unit = candidate_});
    if (Unit* b = host.units().find(bishop())) b->flags &= ~static_cast<uint32_t>(game::units::UnitStrikeTeam);
}

// Welle, Sequenzen, Ruf

void C2m5Script::spawn_wave(ScriptHost& host) {
    const C2m5Values& v = c2m5_values();
    vec3 target = node(host, "SS5");
    if (const nav::NavMesh* mesh = host.nav()) {
        const nav::NodeIndex n = mesh->find_id(v.warrior_target);  // list_find_obj_field8_48bc40
        if (n != nav::kNoIndex) target = mesh->node(n).pos;
    }
    for (size_t i = 0; i < warriors_.size(); ++i) {
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.warrior_type);
        req.side = Side::Computer;
        req.position = node(host, v.warrior_nodes[i % 2]);
        warriors_[i] = host.spawn(req);
        move(host, warriors_[i], target);  // 0x317 mit dem Knoten
    }
    wave_ = true;
}

void C2m5Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC2m5SeqRetIn) {
        zone(host, RetrievalAction::Unlock, "RZone");
        boat_ = true;
    } else if (id == kC2m5SeqSs6b) {
        if (Unit* u = host.units().find(candidate_)) {
            u->flags |= game::units::UnitDead;  // Leben -1
            u->health = -1.0f;
        }
        bishop_back(host, bishop());
        state_ = 10;
        show(host, 10);
    } else if (id == kC2m5SeqSs6) {
        state_ = 7;
        show(host, 7);
        bishop_back(host, bishop());
        host.units().clear_selection();
    } else if (id == kC2m5SeqSs5) {
        state_ = 5;
        show(host, 5);
        end_ = 7;
        timer_ = 0.0;
    } else if (id == kC2m5SeqSs4) {
        icon(host, 2, Icon::Show, "SS5");
    } else if (id == kC2m5SeqDropShip) {
        host.log("[c2m5 ss1]: Bishop request rescue!");  // 0x5710b8
        play(host, 0);
    }
}

void C2m5Script::on_retrieval_called(ScriptHost& host, bool first) {
    if (!first) return;
    start(host, kC2m5SeqRetIn);
    state_ = 0xb;
}

void C2m5Script::on_event(ScriptHost& host, const GameEvent& e) {
    if (e.kind != game::EventKind::SequenceMessage) return;
    if (e.a == 0x941) play(host, 2);
    if (e.a == 0x93e) host.play_effect(0x102);
}

// Je Bild

void C2m5Script::on_frame(ScriptHost& host, double seconds) {
    timer_ = float32(timer_ + float32(seconds));
    advance_state(host);
    advance_end(host);
}

// The objective chain on every frame: what the states 1, 3, 5, 7, 8 and 0xb wait for.
void C2m5Script::advance_state(ScriptHost& host) {
    const C2m5Values& v = c2m5_values();
    if (state_ == 3) {
        if (!bugs_near(host, schmidt_, v.schmidt_clear)) schmidt_clear(host);
    } else if (state_ == 1) {
        if (!bugs_near(host, bishop(), v.bishop_clear)) group_joins(host);
    } else if (state_ == 5 && wave_) {
        if (warriors_gone(host) || timer_ > v.destruct_after) destruct_start(host);
    } else if ((state_ == 7 || state_ == 8) && !volunteered_) {
        request_volunteer(host);
    } else if (state_ == 0xb && boat_ && team_in_field(host) == 0) {
        boat_out(host);
    }
}

void C2m5Script::schmidt_clear(ScriptHost& host) {
    start(host, kC2m5SeqSs4, bishop(), schmidt_);
    icon(host, 1, Icon::Hide);
    state_ = 4;
    show(host, 4);
    host.log("[c2m5 ss4] Bishop talk to commander");  // 0x571240
}

void C2m5Script::group_joins(ScriptHost& host) {
    state_ = 2;
    show(host, 2);
    icon(host, 0, Icon::Hide);
    icon(host, 1, Icon::Show, "SS4");
    joined_ = true;
    for (const UnitId id : group_) join_team(host, id);
    host.log("[c2m5] Bishop and his group join the strike team");  // 0x57120c
    play(host, 1);
}

bool C2m5Script::warriors_gone(ScriptHost& host) const {
    bool all_gone = true;
    for (const UnitId id : warriors_) {
        const Unit* u = host.units().find(id);
        if (u && u->alive()) all_gone = false;
    }
    return all_gone;
}

void C2m5Script::destruct_start(ScriptHost& host) {
    end_ = 8;
    host.log("Auto Destruction Start");  // 0x5711f4
    countdown_start(host, c2m5_values().countdown, kSignalC2m5Countdown);
    timer_ = 0.0;
    state_ = 6;
}

void C2m5Script::boat_out(ScriptHost& host) {
    host.log("Unit entering R Zone. Ret boat out");  // 0x56ef20
    state_ = 0xc;
    start(host, kC2m5SeqRetOut, extra_);
    host.play_music(c2m5_values().victory_music);
    play(host, 6);
    std::vector<UnitId> enemies;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && u.kind != UnitKind::Object) enemies.push_back(u.id);
    });
    for (const UnitId id : enemies) host.remove(id);  // 0x114 an alle Einheiten des Computers
    end_ = 0xf;
    timer_ = 0.0;
}

// The end timer (+0x48) on every frame.
void C2m5Script::advance_end(ScriptHost& host) {
    const C2m5Values& v = c2m5_values();
    switch (end_) {
        case 1:
            if (timer_ > 8.0f) end_ = 2;
            break;
        case 7:
            if (timer_ > v.wave_after) second_wave(host);
            break;
        case 8:
            if (timer_ > v.fail_after) destruct_fail(host);
            break;
        case 9:
            if (timer_ > v.report_after) {
                end_ = 10;
                timer_ = 0.0;
                play(host, 4);
            }
            break;
        case 10:
            if (timer_ > v.leave_after) bishop_leaves(host);
            break;
        case 0xe:
            if (timer_ > 5.0f) {
                end_ = 2;
                lose(host, failure_line_,
                     failure_line_ == v.failure_bishop ? "Mission failed - Bishop killed"
                                                       : "Mission failed - squad lost");
            }
            break;
        case 0xf:
            if (timer_ > v.win_after) {
                end_ = 2;
                win(host);
            }
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 0xb:
        case 0xc:
            if (timer_ > 10.0f) {
                end_ = 2;
                timer_ = 0.0;
            }
            break;
        default:
            break;
    }
}

void C2m5Script::second_wave(ScriptHost& host) {
    end_ = 2;
    timer_ = 0.0;
    host.log("Second wave bug attack start!");  // 0x5711d4
    spawn_wave(host);
}

void C2m5Script::destruct_fail(ScriptHost& host) {
    end_ = 9;
    timer_ = 0.0;
    countdown_stop(host, kSignalC2m5Countdown);
    host.log("Auto Destruction Fail");  // 0x5711bc
}

void C2m5Script::bishop_leaves(ScriptHost& host) {
    end_ = 0xb;
    timer_ = 0.0;
    start(host, kC2m5SeqSs6, bishop());
    show(host, state_);
    host.log("[c2m5 ss6] Bishop leave the lab");  // 0x571198
}

std::string C2m5Script::state_lines() const {
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "c2m5_zustand: %d\nc2m5_ende: %d\nc2m5_zeit: %.1f\nc2m5_bishop: %u\n"
                  "c2m5_freiwilliger: %u\n",
                  state_, end_, timer_, group_[0], candidate_);
    return buf;
}

std::unique_ptr<MissionScript> make_c2m5() {
    return std::make_unique<C2m5Script>();
}

}  // namespace restta::mission::scripts
