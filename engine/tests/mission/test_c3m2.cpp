// Tests des Missionsskripts C3M2 (mission/scripts/c3m2.h): Sieg nur mit Ereignissen, die Spieler und Systeme erzeugen
// (Sequenzende, Tod der Bugs, Ruf, Einsteigen), Tempel und Nachschub; mit RESTTA_DATA Tabellen gegen die Exe,
// Sequenzen und Knoten. Paket w9-skripte-c3.
#include "test_chapter_host.h"

#include "mission/script_registry.h"
#include "mission/scripts/c3m2.h"
#include "mission/scripts/scripts.h"
#include "mission/teleporter.h"
#include "world/terrain_file.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::units::kNoUnit;
using game::units::Side;
using game::units::UnitId;
using game::units::UnitKind;

namespace {

struct Run : chaptertest::Run<C3m2Script> {
    UnitId egg = kNoUnit, warrior = kNoUnit, brain = kNoUnit, hopper = kNoUnit;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"RZone", {500, 500, 50}}, {"TEMP1", {200, 840, 64}}, {"TEMP2", {830, 850, 65}},
                      {"TEMP3", {200, 180, 60}}, {"ISLE1", {210, 800, 60}}, {"ISL1A", {220, 810, 60}},
                      {"ISLE2", {800, 800, 60}}, {"ISL2A", {810, 810, 60}}, {"ISLE3", {200, 200, 60}},
                      {"ISL3A", {210, 210, 60}}, {"TP1", {190, 830, 60}},   {"TP2", {180, 820, 60}},
                      {"TP5", {820, 820, 60}},   {"TP8", {190, 190, 60}},   {"TP10", {500, 480, 60}}};
        make_team({500, 500, 50}, 2);
        place_bugs();
        create();
    }
    void place_bugs() {
        const C3m2Values& v = c3m2_values();
        egg = add(v.egg_type, {210, 805, 60}, UnitKind::Structure, Side::Computer);
        brain = add(v.brain_type, {215, 805, 60}, UnitKind::Bug, Side::Computer);
        warrior = add(26, {205, 805, 60}, UnitKind::Bug, Side::Computer);
        hopper = add(v.hopper_type, {400, 400, 60}, UnitKind::Bug, Side::Computer);
    }
    void land() {
        end_sequence(kC3m2SeqDropship);
        REQUIRE(script.state() == 2);
    }
};

}  // namespace

TEST("mission: C3M2 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m2();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M2"));
    Run r;
    CHECK_EQ(r.count_line("c3m2 start!"), 1);
    CHECK_EQ(r.count_line("C3M2 Changed State [ST_C3M2_STATE_BEGIN]"), 1);
    CHECK_EQ(r.count_line("C3M2 Changed State [ST_C3M2_STATE_WAIT_DEPLOYMENT]"), 1);
    CHECK_EQ(r.script.state(), 1);
    REQUIRE(r.running(kC3m2SeqDropship));
    CHECK_EQ(r.started(kC3m2SeqDropship)->b, game::kSequenceCamera);
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "RZone"), 1);
    CHECK_EQ(r.zones.front().b, kRetrievalZoneCall);
    CHECK_EQ(r.script.brain(0), r.brain);
    r.script.destroy(r.host);
    CHECK_EQ(r.count_line("c3m2 destroy!"), 1);
}

