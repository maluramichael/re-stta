// Missionsskript C2M7 (Paket w9-skripte-c2). Zielkette und Marken im Kopf von c2m7.h.
//
// Nachrichten des Handlers fn_4bffa0: 1 Create, 2 Destroy, 8 je Bild, 0x913 Knoten (SCI, SS3 bis SS6, fight, DROP),
// 0x915 Landung, 0x91a Terraner tot, 0x91c Bug tot, 0x928 Ruf, 0x92c Ausstieg, 0xc13 Sequenz zu Ende. Ohne
// Gegenstück: 0x914/0x916/0x917 (nur Logzeilen), 0x918 (nur Zähler), 0x935 (kein Absender gefunden), 0x939
// (Wiederbelebung nach dem Tod des Leutnants), 0x93e (Blitz). Der Handler wertet 0x1717 nicht aus.
#include "mission/scripts/c2m7.h"

#include "game/airstrike.h"
#include "mission/scripts/scripts.h"

#include <algorithm>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::TypeId;

constexpr uint32_t kBusy = game::units::UnitNoSelect | game::units::UnitScripted;  // 0x600000

bool zombie(int32_t type) {
    return type >= 0x87 && type <= 0x8a;
}

}  // namespace

UnitId C2m7Script::spawn_bug(ScriptHost& host, const BugSpec& spec) {
    SpawnRequest req;
    req.type = static_cast<TypeId>(spec.type);
    req.side = Side::Computer;
    req.position = spec.at;
    req.label = std::string(spec.label);
    req.flags = spec.flags;
    return host.spawn(req);
}

// Create: Zombies zählen, Bishop, Brücke, fünf Cherry-Bomber und fünf Forscher anlegen, Gehege sperren, Symbole,
// Rückholzone.
void C2m7Script::on_create(ScriptHost& host) {
    const C2m7Values& v = c2m7_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    host.log("c2m7 start!");                       // 0x571b14
    zombies_ = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !zombie(u.type)) return;
        ++zombies_;
        if (is(u.label, "Rippon")) rippon_ = u.id;
    });
    logf(host, "C2M7: Num Zombies = %d", zombies_);  // 0x571b24
    if (rippon_ != kNoUnit) logf(host, "C2M7: Found Rippon UnitID=%u", rippon_);
    set_node_links(host, "Pen1", Links::Blocked);
    set_node_links(host, "Pen2", Links::Blocked);
    signal(host, kSignalC2m7Zombies, {.a = 0});
    icon(host, 0, Icon::Show);
    zone(host, RetrievalAction::Create, "RZone", kRetrievalZoneCall);

    // mission_setup_computer_bishop_4c2160. Bishop wartet verborgen bis zum Ausstieg.
    bishop_ = spawn_soldier(host, {v.bishop_type, node(host, "Drop"), 0.0f, "Alexander Bishop",
                                   kBusy | game::units::UnitHidden | game::units::UnitInvulnerable});
    for (size_t i = 0; i < bombers_.size(); ++i)
        bombers_[i] = spawn_bug(host, {v.bomber_type, v.bombers[i], "Bomber", game::units::UnitScripted});
    (void)spawn_bug(host, {v.bridge_type, v.bridge, "Bridge", game::units::UnitNoSelect});
    const vec3 pen = node(host, "Pen2");
    for (int i = 0; i < kScientists; ++i) {
        const vec3 at = {pen.x + static_cast<float>(i * 3 > 5 ? i * 3 - 6 : i * 3), pen.y + (i * 3 > 5 ? 3.0f : 0.0f),
                         pen.z};
        scientists_[static_cast<size_t>(i)] =
            spawn_soldier(host, {host.rng().next() % 2 ? 0x8d : 0x8c, at, 0.0f, "Scientist", kBusy});
    }
    storm_at_ = 300.0f + static_cast<float>(host.rng().next() % 180);
    objective(host, v.objective_holland);
    start(host, kC2m7SeqDropShip);
}

void C2m7Script::on_destroy(ScriptHost& host) {
    host.log("C2M7: Destroy!");
}  // 0x571994

void C2m7Script::follow(ScriptHost& host, UnitId unit, double seconds) {
    signal(host, kSignalC2m7Camera, {.a = 0, .b = 0, .unit = unit, .value = static_cast<float>(seconds)});
}

