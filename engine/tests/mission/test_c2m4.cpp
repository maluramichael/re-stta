// Tests des Missionsskripts C2M4 (mission/scripts/c2m4.h). Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m4.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m4Script>;

constexpr TypeId kEngineer = 0x74;

struct Setup {
    Game g;
    UnitId airstrip = kNoUnit;

    Setup() {
        for (int i = 0; i < 6; ++i) {
            const float x = 1000.0f + 100.0f * static_cast<float>(i);
            g.host.nodes[std::string(kC2m4HouseNodes[static_cast<size_t>(i)])] = {x, 100, 0};
            g.host.nodes[std::string(kC2m4PadNodes[static_cast<size_t>(i)])] = {x, 140, 0};
            g.host.nodes[std::string(kC2m4BeaconNodes[static_cast<size_t>(i)])] = {x, 160, 0};
        }
        g.host.nodes["SS3"] = {300, 300, 0};
        g.host.nodes["SS5"] = c2m4_values().comms;
        g.begin();
        g.host.units().find(g.team[1])->type = kEngineer;
        airstrip = g.add(0x22, {20, 20, 0});
        g.host.units().find(airstrip)->label = std::string(c2m4_values().airstrip_note);
    }
    Unit& unit(UnitId id) { return *g.host.units().find(id); }
    // Das Bewegungssystem: jede Einheit mit Gehbefehl kommt an.
    void walk() {
        std::vector<UnitId> ids;
        g.host.units().for_each([&](const Unit& u) {
            if (u.order.kind == game::units::OrderKind::Move) ids.push_back(u.id);
        });
        for (const UnitId id : ids) unit(id).position = unit(id).order.point;
    }
    // Zeit vergehen lassen, Wege werden gegangen.
    void live(double s) {
        for (int half = 0; half * 0.5 < s; ++half) {
            walk();
            g.step(15);
        }
    }
    void locked() {
        GameEvent e;
        e.kind = EventKind::RetrievalState;
        e.a = 1;
        e.b = static_cast<int32_t>(RetrievalZoneState::Locked);
        e.text = "MDoor";
        g.push(e);
    }
    void to_munroe() {
        g.step();
        g.landed();
        g.end_sequence(kC2m4SeqDropShip);
        g.killed(airstrip);
        g.seconds(5.1);
        g.dialogue_done(0);
        locked();
        g.seconds(30.1);
        g.end_sequence(kC2m4SeqCrewDrop);
    }
    void to_repair() {
        to_munroe();
        unit(g.team[2]).position = c2m4_values().munroe;
        g.step();
        g.dialogue_done(1);
    }
    void to_first_farm() {
        to_repair();
        g.node("SS3", g.team[1]);
        g.seconds(10.1);
        g.seconds(8.1);
        g.dialogue_done(2);
        g.seconds(20.1);
        g.dialogue_done(3);
        unit(g.script.munroe()).position = c2m4_values().comms;
        g.step();
        g.dialogue_done(4);
        g.end_sequence(kC2m4SeqSs5);
        g.seconds(60.1);
        g.dialogue_done(5);
        g.seconds(5.1);
        g.dialogue_done(6);
        g.seconds(20.1);
    }
    void to_farms() {
        to_first_farm();
        g.end_sequence(kC2m4SeqFarmIn + 2);
        unit(g.script.munroe()).position = g.host.nodes["HPad3e"];
        for (int i = 0; i < 40 && g.script.farm(2).pending > 0; ++i) live(1);
        live(3);
        g.dialogue_done(7);
        for (int i = 0; i < 60 && g.script.farm(2).state != 4; ++i) live(1);
    }
    // Ein Hof: Soldat an die Bake, Schiff, Siedler ins Haus.
    void serve(int i) {
        unit(g.team[0]).position = g.host.nodes[std::string(kC2m4BeaconNodes[static_cast<size_t>(i)])];
        g.step();
        g.seconds(10.1);
        g.end_sequence(kC2m4SeqFarmIn + i);
        for (int n = 0; n < 60 && g.script.farm(i).state != 4; ++n) live(1);
    }
    void to_cleared() {
        to_farms();
        for (const int i : {0, 1, 3, 4, 5}) serve(i);
        g.seconds(5.1);
        g.seconds(20.1);
        g.dialogue_done(8);
        g.seconds(5.1);
        g.dialogue_done(9);
        g.step(2);
    }
};

}  // namespace

