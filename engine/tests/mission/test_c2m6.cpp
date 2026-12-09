// Tests des Missionsskripts C2M6 (mission/scripts/c2m6.h). Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m6.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m6Script>;

constexpr TypeId kPlasma = 0x15;

struct Setup {
    Game g;
    std::vector<UnitId> plasma;
    Setup() {
        g.host.nodes = {
            {"SS2", {100, 100, 20}}, {"SS4", {200, 100, 20}}, {"SS5", {1018, 1043, 26}}, {"RZone", {9, 9, 0}}};
        for (int i = 0; i < 3; ++i)
            plasma.push_back(g.add(kPlasma, {800.0f + static_cast<float>(i), 0, 0}, UnitKind::Bug));
        g.begin();
    }
    void to_plasma() {
        g.landed();
        g.seconds(16.1);
        g.dialogue_done(0);
        g.seconds(2.1);
        g.dialogue_done(1);
    }
    void to_crash() {
        to_plasma();
        for (const UnitId p : plasma) g.killed(p);
        g.dialogue_done(2);
    }
    void to_chaplin() {
        to_crash();
        g.node("SS4", g.team[1]);
        g.end_sequence(kC2m6SeqSs4);
        g.dialogue_done(3);
        g.seconds(5.1);
        g.seconds(9.6);
        g.seconds(9.1);
        g.seconds(3.1);
        g.dialogue_done(4);
    }
    void meet() {
        const vec3 ss5 = g.host.nodes["SS5"];
        g.host.units().find(g.script.bishop())->position = ss5;
        g.host.units().find(g.script.kursov())->position = {ss5.x + 5, ss5.y, ss5.z};
        g.step();
    }
};

}  // namespace

TEST("mission: C2M6 Create: Bishop, Chaplin, Kursov, Plasma-Bugs gezählt, Transporter-Sequenz") {
    Setup s;
    CHECK_EQ(s.g.host.spawns.size(), 3u);
    CHECK_EQ(s.g.host.spawns[1].type, 0xd3);
    CHECK_EQ(s.g.script.plasma_left(), 3);
    CHECK_EQ(s.g.start_count(kC2m6SeqTransports), 1);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(s.g.count_line("C2M6: Create"), 1);
    s.g.step();
    CHECK_EQ(s.g.script.state(), 1);
    CHECK_EQ(s.g.start_count(kC2m6SeqDropShip), 1);
    CHECK(s.g.objective_shown(0x31c));
    s.g.landed();
    CHECK(s.g.host.units().find(s.g.script.bishop())->has(game::units::UnitStrikeTeam));
    CHECK(!s.g.host.units().find(s.g.script.chaplin())->has(game::units::UnitStrikeTeam));
}

TEST("mission: C2M6 meldet das Wecken der Verwundeten (0x927, UnitAwake von mission::WakeSystem)") {
    Setup s;
    s.g.push(EventKind::UnitAwake, s.g.trooper);
    CHECK_EQ(s.g.count_signal(kSignalC2m6Awake), 1);
    CHECK_EQ(s.g.signals.back().unit, s.g.trooper);
    CHECK_EQ(s.g.count_line("C2M6: Terran awake UnitID=" + std::to_string(s.g.trooper)), 1);
}

