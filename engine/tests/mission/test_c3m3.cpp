// Tests des Missionsskripts C3M3 (mission/scripts/c3m3.h): Sieg nur mit Ereignissen, die Spieler und Systeme erzeugen
// (Knoten, Dialogende, zerstörtes Eiergelege, Sequenzende, Zonenzustand, Ruf, Einsteigen), Niederlagen und die
// Technikerrettung; mit RESTTA_DATA Tabellen gegen die Exe, Sequenzen, Knoten und Zonen. Paket w9-skripte-c3.
#include "test_chapter_host.h"

#include "mission/scripts/c3m3.h"
#include "mission/scripts/scripts.h"
#include "ui/ingame/hud.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::UnitId;
using game::units::UnitKind;

namespace {

constexpr int32_t kTruck = static_cast<int32_t>(ui::ingame::SpecialCommand::Truck);
static_assert(kTruck == kC3m3SpecialTruck);

struct Run : chaptertest::Run<C3m3Script> {
    UnitId egg = kNoUnit, rhino = kNoUnit, hole = kNoUnit;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"SS1", {980, 280, 27}},
                      {"SS11", {320, 420, 32}},
                      {"RDoor", {900, 100, 20}},
                      {"SDoor", {200, 600, 35}},
                      {"TDoor", {310, 390, 32}}};
        make_team({980, 270, 27}, 2);
        const C3m3Values& v = c3m3_values();
        egg = add(v.egg_type, {600, 600, 30}, UnitKind::Structure, Side::Computer);
        rhino = add(v.rhino_type, {500, 500, 30}, UnitKind::Bug, Side::Computer);
        hole = add(v.bughole_type, v.student_holes[1], UnitKind::Structure, Side::Computer);
        create();
        step();
    }
    void dialogue(int n) {
        REQUIRE(!host.dialogues.empty());
        CHECK_EQ(host.dialogues.back(), n);
        dialogue_done(n);
        seconds(2.2);
    }
    void zone_state(std::string_view door, RetrievalZoneState s) {
        GameEvent e;
        e.kind = EventKind::RetrievalState;
        e.b = static_cast<int32_t>(s);
        e.text = std::string(door);
        push(e);
    }
    UnitId ch() const { return script.cheng(); }
    // Zahl der Ereignisse kind mit a und b (HudSpecialMode, SequenceAttach, SequenceDetach).
    int count_other(EventKind kind, int32_t a, int32_t b) const {
        return static_cast<int>(std::count_if(
            others.begin(), others.end(), [&](const GameEvent& e) { return e.kind == kind && e.a == a && e.b == b; }));
    }
    // SS1 bis zum Eisturz und SS7 (Phase 4).
    void to_academy() {
        end_sequence(kC3m3SeqDropship);
        node("SS1", lt);
        dialogue(kC3m3Ss1);
        REQUIRE(script.phase() == 2);
        node("SS3", ch());
        dialogue(kC3m3Ss3);
        killed(egg);
        seconds(6.5);
        dialogue(kC3m3Ss4);
        REQUIRE(script.phase() == 3);
        node("SS5", ch());
        dialogue(kC3m3Ss5);
        node("SS6", ch());
        dialogue(kC3m3Ss6);
        seconds(12);
        dialogue(kC3m3Ss7);
        REQUIRE(script.phase() == 4);
    }
    // Letzte Rate der zweiten Truck-Sequenz (SequenceRate), wie sie der Abspieler bekommt.
    float truck_rate() const {
        float rate = 0.0f;
        for (const GameEvent& e : others)
            if (e.kind == EventKind::SequenceRate && e.a == kC3m3SeqTruckB) rate = e.value;
        return rate;
    }
    // Akademie, Schüler mit dem Lastwagen, Schülerboot, Lastwagen in der Zone: Phase 7.
    void to_final() {
        CHECK(unit(script.student(0)).has(game::units::UnitPassable));
        CHECK(unit(script.truck()).has(game::units::UnitPassable));
        to_academy();
        node("SS8", ch());
        dialogue(kC3m3Ss8);
        REQUIRE(script.phase() == 5);
        seconds(1.5);
        REQUIRE(running(kC3m3SeqTruckA));
        CHECK(unit(script.truck()).has(game::units::UnitPassable));
        end_sequence(kC3m3SeqTruckA);
        seconds(5.5);
        dialogue(kC3m3Ss9);
        zone_state("SDoor", RetrievalZoneState::Locked);
        REQUIRE(running(kC3m3SeqStudentsIn));
        // Die Schüler laufen zum Heck (Bewegung der Engine) und steigen ein.
        seconds(8);
        for (int i = 0; i < kC3m3Students; ++i)
            if (game::units::Unit* u = host.units().find(script.student(i))) {
                CHECK(u->order.kind == game::units::OrderKind::Move);
                CHECK(u->has(game::units::UnitPassable));
                CHECK(!u->has(game::units::UnitAsleep));
                u->position = script.pickup();
            }
        step(3);
        CHECK_EQ(script.students_waiting(), 0);
        REQUIRE(running(kC3m3SeqTruckB));
        CHECK(!unit(script.truck()).has(game::units::UnitPassable));
        // Der Knopf gilt für das Strike-Team (unit leer), der Lastwagen hängt an der zweiten Truck-Sequenz.
        CHECK_EQ(count_other(EventKind::HudSpecialMode, kTruck, 1), 1);
        CHECK_EQ(count_other(EventKind::SequenceAttach, kC3m3SeqTruckA, kC3m3TruckEntry), 1);
        CHECK_EQ(count_other(EventKind::SequenceDetach, kC3m3SeqTruckA, kC3m3TruckEntry), 1);
        CHECK_EQ(count_other(EventKind::SequenceAttach, kC3m3SeqTruckB, kC3m3TruckEntry), 1);
        for (const GameEvent& e : others) {
            if (e.kind == EventKind::HudSpecialMode) CHECK_EQ(e.unit, kNoUnit);
            if (e.kind == EventKind::SequenceAttach) CHECK_EQ(e.unit, script.truck());
        }
        seconds(2);
        CHECK(truck_rate() == 0.0f);                     // ohne den Knopf fährt er nicht
        push(EventKind::SpecialCommand, lt, kTruck, 1);  // Knopf: fahren
        seconds(2);
        CHECK(truck_rate() == c3m3_values().truck_top_rate);
        end_sequence(kC3m3SeqStudentsIn);
        end_sequence(kC3m3SeqTruckB);
        step();
        CHECK_EQ(count_other(EventKind::SequenceDetach, kC3m3SeqTruckB, kC3m3TruckEntry), 1);
        CHECK_EQ(count_other(EventKind::HudSpecialMode, kTruck, 0), 2);  // beim Losschicken und am Ziel
        REQUIRE(running(kC3m3SeqStudentsOut));
        end_sequence(kC3m3SeqStudentsOut);
        REQUIRE(script.phase() == 7);
        step();
        dialogue(kC3m3Ss10a);
        REQUIRE(zone_count(RetrievalAction::Activate, "RDoor") == 1);
    }
};

}  // namespace

