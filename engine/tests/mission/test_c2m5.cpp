// Tests des Missionsskripts C2M5 (mission/scripts/c2m5.h). Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m5.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m5Script>;

void prepare(Game& g) {
    g.host.nodes = {{"SS2", {100, 100, 0}},  {"SS3", {515, 760, 16}},  {"SS4", {600, 800, 16}},
                    {"SS5", {700, 800, 16}}, {"SWB3", {800, 850, 26}}, {"SWB4", {810, 860, 26}},
                    {"RZone", {9, 9, 0}}};
    g.begin(4);
    g.landed();
}

// Auswahl wie das HUD: nur diese Einheiten gewählt.
void select(Game& g, std::initializer_list<UnitId> ids) {
    g.host.units().clear_selection();
    for (const UnitId id : ids) REQUIRE(g.host.units().select(id));
    g.step();
}

// Bis Zustand 5: SS3, Bishop frei, SS4, SS5.
void to_lab(Game& g) {
    g.node("SS3", g.lt);
    g.step();
    g.node("SS4", g.script.bishop());
    g.step();
    g.end_sequence(kC2m5SeqSs4);
    g.node("SS5", g.script.bishop());
}

// Bis Zustand 7: Welle, Selbstzerstörung scheitert, Bishop verlässt das Labor.
void to_volunteer(Game& g) {
    to_lab(g);
    g.end_sequence(kC2m5SeqSs5);
    g.seconds(15.1);
    for (int i = 0; i < 4; ++i) g.killed(g.script.warrior(i));
    g.seconds(10.1);
    g.seconds(10.1);
    g.seconds(35.1);
    g.end_sequence(kC2m5SeqSs6);
}

}  // namespace