TEST("mission: C2M6 Sieg: Plasma-Bugs, Absturzstelle, Vulkan, Chaplin, Rückholung") {
    Setup s;
    s.g.host.with_locale = true;
    s.to_plasma();
    CHECK_EQ(s.g.script.state(), 2);
    CHECK_EQ(s.g.host.status().objective_text, std::string("L797 (3 L803)"));
    s.g.killed(s.plasma[0]);
    CHECK_EQ(s.g.host.status().objective_text, std::string("L797 (2 L803)"));
    s.g.killed(s.plasma[1]);
    s.g.killed(s.plasma[2]);
    CHECK_EQ(s.g.host.dialogues.back(), 2);
    s.g.dialogue_done(2);
    CHECK_EQ(s.g.script.state(), 3);
    CHECK_EQ(s.g.count_signal(kSignalC2m6Icon, 0, 1), 1);
    CHECK_EQ(s.g.count_signal(kSignalC2m6Transports), 1);
    s.g.node("SS4", s.g.script.kursov());  // Kursov selbst zählt nicht
    CHECK_EQ(s.g.start_count(kC2m6SeqSs4), 0);
    s.g.node("SS4", s.g.team[1]);
    CHECK_EQ(s.g.started(kC2m6SeqSs4)->unit, s.g.team[1]);
    s.g.end_sequence(kC2m6SeqSs4);
    CHECK(s.g.host.units().find(s.g.script.kursov())->has(game::units::UnitStrikeTeam));
    s.g.dialogue_done(3);
    s.g.seconds(5.1);
    CHECK_EQ(s.g.count_line("C2M6: Begin volcano erruption"), 1);
    s.g.seconds(9.6);
    s.g.seconds(9.1);
    CHECK(s.g.script.bit(kC2m6VolcanoOver));
    s.g.seconds(3.1);
    CHECK_EQ(s.g.host.dialogues.back(), 4);
    s.g.dialogue_done(4);
    CHECK_EQ(s.g.script.state(), 4);
    s.g.step(3);
    CHECK(!s.g.script.bit(kC2m6Chaplin));
    s.meet();
    CHECK(s.g.script.bit(kC2m6Chaplin));
    CHECK_EQ(s.g.host.dialogues.back(), 5);
    s.g.seconds(7.1);
    CHECK_EQ(s.g.host.units().find(s.g.script.chaplin())->order.kind, game::units::OrderKind::Move);
    s.g.dialogue_done(5);
    CHECK_EQ(s.g.script.state(), 6);
    CHECK(s.g.host.units().find(s.g.script.chaplin())->has(game::units::UnitStrikeTeam));
    CHECK(s.g.objective_shown(0x321));
    s.g.call_retrieval();
    CHECK_EQ(s.g.count_line("C2M6:   SGF_C2M6_CLEARED_FOR_RETRIEVAL set."), 1);
    s.g.end_sequence(kC2m6SeqRetIn);
    s.g.board_team();
    s.g.step();
    CHECK_EQ(s.g.start_count(kC2m6SeqRetOut), 1);
    s.g.seconds(6.5);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    s.g.seconds(0.6);
    CHECK(s.g.host.outcome == MissionOutcome::Won);
    CHECK_EQ(s.g.count_line("C2M6: Mission completed"), 1);
}

TEST("mission: C2M6 Soldat an SS2 verkürzt die Wartezeit bis Dialog 1") {
    Setup s;
    s.g.step();
    s.g.node("SS2", s.g.lt);
    s.g.seconds(16.1);
    s.g.dialogue_done(0);
    CHECK_EQ(s.g.host.dialogues.size(), 1u);  // 2 s Dialogsperre
    s.g.seconds(2.1);
    CHECK_EQ(s.g.host.dialogues.back(), 1);
}

TEST("mission: C2M6 Niederlage: Bishop, Chaplin oder Kursov tot") {
    const struct {
        int who;
        int line;
    } cases[] = {{0, 0x324}, {1, 0x326}, {2, 0x325}};
    for (const auto& c : cases) {
        Setup s;
        s.g.step();
        const UnitId id = c.who == 0 ? s.g.script.bishop() : (c.who == 1 ? s.g.script.chaplin() : s.g.script.kursov());
        s.g.killed(id);
        CHECK(s.g.host.outcome == MissionOutcome::Lost);
        CHECK_EQ(s.g.host.status().result_line, c.line);
    }
}

TEST("mission: C2M6 Fabrik, Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    REQUIRE(make_c2m6() != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m6_dialogues(), c2m6_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m6Values& v = c2m6_values();
    for (const int n : {1, 2, 3, 4, 6}) CHECK(!loc->line(v.objective_base, n).empty());
    for (const int line : {v.plasma_line, v.failure_bishop, v.failure_kursov, v.failure_chaplin})
        CHECK(!loc->line(line).empty());
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    CHECK_EQ(exe.f32(0x56f330), v.chaplin.x);
    CHECK_EQ(exe.f32(0x56f350), v.kursov.x);
    for (int i = 0; i < 3; ++i)
        CHECK_EQ(exe.f32(0x56f390u + static_cast<uint32_t>(i) * 16), v.meet[static_cast<size_t>(i)].x);
    CHECK_EQ(exe.i32(0x596478 + 15 * 200), kScriptClassC2M6);
    CHECK_EQ(exe.i32(0x596478 + 15 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M6 Knoten im Wegnetz von c2m6") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m6");
    for (const char* n : {"SS2", "SS4", "SS5", "RZone", "br_03"})
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    for (const char* n : {"SS2", "SS4"}) {
        bool trigger = false;
        mesh.for_each_by_note(n, [&](nav::NodeIndex i) {
            trigger = trigger || (mesh.node(i).flags & 0x2000000u) != 0;
            return true;
        });
        if (!trigger) test::fail(__FILE__, __LINE__, n);
    }
}
