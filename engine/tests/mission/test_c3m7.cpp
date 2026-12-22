// Tests des Missionsskripts C3M7 (mission/scripts/c3m7.h): Sieg und Niederlagen nur mit Ereignissen, die Spieler und
// Systeme erzeugen (Sequenzende, Knoten, Nova-Bomben, Einsteigen); mit RESTTA_DATA Tabellen gegen die Exe, Sequenzen
// und Knoten. Paket w9-skripte-c3.
#include "test_chapter_host.h"

#include "game/nova_bomb.h"
#include "game_data/mission_interface.h"
#include "mission/scripts/c3m7.h"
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

struct Run : chaptertest::Run<C3m7Script> {
    UnitId brain_unit = kNoUnit;

    // bombs: Vorrat im Bombenplatz des Soldaten; -1 = Platz ohne Vorrat (so rüstet die Engine die Pflicht aus), 0 = der
    // Soldat führt keine.
    explicit Run(int bombs = -1, nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"RZone", {500, 900, 20}},
                      {"SS2", {600, 900, 20}},
                      {"SS3", {550, 960, 15}},
                      {"FakeT", {560, 940, 15}},
                      {"QUEEN", {540, 990, 10}}};
        make_team({100, 100, 20}, 2);
        if (bombs != 0) {
            unit(trooper).weapons[1].type = game::kNovaBombType;
            unit(trooper).weapons[1].ammo = bombs;
        }
        brain_unit = add(c3m7_values().brain_type, c3m7_values().brain_points[2], UnitKind::Bug);
        create();
    }
    // Der Träger legt eine Bombe (game::NovaBombSystem meldet b = gelegt).
    void bomb(vec3 where) {
        game::GameEvent e;
        e.kind = EventKind::NovaBomb;
        e.unit = trooper;
        e.a = game::kNovaBombType;
        e.b = game::kNovaBombLaid;
        e.pos = where;
        push(e);
    }
    void plant(int i) {
        const vec3 p = c3m7_values().bomb_points[static_cast<size_t>(i)];
        bomb({p.x + 5, p.y, p.z});
    }
    void to_queen() {
        end_sequence(kC3m7SeqIntro);
        seconds(5.2);
        node("SS2", lt);
        node("SS3", lt);
        REQUIRE(running(kC3m7SeqSs3));
        end_sequence(kC3m7SeqSs3);
    }
};

}  // namespace

TEST("mission: C3M7 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m7();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M7"));
    Run r;
    CHECK_EQ(r.script.brain(2), r.brain_unit);
    // Ein Platz ohne Vorrat: ergänzt auf die Pflichtzahl 6 und an das Nova-System gemeldet; die Mission hält die
    // Zünder.
    CHECK_EQ(r.script.bombs_left(), kC3m7Points);
    CHECK_EQ(r.count_signal(game::kSignalNovaBombStock, kC3m7Points), 1);
    CHECK_EQ(r.count_signal(game::kSignalNovaBombHold, 1), 1);
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(r.zones.front().b, kRetrievalZoneCall | kRetrievalZoneWalkIn);
    CHECK_EQ(r.host.music.back(), c3m7_values().level_music);
    REQUIRE(r.running(kC3m7SeqIntro));
    CHECK_EQ(r.script.countdown(), -1.0f);
}

TEST("mission: C3M7 Sieg: Königin finden, sechs Bomben legen, durch die Zone zurück") {
    Run r;
    r.to_queen();
    CHECK_EQ(r.host.dialogues.back(), kC3m7Ss2);
    CHECK_EQ(r.host.objectives.back(), c3m7_values().queen_line);
    CHECK_EQ(r.count_signal(kSignalC3m7Swarm), 1);
    CHECK_EQ(r.count_signal(kSignalC3m7Marker, -1000, 1), 7);  // FakeT und sechs Punkte
    for (int i = 0; i < kC3m7Points; ++i) {
        CHECK_EQ(r.zone_count(RetrievalAction::Activate, "RZone"), 0);
        r.plant(i);
        CHECK_EQ(r.script.points_left(), kC3m7Points - 1 - i);
        CHECK_EQ(r.script.bombs_left(), kC3m7Points - 1 - i);
    }
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, "RZone"), 1);
    CHECK_EQ(r.host.dialogues.back(), kC3m7AllPlanted);
    CHECK_EQ(r.host.objectives.back(), c3m7_values().planted_line);
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    r.retrieve_team();
    r.step();
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
}

TEST("mission: C3M7 Gehirnbug weckt seine Löcher") {
    Run r;
    r.end_sequence(kC3m7SeqIntro);
    r.seconds(5.2);
    CHECK_EQ(r.count_hole(), 0);
    const vec3 at = c3m7_values().brain_points[2];
    r.unit(r.trooper).position = {at.x + 50, at.y, at.z};
    r.step();
    CHECK_EQ(r.count_hole(3, kBugholeWake), 1);
    CHECK_EQ(r.count_hole(3, kBugholeActivate), 1);
    CHECK_EQ(r.script.brain(2), kNoUnit);
}

TEST("mission: C3M7 Niederlage: Countdown abgelaufen") {
    Run r;
    r.end_sequence(kC3m7SeqIntro);
    CHECK_EQ(r.count_signal(kSignalC3m7Timer, 1), 1);
    r.seconds(3599);
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    r.seconds(2);
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m7_values().time_up_line);
}

