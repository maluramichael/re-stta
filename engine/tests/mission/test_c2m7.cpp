// Tests des Missionsskripts C2M7 (mission/scripts/c2m7.h). Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m7.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m7Script>;

constexpr TypeId kZombie = 0x87;

struct Setup {
    Game g;
    std::vector<UnitId> zombies;

    Setup() {
        g.host.nodes = {{"SS3", {100, 100, 8}},    {"SS4", {200, 100, 8}},  {"SS7", {1200, 300, 8}},
                        {"Pen1", {300, 300, 8}},   {"Pen2", {320, 300, 8}}, {"Drop", {360, 360, 8}},
                        {"Fight", {1100, 200, 8}}, {"RZone", {9, 9, 0}},    {"bNode", {812, 96, 8}}};
        for (int i = 0; i < 3; ++i)
            zombies.push_back(g.add(kZombie, {700.0f + static_cast<float>(i), 0, 0}, UnitKind::Soldier));
        g.host.units().find(zombies[0])->label = "Rippon";
        g.begin();
    }
    Unit& unit(UnitId id) { return *g.host.units().find(id); }
    void to_zombies_dead() {
        g.landed();
        g.end_sequence(kC2m7SeqDropShip);
        g.seconds(8.1);
        for (const UnitId z : zombies) g.killed(z);
    }
    void to_pens() {
        to_zombies_dead();
        g.node("SS3", g.team[1]);
        g.seconds(25.1);
    }
    void to_fleeing() {
        to_pens();
        g.node("SS4", g.team[1]);
    }
    void to_fight() {
        to_fleeing();
        g.node("fight", g.script.bishop());
    }
};

}  // namespace

TEST("mission: C2M7 Create: Zombies gezählt, Bishop, Brücke, Bomber, Forscher") {
    Setup s;
    CHECK_EQ(s.g.script.zombies_left(), 3);
    CHECK_EQ(s.g.host.spawns.size(), 12u);
    CHECK_EQ(s.g.host.spawns[0].type, 0x80);
    CHECK_EQ(s.g.host.spawns[6].type, 0x44);
    CHECK(s.g.objective_shown(0x328));
    CHECK_EQ(s.g.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK(s.unit(s.g.script.bishop()).has(game::units::UnitHidden));
    s.g.landed();
    CHECK(s.unit(s.g.script.bishop()).has(game::units::UnitStrikeTeam));
    CHECK(!s.unit(s.g.script.bishop()).has(game::units::UnitHidden));
    CHECK_EQ(s.g.host.dialogues.back(), 0);
}

TEST("mission: C2M7 Sieg: Zombies, Forscher, Holland und Gehirn, Rückholung") {
    Setup s;
    s.to_zombies_dead();
    CHECK_EQ(s.g.script.state(), 7);
    CHECK(s.g.objective_shown(0x329));
    CHECK_EQ(s.g.host.dialogues.back(), 1);
    s.g.seconds(65.1);
    CHECK_EQ(s.g.count_hole(2, 0x344), 1);  // alle Löcher mit Datei-id 2
    s.g.node("SS3", s.g.team[1]);
    CHECK_EQ(s.g.script.state(), 8);
    s.g.seconds(25.1);
    CHECK_EQ(s.g.script.state(), 9);
    CHECK(s.g.objective_shown(0x32a));
    s.g.node("SCI", s.g.team[1]);
    s.g.seconds(25.1);
    CHECK_EQ(s.g.script.state(), 5);
    s.g.end_sequence(kC2m7SeqBoatIn);
    CHECK_EQ(s.unit(s.g.script.scientist(0)).order.kind, game::units::OrderKind::Move);
    for (int i = 0; i < 5; ++i) s.g.node("DROP", s.g.script.scientist(i));
    CHECK(s.g.script.bit(kC2m7ScientistsGone));
    CHECK_EQ(s.g.start_count(kC2m7SeqBoatOut), 1);
    CHECK_EQ(s.g.host.status().platoon_medals, kAwardPlatoonHero);
    s.g.node("SS4", s.g.team[1]);
    CHECK(s.g.objective_shown(0x32b));
    CHECK_EQ(s.g.start_count(kC2m7SeqDs10In), 1);
    s.g.node("fight", s.g.team[1]);  // nur Bishop löst den Kampf aus
    CHECK_EQ(s.g.script.holland(), kNoUnit);
    s.g.node("fight", s.g.script.bishop());
    CHECK(s.g.script.holland() != kNoUnit);
    CHECK_EQ(s.g.started(kC2m7SeqSs8)->unit, s.g.script.holland());
    s.g.step();
    CHECK_EQ(s.g.host.dialogues.back(), 5);
    s.g.end_sequence(kC2m7SeqSs8);
    s.g.seconds(25.1);
    CHECK(s.g.script.bit(kC2m7Possessed));
    CHECK(s.unit(s.g.script.bishop()).has(game::units::UnitNoSelect));
    s.g.killed(s.g.script.holland());
    CHECK_EQ(s.g.start_count(kC2m7SeqDs10Out), 0);
    s.g.killed(s.g.script.brain());
    CHECK_EQ(s.g.start_count(kC2m7SeqDs10Out), 1);
    s.g.seconds(10.1);
    CHECK(!s.unit(s.g.script.bishop()).has(game::units::UnitNoSelect));
    CHECK_EQ(s.g.script.state(), 0x14);
    s.g.end_sequence(kC2m7SeqDs10Out);
    s.g.call_retrieval();
    s.g.end_sequence(kC2m7SeqRetIn);
    s.g.board_team();
    s.g.step();
    CHECK_EQ(s.g.start_count(kC2m7SeqRetOut), 1);
    s.g.seconds(9.5);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    s.g.seconds(0.6);
    CHECK(s.g.host.outcome == MissionOutcome::Won);
}

TEST("mission: C2M7 the scientists are passable while they wait for the boat (flag 0x400000)") {
    Setup s;
    const auto passable = [&] {
        int n = 0;
        for (int i = 0; i < 5; ++i)
            if (s.unit(s.g.script.scientist(i)).has(game::units::UnitPassable)) ++n;
        return n;
    };
    s.to_pens();
    CHECK_EQ(passable(), 0);
    s.g.node("SCI", s.g.team[1]);
    s.g.seconds(25.1);
    CHECK_EQ(passable(), 5);
    s.g.end_sequence(kC2m7SeqBoatIn);
    CHECK_EQ(passable(), 0);
}

TEST("mission: C2M7 ohne Kampf erreicht Holland nach 420 s das Flugfeld") {
    Setup s;
    s.to_fleeing();
    s.unit(s.g.script.bishop()).position = {0, 0, 0};
    s.g.seconds(420.1);
    CHECK_EQ(s.g.start_count(kC2m7SeqSs7), 1);
    s.g.end_sequence(kC2m7SeqSs7);
    CHECK_EQ(s.g.script.state(), 0x14);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "RZone"), 1);
    // Nach Hollands Tod ist Bishops Tod keine Niederlage mehr.
    s.g.killed(s.g.script.bishop());
    s.g.seconds(6.0);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
}

