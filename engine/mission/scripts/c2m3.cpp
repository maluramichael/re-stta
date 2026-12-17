// Missionsskript C2M3 (Paket w9-skripte-c2). Zielkette und Marken im Kopf von c2m3.h.
//
// Nachrichten des Handlers fn_4baeb0: 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten, 0x915/0x916 Landung, 0x919 Leutnant
// tot, 0x91a Terraner tot, 0x921 Tor offen/zu, 0x928 Ruf, 0x929 Uhr, 0x92c Ausstieg (Bishop geht vor), 0xc13 Sequenz
// zu Ende, 0x1413 Ton zu Ende, 0x1717 Sprechkopf. Ohne Gegenstück: 0x93c (Sequenz meldet die Tore), 0x939.
#include "mission/scripts/c2m3.h"

#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"

#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::GameEvent;
using game::units::kNoUnit;
using game::units::Unit;
using game::units::UnitId;

constexpr uint32_t kBusy = game::units::UnitNoSelect | game::units::UnitScripted;
constexpr std::array<std::string_view, 2> kShieldGates = {"DGATE1", "DGATE2"};  // 0x570a10, 0x570b10

}  // namespace

// Create: Sequenzen, Symbol an SS1b, Rückholzone, Bishop im Trupp (Lage kommt mit der Landung), Löcher mit id 2
// merken, Kuppel anlegen (Ton 0xd0), Kanten der Tore DGATE sperren.
void C2m3Script::on_create(ScriptHost& host) {
    icon(host, 1, true, "SS1b", 5.0f);
    zone(host, RetrievalAction::Create, "RZone", kRetrievalZoneCall);
    bishop_ = spawn_soldier(
        host, {c2m3_values().bishop_type, node(host, "SS1b"), 0.0f, "Bishop", game::units::UnitStrikeTeam});
    start(host, kC2m3SeqInit);
    start(host, kC2m3SeqDropShip);
    for (const std::string_view g : kShieldGates) block_node(host, g, true);
    for (int i = 0; i < 2; ++i) set_door_link(host, i, DoorLink::Blocked);  // beide Tore starten zu (0x23c nach 0x93c)
}

// 0x92c: Bishop steigt als Erster aus. ABWEICHUNG: Er wird neben den Leutnant gestellt (das Original legt ihn bei
// (0, 0, 0) an und setzt ihn mit dem Ausstieg der Sequenz an das Schiff).
void C2m3Script::on_landed(ScriptHost& host) {
    host.log("Dropship landed!");  // 0x570cc4
    place_by_leader(host, bishop_);
}

void C2m3Script::icon(ScriptHost& host, int slot, bool on, std::string_view note, float lift) {
    vec3 p = note.empty() ? vec3{} : node(host, note);
    p.z += lift;
    signal(host, kSignalC2m3Icon, {slot, on ? 1 : 0, kNoUnit, p});
}

// Flags &= 0xef9fffff / 0x20 4 (nicht steuerbar) und zurück.
void C2m3Script::busy(ScriptHost& host, UnitId unit, bool on) {
    Unit* u = host.units().find(unit);
    if (!u) return;
    if (on) {
        halt(host, unit);
        u->flags |= kBusy;
        u->flags &= ~static_cast<uint32_t>(game::units::UnitSelected);
    } else {
        u->flags &= ~kBusy;
    }
}

// ---------------------------------------------------------------- Knoten (0x913)

