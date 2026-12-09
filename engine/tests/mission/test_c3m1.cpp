// Tests des Missionsskripts C3M1 (mission/scripts/c3m1.h): Sieg und Niederlagen nur mit Ereignissen, die Spieler und
// Systeme erzeugen (Knoten, Sequenzende, Tod von Einheiten, Nova-Bombe, Einsteigen); mit RESTTA_DATA Tabellen gegen die
// Exe, Sequenzen und Knoten. Paket w9-skripte-c3.
#include "test_chapter_host.h"

#include "game/nova_bomb.h"
#include "mission/script_registry.h"
#include "mission/scripts/c3m1.h"
#include "mission/scripts/scripts.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::units::kNoUnit;
using game::units::Side;
using game::units::UnitId;
using game::units::UnitKind;

namespace {

constexpr vec3 kSs1{400, 100, 10};
constexpr vec3 kBlast{930, 80, 15};
constexpr vec3 kSergeant{866, 750, 6};

struct Run : chaptertest::Run<C3m1Script> {
    std::vector<UnitId> zombies;
    UnitId hole = kNoUnit;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"SS1", kSs1},          {"Blast", kBlast},        {"SgtPea", kSergeant},
                      {"SS3", {500, 500, 5}}, {"RZone", {100, 100, 5}}, {"Hill", {600, 600, 20}},
                      {"LZ", {50, 50, 0}}};
        make_team({50, 50, 0}, 2);
        const C3m1Values& v = c3m1_values();
        for (int i = 0; i < 3; ++i)
            zombies.push_back(add(v.zombie_first + i, {700.0f + 20.0f * static_cast<float>(i), 700, 6},
                                  UnitKind::Soldier, Side::Computer));
        hole = add(v.bughole_type, {800, 300, 5}, UnitKind::Structure, Side::Computer);
        create();
    }
    // Zündung einer Bombe wie game::NovaBombSystem 5 s nach dem Legen.
    void blast(vec3 where, int32_t what = game::kNovaBombDetonated) {
        game::GameEvent e;
        e.kind = EventKind::NovaBomb;
        e.a = game::kNovaBombType;
        e.b = what;
        e.pos = where;
        push(e);
    }
    // Intro, Sprengung am Gebäude, erstes Wanzenloch, bis Zustand 6.
    void to_sergeant() {
        end_sequence(kC3m1SeqIntro);
        seconds(1.1);
        REQUIRE(script.state() == 3);
        blast({kSs1.x + 5, kSs1.y, kSs1.z});
        seconds(1.1);
        REQUIRE(script.state() == 4);
        killed(hole);
        seconds(4.1);
        REQUIRE(script.state() == 5);  // Dialog 0, Zustand 6 erst 22 s später
        seconds(22.1);
        REQUIRE(script.state() == 6);
    }
    // Weiter bis Zustand 9: Leutnant an SgtPea, Sequenz, Sergeant im Trupp.
    void to_tags() {
        to_sergeant();
        node("SgtPea", lt);
        REQUIRE(running(kC3m1SeqPeatree));
        end_sequence(kC3m1SeqPeatree);
        seconds(21.5);
        REQUIRE(script.state() == 9);
    }
};

}  // namespace

TEST("mission: C3M1 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m1();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M1"));
    Run r;
    CHECK_EQ(r.script.state(), 2);
    REQUIRE(r.running(kC3m1SeqIntro));
    CHECK_EQ(r.started(kC3m1SeqIntro)->b, game::kSequenceCamera);
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(r.zones.front().b, kRetrievalZoneCall | kRetrievalZoneWalkIn);
    CHECK_EQ(r.host.objectives.back(), 0x332);
    CHECK_EQ(r.count_signal(kSignalC3m1Object, 0, 1), 1);  // Tor verborgen
    for (const UnitId z : r.zombies) CHECK(r.unit(z).has(game::units::UnitInvulnerable));
}

