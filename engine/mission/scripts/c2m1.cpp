// Missionsskript C2M1 (Paket w9-skripte-c2). Zielkette, Türen und Marken im Kopf von c2m1.h.
//
// Nachrichten des Handlers entry_f_message_4caaa0 und ihre Abbildung (Gemeinsames in chapter_script.h):
//   1 Create, 2 Destroy, 6 Zeitgeber 6000 ms (Bishop kommt ins Team), 8 je Bild
//   0x913 Knoten: SS11/SS12/SS13, SS2, SS3, BASE, STB1, STB2
//   0x915 Landung, 0xc1c Ausstieg fertig -> DropshipLanded
//   0x919 Leutnant tot (Ausgang meldet die Missionssteuerung), 0x91a Bishop tot, 0x91b Bauwerk zerstört
//   0x921 Tor offen/zu, 0x922 Tor schließt, 0x23e Tor zerstört -> Türspiegel dieses Skripts
//   0x928 Rückholung, 0x929 Uhr, 0xc13 Sequenz zu Ende, 0x1717 Sprechkopf
//   0x939 (Wiederbelebung), 0x93a bis 0x93d (Sequenzobjekte melden Kennungen) und 0x940/0x941 (Brückenlagen) sind
//   Verdrahtung der Objekte untereinander und ohne Gegenstück.
#include "mission/scripts/c2m1.h"

#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"

#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::UnitAnim;

constexpr float kHalfPi = 1.5707963f;
constexpr uint32_t kBishopOutOfTeam = game::units::UnitNoSelect | game::units::UnitScripted | game::units::UnitPassable;
// Flags der Torwand ohne Bit 0x400000 (nicht im Objektraster): für KI und Waffen unsichtbar.
constexpr uint32_t kWallOff = game::units::UnitHidden | game::units::UnitNoSelect | game::units::UnitPassable;

constexpr std::array<std::array<std::string_view, 3>, 3> kDoorNodes = {{
    {"Door1", "D1L", "D1R"},  // 0x574760, 0x57475c, 0x574758
    {"Door2", "D2L", "D2R"},  // 0x574750, 0x57474c, 0x574748
    {"Door3", "D3L", "D3R"},  // 0x574740, 0x57473c, 0x574738
}};
constexpr std::array<std::string_view, 3> kDoorPoints = {"DoorPoint1", "DoorPoint2", "DoorPoint3"};  // c2m1_init.sse
constexpr std::array<std::string_view, 2> kBridgeNodes = {"B1", "B2"};  // 0x574734, 0x574730

// Carries a living member of the strike team a flame thrower (0x9e..0x9f)?
bool flame_in_team(ScriptHost& host) {
    const C2m1Values& v = c2m1_values();
    return c2m_team_has_weapon(host, static_cast<game::units::TypeId>(v.flame_first),
                               static_cast<game::units::TypeId>(v.flame_last));
}

}  // namespace

// Lebenslauf

// Create: Sequenzen laden, INIT starten (legt die vier Tore an), Startsequenz mit Bishop (0x93a an sich selbst),
// Rückholzone "RZone" (table_add_entry_4f2a80(Knoten, 1, 0)), drei Torwände, Bishop, Löcher 1 bis 4 aus, Kanten der
// Außentore gesperrt.
void C2m1Script::on_create(ScriptHost& host) {
    const C2m1Values& v = c2m1_values();
    start(host, kC2m1SeqInit);
    zone(host, RetrievalAction::Create, "RZone", kRetrievalZoneCall);
    for (size_t i = 0; i < walls_.size(); ++i) {
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.wall_type);
        req.side = Side::Human;
        req.position = v.walls[i];
        req.flags = kWallOff;
        walls_[i] = host.spawn(req);
        if (Unit* u = host.units().find(walls_[i])) u->kind = UnitKind::Structure;
    }
    SpawnRequest bishop;
    bishop.type = static_cast<game::units::TypeId>(v.bishop_type);
    bishop.side = Side::Human;
    bishop.position = v.bishop_start;
    bishop.yaw = kHalfPi;
    bishop.label = "Bishop";
    bishop.flags = kBishopOutOfTeam;
    bishop_ = host.spawn(bishop);
    if (Unit* u = host.units().find(bishop_)) u->kind = UnitKind::Soldier;
    start(host, kC2m1SeqDropShip, bishop_);
    for (int id = 1; id <= 4; ++id) one_hole(host, id, {kBugholeDeactivate});
    for (const auto& names : kDoorNodes)
        for (const std::string_view n : names) set_node_links(host, n, Links::Blocked);
}