// 0x915 und 0x92c: Dialog SS1, Kamera auf Rippon, Bishop steigt aus, die Zombies wachen auf.
void C2m7Script::on_landed(ScriptHost& host) {
    play(host, 0);
    follow(host, rippon_, 15.0f);
    camera_back_ = true;
    timer_ = 0.0;
    bits_ |= kC2m7Landed | kC2m7CameraBishop;
    if (Unit* u = host.units().find(bishop_))
        u->flags &= ~static_cast<uint32_t>(game::units::UnitHidden | game::units::UnitInvulnerable);
    place_by_leader(host, bishop_);
    join_team(host, bishop_);
    signal(host, kSignalC2m7Zombies, {.a = 1});
}

void C2m7Script::blow_bridge(ScriptHost& host) {
    if (bits_ & kC2m7Bridge) return;
    host.log("C2M7: Cherry Bombers destroy bridge (SS5)");  // 0x571838
    bits_ |= kC2m7Bridge;
    host.play_effect(0x13b, c2m7_values().bridge);
    set_node_links(host, "bNode", Links::Blocked);
    signal(host, kSignalC2m7Bridge);
}

void C2m7Script::start_fight(ScriptHost& host) {
    if (!(bits_ & kC2m7Ss4) || (bits_ & (kC2m7Airstrip | kC2m7FightSaid | kC2m7Fight))) return;
    const C2m7Values& v = c2m7_values();
    const vec3 at = node(host, "Fight");
    host.play_effect(0x274);
    holland_ = spawn_bug(host, {v.holland_type, at, "Holland", game::units::UnitScripted});
    brain_ = spawn_bug(host, {v.brain_type, {at.x + 10.0f, at.y, at.z}, "HollandsBrain", 0});
    start(host, kC2m7SeqSs8, holland_, brain_);
    host.log("C2M7[SS8]: Holland!");  // 0x571974
    host.log("C2M7[SS8]: Brain!");    // 0x571950
    host.log("C2M7[SS8]: Bishop!");   // 0x571934
    timer_ = 0.0;
    bits_ |= kC2m7Fight;
}

void C2m7Script::possess(ScriptHost& host, Control control) {
    Unit* u = host.units().find(bishop_);
    if (!u) return;
    const bool on = control == Control::Possessed;
    if (on) {
        u->flags |= game::units::UnitNoSelect;
        bits_ |= kC2m7Possessed;
        host.log("C2M7: Possess Bishop()");  // 0x571bd4
    } else {
        u->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect);
        bits_ &= ~kC2m7Possessed;
        host.log("C2M7: Unpossess Bishop()");  // 0x571bb8
    }
    halt(host, bishop_);
    signal(host, kSignalC2m7Possess, {.a = 0, .b = on ? 1 : 0, .unit = bishop_});
}

void C2m7Script::boat_leaves(ScriptHost& host) {
    start(host, kC2m7SeqBoatOut);
    signal(host, kSignalC2m7Boat, {.a = 0, .b = 0, .pos = node(host, "Drop")});
    icon(host, 3, Icon::Hide);
}

// Ein Forscher ist weg (am Platz "Drop" oder tot). Mit dem letzten fliegt das Boot ab.
void C2m7Script::scientist_gone(ScriptHost& host, UnitId id, Gone how) {
    const bool saved = how == Gone::Saved;
    std::replace(scientists_.begin(), scientists_.end(), id, kNoUnit);
    if (saved) bits_ |= kC2m7Saved;
    if (std::any_of(scientists_.begin(), scientists_.end(), [](UnitId s) { return s != kNoUnit; }) ||
        (bits_ & (kC2m7ScientistsGone | (saved ? 0u : kC2m7Fight))))
        return;
    bits_ |= kC2m7ScientistsGone;
    if (bits_ & kC2m7Saved) host.status().platoon_medals |= kAwardPlatoonHero;  // 0x4b1650
    boat_leaves(host);
    objective(host, c2m7_values().objective_holland);
    if (!saved && !(bits_ & kC2m7Saved)) {
        play(host, 9);
        follow(host, bishop_, 10.0f);
        icon(host, 1, Icon::Show);
    }
}

void C2m7Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    total_ += dt;
    timer_ = float32(timer_ + dt);
    frame_fight(host);
    frame_bishop(host);
    advance_state(host);
    fight_dialogue(host);
}

