// Tests des Missionsskripts C3M6 (mission/scripts/c3m6.h): Sieg und Niederlage nur mit Ereignissen, die Spieler und
// Systeme erzeugen; mit RESTTA_DATA Tabellen gegen die Exe, Sequenzen und Knoten. Paket w9-skripte-c3.
#include "test_chapter_host.h"

#include "mission/scripts/c3m6.h"
#include "mission/scripts/scripts.h"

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

struct Run : chaptertest::Run<C3m6Script> {
    std::vector<UnitId> plasma, brains;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {
            {"B1", {1040, 110, 58}}, {"B2", {1050, 110, 58}}, {"B3", {1060, 110, 58}}, {"MAJOR", {1070, 110, 58}}};
        make_team({100, 100, 20}, 2);
        const C3m6Values& v = c3m6_values();
        for (int i = 0; i < 3; ++i) plasma.push_back(add(v.plasma_type, {500, 500, 20}, UnitKind::Bug, Side::Computer));
        for (int i = 0; i < 2; ++i) brains.push_back(add(v.brain_type, {600, 600, 20}, UnitKind::Bug, Side::Computer));
        create();
    }
    // Drop, 5 s, Befehl, ss1: Countdown läuft.
    void to_countdown() {
        push(EventKind::DropshipLanded);
        end_sequence(kC3m6SeqDrop);
        seconds(5.2);
        end_sequence(kC3m6SeqSs1);
        REQUIRE(script.countdown() > 599.0f);
    }
};

}  // namespace

TEST("mission: C3M6 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m6();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M6"));
    const Run r;
    CHECK_EQ(static_cast<int>(r.host.spawns.size()), kC3m6Soldiers + 2);
    CHECK_EQ(r.script.plasma_left(), 3);
    CHECK_EQ(r.script.brains_left(), 2);
    CHECK_EQ(r.script.tankers_left(), 0);
    REQUIRE(r.running(kC3m6SeqDrop));
    CHECK_EQ(r.count_signal(kSignalC3m6Dome, 1), 1);
}

TEST("mission: C3M6 Sieg: Plasma- und Gehirnbugs vor Ablauf, Meldung beim Major") {
    Run r;
    r.to_countdown();
    CHECK_EQ(r.host.dialogues.back(), kC3m6Order);
    CHECK_EQ(r.host.objectives.back(), c3m6_values().drop_line);
    r.node("B2", r.lt);  // zu früh
    CHECK_EQ(r.start_count(kC3m6SeqSs5), 0);
    for (const UnitId id : r.plasma) r.killed(id);
    for (const UnitId id : r.brains) r.killed(id);
    CHECK_EQ(r.script.phase(), 2);
    CHECK_EQ(r.host.objectives.back(), c3m6_values().base_line);
    CHECK_EQ(r.host.dialogues.back(), kC3m6Base);
    r.seconds(700);  // Countdown aus
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    r.node("B2", r.lt);
    REQUIRE(r.running(kC3m6SeqSs5));
    CHECK_EQ(r.started(kC3m6SeqSs5)->unit, r.script.soldier(0));
    r.message(0x93b);
    CHECK_EQ(r.host.dialogues.back(), kC3m6Major);
    r.end_sequence(kC3m6SeqSs5);
    r.dialogue_done(kC3m6Major);
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
}

TEST("mission: C3M6 Niederlage: Countdown abgelaufen") {
    Run r;
    r.to_countdown();
    r.killed(r.plasma[0]);
    r.seconds(601);
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m6_values().fail_line);
}

TEST("mission: C3M6 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m6_dialogues());
    for (uint32_t i = 0; i < kC3m6Soldiers; ++i) {
        const C3m6Soldier& s = c3m6_soldiers()[i];
        CHECK_EQ(exe.i32(0x57a190 + i * 4), s.type);
        CHECK_EQ(exe.i32(0x57a1c0 + i * 4), s.weapon);
        CHECK_EQ(exe.f32(0x57a070 + i * 12), s.at.x);
        CHECK_EQ(exe.f32(0x57a070 + i * 12 + 4), s.at.y);
        CHECK_EQ(exe.f32(0x57a070 + i * 12 + 8), s.at.z);
        CHECK_EQ(exe.f32(0x57a100 + i * 12), s.facing.x);
        CHECK_EQ(exe.f32(0x57a100 + i * 12 + 4), s.facing.y);
    }
    CHECK_EQ(exe.f32(0x55c344), c3m6_values().wander_seconds);
    chaptertest::check_strings(exe, {{0x57a394, kC3m6NodeMajor},
                                     {0x574734, kC3m6NodeB1},
                                     {0x574730, kC3m6NodeB2},
                                     {0x57a390, kC3m6NodeB3},
                                     {0x57a35c, "C3M6: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.\n"}});
}

TEST("mission: C3M6 Sequenzen und Knoten der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m6_sequences());
    const nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m6");
    for (const std::string_view note : {kC3m6NodeMajor, kC3m6NodeB1, kC3m6NodeB2, kC3m6NodeB3})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
}