void C2m1Script::on_destroy(ScriptHost& host) {
    countdown_stop(host, kSignalC2m1Countdown);
}

// 0xc1c "Disembark finished!": Bishop zum Sammelpunkt, in 6 s kommt er ins Team.
void C2m1Script::on_landed(ScriptHost& host) {
    host.log("Dropship landed!");     // 0x570cc4 (0x915)
    host.log("Disembark finished!");  // 0x57461c (0xc1c)
    // 0x4cd921 restores collision six seconds before Bishop joins the team.
    if (Unit* u = host.units().find(bishop_)) u->flags &= ~game::units::UnitPassable;
    move(host, bishop_, c2m1_values().bishop_disembark);
    join_in_ = static_cast<float>(c2m1_values().disembark_seconds);
}

// Nachricht 6: Bishop hält, Flags |= 0x10600000 (Strike-Team), Salut, Dialog 0, Zieltext 0x2d3, Symbole SS2 und SS3.
void C2m1Script::join_bishop(ScriptHost& host) {
    halt(host, bishop_);
    if (Unit* u = host.units().find(bishop_)) {
        u->flags &= ~kBishopOutOfTeam;
        u->flags |= game::units::UnitStrikeTeam;
    }
    signal(host, kSignalC2m1Unit, {.b = 0x27e, .unit = bishop_});
    play(host, 0);
    objective(host, c2m1_values().objective_start);
    vec3 ss2 = node(host, "SS2");
    ss2.z += 1.5f;
    icon(host, 0, Icon::Show, ss2);
    icon(host, 2, Icon::Show, node(host, "SS3"));
}

// Knoten (0x913)

void C2m1Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (!human_mobile(unit)) return;  // +0x18 & 0x10000
    const bool bishop = unit.id == bishop_;
    if (is(note, "SS11") || is(note, "SS12") || is(note, "SS13")) {
        node_gate(host, note);
    } else if (is(note, "SS2")) {
        node_ss2(host);
    } else if (is(note, "SS3")) {
        node_ss3(host, bishop);
    } else if (is(note, "BASE")) {
        if (!bishop || base_) return;
        door_command(host, 0, DoorMove::Close);
        base_ = true;
    } else if (is(note, "STB1") || is(note, "STB2")) {
        node_stb(host, note);
    }
}

// The late branch of SS11 and SS2 in state 5 (wave 7).
void C2m1Script::late_wave() {
    if (state_ != 5 || late_wave_) return;
    late_wave_ = true;
    wave_ = 7;
}

void C2m1Script::node_gate(ScriptHost& host, std::string_view note) {
    const C2m1Values& v = c2m1_values();
    if (first_gate_) {
        if (is(note, "SS11")) late_wave();  // nur SS11 hat den späten Zweig
        return;
    }
    first_gate_ = true;
    second_wave(host, is(note, "SS11") ? 0 : (is(note, "SS12") ? 1 : 2));
    host.log("2nd Wave Bugs!");  // 0x5746d4
    if (state_ != 0) return;
    state_ = 1;
    objective(host, flame_in_team(host) ? v.objective_doors : v.objective_noflame);
}