TEST("mission: C2M5 Create: Gruppe um Bishop außerhalb des Trupps, Schmidt, Zone") {
    Game g;
    prepare(g);
    CHECK_EQ(g.host.spawns.size(), 8u);
    CHECK_EQ(g.host.spawns[1].type, 0xd4);
    CHECK_EQ(g.host.spawns[6].type, 0x82);
    CHECK(!g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    CHECK(g.objective_shown(0x30b));
    CHECK_EQ(g.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(g.started(kC2m5SeqInit)->unit, g.script.schmidt());
    CHECK_EQ(g.host.music.back(), c2m5_values().battle_music);
    g.end_sequence(kC2m5SeqDropShip);
    CHECK_EQ(g.count_line("[c2m5 ss1]: Bishop request rescue!"), 1);
    CHECK_EQ(g.host.dialogues.back(), 0);
}

TEST("mission: C2M5 die Gruppe kommt erst, wenn keine Bugs um Bishop sind") {
    Game g;
    prepare(g);
    const UnitId bug = g.add(0x1a, {530, 770, 16}, UnitKind::Bug);
    g.node("SS3", g.lt);
    g.step(3);
    CHECK_EQ(g.script.state(), 1);
    g.killed(bug);
    g.step();
    CHECK_EQ(g.script.state(), 2);
    for (int i = 0; i < 6; ++i) CHECK(g.host.units().find(g.script.member(i))->has(game::units::UnitStrikeTeam));
}

TEST("mission: C2M5 who waits or goes into the lab is passable (flag 0x400000)") {
    Game g;
    prepare(g);
    const auto passable = [&](UnitId id) { return g.unit(id).has(game::units::UnitPassable); };
    UnitId extra = kNoUnit;
    g.host.units().for_each([&](const Unit& u) {
        if (u.type == 0x83) extra = u.id;
    });
    for (int i = 0; i < 6; ++i) CHECK(passable(g.script.member(i)));
    CHECK(passable(g.script.schmidt()));
    CHECK(passable(extra));
    g.node("SS3", g.lt);
    g.step();
    for (int i = 0; i < 6; ++i) CHECK(!passable(g.script.member(i)));
    g.node("SS4", g.script.bishop());
    g.step();
    g.end_sequence(kC2m5SeqSs4);
    g.node("SS5", g.script.bishop());
    CHECK(passable(g.script.bishop()));
    g.end_sequence(kC2m5SeqSs5);
    g.seconds(15.1);
    for (int i = 0; i < 4; ++i) g.killed(g.script.warrior(i));
    g.seconds(10.1);
    g.seconds(10.1);
    g.seconds(35.1);
    g.end_sequence(kC2m5SeqSs6);
    CHECK(!passable(g.script.bishop()));
    select(g, {g.script.bishop(), g.team[1]});
    select(g, {g.team[1]});
    CHECK(!passable(g.team[1]));
    g.node("SS5", g.team[1]);
    CHECK(passable(g.team[1]));
    CHECK(passable(g.script.schmidt()));
}

TEST("mission: C2M5 Sieg: Labor, Selbstzerstörung, Freiwilliger, Rückholung") {
    Game g;
    prepare(g);
    to_lab(g);
    CHECK_EQ(g.script.state(), 5);
    CHECK(!g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    g.end_sequence(kC2m5SeqSs5);
    g.seconds(15.1);
    CHECK_EQ(g.count_line("Second wave bug attack start!"), 1);
    CHECK_EQ(g.host.units().find(g.script.warrior(3))->order.kind, game::units::OrderKind::Move);
    for (int i = 0; i < 4; ++i) g.killed(g.script.warrior(i));
    CHECK_EQ(g.script.state(), 6);
    CHECK_NEAR(g.script.countdown(), 60.0, 0.5);
    g.seconds(10.1);
    CHECK_EQ(g.count_line("Auto Destruction Fail"), 1);
    CHECK(g.script.countdown() < 0.0f);
    g.seconds(10.1);
    CHECK_EQ(g.host.dialogues.back(), 4);
    g.seconds(35.1);
    CHECK_EQ(g.start_count(kC2m5SeqSs6), 1);
    g.end_sequence(kC2m5SeqSs6);
    CHECK_EQ(g.script.state(), 7);
    CHECK(g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    // Der Leutnant taugt nicht als Freiwilliger.
    select(g, {g.script.bishop(), g.lt});
    CHECK_EQ(g.script.state(), 8);
    CHECK(g.host.units().selected().empty());
    select(g, {g.lt});
    CHECK_EQ(g.script.state(), 7);
    CHECK_EQ(g.host.dialogues.back(), 8);
    // Ein anderer Soldat wird bestätigt.
    g.host.units().clear_selection();
    select(g, {g.script.bishop(), g.team[1]});
    select(g, {g.team[1]});
    CHECK_EQ(g.script.state(), 9);
    CHECK_EQ(g.script.volunteer(), g.team[1]);
    CHECK_EQ(g.host.dialogues.back(), 5);
    g.node("SS5", g.team[1]);
    CHECK_EQ(g.script.state(), 10);
    CHECK(g.host.units().find(g.team[1])->has(game::units::UnitHidden));
    CHECK_EQ(g.zone_count(RetrievalAction::Activate, "RZone"), 1);
    g.end_sequence(kC2m5SeqSs6b);
    CHECK(!g.host.units().find(g.team[1])->alive());
    CHECK(g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    const UnitId enemy = g.add(0x1a, {50, 50, 0}, UnitKind::Bug);
    g.call_retrieval();
    g.end_sequence(kC2m5SeqRetIn);
    g.board_team();
    g.step();
    CHECK_EQ(g.script.state(), 0xc);
    CHECK(g.host.units().find(enemy) == nullptr);
    CHECK_EQ(g.host.music.back(), 8);
    g.seconds(21.5);
    CHECK(g.host.outcome == MissionOutcome::Running);
    g.seconds(0.6);
    CHECK(g.host.outcome == MissionOutcome::Won);
}

TEST("mission: C2M5 stirbt ein Terraner, während der Freiwillige geht, beginnt die Wahl neu") {
    Game g;
    prepare(g);
    to_volunteer(g);
    select(g, {g.script.bishop(), g.team[1]});
    select(g, {g.team[1]});
    REQUIRE(g.script.state() == 9);
    g.killed(g.team[2]);
    CHECK_EQ(g.script.state(), 7);
    CHECK_EQ(g.host.dialogues.back(), 9);
}

TEST("mission: C2M5 Niederlagen: Bishop tot (0x319), Trupp unter drei Mann (0x318)") {
    Game g;
    prepare(g);
    g.killed(g.script.bishop());
    g.step();
    CHECK(g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(g.host.status().result_line, 0x319);

    Game h;
    prepare(h);
    h.node("SS3", h.lt);
    h.step();
    REQUIRE(h.script.state() == 2);
    for (int i = 1; i < 6; ++i) h.killed(h.script.member(i));
    CHECK(h.host.outcome == MissionOutcome::Running);
    for (int i = 1; i < 4; ++i) h.killed(h.team[static_cast<size_t>(i)]);
    h.step();
    CHECK(h.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(h.host.status().result_line, 0x318);
}

TEST("mission: C2M5 Fabrik, Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    REQUIRE(make_c2m5() != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m5_dialogues(), c2m5_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m5Values& v = c2m5_values();
    for (int n = 0; n <= 10; ++n)
        if (loc->line(v.objective_base, n).empty()) test::fail(__FILE__, __LINE__, "Ziel " + std::to_string(n));
    CHECK(!loc->line(v.failure_squad).empty());
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    CHECK_EQ(exe.f32(0x570f70), v.bishop.x);
    CHECK_EQ(exe.f32(0x570f74), v.bishop.y);
    CHECK_EQ(exe.cstring(exe.u32(0x570f84)), std::string(v.warrior_nodes[0]));
    CHECK_EQ(exe.cstring(exe.u32(0x570f88)), std::string(v.warrior_nodes[1]));
    CHECK_EQ(exe.i32(0x596478 + 14 * 200), kScriptClassC2M5);
    CHECK_EQ(exe.i32(0x596478 + 14 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M5 Knoten im Wegnetz von c2m5") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m5");
    for (const char* n : {"SS2", "SS3", "SS4", "SS5", "SWB3", "SWB4", "RZone"})
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    for (const char* n : {"SS2", "SS3", "SS4", "SS5"}) {
        bool trigger = false;
        mesh.for_each_by_note(n, [&](nav::NodeIndex i) {
            trigger = trigger || (mesh.node(i).flags & 0x2000000u) != 0;
            return true;
        });
        if (!trigger) test::fail(__FILE__, __LINE__, n);
    }
    CHECK(mesh.find_id(c2m5_values().warrior_target) != nav::kNoIndex);
}
