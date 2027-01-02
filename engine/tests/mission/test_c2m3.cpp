// Tests des Missionsskripts C2M3 (mission/scripts/c2m3.h). Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include <algorithm>

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m3.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m3Script>;

void prepare(Game& g) {
    g.host.nodes = {{"SS1b", {10, 10, 0}}, {"SS2", {20, 10, 0}},  {"SS3", {30, 10, 0}},  {"SS4", {40, 10, 0}},
                    {"SS4A", {41, 10, 0}}, {"SS4B", {42, 10, 0}}, {"SS5", {50, 10, 0}},  {"SS6", {60, 10, 0}},
                    {"SS7", {70, 10, 0}},  {"SS7A", {71, 10, 0}}, {"SS7C", {72, 10, 0}}, {"RZone", {9, 9, 0}}};
    g.begin(4);
    g.landed();
    g.end_sequence(kC2m3SeqDropShip);
}

// Bis Zustand 6: SS2, SS3, SS4 mit dem Soldaten 1, Tor A, "D", 9 s.
void to_power(Game& g) {
    g.node("SS2", g.lt);
    g.node("SS3", g.lt);
    g.node("SS4", g.team[1]);
    g.seconds(kC2DoorSeconds);
    g.node("D", g.team[1]);
    g.seconds(kC2DoorSeconds);
    g.seconds(9.1);
}

// Bis Zustand 9: SS5 mit Soldat 2, SS6, Bishop durch Tor B.
void to_hold(Game& g) {
    to_power(g);
    g.seconds(kC2DoorSeconds);
    g.node("SS4B", g.team[1]);
    g.node("SS5", g.team[2]);
    g.node("SS6", g.team[2]);
    g.node("SS7", g.script.bishop());
    g.seconds(kC2DoorSeconds);
    g.node("SS7B", g.script.bishop());
}

}  // namespace

