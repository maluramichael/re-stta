// Tests des Missionsskripts C3M4 (mission/scripts/c3m4.h): Sieg und Niederlagen nur mit Ereignissen, die Spieler und
// Systeme erzeugen; mit RESTTA_DATA Tabellen gegen die Exe, Sequenzen und Knoten. Paket w9-skripte-c3.
#include "test_chapter_host.h"

#include "mission/scripts/c3m4.h"
#include "mission/scripts/scripts.h"
#include "mission/wake.h"

#include <vector>

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::units::kNoUnit;
using game::units::Side;
using game::units::UnitId;
using game::units::UnitKind;

namespace {

struct Run : chaptertest::Run<C3m4Script> {
    std::vector<UnitId> plasma, consort;
    UnitId guard = kNoUnit;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"RZone", {400, 300, 40}}, {"SS3", {900, 200, 50}}};
        make_team({100, 100, 20}, 2);
        const C3m4Values& v = c3m4_values();
        for (int i = 0; i < 2; ++i) plasma.push_back(add(v.plasma_type, {200, 200, 20}, UnitKind::Bug, Side::Computer));
        for (int i = 0; i < 8; ++i)
            consort.push_back(add(v.consort_type, {950, 250, 50}, UnitKind::Bug, Side::Computer));
        guard = add(122, {405, 300, 40}, UnitKind::Soldier, Side::Human);
        unit(guard).label = "SB16";
        create();
        step();
    }
    void dialogue(int n) {
        REQUIRE(!host.dialogues.empty());
        CHECK_EQ(host.dialogues.back(), n);
        dialogue_done(n);
    }
    // Bis Phase 3: Abwurf, SS1, Plasma-Bugs, SS2, Chengs Schiff, Cheng wecken, SS5.
    void to_cheng() {
        end_sequence(kC3m4SeqDropship);
        seconds(5.5);
        dialogue(kC3m4Ss1);
        for (const UnitId p : plasma) killed(p);
        seconds(3.5);
        dialogue(kC3m4Ss2);
        REQUIRE(script.phase() == 2);
        seconds(3.5);
        REQUIRE(running(kC3m4SeqChengDrop));
        end_sequence(kC3m4SeqChengDrop);
        seconds(2);
        // Der Leutnant geht zu Cheng: das Wecken (mission::WakeSystem) meldet UnitAwake. Nähe allein tut im Skript
        // nichts.
        const vec3 at = unit(script.cheng()).position;
        unit(lt).position = {at.x + 6, at.y, at.z};
        step(2);
        CHECK(unit(script.cheng()).has(game::units::UnitAsleep));
        CHECK_EQ(count_line("C3M4: Play SS5 dialogue"), 0);
        unit(script.cheng()).flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        push(EventKind::UnitAwake, script.cheng());
        dialogue(kC3m4Ss5);
        REQUIRE(script.phase() == 3);
    }
};

}  // namespace

TEST("mission: C3M4 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m4();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M4"));
    Run r;
    CHECK_EQ(r.count_line("C3M4: Create"), 1);
    CHECK_EQ(r.count_line("C3M4: Plasma Bugs = 2"), 1);
    CHECK_EQ(r.count_line("C3M4: Consorts = 8"), 1);
    CHECK(r.unit(r.script.cheng()).has(game::units::UnitHidden));
    CHECK(r.unit(r.guard).has(game::units::UnitAsleep));
    // Die Begleiter dürfen nicht durch Nähe erwachen (mission::WakeSystem liest DormantActivity).
    REQUIRE(r.others.size() == 1);
    CHECK(r.others[0].kind == EventKind::UnitControl);
    CHECK_EQ(r.others[0].unit, r.guard);
    CHECK_EQ(r.others[0].a, kUnitControlDormantActivity);
    CHECK_EQ(r.others[0].b, 1);
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(r.zones.front().b, 0);
    CHECK_EQ(r.script.phase(), 1);
    REQUIRE(r.running(kC3m4SeqDropship));
}

TEST("mission: C3M4 Sieg: Plasma-Bugs, Cheng, Consort-Kampf, Sieger zur Rampe") {
    Run r;
    r.to_cheng();
    CHECK(!r.unit(r.script.cheng()).has(game::units::UnitHidden));
    CHECK(!r.unit(r.guard).has(game::units::UnitAsleep));
    r.node("SS3", r.script.cheng());
    CHECK_EQ(r.count_line("C3M4: Start Consort Battle"), 1);
    CHECK_EQ(r.count_signal(kSignalC3m4Consort, 1), c3m4_values().wave[0]);
    r.dialogue(kC3m4Ss3);
    for (size_t i = 0; i + 1 < r.consort.size(); ++i) r.killed(r.consort[i]);
    const UnitId victor = r.script.victor();
    CHECK_EQ(victor, r.consort.back());
    CHECK_EQ(r.host.objectives.back(), c3m4_values().ramp_line);
    CHECK(r.unit(victor).order.kind == game::units::OrderKind::Move);
    r.unit(victor).position = c3m4_values().ramp;  // Bewegung der Engine
    r.step();
    CHECK_EQ(r.count_line("C3M4: Consort reached ramp"), 1);
    r.unit(r.script.cheng()).position = {c3m4_values().ramp.x - 10, c3m4_values().ramp.y, c3m4_values().ramp.z};
    r.step();
    r.dialogue(kC3m4Ss4);
    CHECK_EQ(r.script.phase(), 5);
    REQUIRE(r.running(kC3m4SeqExit));
    r.seconds(8.5);
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
    CHECK_EQ(r.count_line("C3M4: Mission completed"), 1);
}

TEST("mission: C3M4 Niederlagen: Cheng tot bzw. alle Consorts tot") {
    {
        Run r;
        r.killed(r.script.cheng());
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
        CHECK_EQ(r.host.status().result_line, c3m4_values().cheng_dead_line);
    }
    Run r;
    r.to_cheng();
    r.node("SS3", r.script.cheng());
    for (const UnitId c : r.consort) r.killed(c);
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m4_values().consorts_dead_line);
}

TEST("mission: C3M4 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m4_dialogues());
    const C3m4Values& v = c3m4_values();
    CHECK_EQ(exe.f32(0x578200), v.ramp.x);
    CHECK_EQ(exe.f32(0x578204), v.ramp.y);
    CHECK_EQ(exe.f32(0x578208), v.ramp.z);
    for (uint32_t i = 0; i < 3; ++i) CHECK_EQ(exe.i32(0x57820c + i * 4), v.wave[i]);
    CHECK_EQ(exe.f32(0x55c3b8), v.ramp_distance);
    CHECK_EQ(exe.f32(0x55c310), v.consort_seconds);
    const uint32_t level = 0x596478 + 20 * 200;
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C3M4"));
    CHECK_EQ(exe.i32(level + 0x74), v.level_music);
    chaptertest::check_strings(exe, {{0x56ddcc, kC3m4NodeRZone},
                                     {0x56dd80, kC3m4NodeSs3},
                                     {0x56fc4c, kC3m4NodeSs5},
                                     {0x578a3c, "ChengDS"},
                                     {0x578a00, "SB16"},
                                     {0x578770, "C3M4: Begin mission\n"},
                                     {0x5787bc, "C3M4: Mission completed\n"}});
}

TEST("mission: C3M4 Sequenzen und Knoten der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m4_sequences());
    nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m4");
    for (const std::string_view note : {kC3m4NodeRZone, kC3m4NodeSs3, kC3m4NodeSs5})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
}