void C2m1Script::node_ss2(ScriptHost& host) {
    const C2m1Values& v = c2m1_values();
    if ((state_ != 0 && state_ != 1 && state_ != 2) || ss2_) {
        late_wave();
        return;
    }
    ss2_ = true;
    play(host, 1);
    icon(host, 0, Icon::Hide);
    if (state_ != 2) state_ = 1;
    if (flame_in_team(host)) {
        objective(host, v.objective_mounds);
        icon(host, 1, Icon::Show, {284.0f, 864.0f, 25.7f});
    } else {
        objective(host, v.objective_noflame);
    }
}

void C2m1Script::node_ss3(ScriptHost& host, bool bishop) {
    if (bishop && !bishop_out_ && state_ == 2)
        bishop_leaves(host);
    else if (bishop && state_ == 4 && !bishop_back_)
        bishop_returns(host);
}

void C2m1Script::bishop_leaves(ScriptHost& host) {
    bishop_out_ = true;
    icon(host, 0, Icon::Hide);
    icon(host, 1, Icon::Hide);
    icon(host, 2, Icon::Hide);
    // Flags &= 0xef1fffff: Bishop gehört nicht mehr zum Trupp des Spielers, bis er zurückkommt.
    if (Unit* u = host.units().find(bishop_)) {
        u->flags &= ~static_cast<uint32_t>(game::units::UnitStrikeTeam | game::units::UnitSelected);
        u->flags |= kBishopOutOfTeam;
    }
    halt(host, bishop_);
    // 0x4cc63a: Steuerblock 0x20 mit 4 an den Beweger, die Kanten durch das Haupttor haben Klasse 4.
    cost_class(host, bishop_, 4);
    door_command(host, 0, DoorMove::Open);
    for (int i = 0; i < 3; ++i) {
        const C2Door::State s = doors_[static_cast<size_t>(i + 1)].state;
        if (s != C2Door::State::Open && s != C2Door::State::Destroyed) set_wall(host, i, C2m1Wall::Targetable);
    }
}

void C2m1Script::bishop_returns(ScriptHost& host) {
    bishop_back_ = true;
    door_command(host, 0, DoorMove::Close);
    if (Unit* u = host.units().find(bishop_)) {  // Flags |= 0x10e00000
        u->flags &= ~kBishopOutOfTeam;
        u->flags |= game::units::UnitStrikeTeam;
    }
    halt(host, bishop_);
    cost_class(host, bishop_, 1);  // 0x4cc88d
}

void C2m1Script::node_stb(ScriptHost& host, std::string_view note) {
    const bool one = is(note, "STB1");
    bool& done = one ? stb1_ : stb2_;
    if (done || state_ != 5) return;
    done = true;
    signal(host, kSignalC2m1Unit, {.b = 0x31b, .unit = tankers_[one ? 1 : 0]});
    bugs_move(host, "SS3", 300.0f);  // grid_visit_radius300_4cfe60 (0x32c)
}

// Höchste Kostenklasse der Wegsuche für eine Einheit (UnitControl wie c1m7).
void C2m1Script::cost_class(ScriptHost& host, UnitId unit, int32_t cls) {
    GameEvent e;
    e.kind = game::EventKind::UnitControl;
    e.unit = unit;
    e.a = game::kUnitControlCostClass;
    e.b = cls;
    host.events().push(std::move(e));
}

// Türen

// Die Einheit des Tors: SSC2M1INIT legt sie unter dem Namen des Sequenzpunkts an (Point01, DoorPoint1..3).
Unit* C2m1Script::door_unit(ScriptHost& host, int i) {
    return host.units().find_label(i == 0 ? std::string_view("Point01") : kDoorPoints[static_cast<size_t>(i - 1)]);
}

