// Tests des Missionsskripts C2M1 (mission/scripts/c2m1.h): Create, Weg zum Sieg und Niederlagen mit den Ereignissen,
// die Spieler und Systeme erzeugen; mit RESTTA_DATA Tabellen gegen die Exe, Sequenzen unter export/sse, Knoten im
// Wegnetz von c2m1, Zieltexte in der Locale. Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m1.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m1Script>;

void prepare(Game& g, TypeId weapon = 0x9e) {
    g.host.nodes = {{"SS2", {284, 860, 24}},  {"SS3", {200, 1060, 20}}, {"SS11", {640, 850, 20}},
                    {"SS12", {350, 890, 20}}, {"SS13", {220, 960, 20}}, {"RZone", {900, 200, 8}}};
    g.begin();
    g.host.units().find(g.team[1])->weapons[0].type = weapon;
}

// Landung bis zum Beitritt Bishops (6 s) samt Ende des Dialogs.
void land(Game& g) {
    g.landed();
    g.seconds(6.1);
    g.dialogue_done(0);
}

// Drei Schneehügel (Platzierung, Partei Computer) schmelzen.
void melt(Game& g) {
    for (const vec3& m : c2m1_values().mounds) g.killed(g.add(0x1e, m));
}

// Bis Zustand 3: SS2, Hügel, Tor 1 bedienen, Bishop über SS3 durch das Haupttor in die Basis.
void to_inside(Game& g) {
    land(g);
    g.node("SS2", g.lt);
    melt(g);
    g.signal(kSignalC2m1DoorUse, 1);
    g.seconds(kC2DoorSeconds);
    REQUIRE(g.script.state() == 2);
    g.node("SS3", g.script.bishop());
    g.seconds(kC2DoorSeconds);
    g.node("BASE", g.script.bishop());
    g.seconds(kC2DoorSeconds);
}

// Bis zur Rückholung: 5 s, 180 s Verteidigung, 30 s, Bishop zurück zu SS3, Haupttor zu.
void to_retrieval(Game& g) {
    to_inside(g);
    g.seconds(5.1);
    g.dialogue_done(2);
    g.seconds(180.0);
    g.seconds(30.1);
    g.seconds(kC2DoorSeconds);
    g.node("SS3", g.script.bishop());
    g.seconds(kC2DoorSeconds);
}

}  // namespace

TEST("mission: C2M1 Create legt Torwände, Bishop, Zone und Sequenzen an") {
    Game g;
    prepare(g);
    CHECK_EQ(g.host.spawns.size(), 4u);
    CHECK_EQ(g.host.spawns[0].type, 0x41);
    CHECK_EQ(g.host.spawns[3].type, 0x80);
    const Unit* b = g.host.units().find(g.script.bishop());
    REQUIRE(b != nullptr);
    CHECK(b->has(game::units::UnitNoSelect));
    CHECK(b->has(game::units::UnitPassable));
    CHECK(!b->has(game::units::UnitStrikeTeam));
    for (int i = 0; i < 3; ++i) CHECK(g.host.units().find(g.script.wall(i))->has(game::units::UnitHidden));
    CHECK_EQ(g.zone_count(RetrievalAction::Create, "RZone"), 1);
    REQUIRE(g.starts.size() == 2u);
    CHECK_EQ(g.starts[0].a, kC2m1SeqInit);
    CHECK_EQ(g.starts[1].a, kC2m1SeqDropShip);
    CHECK_EQ(g.starts[1].unit, g.script.bishop());
    CHECK_EQ(g.starts[1].b, game::kSequenceCamera);
    CHECK_EQ(g.count_hole(-1000, 0x343), 4);
    // Je Datei-id nur ein Loch (das zuletzt angelegte), wie die Zeigertabelle des Originals.
    for (const GameEvent& e : g.holes) CHECK_EQ(e.b & kBugholeOnlyLast, kBugholeOnlyLast);
    CHECK(g.host.objectives.empty());
}