TEST("mission: C3M2 Sieg: Eier und Bugs vernichten, Rückholung rufen, einsteigen, Abflug") {
    Run r;
    r.land();
    CHECK_EQ(r.host.objectives.back(), c3m2_values().landed_line);
    CHECK_EQ(r.host.dialogues.back(), 0);
    r.killed(r.egg);
    CHECK_EQ(r.count_hole(0, kBugholeDeactivate), 1);  // das Loch ohne Datei-id
    r.killed(r.brain);
    CHECK_EQ(r.script.brain(0), kNoUnit);
    r.killed(r.warrior);
    r.step();
    // Hopper und Chamäleons halten das Ziel nicht auf.
    CHECK_EQ(r.script.state(), 6);
    CHECK_EQ(r.host.dialogues.back(), 1);
    CHECK_EQ(r.host.objectives.back(), c3m2_values().retrieval_line);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, "RZone"), 1);
    r.push(EventKind::RetrievalCalled, r.lt);
    r.push(EventKind::RetrievalCalled, r.lt);
    CHECK_EQ(r.start_count(kC3m2SeqRetIn), 1);
    r.end_sequence(kC3m2SeqRetIn);
    CHECK_EQ(r.script.state(), 7);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, "RZone"), 1);
    r.retrieve_team();
    CHECK_EQ(r.script.state(), 8);
    CHECK_EQ(r.host.music.back(), 8);
    REQUIRE(r.running(kC3m2SeqRetOut));
    CHECK_EQ(r.host.outcome, MissionOutcome::Running);
    r.end_sequence(kC3m2SeqRetOut);
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
}

TEST("mission: C3M2 Tempel: Gong, Flammen, zwei Sekunden eigener Zustand") {
    Run r;
    r.land();
    r.node("TEMP1", r.trooper);
    CHECK_EQ(r.script.state(), 3);
    CHECK_EQ(r.count_signal(kSignalC3m2Flames, 0), 2);
    CHECK_EQ(r.count_signal(kSignalC3m2Teleport, 2), 1);
    CHECK(std::count(r.host.effects.begin(), r.host.effects.end(), 0x14a) == 1);
    r.seconds(2.2);
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.host.effects.back(), c3m2_values().gong_end_effect);
    r.node("TEMP1", r.trooper);  // nur einmal
    CHECK_EQ(r.script.state(), 2);
    r.node("TEMP2", r.trooper);
    r.node("TEMP3", r.trooper);
    CHECK_EQ(r.count_signal(kSignalC3m2Gate, 1), 1);
    r.node("TP1", r.trooper);
    CHECK_EQ(r.count_signal(kSignalC3m2Teleport, 1, 1), 1);
}

TEST("mission: C3M2 Nachschub am Teleporter, solange der Gehirnbug der Insel lebt") {
    Run r;
    r.land();
    r.killed(r.warrior);
    CHECK_EQ(r.script.queued(), 2);
    CHECK_EQ(r.script.island(), 0);
    r.seconds(11.5);
    REQUIRE(!r.host.spawns.empty());
    CHECK_EQ(static_cast<int>(r.host.spawns.front().type), 26);
    CHECK_NEAR(r.host.spawns.front().position.x, 180, 1.01);
    CHECK_NEAR(r.host.spawns.front().position.y, 820, 1.01);
    r.seconds(24);
    CHECK_EQ(r.script.queued(), 0);
    CHECK_EQ(static_cast<int>(r.host.spawns.size()), 2);
    // Ohne Gehirnbug wird die Liste nur noch abgebaut; ein Arbeiter käme als Cherrybomber.
    const UnitId worker = r.add(c3m2_values().worker_type, {205, 806, 60}, UnitKind::Bug, Side::Computer);
    r.killed(worker);
    r.seconds(12);
    CHECK_EQ(static_cast<int>(r.host.spawns.back().type), c3m2_values().bomber_type);
    r.killed(r.brain);
    r.seconds(30);
    const size_t before = r.host.spawns.size();
    r.seconds(30);
    CHECK_EQ(r.host.spawns.size(), before);
}