// Marke und Einheit zu einem Tor: Das Tor der Klasse 0xc1 bewegt sich selbst (Spur 0x23b bzw. 0x23c), hier fährt die
// Animation der Einheit mit (Special offen, Idle zu).
void C2m1Script::door_command(ScriptHost& host, int i, DoorMove direction) {
    if (!doors_[static_cast<size_t>(i)].command(direction, kC2DoorSeconds)) return;
    const bool open = direction == DoorMove::Open;
    if (Unit* u = door_unit(host, i)) u->set_anim(open ? UnitAnim::Special : UnitAnim::Idle, host.events().tick());
    const vec3 pos = i == 0 ? c2m1_values().main_door : c2m1_values().doors[static_cast<size_t>(i - 1)];
    signal(host, kSignalC2m1Door, {.a = i, .b = open ? 0x23b : 0x23c, .pos = pos});
    if (open) return;  // Schließen sperrt sofort (0x46f3c0, 0x922), Öffnen erst am Ende der Animation
    if (i == 0)
        block_main_link(host, !open);
    else
        for (const std::string_view n : kDoorNodes[static_cast<size_t>(i - 1)]) set_node_links(host, n, Links::Blocked);
}

// SSC2M1INIT (0x509190) gibt dem Haupttor per 0x23d die Kante zwischen den Knoten "SS3" und "D"
// (door_d_dispatch_14_5031b0); in der Datei ist sie gesperrt, das Ende des Öffnens gibt sie frei (0x46f500).
void C2m1Script::block_main_link(ScriptHost& host, bool blocked) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex a = mesh->find_by_note("SS3");
    const nav::NodeIndex b = mesh->find_by_note("D");
    if (a == nav::kNoIndex || b == nav::kNoIndex) return;
    const nav::LinkIndex l = mesh->link_between(a, b);
    if (l != nav::kNoIndex) mesh->set_link_blocked(l, blocked);
}

// 0x921: Die Animation des Tors ist zu Ende (event_door_921_46f500).
void C2m1Script::door_done(ScriptHost& host, int i, bool open) {
    if (i == 0) {
        block_main_link(host, !open);
        if (!open && state_ == 4) main_closed_ = true;
        if (open && state_ == 4) move(host, bishop_, node(host, "SS3"));
        if (!open && state_ == 2) {
            state_ = 3;
            timer_ = 0.0;
        }
        if (open && state_ == 2) move(host, bishop_, c2m1_values().bishop_inside);
        return;
    }
    if (!open) {
        set_wall(host, i - 1, C2m1Wall::Targetable);
        return;
    }
    enter_ss3_state(host);
    variant_ = i - 1;
    for (const std::string_view n : kDoorNodes[static_cast<size_t>(i - 1)]) set_node_links(host, n, Links::Open);
    set_wall(host, i - 1, C2m1Wall::Hidden);
}

// 0x23e: Tor zerstört.
void C2m1Script::door_destroyed(ScriptHost& host, int i) {
    C2Door& d = doors_[static_cast<size_t>(i)];
    if (d.state == C2Door::State::Destroyed) return;
    d.state = C2Door::State::Destroyed;
    d.usable = false;
    if (Unit* u = door_unit(host, i)) {  // das Tor verschwindet (+0x48 |= 0x40), kein Klick mehr
        u->flags &= ~static_cast<uint32_t>(game::units::UnitUsable);
        u->flags |= game::units::UnitHidden;
    }
    const vec3 pos = c2m1_values().doors[static_cast<size_t>(i - 1)];
    signal(host, kSignalC2m1Door, {.a = i, .b = 0x23e, .pos = pos});
    host.play_effect(c2m1_values().door_effect, pos);
    bugs_move(host, "SS3");
    enter_ss3_state(host);
    const auto& names = kDoorNodes[static_cast<size_t>(i - 1)];
    set_node_links(host, names[0], Links::Open);
    set_node_links(host, names[1], Links::Blocked);
    set_node_links(host, names[2], Links::Blocked);
    set_wall(host, i - 1, C2m1Wall::Hidden);
}

void C2m1Script::enter_ss3_state(ScriptHost& host) {
    if (state_ != 1) return;
    state_ = 2;
    objective(host, c2m1_values().objective_ss3);
    icon(host, 2, Icon::Show, node(host, "SS3"));
}