TEST("mission: C3M7 Niederlage durch Bomben: Fehlzündung, Tod des Trägers, zu wenige beim Start") {
    {
        Run r;  // sechs Bomben, sechs Punkte: die erste Fehlzündung verliert
        r.bomb({0, 0, 0});
        CHECK_EQ(r.script.bombs_left(), kC3m7Points - 1);
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
        CHECK_EQ(r.host.status().result_line, c3m7_values().no_bombs_line);
    }
    {
        Run r;  // zwei Punkte gelegt, dann stirbt der Träger mit den übrigen vier
        r.plant(0);
        r.plant(1);
        CHECK_EQ(r.host.outcome, MissionOutcome::Running);
        r.killed(r.trooper);
        CHECK_EQ(r.script.bombs_left(), 0);
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
        CHECK_EQ(r.host.status().result_line, c3m7_values().no_bombs_line);
    }
    {
        Run r;  // ein Tod ohne Bomben nach der ersten Bombe verliert nicht (Original: "< 6", 0x4e5e33)
        r.plant(0);
        r.killed(r.lt);
        CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    }
    {
        Run r(7);  // eine Reserve: erst die zweite Fehlzündung verliert
        CHECK_EQ(r.count_signal(game::kSignalNovaBombStock), 0);
        r.bomb({0, 0, 0});
        CHECK_EQ(r.host.outcome, MissionOutcome::Running);
        r.bomb({0, 0, 0});
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    }
    // Vier Bomben mit Vorrat, sechs Punkte: nichts wird ergänzt, die erste gelegte Bombe verliert.
    Run r(4);
    CHECK_EQ(r.script.bombs_left(), 4);
    r.plant(0);
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
}

TEST("mission: C3M7 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m7_dialogues());
    const C3m7Values& v = c3m7_values();
    for (uint32_t i = 0; i < kC3m7Points; ++i) {
        CHECK_EQ(exe.f32(0x57a4d8 + i * 12), v.bomb_points[i].x);
        CHECK_EQ(exe.f32(0x57a4d8 + i * 12 + 4), v.bomb_points[i].y);
        CHECK_EQ(exe.f32(0x57a4d8 + i * 12 + 8), v.bomb_points[i].z);
        CHECK_EQ(exe.f32(0x57a520 + i * 12), v.brain_points[i].x);
        CHECK_EQ(exe.f32(0x57a520 + i * 12 + 4), v.brain_points[i].y);
        CHECK_EQ(exe.f32(0x57a520 + i * 12 + 8), v.brain_points[i].z);
    }
    CHECK_EQ(exe.f32(0x55c52c), v.point_distance_sq);
    CHECK_EQ(exe.f32(0x55c564), v.alarm_seconds);
    const uint32_t level = 0x596478 + 23 * 200;
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C3M7"));
    CHECK_EQ(exe.i32(level + 0x74), v.level_music);
    // ENDGAME (Klasse 29) ist über tables_register_all_51aa30 registriert (nicht in tables_register_all_4ed8e0):
    // tables_register_all_51aa30 ruft table_entry_init_id1d_4ecbf0 mit dem Handler 0x4ecc50 (Endsequenz und Abspann).
    const uint32_t endgame = 0x596478 + 24 * 200;
    CHECK_EQ(exe.cstring(exe.u32(endgame + 4)), std::string("ENDGAME"));
    CHECK_EQ(exe.i32(endgame), 29);
    bool called = false, handler = false;
    for (uint32_t a = 0x51aa30; a < 0x51aa30 + 491; ++a)
        called = called || ((exe.u32(a) & 0xff) == 0xe8 && a + 5 + exe.u32(a + 1) == 0x4ecbf0);
    for (uint32_t a = 0x4ecbf0; a < 0x4ecbf0 + 83; ++a) handler = handler || exe.u32(a) == 0x4ecc50;
    CHECK(called);
    CHECK(handler);
    chaptertest::check_strings(exe, {{0x56ddcc, kC3m7NodeRZone},
                                     {0x56ddb8, kC3m7NodeSs2},
                                     {0x56dd80, kC3m7NodeSs3},
                                     {0x57a668, kC3m7NodeFake},
                                     {0x57a660, kC3m7NodeQueen},
                                     {0x57a614, "Bombs left = %d\n"},
                                     {0x57a600, "Bombs planted = %d\n"}});
}

TEST("mission: C3M7 Sequenzen und Knoten der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m7_sequences());
    const nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m7");
    for (const std::string_view note : {kC3m7NodeRZone, kC3m7NodeSs2, kC3m7NodeSs3, kC3m7NodeFake, kC3m7NodeQueen})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
}

TEST("mission: C3M7 und C3M1 verlangen so viele Nova-Bomben, wie das Skript braucht (interface.txt)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto required = [&](std::string_view level) {
        const auto mi = game_data::load_mission_interface(fs, level);
        REQUIRE(mi.ok());
        for (const auto& u : mi->mandatory)
            if (files::iequals(u.type, "ST_UNIT_TYPE_TECH_NOVABOMB")) return u.count;
        return 0;
    };
    CHECK_EQ(required("c3m7"), kC3m7Points);
    CHECK_EQ(required("c3m1"), 1);
}