TEST("mission: C2M1 Bishop tritt 6 s nach der Landung dem Trupp bei") {
    Game g;
    prepare(g);
    g.landed();
    CHECK_EQ(g.host.units().find(g.script.bishop())->order.kind, game::units::OrderKind::Move);
    CHECK(!g.unit(g.script.bishop()).has(game::units::UnitPassable));
    g.seconds(5.5);
    CHECK(g.host.objectives.empty());
    g.seconds(1.0);
    CHECK(g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    CHECK(g.objective_shown(0x2d3));
    CHECK_EQ(g.host.dialogues.size(), 1u);
    g.dialogue_done(0);
    CHECK_EQ(g.host.music.back(), c2m1_values().battle_music);
    CHECK_EQ(g.count_line("C2M1: TalkingHead dialogue finished (soundID=170) (STTH_DEF=00573f28)."), 1);
}

TEST("mission: C2M1 ohne Flammenwerfer anderer Zieltext an SS2") {
    Game g;
    prepare(g, 0xa7);
    land(g);
    g.node("SS2", g.lt);
    CHECK_EQ(g.host.status().objective_line, 0x2d6);
}

namespace {

// Landung, SS2, Hügel schmelzen und Tor 1 bedienen: Zustand 2.
void win_to_door(Game& g) {
    land(g);
    g.node("SS2", g.lt);
    CHECK_EQ(g.script.state(), 1);
    CHECK(g.objective_shown(0x2d4));
    CHECK(!g.script.door(1).usable);
    g.signal(kSignalC2m1DoorUse, 1);  // noch nicht bedienbar
    CHECK(g.script.door(1).state == C2Door::State::Closed);
    melt(g);
    CHECK_EQ(g.script.mounds(), 3);
    CHECK_EQ(g.host.status().objective_line, 0x2d5);
    CHECK_EQ(g.count_signal(kSignalC2m1Door, -1000, 0x241), 3);
    g.signal(kSignalC2m1DoorUse, 1);
    g.seconds(kC2DoorSeconds);
    CHECK_EQ(g.script.state(), 2);
    CHECK_EQ(g.host.status().objective_line, 0x2d7);
}

// Bishop geht an SS3 hinein: Haupttor auf, Torwände 2 und 3 werden angreifbar, Tor 1 steht offen.
void win_bishop_inside(Game& g) {
    g.node("SS3", g.lt);  // nur Bishop zählt
    CHECK(g.script.door(0).state == C2Door::State::Closed);
    g.node("SS3", g.script.bishop());
    CHECK(g.host.units().find(g.script.bishop())->has(game::units::UnitScripted));
    CHECK(g.unit(g.script.bishop()).has(game::units::UnitPassable));
    CHECK(g.unit(g.script.wall(0)).has(game::units::UnitPassable));
    CHECK(!g.unit(g.script.wall(1)).has(game::units::UnitPassable));
    const auto cost = [&](int cls) {
        return std::count_if(g.others.begin(), g.others.end(), [&](const GameEvent& e) {
            return e.kind == EventKind::UnitControl && e.unit == g.script.bishop() &&
                   e.a == game::kUnitControlCostClass && e.b == cls;
        });
    };
    g.collect();
    CHECK_EQ(cost(4), 1);  // Kanten durchs Haupttor haben Klasse 4
    CHECK(g.host.units().find(g.script.wall(0))->has(game::units::UnitHidden));
    CHECK(!g.host.units().find(g.script.wall(1))->has(game::units::UnitHidden));
    g.seconds(kC2DoorSeconds);
    CHECK_NEAR(g.host.units().find(g.script.bishop())->order.point.y, c2m1_values().bishop_inside.y, 0.1);
    g.node("BASE", g.script.bishop());
    g.seconds(kC2DoorSeconds);
    CHECK_EQ(g.script.state(), 3);
}

// Verteidigung: 180 s, dann Bishop zurück zu SS3 und Haupttor zu (Zustand 5).
void win_defend(Game& g) {
    g.seconds(5.1);
    CHECK_EQ(g.script.state(), 4);
    CHECK_EQ(g.host.status().objective_line, 0x2d8);
    CHECK_NEAR(g.script.countdown(), 180.0, 1.0);
    g.dialogue_done(2);
    CHECK_EQ(g.count_line("3rd Wave Bugs!"), 1);
    CHECK_EQ(g.count_hole(12, 0x342), 1);
    g.seconds(100.0);
    CHECK(g.script.door(0).state == C2Door::State::Closed);
    g.seconds(80.0);
    CHECK_EQ(g.count_line("C2M1: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."), 1);
    CHECK_EQ(g.host.dialogues.back(), 3);
    g.seconds(30.1);
    g.seconds(kC2DoorSeconds);
    CHECK(g.script.door(0).state == C2Door::State::Open);
    g.node("SS3", g.script.bishop());
    CHECK(g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    CHECK(!g.unit(g.script.bishop()).has(game::units::UnitPassable));
    g.seconds(kC2DoorSeconds);
    CHECK_EQ(g.script.state(), 5);
}

// Vierte Welle, Rückholung und Sieg.
void win_retrieve(Game& g) {
    CHECK_EQ(g.count_line("4TH WAVE BUGS!"), 1);
    CHECK_EQ(g.host.spawns.size(), 6u);  // zwei Tanker
    // ORIGINAL: Loch 7 bekommt in der vierten Welle nichts, Loch 6 doppelt.
    CHECK_EQ(g.count_hole(7), 0);
    CHECK_EQ(g.count_hole(6, 0x344), 2);
    g.call_retrieval();
    CHECK(g.running(kC2m1SeqRetIn));
    g.end_sequence(kC2m1SeqRetIn);
    CHECK_EQ(g.zone_count(RetrievalAction::Unlock, "RZone"), 1);
    g.board_team();
    g.step();
    CHECK_EQ(g.script.state(), 6);
    CHECK_EQ(g.host.music.back(), c2m1_values().victory_music);
    CHECK(g.host.outcome == MissionOutcome::Running);
    g.end_sequence(kC2m1SeqRetOut);
    CHECK(g.host.outcome == MissionOutcome::Won);
    CHECK_EQ(g.host.outcome_reason, std::string("Mission completed"));
}

}  // namespace

TEST("mission: C2M1 Sieg: Hügel, Tor, Bishop in die Basis, Verteidigung, Rückholung") {
    Game g;
    prepare(g);
    win_to_door(g);
    win_bishop_inside(g);
    win_defend(g);
    win_retrieve(g);
}

TEST("mission: C2M1 zerstörte Torwand sprengt das Tor, offene Tore überleben") {
    Game g;
    prepare(g);
    land(g);
    g.node("SS2", g.lt);
    g.killed(g.script.wall(2));
    CHECK(g.script.door(3).state == C2Door::State::Destroyed);
    CHECK_EQ(g.script.state(), 2);
    CHECK_EQ(g.count_signal(kSignalC2m1Door, 3, 0x23e), 1);
    Game h;
    prepare(h);
    land(h);
    melt(h);
    h.signal(kSignalC2m1DoorUse, 2);
    h.seconds(kC2DoorSeconds);
    h.killed(h.script.wall(1));
    CHECK(h.script.door(2).state == C2Door::State::Open);
}

namespace {

// Die Tore als Einheiten, wie SSC2M1INIT sie anlegt (Namen der Sequenzpunkte, Computer, Objekte).
std::array<UnitId, 4> add_door_units(Game& g) {
    std::array<UnitId, 4> ids{};
    const C2m1Values& v = c2m1_values();
    for (size_t i = 0; i < ids.size(); ++i) {
        ids[i] = g.add(0, i == 0 ? v.main_door : v.doors[i - 1], UnitKind::Object);
        g.unit(ids[i]).label = i == 0 ? "Point01" : "DoorPoint" + std::to_string(i);
    }
    return ids;
}

}  // namespace

TEST("mission: C2M1 Klick auf ein Tor (UnitUsed) kehrt es um, erst nach dem Schmelzen des Hügels") {
    Game g;
    prepare(g);
    const std::array<UnitId, 4> doors = add_door_units(g);
    land(g);
    g.node("SS2", g.lt);
    g.push(EventKind::UnitUsed, doors[1]);  // Tor 1 ist noch nicht bedienbar
    CHECK(g.script.door(1).state == C2Door::State::Closed);
    for (size_t i = 0; i < 4; ++i) CHECK(!g.unit(doors[i]).has(game::units::UnitUsable));
    melt(g);
    for (size_t i = 1; i < 4; ++i) CHECK(g.unit(doors[i]).has(game::units::UnitUsable));
    CHECK(!g.unit(doors[0]).has(game::units::UnitUsable));  // das Haupttor bedient der Spieler nie (Typ 3: Modus 9)
    g.push(EventKind::UnitUsed, doors[1]);
    CHECK(g.script.door(1).state == C2Door::State::Opening);
    CHECK(g.unit(doors[1]).anim == game::units::UnitAnim::Special);
    CHECK_EQ(g.count_signal(kSignalC2m1Door, 1, 0x23b), 1);
    g.seconds(kC2DoorSeconds);
    CHECK(g.script.door(1).state == C2Door::State::Open);
    CHECK_EQ(g.script.state(), 2);
    g.push(EventKind::UnitUsed, doors[1]);  // zweiter Klick schließt (Fall 0x22f: offen -> 0x922, 0x23c)
    CHECK(g.script.door(1).state == C2Door::State::Closing);
    CHECK(g.unit(doors[1]).anim == game::units::UnitAnim::Idle);
    g.seconds(kC2DoorSeconds);
    CHECK(g.script.door(1).state == C2Door::State::Closed);
    // Andere Tore und das Haupttor bleiben unberührt.
    CHECK(g.script.door(2).state == C2Door::State::Closed);
    CHECK(g.script.door(0).state == C2Door::State::Closed);
}

TEST("mission: C2M1 zerstörtes Tor verschwindet und lässt sich nicht mehr bedienen") {
    Game g;
    prepare(g);
    const std::array<UnitId, 4> doors = add_door_units(g);
    land(g);
    g.node("SS2", g.lt);
    melt(g);
    g.killed(g.script.wall(2));
    CHECK(g.script.door(3).state == C2Door::State::Destroyed);
    CHECK(g.unit(doors[3]).has(game::units::UnitHidden));
    CHECK(!g.unit(doors[3]).has(game::units::UnitUsable));
    g.push(EventKind::UnitUsed, doors[3]);
    CHECK(g.script.door(3).state == C2Door::State::Destroyed);
}

TEST("mission: C2M1 zweite Welle an SS11 bis SS13, Löcher nach 90 s wieder aus") {
    Game g;
    prepare(g);
    land(g);
    g.node("SS12", g.lt);
    CHECK_EQ(g.count_line("2nd Wave Bugs!"), 1);
    CHECK_EQ(g.script.state(), 1);
    CHECK_EQ(g.host.status().objective_line, 0x2d5);
    CHECK_EQ(g.count_hole(1, 0x342), 1);
    g.node("SS11", g.lt);  // nur einmal
    CHECK_EQ(g.count_line("2nd Wave Bugs!"), 1);
    g.seconds(90.1);
    CHECK_EQ(g.count_hole(1, 0x343), 2);  // Create und Ende der Welle
}

TEST("mission: C2M1 Tanker schmelzen die Brücken, tote Tanker nicht; Sprengung nach der zweiten Uhr") {
    Game g;
    prepare(g);
    to_retrieval(g);
    REQUIRE(g.script.state() == 5);
    g.killed(g.script.tanker(0));  // Tanker 1 gehört zur Brücke B2
    g.seconds(201.0);
    CHECK_EQ(g.count_signal(kSignalC2m1Bridge, 1), 1);
    g.seconds(70.0);
    CHECK_EQ(g.count_signal(kSignalC2m1Bridge, 2), 0);
    CHECK_EQ(g.count_signal(kSignalC2m1Nuke), 5);  // 60 s Uhr, dann fünf Stufen
    CHECK(g.host.outcome == MissionOutcome::Running);
}

TEST("mission: C2M1 Niederlage: Bishop tot (Locale 0x319)") {
    Game g;
    prepare(g);
    land(g);
    g.killed(g.script.bishop());
    g.step();
    CHECK(g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(g.host.status().result_line, 0x319);
}

TEST("mission: C2M1 Leutnant tot hält das Skript an (Ausgang meldet die Steuerung)") {
    Game g;
    prepare(g);
    land(g);
    g.killed(g.lt);
    CHECK_EQ(g.script.state(), 7);
}

TEST("mission: C2M1 Fabrik liefert das Skript") {
    const auto s = make_c2m1();
    REQUIRE(s != nullptr);
    CHECK_EQ(std::string(s->name()), std::string("C2M1"));
}

TEST("mission: C2M1 Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m1_dialogues(), c2m1_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m1Values& v = c2m1_values();
    for (const int line : {v.objective_start, v.objective_mounds, v.objective_doors, v.objective_noflame,
                           v.objective_ss3, v.objective_defend, v.failure_bishop})
        CHECK(!loc->line(line).empty());
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    for (int i = 0; i < 3; ++i) {
        const uint32_t at = 0x573bb8u + static_cast<uint32_t>(i) * 12;
        CHECK_EQ(exe.f32(at), v.mounds[static_cast<size_t>(i)].x);
        CHECK_EQ(exe.f32(at + 4), v.mounds[static_cast<size_t>(i)].y);
        CHECK_EQ(exe.f32(at + 8), v.mounds[static_cast<size_t>(i)].z);
    }
    CHECK_EQ(exe.f32(0x573be0), v.nuke_centre.x);
    CHECK_EQ(exe.i32(0x596478 + 10 * 200), kScriptClassC2M1);
    CHECK_EQ(exe.i32(0x596478 + 10 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M1 Knoten im Wegnetz von c2m1, Auslöser an den Sprechpunkten") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m1");
    // D1L/D1R usw. nennt der Handler, im Wegnetz gibt es sie nicht (node_flag31_set_by_name_4cf470 tut dann nichts).
    for (const char* n : {"SS2", "SS3", "SS11", "SS12", "SS13", "BASE", "STB1", "STB2", "RZone", "Door1", "Door2",
                          "Door3", "B1", "B2"}) {
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    }
    for (const char* n : {"SS2", "SS3", "SS11", "SS12", "SS13", "BASE", "STB1", "STB2"}) {
        const nav::NodeIndex i = mesh.find_by_note(n);
        REQUIRE(i != nav::kNoIndex);
        if ((mesh.node(i).flags & 0x2000000u) == 0) test::fail(__FILE__, __LINE__, n);
    }
    // Create sperrt die Kanten der drei Außentore.
    Game g;
    g.host.mesh = &mesh;
    g.begin();
    const nav::NodeIndex d1 = mesh.find_by_note("Door1");
    for (const nav::LinkIndex l : mesh.node(d1).links) CHECK(mesh.link(l).blocked());
}

TEST("mission: C2M1 Tor 1 und Haupttor geben die Kanten im Wegnetz von c2m1 frei und sperren sie") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m1");
    Game g;
    g.host.mesh = &mesh;
    prepare(g);
    land(g);
    g.node("SS2", g.lt);
    melt(g);
    const nav::NodeIndex door = mesh.find_by_note("Door1");
    REQUIRE(door != nav::kNoIndex);
    const auto all_blocked = [&](bool blocked) {
        for (const nav::LinkIndex l : mesh.node(door).links)
            if (mesh.link(l).blocked() != blocked) return false;
        return !mesh.node(door).links.empty();
    };
    CHECK(all_blocked(true));
    g.signal(kSignalC2m1DoorUse, 1);
    CHECK(all_blocked(true));  // die Kanten bleiben zu, bis die Animation fertig ist (0x921)
    g.seconds(kC2DoorSeconds);
    CHECK(all_blocked(false));
    g.signal(kSignalC2m1DoorUse, 1);  // schließen sperrt sofort (0x922)
    CHECK(all_blocked(true));
    // Haupttor: Kante SS3-D, frei erst am Ende des Öffnens, das Schließen an BASE sperrt sofort.
    const nav::LinkIndex main = mesh.link_between(mesh.find_by_note("SS3"), mesh.find_by_note("D"));
    REQUIRE(main != nav::kNoIndex);
    g.node("SS3", g.script.bishop());
    CHECK(mesh.link(main).blocked());
    g.seconds(kC2DoorSeconds);
    CHECK(!mesh.link(main).blocked());
    g.node("BASE", g.script.bishop());
    CHECK(mesh.link(main).blocked());
}