TEST("mission: C3M3 Fabrik und Create legen an, was das Original anlegt") {
    auto made = make_c3m3();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("C3M3"));
    Run r;
    CHECK_EQ(r.count_line("C3M3: Create"), 1);
    // Das eine Loch des Tests steht an einem Platz der Schüler: es verlässt die Datei-id 2.
    CHECK_EQ(r.count_signal(kSignalC3m3Hole, kC3m3HoleReassign, kC3m3HoleReservedId), 1);
    CHECK_EQ(static_cast<int>(r.host.spawns.size()), 1 + kC3m3Technicians + kC3m3Students + 1);
    CHECK_EQ(r.unit(r.ch()).label, std::string("Cheng"));
    CHECK(!r.unit(r.ch()).has(game::units::UnitStrikeTeam));
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "RDoor"), 1);
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "SDoor"), 1);
    CHECK_EQ(r.zone_count(RetrievalAction::Create, "TDoor"), 1);
    CHECK_EQ(r.zones[0].b, kRetrievalZoneCall);
    CHECK_EQ(r.zones[1].b, kRetrievalZoneSilent);
    CHECK_EQ(r.script.rhinos(), 1);
    CHECK_EQ(r.script.phase(), 1);
    CHECK_EQ(r.host.objectives.back(), 0x345);
    REQUIRE(r.running(kC3m3SeqDropship));
}