TEST("mission: C2M7 Bishop nahe an Fight löst den Kampf auch ohne Knoten aus") {
    Setup s;
    s.to_fleeing();
    s.unit(s.g.script.bishop()).position = {1100, 250, 8};
    s.g.step();
    CHECK(s.g.script.holland() != kNoUnit);
}

TEST("mission: C2M7 Niederlage: Bishop tot (0x319) nach 5 s; sterben die Forscher, geht es weiter") {
    Setup s;
    s.to_pens();
    for (int i = 0; i < 5; ++i) s.g.killed(s.g.script.scientist(i));
    CHECK(s.g.script.bit(kC2m7ScientistsGone));
    CHECK_EQ(s.g.host.dialogues.back(), 9);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    CHECK_EQ(s.g.host.status().platoon_medals, 0u);  // no scientist saved
    s.g.killed(s.g.script.bishop());
    s.g.seconds(4.5);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    s.g.seconds(0.6);
    CHECK(s.g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(s.g.host.status().result_line, 0x319);
}

TEST("mission: C2M7 ein toter Cherry-Bomber sprengt die Brücke, einmal") {
    Setup s;
    s.g.landed();
    s.g.killed(s.g.script.bomber(2));
    s.g.node("SS5", s.g.team[1]);
    CHECK_EQ(s.g.count_signal(kSignalC2m7Bridge), 1);
}

TEST("mission: C2M7 Fabrik, Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    REQUIRE(make_c2m7() != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m7_dialogues(), c2m7_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m7Values& v = c2m7_values();
    for (const int line :
         {v.objective_holland, v.objective_zombies, v.objective_scientists, v.objective_airstrip, v.failure_bishop})
        CHECK(!loc->line(line).empty());
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    CHECK_EQ(exe.i32(0x596478 + 16 * 200), kScriptClassC2M7);
    CHECK_EQ(exe.i32(0x596478 + 16 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M7 Knoten im Wegnetz von c2m7") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m7");
    for (const char* n : {"SCI", "SS3", "SS4", "SS5", "SS6", "SS7", "Fight", "Drop", "Pen1", "Pen2", "RZone"})
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    for (const char* n : {"SCI", "SS3", "SS4", "Fight", "Drop"}) {
        bool trigger = false;
        mesh.for_each_by_note(n, [&](nav::NodeIndex i) {
            trigger = trigger || (mesh.node(i).flags & 0x2000000u) != 0;
            return true;
        });
        if (!trigger) test::fail(__FILE__, __LINE__, n);
    }
}