TEST("mission: C3M1 Sieg: Gebäude sprengen, Wanzenloch, Sergeant, Marken, Rückholung") {
    Run r;
    r.to_sergeant();
    CHECK_EQ(r.count_signal(kSignalC3m1Blast), 1);
    CHECK_EQ(r.count_signal(kSignalC3m1Object, 1, 1), 1);  // Gebäude weg
    CHECK_EQ(r.count_signal(kSignalC3m1Object, 0, 0), 1);  // Tor da
    CHECK_EQ(r.count_hole(2, kBugholeActivate), 1);
    CHECK_EQ(r.count_hole(2, kBugholeWake), 1);
    for (const game::GameEvent& e : r.holes) CHECK_EQ(e.b & kBugholeOnlyFirst, kBugholeOnlyFirst);
    CHECK_EQ(r.host.dialogues.back(), 0);
    CHECK_EQ(r.host.effects.back(), c3m1_values().blast_effect);
    CHECK_EQ(r.host.music.back(), c3m1_values().level_music);
    r.node("SgtPea", r.lt);
    REQUIRE(r.running(kC3m1SeqPeatree));
    CHECK_EQ(r.started(kC3m1SeqPeatree)->unit, r.lt);
    r.end_sequence(kC3m1SeqPeatree);
    CHECK_EQ(r.count_line("C3M1: Activating Zombies"), 3);
    CHECK_EQ(r.script.zombies_open(), 3);
    CHECK_EQ(r.host.dialogues.back(), 1);  // "Talk" ohne SequenceMessage nachgeholt
    const UnitId pea = r.script.sergeant();
    REQUIRE(pea != kNoUnit);
    CHECK(r.unit(pea).has(game::units::UnitStrikeTeam));
    CHECK_EQ(r.unit(pea).label, std::string(kC3m1Sergeant));
    for (const UnitId z : r.zombies) CHECK(!r.unit(z).has(game::units::UnitInvulnerable));
    r.seconds(21.5);
    CHECK_EQ(r.script.state(), 9);
    CHECK_EQ(r.host.objectives.back(), 0x339);
    r.node("SS3", r.lt);
    CHECK_EQ(r.host.dialogues.back(), 2);
    for (const UnitId z : r.zombies) r.killed(z);
    CHECK_EQ(static_cast<int>(r.script.tags().size()), 3);
    CHECK_EQ(r.count_line("C3M1: Zombie Killed"), 3);
    CHECK(r.script.flashing() || r.count_signal(kSignalC3m1Flash, 1) > 0);
    // Der Soldat läuft die Marken ab.
    for (const auto& tag : std::vector<C3m1Script::Tag>(r.script.tags())) {
        r.unit(r.trooper).position = tag.pos;
        r.step();
    }
    CHECK_EQ(r.script.zombies_open(), 0);
    r.step();  // die Zustände laufen im Bild vor dem Einsammeln (fn_4d4170 vor 0x4d4e70)
    CHECK_EQ(r.host.dialogues.back(), 3);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, "RZone"), 1);
    CHECK_EQ(r.script.state(), 11);
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    r.retrieve(r.lt);
    r.retrieve(r.trooper);
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);  // der Sergeant fehlt noch
    r.retrieve(pea);
    r.step(3);
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.host.music.back(), 8);
    r.seconds(11);
    CHECK_EQ(r.host.finish_calls, 1);  // der Zeitgeber "niemand im Feld" ändert den Ausgang nicht
}

TEST("mission: C3M1 Niederlage: Sergeant Peatree stirbt") {
    Run r;
    r.to_tags();
    r.killed(r.script.sergeant());
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m1_values().sergeant_dead_line);
}