void C2m3Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!human_mobile(unit)) return;
    const C2m3Values& v = c2m3_values();
    const bool bishop = unit.id == bishop_;
    if (is(note, "SS1b")) {
        if (ss1b_) return;
        ss1b_ = true;
        play(host, 1);
        icon(host, 1, false);
        ss1c_done_ = false;
    } else if (is(note, "SS1c")) {
        if (ss1c_done_) return;
        ss1c_done_ = true;
        play(host, 2);
    } else if (is(note, "SS2")) {
        if (state_ != 2 || ss2_) return;
        host.log("Unit entering SS2 - found central base!");  // 0x570d8c
        ss2_ = true;
        icon(host, 2, false);
        play(host, 3);
        state_ = 3;
        icon(host, 3, true, "SS3");
        objective(host, v.objective_ss3);
    } else if (is(note, "SS3")) {
        if (state_ != 3 || !ss2_) return;
        host.log("Unit entering SS3 - find collection depot! (dialog only)");  // 0x570d50
        play(host, 4);
        signal(host, kSignalC2m3Camera, {0, 0, bishop_, {}, 17.5f});
        icon(host, 3, false);
        state_ = 4;
        icon(host, 4, true, "SS4");
        objective(host, v.objective_ss4);
    } else if (is(note, "SS4")) {
        if (state_ != 4 || ss4_) return;
        host.log("Unit entering SS4 - Activating Power");  // 0x570d24
        ss4_ = true;
        icon(host, 4, false);
        door_command(host, 0, true);
        power_man_ = unit.id;
        busy(host, power_man_, true);
        state_ = 5;
    } else if (is(note, "D")) {  // 0x560c38
        if (state_ != 5 || d_ || unit.id != power_man_) return;
        d_ = true;
        door_command(host, 0, false);
    } else if (is(note, "SS4B")) {
        if (state_ != 6 || unit.id != power_man_ || ss4b_) return;
        ss4b_ = true;
        door_command(host, 0, false);
        halt(host, power_man_);
        play(host, 5);
        icon(host, 5, true, "SS5", 5.0f);
    } else if (is(note, "SS5")) {
        if (state_ != 6 || !door_a_closed_ || bishop) return;
        icon(host, 5, false);
        activator_ = unit.id;
        signal(host, kSignalC2m3Select, {0, 0x11f, activator_});
        start(host, kC2m3SeqSs5, activator_);
        play(host, 6);
        state_ = 7;
        objective(host, v.objective_ss6);
        icon(host, 6, true, "SS6");
    } else if (is(note, "SS6")) {
        if (state_ != 7) return;
        host.log("Unit entering SS6 - found shield button");  // 0x570cf0
        state_ = 8;
        icon(host, 6, false);
        play(host, 7);
        icon(host, 7, true, "SS7");
        objective(host, v.objective_ss7);
        for (const std::string_view g : kShieldGates) block_node(host, g, false);
        signal(host, kSignalC2m3Shield, {0});
        host.play_effect(v.shield_effect);
    } else if (is(note, "SS7")) {
        if (ss7_ || state_ != 8 || !bishop) return;
        ss7_ = true;
        icon(host, 7, false);
        unit.flags &= ~static_cast<uint32_t>(game::units::UnitStrikeTeam);
        busy(host, bishop_, true);
        door_command(host, 1, true);
    } else if (is(note, "SS7B")) {
        if (state_ != 8 || !bishop) return;
        state_ = 9;
        door_command(host, 1, false);
        countdown_start(host, v.countdown, kSignalC2m3Countdown);
        play(host, 8);
        objective(host, v.objective_hold);
        bughole(host, v.hole_id, {kBugholeWake});  // handles_notify_4bd130
        bughole(host, v.hole_id, {kBugholeActivate});
    } else if (is(note, "SS7A")) {
        if (state_ != 10 || ss7a_ || !bishop) return;
        ss7a_ = true;
        door_command(host, 1, true);
        move(host, bishop_, node(host, "SS7C"));
    } else if (is(note, "SS7C")) {
        if (state_ != 10 || ss7c_ || !bishop) return;
        ss7c_ = true;
        door_command(host, 1, false);
        unit.flags |= game::units::UnitStrikeTeam;  // |= 0x10600000
        busy(host, bishop_, false);
        halt(host, bishop_);
    }
}

// ---------------------------------------------------------------- Tore