void C2m1Script::set_wall(ScriptHost& host, int i, C2m1Wall wall) {
    Unit* u = host.units().find(walls_[static_cast<size_t>(i)]);
    if (!u || !u->alive()) return;
    if (wall == C2m1Wall::Targetable)
        u->flags &= ~kWallOff;
    else
        u->flags |= kWallOff;
}

// Tote (0x91a, 0x91b)

void C2m1Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m1Values& v = c2m1_values();
    if (e.unit != kNoUnit && e.unit == bishop_) {
        // Bishop tot: Zustand 7, Grund Locale 0x319, nächstes Bild 0x924 mit 2.
        if (state_ == 7) return;
        state_ = 7;
        bishop_dead_ = true;
        wave_ = 0xc;
        host.set_result_text(v.failure_bishop);
        return;
    }
    if (unit && unit->has(game::units::UnitLeader)) {  // 0x919
        state_ = 7;
        return;
    }
    for (int i = 0; i < 3; ++i) {
        if (e.unit != walls_[static_cast<size_t>(i)] || e.unit == kNoUnit) continue;
        // Das Skript schickt dem Tor tödlichen Schaden (0x219); ein offenes Tor überlebt ihn (fn_46f6c0).
        if (doors_[static_cast<size_t>(i + 1)].state != C2Door::State::Open) door_destroyed(host, i + 1);
        return;
    }
    if (!unit || unit->kind != UnitKind::Structure || unit->side == Side::Human) return;
    for (int i = 0; i < 3; ++i) {
        if (distance(unit->position, v.mounds[static_cast<size_t>(i)]) > v.mound_radius) continue;
        mound_destroyed(host, i, unit->position);
        return;
    }
}

// Drei Schneehügel: beim dritten neuer Zieltext; je Hügel wird ein Außentor bedienbar (0x241), Geschütze Twin80 im
// Umkreis von 15 m wachen auf (0x1c1e).
void C2m1Script::mound_destroyed(ScriptHost& host, int index, vec3 pos) {
    const C2m1Values& v = c2m1_values();
    if (++mounds_ == 3) {
        if (state_ == 0) state_ = 1;
        if (state_ == 1)
            objective(host, v.objective_doors);
        else if (state_ == 2)
            objective(host, v.objective_ss3);
    }
    icon(host, 1, Icon::Hide);
    C2Door& d = doors_[static_cast<size_t>(index + 1)];
    if (d.state != C2Door::State::Destroyed) {
        d.usable = true;
        if (Unit* u = door_unit(host, index + 1)) u->flags |= game::units::UnitUsable;  // 0x24f liefert Modus 4
        signal(host, kSignalC2m1Door, {.a = index + 1, .b = 0x241, .pos = v.doors[static_cast<size_t>(index)]});
    }
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.type == static_cast<game::units::TypeId>(v.twin_type) && distance(u.position, pos) <= 15.0f)
            signal(host, kSignalC2m1Turret, {.b = 0x1c1e, .unit = u.id});
    });
}

// Wellen

std::string_view C2m1Script::variant_node() const {
    return variant_ == 0 ? "SS11" : (variant_ == 1 ? "SS12" : "SS13");
}

void C2m1Script::second_wave(ScriptHost& host, int variant) {
    variant_ = variant;
    wave_pending_ = true;
    wave_ = 5;
    timer_ = 0.0;
    bugs_move(host, variant_node());
    one_hole(host, 1, {kBugholeActivate});
    one_hole(host, 2, {kBugholeActivate});
}

void C2m1Script::third_wave(ScriptHost& host) {
    wave_pending_ = true;
    wave_ = 6;
    timer_ = 0.0;
    for (int id = 1; id <= 4; ++id) {
        one_hole(host, id, {kBugholeActivate});
        one_hole(host, id, {kBugholeCount, 20.0f});
        one_hole(host, id, {kBugholeInterval, 1000.0f});
        one_hole(host, id, {kBugholeWake});
    }
    for (int id = 10; id <= 12; ++id) {
        one_hole(host, id, {kBugholeWake});
        one_hole(host, id, {kBugholeActivate});
    }
    bugs_move(host, variant_node());
}