void C2m7Script::frame_fight(ScriptHost& host) {
    const C2m7Values& v = c2m7_values();
    if (!storm_ && total_ > storm_at_) {
        storm_ = true;
        signal(host, kSignalC2m7Storm);
    }
    const Unit* bishop = host.units().find(bishop_);
    if ((bits_ & kC2m7Ss4) && bishop && bishop->alive() &&
        distance(bishop->position, node(host, "Fight")) < v.fight_radius)
        start_fight(host);
    if ((bits_ & kC2m7Ss8Over) && !(bits_ & kC2m7Chameleons) && timer_ > 10.0f) {
        bits_ |= kC2m7Chameleons;
        host.play_effect(0x274);
        for (const vec3& at : v.chameleons) (void)spawn_bug(host, {v.chameleon_type, at, "Xenophon", 0});
    }
}

void C2m7Script::frame_bishop(ScriptHost& host) {
    const C2m7Values& v = c2m7_values();
    if ((bits_ & kC2m7CameraBishop) && timer_ > 15.0f) {
        if (camera_back_) {
            camera_back_ = false;
            follow(host, bishop_, 22.0f);
        }
        bits_ &= ~kC2m7CameraBishop;
    }
    if ((bits_ & kC2m7Free) && !(bits_ & kC2m7FreeDone) && timer_ > 10.0f) {
        bits_ |= kC2m7FreeDone;
        possess(host, Control::Released);
        play(host, 6);
        follow(host, bishop_, 20.0f);
        state_ = 0x14;
    }
    if ((bits_ & kC2m7Ss4) && !(bits_ & (kC2m7Airstrip | kC2m7FightSaid)) && timer_ > v.holland_seconds) {
        play(host, 4);
        host.log("C2M7: Holland arrived at AirStrip2 (SS7)");  // 0x571908
        bits_ |= kC2m7Airstrip | kC2m7HollandDead;
        host.log("Playing SS7!");  // 0x5718f8
        holland_ = spawn_bug(host, {v.holland_type, node(host, "Fight"), "Holland", game::units::UnitScripted});
        start(host, kC2m7SeqSs7, holland_);
        icon(host, 2, Icon::Hide);
    }
}

void C2m7Script::advance_state(ScriptHost& host) {
    const C2m7Values& v = c2m7_values();
    switch (state_) {
        case 1:
            if (timer_ > 8.0f) state_ = 2;
            break;
        case 7:
            if (timer_ > 65.0f) {
                bughole(host, 2, {kBugholeWake});  // alle Löcher mit Datei-id 2 (0x34e == 2, in fn_4bffa0)
                timer_ = 0.0;
            }
            break;
        case 8:
            if (timer_ > 25.0f && !(bits_ & (kC2m7PensOpen | kC2m7Sci | kC2m7ScientistsGone))) open_pens(host);
            break;
        case 9:
            if ((bits_ & kC2m7Sci) && timer_ > 25.0f) boat_in(host);
            break;
        case 0xe:
            if (timer_ > 5.0f) lose(host, v.failure_bishop, "Mission failed - Bishop killed");
            break;
        case 0xf:
            if (timer_ > 10.0f) win(host);
            break;
        case 0x14:
            if (!ret_out_ && team_in_field(host) == 0) {
                ret_out_ = true;
                start(host, kC2m7SeqRetOut);
                host.play_music(v.victory_music);
                state_ = 0xf;
                timer_ = 0.0;
            }
            break;
        default:
            break;
    }
}

void C2m7Script::open_pens(ScriptHost& host) {
    const C2m7Values& v = c2m7_values();
    state_ = 9;
    bits_ |= kC2m7PensOpen;
    timer_ = 0.0;
    play(host, 7);
    objective(host, v.objective_scientists);
    set_node_links(host, "Pen1", Links::Open);
    set_node_links(host, "Pen2", Links::Open);
    // 0x317 an die Larven: zum Gehege der Forscher.
    std::vector<UnitId> larvae;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.side == Side::Computer && u.type == static_cast<TypeId>(v.larva_type))
            larvae.push_back(u.id);
    });
    for (const UnitId id : larvae) move(host, id, node(host, "Pen2"));
    signal(host, kSignalC2m7Lasers, {.a = 0});
    icon(host, 3, Icon::Show);
}