void C2m3Script::door_command(ScriptHost& host, int i, bool open) {
    if (!doors_[static_cast<size_t>(i)].command(open, kC2DoorSeconds)) return;
    signal(host, kSignalC2m3Door, {i, open ? 0x23b : 0x23c});
    if (!open)
        set_door_link(host, i, DoorLink::Blocked);  // Schließen sperrt sofort (0x46f3c0), Öffnen erst am Ende (0x921)
}

// SSC2M3INIT (0x5040a0) gibt dem Kraftwerkstor (PowerStationDoor_1) per 0x23d die Kante zwischen "SS4" und dem
// Nachbarn "D", GenericDoor_2 die zwischen "SS7" und "D" (door_d_dispatch_20_504610 und _18_504680 über
// list_foreach_others_48d950); die Kante steht im Wegnetz offen, das Tor sperrt sie bei 0x23c.
void C2m3Script::set_door_link(ScriptHost& host, int i, DoorLink link) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex n = mesh->find_by_note(i == 0 ? "SS4" : "SS7");
    if (n == nav::kNoIndex) return;
    for (const nav::LinkIndex l : std::vector<nav::LinkIndex>(mesh->node(n).links)) {
        const nav::NodeIndex other = mesh->link(l).other(n);
        if (other != nav::kNoIndex && mesh->node(other).note == "D")
            mesh->set_link_blocked(l, link == DoorLink::Blocked);
    }
}

// 0x921
void C2m3Script::door_done(ScriptHost& host, int i, bool open) {
    set_door_link(host, i, open ? DoorLink::Free : DoorLink::Blocked);
    if (i == 1) {
        if (open && state_ == 8) move(host, bishop_, c2m3_values().bishop_inside);
        return;
    }
    if (open && state_ == 6) {
        move(host, power_man_, node(host, "SS4B"));
    } else if (!open && state_ == 5) {
        door_a_closed_ = true;
        timer_ = 0.0f;
    } else if (open && state_ == 5) {
        move(host, power_man_, node(host, "SS4A"));
    }
}

// ---------------------------------------------------------------- Tote

void C2m3Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m3Values& v = c2m3_values();
    if (state_ == 7 && e.unit != kNoUnit && e.unit == activator_) {
        play(host, 9);
        state_ = 6;
        icon(host, 6, false);
        icon(host, 5, true, "SS5", 5.0f);
        objective(host, v.objective_ss5);
    }
    if (e.unit != kNoUnit && e.unit == bishop_) {
        state_ = 0xe;
        host.set_result_text(v.failure_bishop);
        lose(host, v.failure_bishop, "Mission failed - Bishop killed");
        return;
    }
    if (unit && unit->has(game::units::UnitLeader)) state_ = 0xe;  // 0x919
}

// ---------------------------------------------------------------- Dialoge, Sequenzen, Ruf, Uhr

void C2m3Script::on_dialogue_end(ScriptHost& host, int number) {
    log_dialogue_end(host, number);
    if (number == 0) host.play_music(c2m3_values().battle_music);
}

void C2m3Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC2m3SeqDropShip) {
        play(host, 0);
        state_ = 2;
        icon(host, 2, true, "SS2");
        objective(host, c2m3_values().objective_ss2);
    } else if (id == kC2m3SeqRetIn) {
        zone(host, RetrievalAction::Unlock, "RZone");
    } else if (id == kC2m3SeqRetOut) {
        win(host);
    }
}

void C2m3Script::on_retrieval_called(ScriptHost& host, bool first) {
    if (first) start(host, kC2m3SeqRetIn);
}