void C2m1Script::fourth_wave(ScriptHost& host) {
    const C2m1Values& v = c2m1_values();
    wave_pending_ = true;
    timer_ = 0.0;
    for (size_t i = 0; i < tankers_.size(); ++i) {
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.tanker_type);
        req.side = Side::Computer;
        req.position = v.tankers[i];
        req.yaw = v.tanker_yaw[i];
        tankers_[i] = host.spawn(req);
        signal(host, kSignalC2m1Unit, {.a = 4, .b = 0x319, .unit = tankers_[i]});
    }
    for (int id = 1; id <= 2; ++id) {
        one_hole(host, id, {kBugholeActivate});
        one_hole(host, id, {kBugholeCount, 15.0f});
        one_hole(host, id, {kBugholeInterval, 4000.0f});
        one_hole(host, id, {kBugholeWake});
    }
    one_hole(host, 3, {kBugholeActivate});
    one_hole(host, 4, {kBugholeActivate});
    // ORIGINAL: Der Zweig für Loch 7 (+0x2b0) schickt seine Nachrichten noch einmal an Loch 6 (+0x2ac).
    for (const int id : {5, 6, 6, 8, 9}) {
        one_hole(host, id, {kBugholeWake});
        one_hole(host, id, {kBugholeActivate});
    }
}

void C2m1Script::retrieval_open(ScriptHost& host) {
    const C2m1Values& v = c2m1_values();
    state_ = 5;
    zone(host, RetrievalAction::Activate, "RZone");
    countdown_start(host, v.retrieval_countdown, kSignalC2m1Countdown);
    host.play_effect(v.nuke_effect, v.nuke_centre);  // Ton 0x31e an der Basis (Instanz c2m2Base)
    nuke_left_ = static_cast<float>(v.nuke_seconds);
    fourth_wave(host);
    host.log("4TH WAVE BUGS!");  // 0x5746ec
}

// 0x929: Uhr abgelaufen. Zustand 4: Dialog 3, 30 s später öffnet das Haupttor. Zustand 5: Sprengung beginnt.
void C2m1Script::on_countdown(ScriptHost& host) {
    host.log("C2M1: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");  // 0x574688
    if (state_ == 5 && !nuke_) {
        nuke_ = true;
    } else if (state_ == 4) {
        play(host, 3);
        timer_ = 0.0;
        door_again_ = false;
    }
}

// Dialoge, Sequenzen, Ruf, Spielerbefehle

void C2m1Script::on_dialogue_end(ScriptHost& host, int number) {
    log_dialogue_end(host, number);
    if (number == 0) host.play_music(c2m1_values().battle_music);
    if (number == 2) {
        host.log("3rd Wave Bugs!");  // 0x574634
        third_wave(host);
    }
}

void C2m1Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC2m1SeqRetOut) win(host);
    if (id == kC2m1SeqRetIn) zone(host, RetrievalAction::Unlock, "RZone");
    if (id == kC2m1SeqDropShip) {
        wave_ = 2;
        timer_ = 0.0;
    }
}

void C2m1Script::on_retrieval_called(ScriptHost& host, bool first) {
    if (first) start(host, kC2m1SeqRetIn);
}

// 0x22f: Der Spieler bedient ein freigeschaltetes Außentor, per Klick auf die Einheit (UnitUsed) oder mit der Marke.
void C2m1Script::on_event(ScriptHost& host, const GameEvent& e) {
    if (e.kind == game::EventKind::UnitUsed) {
        for (int i = 1; i <= 3; ++i) {
            const Unit* u = door_unit(host, i);
            if (u && u->id == e.unit) use_door(host, i);
        }
    } else if (e.kind == game::EventKind::ScriptSignal && e.text == kSignalC2m1DoorUse) {
        use_door(host, e.a);
    }
}