TEST("mission: C3M1 Niederlage: Nova-Bombe zu weit vom Gebäude, nahe vor dem Intro wirkt nicht") {
    Run laid;
    laid.end_sequence(kC3m1SeqIntro);
    laid.blast({kSs1.x + 31, kSs1.y, kSs1.z}, game::kNovaBombLaid);  // erst die Zündung zählt
    CHECK_EQ(laid.host.outcome, MissionOutcome::Running);
    Run early;
    early.blast(kSs1);
    CHECK_EQ(early.host.outcome, MissionOutcome::Running);
    CHECK((early.script.bits() & kC3m1BitBlown) == 0);
    Run r;
    r.end_sequence(kC3m1SeqIntro);
    r.blast({kSs1.x + 31, kSs1.y, kSs1.z});
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m1_values().wrong_blast_line);
}

TEST("mission: C3M1 Niederlage: niemand mehr im Feld, nach 10 s") {
    Run r;
    r.killed(r.lt);
    r.killed(r.trooper);
    r.seconds(9.5);
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    r.seconds(1.0);
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
}

TEST("mission: C3M1 nutzt die Nachrichten der Sequenzobjekte, wenn der Abspieler sie schickt") {
    Run r;
    r.message(0x93b);
    CHECK((r.script.bits() & kC3m1BitIntroDone) != 0);
    r.message(0x940);
    CHECK_EQ(r.host.dialogues.back(), 1);
    const UnitId pea = r.add(c3m1_values().sergeant_type, kSergeant, UnitKind::Soldier, Side::Human);
    r.message(0x93d, pea);
    CHECK_EQ(r.script.sergeant(), pea);
    CHECK((r.script.bits() & kC3m1BitSergeantHere) != 0);
}

TEST("mission: C3M1 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m1_dialogues());
    const C3m1Values& v = c3m1_values();
    for (int i = 0; i < kC3m1StateCount; ++i) {
        CHECK_EQ(exe.i32(0x575bd4 + static_cast<uint32_t>(i) * 4), v.state_delay_ms[static_cast<size_t>(i)]);
        CHECK_EQ(exe.u32(0x575c08 + static_cast<uint32_t>(i) * 4), v.state_bits[static_cast<size_t>(i)]);
    }
    CHECK_EQ(exe.f32(0x55c3bc), v.blast_radius);
    CHECK_EQ(exe.f32(0x55c340), v.tag_radius);
    CHECK_EQ(exe.f32(0x55c358), v.tag_icon_height);
    const uint32_t level = 0x596478 + 17 * 200;
    CHECK_EQ(exe.i32(level), kScriptClassC3M1);
    CHECK_EQ(exe.i32(level + 0x74), v.level_music);
    chaptertest::check_strings(exe, {{0x575ce4, kC3m1NodeHill},
                                     {0x575ccc, kC3m1NodeBlast},
                                     {0x5690b8, kC3m1NodeSs1},
                                     {0x56dd80, kC3m1NodeSs3},
                                     {0x575cc4, kC3m1NodeSergeant},
                                     {0x56ddcc, kC3m1NodeRZone},
                                     {0x575cac, "C3M1: Zombie Killed\n"},
                                     {0x575d2c, "C3M1: Activating Zombies\n"},
                                     {0x575d48, "C3M1: Flashing Zombies on Tact Map\n"}});
}

TEST("mission: C3M1 Sequenzen und Knoten der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m1_sequences());
    nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m1");
    for (const std::string_view note :
         {kC3m1NodeHill, kC3m1NodeBlast, kC3m1NodeSs1, kC3m1NodeSs3, kC3m1NodeSergeant, kC3m1NodeRZone})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    Run r(&mesh);
    const nav::NodeIndex hill = mesh.find_by_note(kC3m1NodeHill);
    REQUIRE(hill != nav::kNoIndex);
    for (const nav::LinkIndex l : mesh.node(hill).links) CHECK(mesh.link(l).blocked());
    r.end_sequence(kC3m1SeqIntro);
    r.seconds(1.1);
    r.blast(mesh.node(mesh.find_by_note(kC3m1NodeSs1)).pos);
    r.seconds(1.1);
    for (const nav::LinkIndex l : mesh.node(hill).links) CHECK(!mesh.link(l).blocked());
}