TEST("mission: C3M3 Sieg: Cheng, Eiergelege, Eisturz, Schüler, Rückholung vor der Nova-Bombe") {
    Run r;
    r.to_final();
    CHECK_EQ(r.count_line("C3M3: All students picked up"), 1);
    CHECK_EQ(r.count_line("C3M3: Egg fall impact"), 1);
    r.push(EventKind::RetrievalCalled, r.lt);
    r.seconds(9.5);
    CHECK_EQ(r.host.music.back(), c3m3_values().chase_music);
    CHECK(r.script.countdown() > 120.0f);
    r.seconds(87);  // bis unter 40 s Restzeit
    REQUIRE(r.running(kC3m3SeqRetIn));
    r.end_sequence(kC3m3SeqRetIn);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, "RDoor"), 1);
    r.retrieve_team();
    r.step();
    REQUIRE(r.running(kC3m3SeqRetOut));
    CHECK_EQ(r.host.music.back(), c3m3_values().victory_music);
    r.seconds(8.5);
    CHECK_EQ(r.host.outcome, MissionOutcome::Won);
    CHECK_EQ(r.count_line("C3M3: Mission completed"), 1);
    r.seconds(60);
    CHECK_EQ(r.host.finish_calls, 1);
}

TEST("mission: C3M3 Niederlage: Nova-Countdown abgelaufen") {
    Run r;
    r.to_final();
    r.push(EventKind::RetrievalCalled, r.lt);
    r.seconds(9.5 + 127);
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(r.host.status().result_line, c3m3_values().time_up_line);
    CHECK_EQ(r.count_line("C3M3: Mission failed - time elapsed."), 1);
}

TEST("mission: C3M3 Niederlagen: Cheng, Lastwagen, alle Schüler") {
    {
        Run r;
        r.killed(r.ch());
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
        CHECK_EQ(r.host.status().result_line, c3m3_values().cheng_dead_line);
    }
    {
        Run r;
        r.killed(r.script.truck());
        CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
        CHECK_EQ(r.host.status().result_line, c3m3_values().students_dead_line);
    }
    Run r;
    for (int i = 0; i < kC3m3Students; ++i) {
        CHECK_EQ(r.host.outcome, MissionOutcome::Running);
        r.killed(r.script.student(i));
    }
    CHECK_EQ(r.host.outcome, MissionOutcome::Lost);
}

TEST("mission: C3M3 Techniker: SS11, einzeln wach, nach 80 s Zone und Boot") {
    Run r;
    for (int i = 0; i < kC3m3Technicians; ++i) CHECK(r.unit(r.script.technician(i)).has(game::units::UnitPassable));
    r.end_sequence(kC3m3SeqDropship);
    r.node("SS11", r.lt);
    CHECK((r.script.events() & kC3m3Techs) == 0);  // erst nach SS3
    r.node("SS3", r.ch());
    r.dialogue(kC3m3Ss3);
    r.node("SS11", r.lt);
    CHECK((r.script.events() & kC3m3Techs) != 0);
    r.dialogue(kC3m3Ss11);
    CHECK(r.unit(r.script.technician(0)).has(game::units::UnitPassable));
    CHECK(!r.unit(r.script.technician(kC3m3Technicians - 1)).has(game::units::UnitPassable));
    r.seconds(4);
    CHECK(!r.unit(r.script.technician(0)).has(game::units::UnitPassable));
    CHECK(r.unit(r.script.technician(0)).order.kind == game::units::OrderKind::Move);
    CHECK(!r.unit(r.script.technician(0)).has(game::units::UnitAsleep));
    r.seconds(75);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, "TDoor"), 1);
    CHECK_EQ(r.count_hole(4, kBugholeWake), 1);
    CHECK_EQ(r.count_hole(4, kBugholeActivate), 1);
    r.zone_state("TDoor", RetrievalZoneState::Locked);
    REQUIRE(r.running(kC3m3SeqTechIn));
    r.end_sequence(kC3m3SeqTechIn);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, "TDoor"), 1);
    for (int i = 0; i < kC3m3Technicians; ++i) r.retrieve(r.script.technician(i));
    CHECK_EQ(r.host.status().platoon_medals, kAwardPlatoonHero);
    r.seconds(2.5);
    REQUIRE(r.running(kC3m3SeqTechOut));
    r.end_sequence(kC3m3SeqTechOut);
    r.seconds(1);
    CHECK_EQ(r.host.dialogues.back(), kC3m3Ss12);
}