// Das Tor kehrt um (Fall 0x22f in fn_46f6c0): zu oder in Schließung öffnet es, sonst schließt es.
void C2m1Script::use_door(ScriptHost& host, int i) {
    if (i < 1 || i > 3) return;
    const C2Door& d = doors_[static_cast<size_t>(i)];
    if (!d.usable || d.state == C2Door::State::Destroyed) return;
    door_command(
        host, i,
        d.state == C2Door::State::Closed || d.state == C2Door::State::Closing ? DoorMove::Open : DoorMove::Close);
}

// Je Bild (Nachricht 8)

void C2m1Script::on_frame(ScriptHost& host, double seconds) {
    const float dt = static_cast<float>(seconds);
    frame_timers(host, dt);
    frame_state(host, dt);
    frame_nuke(host, dt);
    frame_waves(host);
}

void C2m1Script::frame_timers(ScriptHost& host, float dt) {
    timer_ = float32(timer_ + dt);
    if (join_in_ >= 0.0f) {
        join_in_ -= dt;
        if (join_in_ < 0.0f) join_bishop(host);
    }
    for (int i = 0; i < 4; ++i)
        if (const auto done = doors_[static_cast<size_t>(i)].step(dt)) door_done(host, i, *done);
}

void C2m1Script::frame_state(ScriptHost& host, float dt) {
    const C2m1Values& v = c2m1_values();
    if (state_ == 3) {
        if (timer_ > v.defend_after && !defend_started_) {
            defend_started_ = true;
            timer_ = 0.0;
            state_ = 4;
            door_again_ = true;  // erst der Ablauf der Uhr gibt die 30 s frei
            objective(host, v.objective_defend);
            play(host, 2);
            countdown_start(host, v.defend_countdown, kSignalC2m1Countdown);
            main_closed_ = false;
        }
    } else if (state_ == 4) {
        if (timer_ > v.door_again && !door_again_) {
            door_again_ = true;
            door_command(host, 0, DoorMove::Open);
        }
        if (main_closed_) retrieval_open(host);
    } else if (state_ == 5) {
        frame_bridges(host, dt);
        if (team_in_field(host) == 0 && !sequence_running(kC2m1SeqRetOut) && !finished()) {
            start(host, kC2m1SeqRetOut);
            state_ = 6;
            countdown_stop(host, kSignalC2m1Countdown);
            host.play_music(v.victory_music);
        }
    }
}

// Tanker schmelzen die Brücken: B1 hängt an Tanker 2, B2 an Tanker 1.
void C2m1Script::frame_bridges(ScriptHost& host, float dt) {
    const C2m1Values& v = c2m1_values();
    for (size_t b = 0; b < 2; ++b) {
        const Unit* t = host.units().find(tankers_[1 - b]);
        if (t && t->alive()) bridge_time_[b] += dt;
        if (bridge_time_[b] > v.bridge_block[b] && !bridge_blocked_[b]) {
            bridge_blocked_[b] = true;
            set_node_links(host, kBridgeNodes[b], Links::Blocked);
        }
        if (bridge_time_[b] > v.bridge_melt[b] && !bridge_melted_[b]) {
            bridge_melted_[b] = true;
            signal(host, kSignalC2m1Bridge, {.a = static_cast<int32_t>(b) + 1});
            signal(host, kSignalC2m1Unit, {.b = 0x31b, .unit = tankers_[1 - b]});
            host.play_effect(v.bridge_effect[b], v.bridge_sound[b]);
        }
    }
}

