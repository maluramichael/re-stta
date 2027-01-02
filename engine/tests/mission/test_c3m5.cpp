// Tests des Missionsskripts C3M5 (mission/scripts/c3m5.h): Sieg und Niederlagen nur mit Ereignissen, die Spieler und
// Systeme erzeugen; mit RESTTA_DATA Tabellen gegen die Exe, Sequenzen und Knoten. Paket w9-skripte-c3.
#include "test_c3_names.h"

#include "mission/bughole_file.h"
#include "mission/scripts/c3m5.h"
#include "mission/scripts/scripts.h"

namespace {

struct Run : chaptertest::Run<C3m5Script> {
    UnitId consort_unit = kNoUnit, plasma = kNoUnit, lair = kNoUnit;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"RZone", {150, 1100, 80}}, {"RDoor", {150, 1090, 80}}, {"SS5", {400, 900, 60}}};
        make_team({150, 1200, 80}, 2);
        place_bugs();
        create();
        step();
    }
    void place_bugs() {
        const C3m5Values& v = c3m5_values();
        consort_unit = add(v.consort_type, {500, 700, 50}, UnitKind::Bug, Side::Computer);
        unit(consort_unit).label = "LEADER";
        plasma = add(v.plasma_type, {900, 900, 50}, UnitKind::Bug, Side::Computer);
        lair = add(34, {700, 500, 40}, UnitKind::Structure, Side::Computer);
        unit(lair).label = std::string(kC3m5Lair);
    }
    void dialogue(int n) {
        REQUIRE(!host.dialogues.empty());
        CHECK_EQ(host.dialogues.back(), n);
        dialogue_done(n);
    }
    // Intro, SS1, Consort am Bau, Cheng in der Nähe: SS6.
    void to_ss6() {
        end_sequence(kC3m5SeqIntro);
        dialogue(kC3m5Ss1);
        unit(consort_unit).position = unit(lair).position;  // Bewegung der Engine
        step();
        REQUIRE((script.events() & kC3m5AtLair) != 0);
        unit(script.cheng()).position = {unit(lair).position.x - 100, unit(lair).position.y, unit(lair).position.z};
        step();
        dialogue(kC3m5Ss6);
    }
};

}  // namespace

TEST("mission: C3M5 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m5();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M5"));
    Run r;
    CHECK_EQ(r.count_line("C3M5: Create"), 1);
    CHECK_EQ(r.script.consort(), r.consort_unit);
    CHECK_EQ(r.script.lair(), r.lair);
    CHECK_EQ(r.script.plasma_left(), 1);
    CHECK(r.unit(r.consort_unit).has(game::units::UnitScripted));
    CHECK(!r.unit(r.consort_unit).has(game::units::UnitPassable));
    CHECK(!r.unit(r.script.cheng()).has(game::units::UnitAsleep));  // 0x915 im ersten Bild
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(r.host.objectives.back(), 0x361);
    REQUIRE(r.running(kC3m5SeqIntro));
}

TEST("mission: C3M5 retry makes the living leader passable for ten seconds") {
    Run r;
    r.script.resurrect(r.host);
    r.seconds(9.9);
    CHECK(r.unit(r.consort_unit).has(game::units::UnitPassable));
    r.seconds(0.2);
    CHECK(!r.unit(r.consort_unit).has(game::units::UnitPassable));
}

