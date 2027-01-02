// Tests des Missionsskripts C2M2 (mission/scripts/c2m2.h). Paket w9-skripte-c2.
#include "test_chapter_host.h"

#include "game_data/locale.h"
#include "mission/script_registry.h"
#include "mission/scripts/c2m2.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

using Game = Run<C2m2Script>;

constexpr TypeId kEngineer = 0x74;

// Strike-Team mit zwei Pionieren (Pflichtausrüstung des Levels) und einem Wanzenloch.
struct Setup {
    Game g;
    UnitId hole = kNoUnit;
    explicit Setup(int engineers = 2) {
        g.host.nodes = {{"REP1", {1, 1, 0}}, {"REP2", {2, 2, 0}},  {"REP3", {3, 3, 0}},      {"REP4", {4, 4, 0}},
                        {"REP5", {5, 5, 0}}, {"RZone", {9, 9, 0}}, {"OILW1", {100, 100, 5}}, {"OILW2", {120, 100, 5}}};
        // Pioniere vor Create anlegen: Create zählt sie.
        for (int i = 0; i < 3; ++i) {
            Unit u;
            u.side = Side::Human;
            u.type = i > 0 && i <= engineers ? kEngineer : 0x7a;
            u.flags = game::units::UnitStrikeTeam | (i == 0 ? game::units::UnitLeader : 0u);
            u.place({500, 500, 20}, 0);
            g.team.push_back(g.host.units().add(u));
        }
        g.lt = g.team.front();
        hole = g.add(0x22, {50, 50, 0});
        g.cursor = g.host.events().next_seq();
        g.script.create(g.host);
        g.collect();
    }
    void repair_all() {
        for (const std::string_view n : kC2m2RepairNodes) {
            g.node(n, g.team[1]);
            g.seconds(10.1);
        }
    }
};

}  // namespace

TEST("mission: C2M2 Create legt vier Ölarbeiter an und startet INIT und DropShip") {
    Setup s;
    CHECK_EQ(s.g.host.spawns.size(), 4u);
    CHECK_EQ(s.g.host.spawns[3].type, 0x72);
    CHECK_NEAR(s.g.host.spawns[3].position.x, 109.0f, 0.01);
    CHECK_EQ(s.g.script.engineers(), 2);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(s.g.start_count(kC2m2SeqDropShip), 1);
    CHECK_EQ(s.g.count_signal(kSignalC2m2Icon, -1000, 1), 5);
    CHECK_EQ(s.g.host.effects.size(), 6u);
    s.g.landed();
    CHECK(s.g.objective_shown(0x2de));
    CHECK_EQ(s.g.host.music.back(), c2m2_values().battle_music);
}

TEST("mission: C2M2 nur Pioniere reparieren, Brandzonen töten bis zur Reparatur") {
    Setup s;
    s.g.landed();
    s.g.node("REP1", s.g.team[0]);  // kein Pionier
    CHECK_EQ(s.g.count_signal(kSignalC2m2Repair), 0);
    s.g.node("FIRE3", s.g.team[0]);
    CHECK_EQ(s.g.count_signal(kSignalC2m2Burn), 1);
    s.g.node("REP4", s.g.team[1]);
    CHECK(s.g.host.units().find(s.g.team[1])->has(game::units::UnitScripted));
    CHECK(s.g.unit(s.g.team[1]).has(game::units::UnitPassable));
    s.g.seconds(10.1);
    CHECK(!s.g.host.units().find(s.g.team[1])->has(game::units::UnitScripted));
    CHECK(!s.g.unit(s.g.team[1]).has(game::units::UnitPassable));
    CHECK_EQ(s.g.script.derricks_left(), 4);
    CHECK_EQ(s.g.host.dialogues.back(), 1);
    s.g.node("FIRE3", s.g.team[0]);  // Turm REP4 liegt auf Platz 2
    CHECK_EQ(s.g.count_signal(kSignalC2m2Burn), 1);
    // 24 s nach dem Beginn an REP4 der Atomschlag, 7 s später der Blitz.
    s.g.seconds(14.0);
    CHECK_EQ(s.g.start_count(kC2m2SeqNuke), 1);
    s.g.seconds(7.1);
    CHECK_EQ(s.g.count_signal(kSignalC2m2Flash), 1);
    s.g.end_sequence(kC2m2SeqNuke);
    CHECK_EQ(s.g.host.dialogues.back(), 0);
}

TEST("mission: C2M2 Sieg: fünf Türme, Löcher zerstört, Rückholung") {
    Setup s;
    s.g.landed();
    s.g.host.with_locale = true;
    s.repair_all();
    CHECK_EQ(s.g.script.derricks_left(), 0);
    CHECK_EQ(s.g.script.objective_index(), 2);
    CHECK(s.g.objective_shown(0x2e0));
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "RZone"), 0);
    s.g.killed(s.hole);
    s.g.step(2);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "RZone"), 1);
    CHECK(s.g.objective_shown(0x2e1));
    s.g.call_retrieval();
    CHECK_EQ(s.g.script.objective_index(), 4);
    s.g.end_sequence(kC2m2SeqRetIn);
    s.g.board_team();
    s.g.step();
    CHECK_EQ(s.g.script.objective_index(), 5);
    CHECK_EQ(s.g.host.music.back(), 8);
    s.g.seconds(3.5);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
    s.g.seconds(1.0);
    CHECK(s.g.host.outcome == MissionOutcome::Won);
}