TEST("mission: C3M2 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m2_dialogues());
    for (size_t i = 0; i < c3m2_state_names().size(); ++i)
        CHECK_EQ(exe.cstring(exe.u32(0x575e10 + static_cast<uint32_t>(i) * 4)), std::string(c3m2_state_names()[i]));
    for (int i = 0; i < kC3m2IslandCount; ++i) {
        const C3m2Island& island = c3m2_islands()[static_cast<size_t>(i)];
        for (int f = 0; f < 2; ++f) {
            const uint32_t at = 0x575e38 + static_cast<uint32_t>(i * 24 + f * 12);
            CHECK_EQ(exe.f32(at), island.flames[static_cast<size_t>(f)].x);
            CHECK_EQ(exe.f32(at + 4), island.flames[static_cast<size_t>(f)].y);
            CHECK_EQ(exe.f32(at + 8), island.flames[static_cast<size_t>(f)].z);
        }
    }
    const C3m2Values& v = c3m2_values();
    CHECK_EQ(exe.f32(0x55c358), v.gong_seconds);
    CHECK_EQ(exe.f32(0x55c3ec), v.spawn_scale);
    CHECK_EQ(exe.f32(0x55c30c), v.spawn_base);
    CHECK_EQ(exe.f32(0x55c4ac), v.rand_unit);
    chaptertest::check_strings(exe, {{0x576040, "TEMP1"},
                                     {0x576038, "TEMP2"},
                                     {0x576030, "TEMP3"},
                                     {0x576060, "ISLE1"},
                                     {0x576058, "ISL1A"},
                                     {0x576080, "ISLE2"},
                                     {0x576078, "ISL2A"},
                                     {0x5760a0, "ISLE3"},
                                     {0x576098, "ISL3A"},
                                     {0x5760d0, "TP1"},
                                     {0x5760cc, "TP2"},
                                     {0x5760c0, "TP5"},
                                     {0x5760b4, "TP8"},
                                     {0x5760a8, "TP10"},
                                     {0x576154, "c3m2 start!\n"},
                                     {0x576164, "c3m2 destroy!\n"},
                                     {0x576174, "C3M2 Changed State [%s]\n"}});
    CHECK_EQ(exe.cstring(0x576194).substr(0, 34), std::string("C3M2: Unable to generate a new bug"));
}

TEST("mission: C3M2 Sequenzen und Knoten der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m2_sequences());
    const nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m2");
    CHECK(mesh.find_by_note(kC3m2NodeRZone) != nav::kNoIndex);
    for (const C3m2Island& island : c3m2_islands())
        for (const std::string_view note :
             {island.temple, island.range_node, island.teleporter, island.goal, island.goal_a})
            CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    for (const std::string_view note : {"TP1", "TP3", "TP4", "TP6", "TP7", "TP9"})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    // ORIGINAL: Der Code sucht TP10 (Ton nach dem Gong) und DZ (0x915), beide gibt es in c3m2 nicht.
    CHECK(mesh.find_by_note("TP10") == nav::kNoIndex);
    CHECK(mesh.find_by_note(kC3m2NodeDz) == nav::kNoIndex);
}

// ---- Transportsteine (mission/teleporter.h) ---------------------------------------------------------------------

namespace {

// Komponente je Knoten (Kanten ohne Rücksicht auf Sperren).
std::vector<int> components(const nav::NavMesh& mesh) {
    std::vector<int> comp(mesh.nodes().size(), -1);
    int next = 0;
    for (nav::NodeIndex s = 0; s < comp.size(); ++s) {
        if (comp[s] >= 0) continue;
        std::vector<nav::NodeIndex> todo{s};
        comp[s] = next;
        while (!todo.empty()) {
            const nav::NodeIndex n = todo.back();
            todo.pop_back();
            for (const nav::LinkIndex l : mesh.node(n).links) {
                const nav::NodeIndex o = mesh.link(l).other(n);
                if (o != nav::kNoIndex && comp[o] < 0) comp[o] = next, todo.push_back(o);
            }
        }
        ++next;
    }
    return comp;
}

}  // namespace