TEST("mission: C2M3 Create: Bishop im Trupp, Zone, Landung und DropShip führen zu Ziel SS2") {
    Game g;
    prepare(g);
    CHECK_EQ(g.host.spawns.size(), 1u);
    CHECK_EQ(g.host.spawns[0].type, 0x80);
    const Unit* b = g.host.units().find(g.script.bishop());
    REQUIRE(b != nullptr);
    CHECK(b->has(game::units::UnitStrikeTeam));
    CHECK_NEAR(b->position.x, 503.0f, 0.1);  // neben dem Leutnant
    CHECK_EQ(g.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(g.script.state(), 2);
    CHECK(g.objective_shown(0x2e9));
    CHECK_EQ(g.host.dialogues.back(), 0);
    g.dialogue_done(0);
    CHECK_EQ(g.host.music.back(), c2m3_values().battle_music);
    g.node("SS1c", g.lt);  // erst nach SS1b
    CHECK_EQ(g.host.dialogues.size(), 1u);
    g.node("SS1b", g.lt);
    g.node("SS1c", g.lt);
    CHECK_EQ(g.host.dialogues.size(), 3u);
}

TEST("mission: C2M3 Sieg: Strom, Schild, Bishop in die Basis, Verteidigen, Rückholung") {
    Game g;
    prepare(g);
    g.node("SS2", g.lt);
    CHECK(g.objective_shown(0x2ea));
    g.node("SS3", g.lt);
    CHECK(g.objective_shown(0x2eb));
    g.node("SS4", g.team[1]);
    CHECK_EQ(g.script.state(), 5);
    CHECK(g.host.units().find(g.team[1])->has(game::units::UnitScripted));
    g.seconds(kC2DoorSeconds);
    CHECK_NEAR(g.host.units().find(g.team[1])->order.point.x, 41.0f, 0.1);  // SS4A
    g.node("D", g.team[1]);
    g.seconds(kC2DoorSeconds);
    g.seconds(9.1);
    CHECK_EQ(g.script.state(), 6);
    CHECK(g.objective_shown(0x2ed));
    CHECK(!g.host.units().find(g.team[1])->has(game::units::UnitScripted));
    g.seconds(kC2DoorSeconds);
    g.node("SS4B", g.team[1]);
    g.node("SS5", g.script.bishop());  // Bishop zählt nicht
    CHECK_EQ(g.script.state(), 6);
    g.node("SS5", g.team[2]);
    CHECK_EQ(g.script.state(), 7);
    CHECK_EQ(g.started(kC2m3SeqSs5)->unit, g.team[2]);
    g.node("SS6", g.team[3]);
    CHECK_EQ(g.script.state(), 8);
    CHECK_EQ(g.count_signal(kSignalC2m3Shield), 1);
    g.node("SS7", g.script.bishop());
    CHECK(!g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    g.seconds(kC2DoorSeconds);
    CHECK_NEAR(g.host.units().find(g.script.bishop())->order.point.y, 483.5f, 0.1);
    g.node("SS7B", g.script.bishop());
    CHECK_EQ(g.script.state(), 9);
    CHECK_EQ(g.count_hole(2, 0x344), 1);
    g.seconds(111.0);
    CHECK_EQ(g.host.dialogues.back(), 10);
    CHECK_EQ(g.zone_count(RetrievalAction::Activate, "RZone"), 0);
    g.seconds(10.0);
    CHECK_EQ(g.script.state(), 10);
    CHECK(g.objective_shown(0x2f7));
    CHECK_EQ(g.zone_count(RetrievalAction::Activate, "RZone"), 1);
    g.node("SS7A", g.script.bishop());
    g.seconds(kC2DoorSeconds);
    g.node("SS7C", g.script.bishop());
    CHECK(g.host.units().find(g.script.bishop())->has(game::units::UnitStrikeTeam));
    g.call_retrieval();
    g.end_sequence(kC2m3SeqRetIn);
    g.board_team();
    g.step();
    CHECK_EQ(g.script.state(), 0xd);
    CHECK_EQ(g.host.music.back(), 8);
    g.end_sequence(kC2m3SeqRetOut);
    CHECK(g.host.outcome == MissionOutcome::Won);
}

TEST("mission: C2M3 Bishop alone is passable from SS7 until SS7C (flag 0x400000)") {
    Game g;
    prepare(g);
    CHECK(!g.unit(g.script.bishop()).has(game::units::UnitPassable));
    to_hold(g);
    CHECK(g.unit(g.script.bishop()).has(game::units::UnitPassable));
    CHECK(!g.unit(g.team[1]).has(game::units::UnitPassable));  // the soldier at SS4 keeps the flag
    g.seconds(121.0);
    g.node("SS7A", g.script.bishop());
    g.seconds(kC2DoorSeconds);
    g.node("SS7C", g.script.bishop());
    CHECK(!g.unit(g.script.bishop()).has(game::units::UnitPassable));
}

TEST("mission: C2M3 stirbt der Soldat an SS5, geht es zurück nach Zustand 6") {
    Game g;
    prepare(g);
    to_power(g);
    g.seconds(kC2DoorSeconds);
    g.node("SS5", g.team[2]);
    g.killed(g.team[2]);
    CHECK_EQ(g.script.state(), 6);
    CHECK_EQ(g.host.dialogues.back(), 9);
    g.node("SS5", g.team[3]);
    CHECK_EQ(g.script.state(), 7);
}

TEST("mission: C2M3 zweite Uhr: Sprengung in fünf Stufen ohne Niederlage") {
    Game g;
    prepare(g);
    to_hold(g);
    REQUIRE(g.script.state() == 9);
    g.seconds(120.1);
    g.seconds(120.1);
    g.seconds(16.0);
    CHECK_EQ(g.count_signal(kSignalC2m3Nuke), 5);
    CHECK(g.host.outcome == MissionOutcome::Running);
}

TEST("mission: C2M3 Niederlage: Bishop tot (Locale 0x319)") {
    Game g;
    prepare(g);
    g.killed(g.script.bishop());
    CHECK(g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(g.host.status().result_line, 0x319);
}

TEST("mission: C2M3 Fabrik, Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    REQUIRE(make_c2m3() != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m3_dialogues(), c2m3_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m3Values& v = c2m3_values();
    for (const int line : {v.objective_ss2, v.objective_ss3, v.objective_ss4, v.objective_ss5, v.objective_ss6,
                           v.objective_ss7, v.objective_hold, v.objective_retrieval, v.failure_bishop})
        CHECK(!loc->line(line).empty());
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    CHECK_EQ(exe.cstring(0x570a10), std::string("DGATE1"));
    CHECK_EQ(exe.cstring(0x570b10), std::string("DGATE2"));
    CHECK_EQ(exe.i32(0x596478 + 12 * 200), kScriptClassC2M3);
    CHECK_EQ(exe.i32(0x596478 + 12 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M3 Knoten im Wegnetz von c2m3 mit Auslösern") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m3");
    for (const char* n : {"RZone", "DGATE1", "DGATE2"})
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    for (const char* n :
         {"SS1b", "SS1c", "SS2", "SS3", "SS4", "SS4A", "SS4B", "D", "SS5", "SS6", "SS7", "SS7A", "SS7B", "SS7C"}) {
        bool trigger = false;
        mesh.for_each_by_note(n, [&](nav::NodeIndex i) {
            trigger = trigger || (mesh.node(i).flags & 0x2000000u) != 0;
            return true;
        });
        // SS4A ist nur Ziel des Soldaten (0x266), kein Auslöser.
        if (!trigger && std::string_view(n) != "SS4A") test::fail(__FILE__, __LINE__, n);
    }
}

TEST("mission: C2M3 Tor A und B sperren die Kante zu \"D\" im Wegnetz von c2m3, bis das Öffnen fertig ist") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m3");
    Game g;
    g.host.mesh = &mesh;
    prepare(g);
    // Kanten der Tore: SS4 und SS7 mit ihrem Nachbarn "D" (door_d_dispatch_20_504610 und _18_504680).
    const auto door_links = [&](const char* node) {
        std::vector<nav::LinkIndex> out;
        const nav::NodeIndex n = mesh.find_by_note(node);
        if (n == nav::kNoIndex) return out;
        for (const nav::LinkIndex l : mesh.node(n).links)
            if (mesh.node(mesh.link(l).other(n)).note == "D") out.push_back(l);
        return out;
    };
    const auto blocked_count = [&](const std::vector<nav::LinkIndex>& ls) {
        return std::count_if(ls.begin(), ls.end(), [&](nav::LinkIndex l) { return mesh.link(l).blocked(); });
    };
    const auto all_blocked = [&](const std::vector<nav::LinkIndex>& ls) {
        return !ls.empty() && blocked_count(ls) == static_cast<std::ptrdiff_t>(ls.size());
    };
    const auto all_free = [&](const std::vector<nav::LinkIndex>& ls) { return !ls.empty() && blocked_count(ls) == 0; };
    const std::vector<nav::LinkIndex> a = door_links("SS4");
    const std::vector<nav::LinkIndex> b = door_links("SS7");
    REQUIRE(!a.empty());
    REQUIRE(!b.empty());
    CHECK(all_blocked(a));  // beide Tore starten zu
    CHECK(all_blocked(b));
    g.node("SS2", g.lt);
    g.node("SS3", g.lt);
    g.node("SS4", g.team[1]);  // Tor A fährt auf, die Kante bleibt zu bis 0x921
    CHECK(all_blocked(a));
    g.seconds(kC2DoorSeconds);
    CHECK(all_free(a));
    CHECK(all_blocked(b));   // Tor B bleibt davon unberührt
    g.node("D", g.team[1]);  // Schließen sperrt sofort
    CHECK(all_blocked(a));
}