TEST("mission: C2M2 Ölarbeiter retten: Zaun, Boot, Rückholung erst danach") {
    Setup s;
    s.g.landed();
    for (int i = 0; i < 4; ++i) CHECK(s.g.unit(s.g.script.worker(i)).has(game::units::UnitPassable));
    s.g.node("OILW1", s.g.team[0]);
    for (int i = 0; i < 4; ++i) CHECK(!s.g.unit(s.g.script.worker(i)).has(game::units::UnitPassable));
    CHECK_EQ(s.g.count_signal(kSignalC2m2Laser), 1);
    CHECK_EQ(s.g.host.dialogues.back(), 6);
    CHECK(s.g.objective_shown(0x2df));
    CHECK_EQ(s.g.start_count(kC2m2SeqFarmerIn), 1);
    s.g.end_sequence(kC2m2SeqFarmerIn);
    CHECK_EQ(s.g.host.units().find(s.g.script.worker(0))->order.kind, game::units::OrderKind::Move);
    s.repair_all();
    s.g.killed(s.hole);
    s.g.step(3);
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "RZone"), 0);  // Arbeiter noch unterwegs
    CHECK_EQ(s.g.host.status().platoon_medals, 0u);
    for (int i = 0; i < 4; ++i) s.g.node("OILW2", s.g.script.worker(i));
    CHECK_EQ(s.g.script.workers_gone(), 4);
    CHECK_EQ(s.g.host.status().platoon_medals, kAwardPlatoonHero);
    CHECK_EQ(s.g.host.dialogues.back(), 7);
    CHECK_EQ(s.g.start_count(kC2m2SeqFarmerOut), 1);
    s.g.step();
    CHECK_EQ(s.g.zone_count(RetrievalAction::Activate, "RZone"), 1);
}

TEST("mission: C2M2 sterben die Arbeiter, fällt das Nebenziel weg") {
    Setup s;
    s.g.landed();
    s.g.node("OILW1", s.g.team[0]);
    for (int i = 0; i < 4; ++i) s.g.killed(s.g.script.worker(i));
    CHECK_EQ(s.g.host.dialogues.back(), 8);
    CHECK((s.g.script.bits() & kC2m2WorkersMoving) == 0);
}

TEST("mission: C2M2 die Pionierrolle als Ausrüstung zählt wie der Typ") {
    Setup s(0);
    s.g.landed();
    s.g.host.units().find(s.g.team[1])->weapons[1].type = kEngineer;
    s.g.node("REP1", s.g.team[1]);
    CHECK_EQ(s.g.count_signal(kSignalC2m2Repair), 1);
}

TEST("mission: C2M2 Niederlage: letzter Pionier tot (Locale 0x2e5)") {
    Setup s(1);
    s.g.landed();
    s.g.killed(s.g.team[1]);
    CHECK(s.g.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(s.g.host.status().result_line, 0x2e5);
}

TEST("mission: C2M2 nach der Reparatur zählen tote Pioniere nicht mehr") {
    Setup s(1);
    s.repair_all();
    s.g.killed(s.g.team[1]);
    s.g.seconds(6.0);
    CHECK(s.g.host.outcome == MissionOutcome::Running);
}

TEST("mission: C2M2 Fabrik, Tabellen, Sequenzen und Zieltexte gegen die Installation") {
    REQUIRE(make_c2m2() != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    check_tables(dir, c2m2_dialogues(), c2m2_sequences());
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C2m2Values& v = c2m2_values();
    for (int n = 0; n < 4; ++n) CHECK(!loc->line(v.objective_base, n).empty());
    CHECK(!loc->line(v.derricks_line).empty());
    CHECK(!loc->line(v.failure_engineers).empty());
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) return;
    for (size_t i = 0; i < kC2m2FireNodes.size(); ++i)
        CHECK_EQ(exe.cstring(exe.u32(0x571e6c + static_cast<uint32_t>(i) * 4)), std::string(kC2m2FireNodes[i]));
    for (size_t i = 0; i < v.fire_places.size(); ++i) {
        const uint32_t at = 0x571e80 + static_cast<uint32_t>(i) * 12;
        CHECK_EQ(exe.f32(at), v.fire_places[i].x);
        CHECK_EQ(exe.f32(at + 4), v.fire_places[i].y);
        CHECK_EQ(exe.f32(at + 8), v.fire_places[i].z);
    }
    CHECK_EQ(exe.i32(0x596478 + 11 * 200), kScriptClassC2M2);
    CHECK_EQ(exe.i32(0x596478 + 11 * 200 + 0x74), v.battle_music);
}

TEST("mission: C2M2 Knoten im Wegnetz von c2m2") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = load_mesh(dir, "c2m2");
    for (const char* n : {"REP1", "REP2", "REP3", "REP4", "REP5", "OILW1", "OILW2", "FEN", "InFEN", "RZone", "FIRE1",
                          "FIRE2", "FIRE3", "FIRE4", "FIRE5"}) {
        if (mesh.find_by_note(n) == nav::kNoIndex) test::fail(__FILE__, __LINE__, n);
    }
    // Je Notiz mindestens ein Knoten mit Auslöser (Bit 25); "fen" gibt es auch ohne (Knoten 721).
    for (const char* n : {"REP1", "REP2", "REP3", "REP4", "REP5", "OILW1", "OILW2", "FEN"}) {
        bool trigger = false;
        mesh.for_each_by_note(n, [&](nav::NodeIndex i) {
            trigger = trigger || (mesh.node(i).flags & 0x2000000u) != 0;
            return true;
        });
        if (!trigger) test::fail(__FILE__, __LINE__, n);
    }
}