TEST("mission: C2M4 Create: Zonen, Munroe und drei Kameraleute versteckt, 18 bis 30 Siedler") {
    Setup s;
    CHECK_EQ(s.g.zone_count(RetrievalAction::Create, "RDoor"), 1);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Create, "MDoor"), 1);
    CHECK_EQ(s.g.host.spawns.size(), 4u);
    CHECK_EQ(s.g.host.spawns[0].type, 0x85);
    CHECK(s.unit(s.g.script.munroe()).has(game::units::UnitHidden));
    CHECK_EQ(s.g.count_line("C2M4: Create"), 1);
    s.g.step();
    CHECK_EQ(s.g.script.state(), 1);
    CHECK(s.g.objective_shown(0x2fb));
    CHECK(s.g.host.spawns.size() >= 4u + 18u);
    CHECK(s.g.host.spawns.size() <= 4u + 30u);
    for (int i = 0; i < 6; ++i) CHECK(s.g.script.farm(i).count >= 3);
    CHECK_EQ(s.g.start_count(kC2m4SeqDropShip), 1);
}

TEST("mission: C2M4 SS1 erst ohne Flugfeldloch und ohne Bugs an der Landestelle") {
    Setup s;
    s.g.step();
    s.g.landed();
    s.g.end_sequence(kC2m4SeqDropShip);
    CHECK_EQ(s.g.count_hole(5, 0x341), 2);
    CHECK_EQ(s.g.host.music.back(), c2m4_values().battle_music);
    s.g.seconds(6.0);
    CHECK(s.g.host.dialogues.empty());
    const UnitId bug = s.g.add(0x1a, {510, 500, 20}, UnitKind::Bug);
    s.g.killed(s.airstrip);
    s.g.seconds(6.0);
    CHECK(s.g.host.dialogues.empty());
    s.g.killed(bug);
    s.g.step();
    CHECK_EQ(s.g.host.dialogues.back(), 0);
    s.g.dialogue_done(0);
    CHECK_EQ(s.g.script.state(), 2);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "MDoor"), 1);
}

TEST("mission: C2M4 Munroe kommt, wird geweckt, Kraftwerk, Funkstation, erster Hof") {
    Setup s;
    s.to_munroe();
    CHECK(!s.unit(s.g.script.munroe()).has(game::units::UnitHidden));
    s.g.step(2);
    CHECK_EQ(s.g.script.state(), 2);
    s.unit(s.g.team[2]).position = c2m4_values().munroe;
    s.g.step();
    CHECK(s.unit(s.g.script.munroe()).has(game::units::UnitStrikeTeam));
    CHECK(s.unit(s.g.script.cameraman(2)).has(game::units::UnitStrikeTeam));
    s.g.dialogue_done(1);
    CHECK_EQ(s.g.script.state(), 3);
    s.g.node("SS3", s.g.team[2]);  // kein Pionier
    CHECK(!s.g.script.bit(kC2m4Repairing));
    s.g.node("SS3", s.g.team[1]);
    CHECK(s.unit(s.g.team[1]).has(game::units::UnitScripted));
    s.g.seconds(10.1);
    CHECK(!s.unit(s.g.team[1]).has(game::units::UnitScripted));
    s.g.seconds(8.1);
    s.g.dialogue_done(2);
    CHECK_EQ(s.g.script.state(), 4);
    s.g.seconds(20.1);
    CHECK_EQ(s.g.count_hole(1, 0x342), 1);
    s.g.dialogue_done(3);
    s.unit(s.g.script.munroe()).position = c2m4_values().comms;
    s.g.step();
    s.g.dialogue_done(4);
    CHECK_EQ(s.g.started(kC2m4SeqSs5)->unit, s.g.script.munroe());
    s.g.end_sequence(kC2m4SeqSs5);
    CHECK(s.g.objective_shown(0x2fa));
}