void C2m7Script::boat_in(ScriptHost& host) {
    start(host, kC2m7SeqBoatIn);
    signal(host, kSignalC2m7Boat, {.a = 1, .b = 0, .pos = node(host, "Drop")});
    for (const UnitId id : scientists_)
        if (Unit* u = host.units().find(id)) {
            u->flags &= ~static_cast<uint32_t>(game::units::UnitScripted);
            u->flags |= game::units::UnitPassable;  // 0x4c2b93
        }
    state_ = 5;
}

// Nach dem Beginn von SS8: Dialog, 25 s später übernimmt das Gehirn Bishop.
void C2m7Script::fight_dialogue(ScriptHost& host) {
    if (!(bits_ & kC2m7Fight) || (bits_ & kC2m7Airstrip)) return;
    if (!(bits_ & kC2m7FightSaid)) {
        bits_ |= kC2m7FightSaid;
        icon(host, 2, Icon::Hide);
        follow(host, bishop_, 35.0f);
        play(host, 5);
    }
    // ABWEICHUNG: Sind Holland und Gehirn schon tot, übernimmt niemand mehr Bishop (das Original täte es 25 s nach
    // dem Tod und gäbe ihn nie mehr frei).
    if (!(bits_ & (kC2m7BishopTaken | kC2m7Free)) && timer_ > 25.0f) {
        possess(host, Control::Possessed);
        bits_ |= kC2m7BishopTaken;
    }
}

void C2m7Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    const C2m7Values& v = c2m7_values();
    if (!human_mobile(unit)) return;
    if (is(note, "SCI")) {
        if (!(bits_ & kC2m7Ss3) || !(bits_ & kC2m7PensOpen) || (bits_ & (kC2m7Sci | kC2m7ScientistsGone))) return;
        timer_ = 0.0;
        bits_ |= kC2m7Sci;
        play(host, 8);
        icon(host, 1, Icon::Show);
    } else if (is(note, "SS3")) {
        if ((bits_ & kC2m7Ss3) || !(bits_ & kC2m7ZombiesDead)) return;
        host.log("C2M7: Full Tac Map revealed (SS3)");  // 0x57188c
        game::push_air_support(host.events(), true);    // dispatch_738_then_723_4ae120(1)
        signal(host, kSignalC2m7Map, {.a = 1});
        play(host, 2);
        state_ = 8;
        timer_ = 0.0;
        icon(host, 0, Icon::Hide);
        bits_ |= kC2m7Ss3;
        icon(host, 1, Icon::Show);
    } else if (is(note, "SS4")) {
        if ((bits_ & kC2m7Ss4) || !(bits_ & kC2m7Ss3)) return;
        host.log("C2M7: Holland & Brain fleeing (SS4)");  // 0x571864
        objective(host, v.objective_airstrip);
        play(host, 3);
        icon(host, 1, Icon::Hide);
        icon(host, 2, Icon::Show);
        timer_ = 0.0;
        bits_ |= kC2m7Ss4;
        start(host, kC2m7SeqDs10In);
    } else if (is(note, "SS5")) {
        blow_bridge(host);
    } else if (is(note, "SS6")) {
        if (bits_ & kC2m7Hoppers) return;
        host.log("C2M7: Hoppers leaving building and attack troops (SS6)");  // 0x5717f8
        bits_ |= kC2m7Hoppers;
    } else if (is(note, "fight")) {
        if (unit.id == bishop_) start_fight(host);
    } else if (is(note, "DROP")) {
        if (std::find(scientists_.begin(), scientists_.end(), unit.id) == scientists_.end()) return;
        const UnitId id = unit.id;
        host.remove(id);
        scientist_gone(host, id, Gone::Saved);
    }
}