TEST("mission: C3M3 Tabellen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    chaptertest::check_dialogues(exe, c3m3_dialogues());
    const C3m3Values& v = c3m3_values();
    const auto check_vec = [&](uint32_t at, vec3 want) {
        CHECK_EQ(exe.f32(at), want.x);
        CHECK_EQ(exe.f32(at + 4), want.y);
        CHECK_EQ(exe.f32(at + 8), want.z);
    };
    for (uint32_t i = 0; i < 6; ++i) CHECK_EQ(exe.i32(0x576328 + i * 4), v.technician_types[i]);
    for (uint32_t i = 0; i < kC3m3Technicians; ++i) {
        check_vec(0x576450 + i * 12, v.technician_at[i]);
        check_vec(0x576490 + i * 12, v.technician_goal[i]);
    }
    for (uint32_t i = 0; i < kC3m3Students; ++i) check_vec(0x5764d0 + i * 12, v.student_at[i]);
    for (uint32_t i = 0; i < 3; ++i) {
        check_vec(0x576528 + i * 12, v.student_holes[i]);
        check_vec(0x576550 + i * 12, v.retrieval_holes[i]);
    }
    check_vec(0x576410, v.truck_at);
    check_vec(0x576420, v.truck_facing);
    check_vec(0x576340, v.cheng_at);
    check_vec(0x576350, v.cheng_facing);
    check_vec(0x5763d0, v.eggfall_point);
    CHECK_EQ(exe.f32(0x55c308), v.truck_top_rate);
    const uint32_t level = 0x596478 + 19 * 200;
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C3M3"));
    CHECK_EQ(exe.i32(level + 0x74), v.level_music);
    chaptertest::check_strings(exe, {{0x56ef7c, kC3m3DoorRetrieval},
                                     {0x577a08, kC3m3DoorStudents},
                                     {0x577a00, kC3m3DoorTech},
                                     {0x577298, "C3M3: Mission completed\n"},
                                     {0x577248, "C3M3: Begin mission\n"},
                                     {0x577640, "C3M3: Egg-cluster destroyed (SS4)\n"},
                                     {0x576d14, "C3M3: Mission failed - time elapsed.\n"}});
}

TEST("mission: C3M3 Sequenzen, Knoten und Zonen der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    chaptertest::check_sequences(dir, c3m3_sequences());
    const nav::NavMesh mesh = chaptertest::load_mesh(dir, "c3m3");
    for (const std::string_view note : {"SS1", "SS2", "SS3", "SS5", "SS6", "SS8", "SS11"})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    for (const std::string_view door : {kC3m3DoorRetrieval, kC3m3DoorStudents, kC3m3DoorTech}) {
        const nav::NodeIndex n = mesh.find_by_note(door);
        REQUIRE(n != nav::kNoIndex);
        bool rzone = false;
        for (const nav::LinkIndex l : mesh.node(n).links)
            rzone = rzone || files::iequals(mesh.node(mesh.link(l).other(n)).note, "RZone");
        CHECK(rzone);
    }
}