TEST("mission: C2M4 Sieg: alle Höfe, Freigabe, Abholung eines Hofs, Rückholung") {
    Setup s;
    s.to_farms();
    CHECK_EQ(s.g.script.state(), 6);
    CHECK_EQ(s.g.script.farm(2).state, 4);
    CHECK_EQ(s.g.count_signal(kSignalC2m4Dome, 2, 1), 1);
    CHECK_EQ(s.g.script.beacons(), 1);
    s.serve(0);
    CHECK_EQ(s.g.script.farm(0).state, 4);
    CHECK_EQ(s.g.script.beacons(), 2);
    for (const int i : {1, 3, 4, 5}) s.serve(i);
    CHECK_EQ(s.g.script.beacons(), 6);
    s.g.seconds(5.1);
    CHECK_EQ(s.g.count_hole(3, 0x342), 1);
    s.g.seconds(20.1);
    s.g.dialogue_done(8);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "RDoor"), 1);
    s.g.seconds(5.1);
    s.g.dialogue_done(9);
    CHECK_EQ(s.g.script.state(), 7);
    s.g.step(2);
    CHECK_EQ(s.g.script.farm(0).state, 3);

    // Abholung eines Hofs: Bake, Schiff, Schirm aus, Siedler zum Landeplatz.
    const int count = s.g.script.farm(0).count;
    s.unit(s.g.team[0]).position = s.g.host.nodes["HPad1e"];
    s.g.step();
    CHECK_EQ(s.g.script.farm(0).state, 2);
    s.g.seconds(10.1);
    s.g.end_sequence(kC2m4SeqFarmIn + 0);
    for (int n = 0; n < 60 && s.g.script.farm(0).state != 4; ++n) s.live(1);
    CHECK_EQ(s.g.script.farm(0).pending, count);
    CHECK_EQ(s.g.count_signal(kSignalC2m4Dome, 0, 0), 1);
    CHECK_EQ(s.g.host.status().platoon_medals, kAwardPlatoonHero);  // Siedler an Bord

    s.g.call_retrieval("RDoor");
    CHECK_EQ(s.g.count_line("C2M4:   SGF_C2M4_CLEARED_FOR_RETRIEVAL set."), 1);
    s.g.end_sequence(kC2m4SeqRetIn);
    CHECK_EQ(s.g.script.state(), 9);
    s.g.board_team("RDoor");
    s.g.step();
    CHECK_EQ(s.g.start_count(kC2m4SeqRetOut), 1);
    s.g.seconds(6.5);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    s.g.seconds(0.6);
    CHECK(s.g.host.outcome == MissionOutcome::Won);
}

TEST("mission: C2M4 the repairing engineer and settlers sent to Munroe are passable (flag 0x400000)") {
    Setup s;
    s.to_repair();
    s.g.node("SS3", s.g.team[1]);
    CHECK(s.unit(s.g.team[1]).has(game::units::UnitPassable));
    s.g.seconds(10.1);
    CHECK(!s.unit(s.g.team[1]).has(game::units::UnitPassable));

    Setup farms;
    farms.to_farms();
    const auto passable = [&](int farm) {
        int n = 0;
        for (int k = 0; k < farms.g.script.farm(farm).count; ++k)
            if (farms.unit(farms.g.script.farm(farm).settlers[static_cast<size_t>(k)]).has(game::units::UnitPassable))
                ++n;
        return n;
    };
    CHECK_EQ(passable(2), farms.g.script.farm(2).count);  // walked to Munroe, never set again
    farms.serve(0);
    CHECK_EQ(passable(0), 0);  // walked from the pad into the house
}