void C2m3Script::on_countdown(ScriptHost& host) {
    const C2m3Values& v = c2m3_values();
    host.log("C2M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");  // 0x570c90
    if (state_ == 9 && !expired_) {
        expired_ = true;
        zone(host, RetrievalAction::Activate, "RZone");
        state_ = 10;
        nuke_ = false;
        countdown_start(host, v.countdown, kSignalC2m3Countdown);
        host.play_music(v.nuke_music);
        nuke_left_ = v.nuke_seconds;
        host.play_effect(v.nuke_effect, v.nuke[0]);
        move(host, bishop_, node(host, "SS7A"));
        objective(host, v.objective_retrieval);
    } else if (state_ == 10 && !nuke_) {
        nuke_ = true;
    }
}

// 0x1413: Töne des Kraftwerks hängen aneinander.
void C2m3Script::on_event(ScriptHost& host, const GameEvent& e) {
    if (e.kind != game::EventKind::SoundFinished) return;
    const C2m3Values& v = c2m3_values();
    if (e.b == v.power_effects[0]) host.play_effect(v.power_effects[1], v.power_sounds[0]);
    if (e.b == v.power_effects[2]) host.play_effect(v.power_effects[3], v.power_sounds[1]);
    if (e.b == v.power_effects[4]) host.play_effect(v.power_effects[5], node(host, "SS4A"));
}

// ---------------------------------------------------------------- Je Bild

void C2m3Script::on_frame(ScriptHost& host, double seconds) {
    const C2m3Values& v = c2m3_values();
    const float dt = static_cast<float>(seconds);
    timer_ += dt;
    for (int i = 0; i < 2; ++i)
        if (const auto done = doors_[static_cast<size_t>(i)].step(dt)) door_done(host, i, *done);
    if (state_ == 5) {
        if (!power_sounds_ && timer_ >= v.power_seconds) {
            power_sounds_ = true;
            host.play_effect(v.power_effects[4], node(host, "SS4A"));
            host.play_effect(v.power_effects[0], v.power_sounds[0]);
            host.play_effect(v.power_effects[2], v.power_sounds[1]);
        }
        if (door_a_closed_ && timer_ >= v.power_done_seconds) {
            busy(host, power_man_, false);
            state_ = 6;
            objective(host, v.objective_ss5);
            door_command(host, 0, true);
            signal(host, kSignalC2m3Power, {1});
            timer_ = 0.0f;
        }
    } else if (state_ == 9) {
        if (!warned_ && countdown() >= 0.0f && countdown() <= v.warning) {
            warned_ = true;
            play(host, 10);
        }
    } else if (state_ == 10) {
        // ORIGINAL: Bishop zählt erst wieder mit, wenn er an SS7C ist; ohne ihn an Bord geht es auch.
        if (team_in_field(host) == 0) {
            start(host, kC2m3SeqRetOut);
            state_ = 0xd;
            countdown_stop(host, kSignalC2m3Countdown);
            host.play_music(v.victory_music);
            return;
        }
        if (!nuke_) return;
        nuke_left_ -= dt;
        constexpr std::array<float, 5> kSteps = {20.0f, 17.0f, 14.0f, 11.0f, 5.0f};
        while (nuke_step_ < 5 && nuke_left_ < kSteps[static_cast<size_t>(nuke_step_)]) {
            signal(host, kSignalC2m3Nuke,
                   {nuke_step_, 0, kNoUnit, v.nuke[static_cast<size_t>(nuke_step_ % 2)], 150.0f});
            ++nuke_step_;
        }
    }
}

std::string C2m3Script::state_lines() const {
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "c2m3_zustand: %d\nc2m3_zeit: %.1f\nc2m3_tore: %d %d\nc2m3_bishop: %u\n"
                  "c2m3_stromtrupp: %u\nc2m3_aktivierer: %u\n",
                  state_, static_cast<double>(timer_), static_cast<int>(doors_[0].state),
                  static_cast<int>(doors_[1].state), bishop_, power_man_, activator_);
    return buf;
}

std::unique_ptr<MissionScript> make_c2m3() {
    return std::make_unique<C2m3Script>();
}

}  // namespace restta::mission::scripts