void C2m1Script::frame_nuke(ScriptHost& host, float dt) {
    if (!nuke_) return;
    nuke_left_ -= dt;
    constexpr std::array<float, 5> kSteps = {15.0f, 13.0f, 11.0f, 9.0f, 7.0f};
    while (nuke_step_ < 5 && nuke_left_ < kSteps[static_cast<size_t>(nuke_step_)]) {
        signal(host, kSignalC2m1Nuke, {.a = nuke_step_, .pos = c2m1_values().nuke_centre, .value = 150.0f});
        ++nuke_step_;
    }
    // At 10 s before the end dust rises at 14 points around the base (0x4cf8b0), 6 m above the table.
    if (nuke_left_ < 10.0f && nuke_left_ + dt >= 10.0f)
        for (const vec3& p : c2m1_values().nuke_dust)
            host.show({.kind = ScriptVisual::Kind::Dust, .at = p + vec3{0.0f, 0.0f, 6.0f}});
}

// Wellensteuerung +0x24
void C2m1Script::frame_waves(ScriptHost& host) {
    const C2m1Values& v = c2m1_values();
    if (wave_ == 2 && timer_ > 25.0f) {
        wave_ = 3;
    } else if (wave_ == 5 && wave_pending_ && timer_ > v.wave2_seconds) {
        wave_ = 3;
        wave_pending_ = false;
        one_hole(host, 1, {kBugholeDeactivate});
        one_hole(host, 2, {kBugholeDeactivate});
    } else if (wave_ == 6 && wave_pending_ && timer_ > v.wave3_seconds) {
        bugs_move(host, "SS3");
        wave_ = 3;
        wave_pending_ = false;
        for (int id = 1; id <= 4; ++id) one_hole(host, id, {kBugholeDeactivate});
        one_hole(host, 11, {kBugholeTankerTo, 0.0f, node(host, "SS13")});  // das Tankerloch schickt seinen Tanker
    } else if (wave_ == 7 && wave_pending_) {
        wave_ = 3;
        wave_pending_ = false;
        for (int id = 1; id <= 4; ++id) one_hole(host, id, {kBugholeDeactivate});
        bugs_move(host, "SS3", 300.0f);
    } else if (wave_ == 0xc) {
        wave_ = 3;
        lose(host, v.failure_bishop, "Mission failed - Bishop killed");
    }
}

// Marken

// computer_register_units_352_4ce980 merkt je Datei-id ein Loch (+0x294 + id * 4), das spätere überschreibt das
// frühere (c2m1 hat unter den Ids 6, 10 und 12 mehrere Knoten); alle Nachrichten des Skripts gehen nur dorthin.
void C2m1Script::one_hole(ScriptHost& host, int id, const HoleMessage& message) {
    bughole(host, id, {message.what | kBugholeOnlyLast, message.value, message.pos});
}

void C2m1Script::bugs_move(ScriptHost& host, std::string_view note, float radius) {
    signal(host, kSignalC2m1BugsMove, {.a = static_cast<int32_t>(radius), .pos = node(host, note)});
}

void C2m1Script::icon(ScriptHost& host, int slot, Icon shown, vec3 pos) {
    signal(host, kSignalC2m1Icon, {.a = slot, .b = shown == Icon::Show ? 1 : 0, .pos = pos});
}

std::string C2m1Script::state_lines() const {
    char buf[320];
    std::snprintf(buf, sizeof buf,
                  "c2m1_zustand: %d\nc2m1_welle: %d\nc2m1_zeit: %.1f\nc2m1_hügel: %d\n"
                  "c2m1_tore: %d %d %d %d (bedienbar %d %d %d)\nc2m1_bishop: %u\nc2m1_sprengung: %d\n",
                  state_, wave_, timer_, mounds_, static_cast<int>(doors_[0].state), static_cast<int>(doors_[1].state),
                  static_cast<int>(doors_[2].state), static_cast<int>(doors_[3].state), doors_[1].usable ? 1 : 0,
                  doors_[2].usable ? 1 : 0, doors_[3].usable ? 1 : 0, bishop_, nuke_ ? 1 : 0);
    return buf;
}

std::unique_ptr<MissionScript> make_c2m1() {
    return std::make_unique<C2m1Script>();
}

}  // namespace restta::mission::scripts