TEST("mission: C2M4 ein toter Siedler hält seinen Hof nicht auf") {
    Setup s;
    s.to_farms();
    s.unit(s.g.team[0]).position = s.g.host.nodes["HPad1e"];
    s.g.step();
    s.g.killed(s.g.script.farm(0).settlers[0]);  // noch im Schiff
    s.g.seconds(10.1);
    s.g.end_sequence(kC2m4SeqFarmIn + 0);
    for (int n = 0; n < 60 && s.g.script.farm(0).state != 4; ++n) s.live(1);
    CHECK_EQ(s.g.script.farm(0).state, 4);
    CHECK_EQ(s.g.count_line("C2M4: Settler killed for farm 1"), 1);
}

TEST("mission: C2M4 Niederlagen: Munroe tot (0x306), letzter Pionier tot (0x307)") {
    Setup s;
    s.to_repair();
    s.g.killed(s.g.script.cameraman(0));
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    s.g.killed(s.g.script.munroe());
    CHECK(s.g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(s.g.host.status().result_line, 0x306);

    Setup t;
    t.g.step();
    t.g.killed(t.g.team[1]);
    CHECK(t.g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(t.g.host.status().result_line, 0x307);
}

TEST("mission: C2M4 Fabrik, Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    REQUIRE(make_c2m4() != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m4_dialogues(), c2m4_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m4Values& v = c2m4_values();
    for (const int n : {0, 1, 2, 3, 4, 5, 6, 7, 9})
        if (loc->line(v.objective_base, n).empty()) test::fail(__FILE__, __LINE__, "Ziel " + std::to_string(n));
    for (const int line : {v.farms_line, v.failure_munroe, v.failure_engineers}) CHECK(!loc->line(line).empty());
    // Das Loch mit der Datei-id 5.
    const auto hole = fs.read_text("missions/c2m4/bh_" + std::string(v.airstrip_note) + ".txt");
    REQUIRE(hole.has_value());
    CHECK(hole->find("id = 5") != std::string::npos);
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    CHECK_EQ(exe.f32(0x572550), v.munroe.x);
    for (uint32_t i = 0; i < 3; ++i) CHECK_EQ(exe.f32(0x5725f0 + i * 12 + 4), v.cameramen[i].y);
    for (uint32_t i = 0; i < 6; ++i) {
        CHECK_NEAR(exe.f32(0x5724f0 + i * 12), v.domes[i].x, 0.001);
        CHECK_NEAR(exe.f32(0x5724f0 + i * 12 + 8), v.domes[i].z, 0.001);
        CHECK_NEAR(exe.f32(0x572538 + i * 4), v.ship_yaw[i], 0.001);
        CHECK_EQ(exe.i32(0x572448 + i * 4), v.settlers[i]);
        CHECK_EQ(exe.cstring(exe.u32(0x572460 + i * 4)), std::string(kC2m4HouseNodes[i]));
        CHECK_EQ(exe.cstring(exe.u32(0x572478 + i * 4)), std::string(kC2m4BeaconNodes[i]));
        CHECK_EQ(exe.cstring(exe.u32(0x572490 + i * 4)), std::string(kC2m4PadNodes[i]));
    }
    CHECK_NEAR(exe.f32(0x572680), v.comms.x, 0.001);
    CHECK_EQ(exe.i32(0x596478 + 13 * 200), kScriptClassC2M4);
    CHECK_EQ(exe.i32(0x596478 + 13 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M4 Knoten im Wegnetz von c2m4") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m4");
    std::vector<std::string> notes = {"SS3", "SS5", "RDoor", "MDoor", std::string(c2m4_values().airstrip_note)};
    for (const auto& list : {kC2m4HouseNodes, kC2m4PadNodes, kC2m4BeaconNodes})
        for (const std::string_view n : list) notes.emplace_back(n);
    for (const std::string& n : notes)
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    bool trigger = false;
    mesh.for_each_by_note("SS3", [&](nav::NodeIndex i) {
        trigger = trigger || (mesh.node(i).flags & 0x2000000u) != 0;
        return true;
    });
    CHECK(trigger);
}