TEST("mission: C3M2 Wegnetz trennt die drei Inseln und die Mitte, zwölf Steine verbinden sie (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m2");
    const std::vector<int> comp = components(mesh);
    const auto of = [&](const char* note) { return comp[mesh.find_by_note(note)]; };
    CHECK(of("TP1") != of("TP4"));
    CHECK(of("TP1") != of("TP7"));
    CHECK(of("TP4") != of("TP7"));
    CHECK_EQ(of("TP1"), of("TP2"));  // Insel 1: TP1 bis TP3
    CHECK_EQ(of("TP1"), of("TP3"));
    CHECK_EQ(of("TP4"), of("TP6"));  // Insel 2
    CHECK_EQ(of("TP7"), of("TP9"));  // Insel 3
    const std::vector<mission::TeleportStone> stones = mission::find_teleport_stones(mesh);
    CHECK_EQ(stones.size(), size_t{12});
    for (const mission::TeleportStone& s : stones) CHECK(comp[s.pad] != comp[s.dest]);  // jeder Stein überbrückt
}

TEST("mission: C3M2 Klick auf den Stein von TP2 setzt den Trupp nach 0,9 s in die Mitte, nach 1,8 s ist Ruhe (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m2");
    auto map = world::load_map_file(fs, "c3m2");
    REQUIRE(map.ok());
    const std::vector<mission::MapFeature> features = mission::map_features(*map);
    game::units::UnitList units;
    mission::TeleporterSystem tele;
    CHECK_EQ(tele.build(mesh, features, units), 12);
    const game::units::Unit* stone = units.find_label("ic3m5IsleStat08");  // Stein '4' auf TP2, Ziel die Mitte
    REQUIRE(stone);
    CHECK(stone->has(game::units::UnitUsable));

    const nav::NavNode& tp2 = mesh.node(mesh.find_by_note("TP2"));
    game::units::Unit soldier;
    soldier.place(tp2.pos + vec3{1.0f, 0.5f, 0.0f}, 0.0f);
    soldier.order.kind = game::units::OrderKind::Move;
    const UnitId id = units.add(soldier);
    const auto node_of = [&](UnitId u) { return mesh.region(*mesh.region_at(units.find(u)->position)).node; };
    REQUIRE(mesh.region_at(units.find(id)->position).has_value());
    CHECK_EQ(node_of(id), mesh.find_by_note("TP2"));

    game::EventQueue events;
    FrameTime t;
    t.seconds = 0.1;
    std::vector<std::pair<UnitId, bool>> cloaks;
    tele.set_cloak_hook([&](game::units::Unit& u, game::units::Cloak to) {
        if (u.id == id) cloaks.emplace_back(u.id, to == game::units::Cloak::On);
    });
    events.push(EventKind::UnitUsed, stone->id, id);
    tele.tick(units, events, t, {});
    CHECK(cloaks == (std::vector<std::pair<UnitId, bool>>{{id, true}}));
    CHECK(units.find(id)->order.kind == game::units::OrderKind::None);  // 0x17: Halt
    CHECK(tele.busy());
    for (int i = 0; i < 8; ++i) tele.tick(units, events, t, {});  // 0,9 s: noch nicht über der Schwelle
    CHECK_EQ(node_of(id), mesh.find_by_note("TP2"));
    tele.tick(units, events, t, {});
    tele.tick(units, events, t, {});
    constexpr uint32_t kCentre = 0x2f8;
    CHECK_EQ(node_of(id), mesh.find_id(kCentre));
    CHECK(tele.busy());
    for (int i = 0; i < 12; ++i) tele.tick(units, events, t, {});
    CHECK(!tele.busy());
    CHECK(cloaks == (std::vector<std::pair<UnitId, bool>>{{id, true}, {id, false}}));
    // Ein zweiter Klick ohne Soldaten auf der Plattform setzt niemanden.
    events.push(EventKind::UnitUsed, stone->id, id);
    tele.tick(units, events, t, {});
    CHECK_EQ(node_of(id), mesh.find_id(kCentre));
}