TEST("mission: C3M5 Sieg: Consort zum Bau, Angriff, Consort tot, Rückholung") {
    Run r;
    r.end_sequence(kC3m5SeqIntro);
    r.dialogue(kC3m5Ss1);
    CHECK(r.unit(r.consort_unit).order.kind == game::units::OrderKind::Move);
    CHECK_EQ(r.host.objectives.back(), 0x362);
    r.node("SS5", r.script.cheng());
    r.dialogue(kC3m5Ss5);
    r.seconds(75.5);
    r.dialogue(kC3m5Ss2);
    r.seconds(120.5);
    r.dialogue(kC3m5Ss3);
    r.seconds(60.5);
    r.dialogue(kC3m5Ss4);
    r.seconds(26);
    CHECK_EQ(r.count_line("C3M5: Start Nova strike"), 1);
    CHECK_EQ(r.count_line("C3M5: End stampede."), 1);
    r.killed(r.plasma);
    CHECK_EQ(r.count_signal(kSignalC3m5Air, 1), 1);
    r.unit(r.consort_unit).position = r.unit(r.lair).position;
    r.step();
    CHECK_EQ(r.count_signal(kSignalC3m5Lair), 1);
    r.unit(r.script.cheng()).position = r.unit(r.lair).position;
    r.step();
    r.dialogue(kC3m5Ss6);
    CHECK_EQ(r.host.objectives.back(), c3m5_values().lair_line);
    r.seconds(3.5);
    CHECK_EQ(r.count_line("C3M5: Consort attack"), 1);
    CHECK(!r.unit(r.consort_unit).has(game::units::UnitScripted));
    CHECK(!r.unit(r.consort_unit).has(game::units::UnitPassable));
    r.killed(r.consort_unit);
    r.seconds(5.5);
    r.dialogue(kC3m5Ss7);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, "RZone"), 1);
    r.seconds(1);
    r.push(EventKind::RetrievalCalled, r.lt);
    REQUIRE(r.running(kC3m5SeqRetIn));
    r.end_sequence(kC3m5SeqRetIn);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, "RZone"), 1);
    r.retrieve_team();
    r.step();
    REQUIRE(r.running(kC3m5SeqRetOut));
    r.seconds(8.5);
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
}

TEST("mission: C3M5 Niederlagen: Consort vor SS6 tot bzw. Cheng tot") {
    {
        Run r;
        r.killed(r.consort_unit);
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
        CHECK_EQ(r.host.status().result_line, c3m5_values().consort_dead_line);
    }
    Run r;
    r.to_ss6();
    r.killed(r.script.cheng());
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m5_values().cheng_dead_line);
}

TEST("mission: C3M5 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m5_dialogues());
    const C3m5Values& v = c3m5_values();
    CHECK_EQ(exe.f32(0x579310), v.cheng_at.x);
    CHECK_EQ(exe.f32(0x579314), v.cheng_at.y);
    CHECK_EQ(exe.f32(0x579320), v.cheng_facing.x);
    CHECK_EQ(exe.f32(0x55c8e0), v.perceive_seconds);
    CHECK_EQ(exe.f32(0x55c51c), v.ss3_seconds);
    CHECK_EQ(exe.f32(0x55c550), v.ss4_seconds);
    CHECK_EQ(exe.f32(0x55c310), v.nova_seconds);
    CHECK_EQ(exe.f32(0x55c8dc), v.attack_seconds);
    CHECK_EQ(exe.f32(0x55c8e4), v.lair_distance);
    const uint32_t level = 0x596478 + 21 * 200;
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C3M5"));
    CHECK_EQ(exe.i32(level + 0x74), v.level_music);
    chaptertest::check_strings(exe, {{0x56ddcc, kC3m5NodeRZone},
                                     {0x56ef7c, kC3m5NodeRDoor},
                                     {0x56fc4c, kC3m5NodeSs5},
                                     {0x579adc, kC3m5Leader},
                                     {0x5798a8, "C3M5: Begin mission\n"},
                                     {0x5798c0, "C3M5: Mission completed\n"}});
}

TEST("mission: C3M5 Sequenzen, Knoten und der Bau der Königin") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m5_sequences());
    const nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m5");
    for (const std::string_view note : {kC3m5NodeRZone, kC3m5NodeRDoor, kC3m5NodeSs5, kC3m5Lair})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    const files::FileSystem fs(dir);
    const auto bh = fs.read_text("missions/c3m5/bh_c_1.txt");
    REQUIRE(bh.has_value());
    CHECK(bh->find("queen") != std::string::npos);
}