void C2m7Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m7Values& v = c2m7_values();
    if (e.unit == bishop_ && e.unit != kNoUnit) {
        host.log("C2M7: Bishop Killed");  // 0x571754
        if (!(bits_ & kC2m7Cleared)) {
            host.log("C2M7: Bishop Killed. Not clear for retreival. Mission FAILED");  // 0x571714
            bits_ |= kC2m7BishopDead;
            host.set_result_text(v.failure_bishop);
            state_ = 0xe;
            timer_ = 0.0;
        }
    }
    if (zombie(e.a) && !(bits_ & kC2m7ZombiesDead)) {
        logf(host, "C2M7: Zombie Killed (%d remaining)%s", zombies_, e.unit == rippon_ ? " [Rippon dead]" : "");
        objective(host, v.objective_zombies);
        if (--zombies_ < 1) {
            objective(host, v.objective_holland);
            host.log("C2M7: play SS2");  // 0x5716cc
            play(host, 1);
            follow(host, bishop_, 8.0f);
            timer_ = 0.0;
            state_ = 7;
            bits_ |= kC2m7ZombiesDead;
            icon(host, 0, Icon::Show);
        }
        return;
    }
    if (std::find(scientists_.begin(), scientists_.end(), e.unit) != scientists_.end() && e.unit != kNoUnit) {
        scientist_gone(host, e.unit, Gone::Killed);
        return;
    }
    if (!unit || unit->side != Side::Computer) return;
    logf(host, "EventBugUnitKilled: %u", e.unit);  // 0x571798
    if (!(bits_ & kC2m7HollandDead) && e.unit == holland_) {
        host.log("C2M7: Holland Killed");  // 0x571780
        bits_ |= kC2m7HollandDead;
    }
    if (!(bits_ & kC2m7BrainDead) && e.unit == brain_) {
        host.log("C2M7: Brain Killed");  // 0x57176c
        bits_ |= kC2m7BrainDead;
    }
    if ((bits_ & kC2m7BrainDead) && (bits_ & kC2m7HollandDead) && !(bits_ & (kC2m7Airstrip | kC2m7Ds10))) {
        start(host, kC2m7SeqDs10Out);
        timer_ = 0.0;
        bits_ |= kC2m7Ds10 | kC2m7Free;
    }
    if (std::find(bombers_.begin(), bombers_.end(), e.unit) != bombers_.end()) blow_bridge(host);
}

void C2m7Script::on_sequence_end(ScriptHost& host, int id) {
    const C2m7Values& v = c2m7_values();
    if (id == kC2m7SeqSs7) {
        host.log("C2M7: Holland killed by Xenophon");  // 0x5716a8
        bits_ |= kC2m7Cleared;
        state_ = 0x14;
        play(host, 6);
        follow(host, bishop_, 20.0f);
        objective(host, v.objective_scientists);  // ORIGINAL: Ziel 2 = Zeile 0x32a (Forscher)
        zone(host, RetrievalAction::Activate, "RZone");
        host.remove(holland_);
    } else if (id == kC2m7SeqSs8) {
        bits_ |= kC2m7Ss8Over;
        timer_ = 0.0;
        halt(host, bishop_);
    } else if (id == kC2m7SeqDs10Out) {
        zone(host, RetrievalAction::Activate, "RZone");
    } else if (id == kC2m7SeqRetIn) {
        host.log("C2M7: Retrieval Boat Landed)");  // 0x571688
        zone(host, RetrievalAction::Unlock, "RZone");
    } else if (id == kC2m7SeqRetOut) {
        host.log("C2M7: Retrieval Boat flew off (Mission Successful)");  // 0x571654
    } else if (id == kC2m7SeqDropShip) {
        host.play_music(v.battle_music);
        state_ = 1;
        timer_ = 0.0;
    } else if (id == kC2m7SeqBoatIn) {
        bits_ |= kC2m7BoatLanded;
        host.play_effect(0x303, node(host, "Pen2"));
        for (const UnitId s : scientists_) {
            Unit* u = host.units().find(s);
            if (!u) continue;
            move(host, s, node(host, "Drop"));
            u->flags |= kBusy;
            u->flags &= ~game::units::UnitPassable;  // 0x4c2014
        }
    }
}

void C2m7Script::on_retrieval_called(ScriptHost& host, bool first) {
    if (first) start(host, kC2m7SeqRetIn);
}

std::string C2m7Script::state_lines() const {
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "c2m7_zustand: %d\nc2m7_bits: 0x%07x\nc2m7_zeit: %.1f\nc2m7_zombies: %d\nc2m7_forscher: %d\n", state_,
                  bits_, timer_, zombies_,
                  static_cast<int>(kScientists - std::count(scientists_.begin(), scientists_.end(), kNoUnit)));
    return buf;
}

std::unique_ptr<MissionScript> make_c2m7() {
    return std::make_unique<C2m7Script>();
}

}  // namespace restta::mission::scripts
