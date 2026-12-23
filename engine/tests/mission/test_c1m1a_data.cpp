// Datentests des Missionsskripts C1M1A (mission/scripts/c1m1a.h) mit RESTTA_DATA: Tabellen, Logmarken und
// Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knotenauslöser im Wegnetz von c1m1a und der Weg zum Sieg mit
// Steuerung und echtem Wegnetz. Die Abläufe mit der Attrappe stehen in test_c1m1a.cpp.
#include "dialogue_check.h"
#include "test.h"
#include "test_c1_host.h"
#include "test_exe_code.h"
#include "test_nav_load.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/scripts/c1m1a.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace restta::mission::scripts;
using game::units::Behaviour;

namespace {

void check_tables(const test::ExeImage& exe) {
    // Dialoge: 13 Einträge am Stück ab 0x57a728.
    const auto dialogues = c1m1a_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m1aDialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m1aDialogue& d = dialogues[i];
        CHECK_EQ(d.address, 0x57a728u + static_cast<uint32_t>(i) * 24);
        test_mission::check_dialogue_head(exe, d.address, d.def);
    }
    // Kamerahalte.
    for (const C1m1aCameraKey& k : c1m1a_camera_keys()) {
        CHECK_EQ(exe.f32(k.eye_address + 0), k.eye.x);
        CHECK_EQ(exe.f32(k.eye_address + 4), k.eye.y);
        CHECK_EQ(exe.f32(k.eye_address + 8), k.eye.z);
        CHECK_EQ(exe.f32(k.rotation_address + 0), k.rotation.x);
        CHECK_EQ(exe.f32(k.rotation_address + 4), k.rotation.y);
        CHECK_EQ(exe.f32(k.rotation_address + 8), k.rotation.z);
        CHECK_EQ(exe.f32(k.rotation_address + 12), k.rotation.w);
    }
    // Neustarts.
    for (const C1m1aRestart& r : c1m1a_restarts()) {
        CHECK_EQ(exe.f32(r.position_address + 0), r.position.x);
        CHECK_EQ(exe.f32(r.position_address + 4), r.position.y);
        CHECK_EQ(exe.f32(r.position_address + 8), r.position.z);
        CHECK_EQ(exe.f32(r.facing_address + 0), r.facing.x);
        CHECK_EQ(exe.f32(r.facing_address + 4), r.facing.y);
        CHECK_EQ(exe.f32(r.facing_address + 8), r.facing.z);
        CHECK_EQ(exe.f32(r.yaw_address), r.camera_yaw);
        CHECK_EQ(exe.cstring(exe.u32(r.wall_address)), std::string(r.wall));
    }
}

void check_values(const test::ExeImage& exe) {
    // Einzelwerte.
    const C1m1aValues& v = c1m1a_values();
    CHECK_EQ(exe.f32(0x55c30c), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c30c), v.first_dialog_seconds);
    CHECK_EQ(exe.f32(0x55c4b0), v.stop_seconds);
    CHECK_EQ(exe.f32(0x55c3ec), v.mode_seconds);
    CHECK_EQ(exe.f32(0x55c358), v.popup_fail_seconds);
    CHECK_EQ(exe.f32(0x55c55c), v.stop_speed_sq);
    CHECK_EQ(exe.i32(0x596478 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + 4)), std::string("C1M1A"));
    CHECK_EQ(exe.f32(0x57a870), v.cage_position.x);
    CHECK_EQ(exe.f32(0x57a874), v.cage_position.y);
    CHECK_EQ(exe.f32(0x57a878), v.cage_position.z);
    CHECK_EQ(exe.f32(0x57a880), v.worker_bug_position.x);
    CHECK_EQ(exe.f32(0x57a884), v.worker_bug_position.y);
    CHECK_EQ(exe.f32(0x57a888), v.worker_bug_position.z);
    CHECK_EQ(exe.f32(0x57a900), v.camera_yaw_after_ss1);
    // Zahlen im Code: Bytefolge innerhalb der Funktion.
    const test_mission::CodeIn in_code{exe};
    const auto le = test_mission::le32f;
    CHECK(in_code(0x4e81b0, 0xf0, le(0, v.poptarget_red_param)));
    CHECK(in_code(0x4e81b0, 0xf0, le(0, v.poptarget_blue_param)));
    CHECK(in_code(0x4e81b0, 0xf0, {0x6a, static_cast<uint8_t>(v.poptarget_red)}));
    CHECK(in_code(0x4e81b0, 0xf0, {0x6a, static_cast<uint8_t>(v.poptarget_green)}));
    CHECK(in_code(0x4e81b0, 0xf0, {0x6a, static_cast<uint8_t>(v.poptarget_blue)}));
    CHECK(in_code(0x4e7ab0, 0x120, le(0x68, static_cast<float>(v.first_camera_seconds))));
    CHECK(in_code(0x4e6b20, 2903, le(0x68, static_cast<float>(v.second_camera_seconds))));
    CHECK(in_code(0x4e6b20, 2903, {0x83, 0x7d, 0x18, static_cast<uint8_t>(v.worker_bug_type)}));
    // Namen und Pfade.
    CHECK_EQ(exe.cstring(0x57b354), std::string(kC1m1aCagePath));
    CHECK_EQ(exe.cstring(exe.u32(0x57a9b0)), std::string(kC1m1aCageOpenTrack));
    CHECK_EQ(exe.cstring(exe.u32(0x57a9b4)), std::string(kC1m1aCageCloseTrack));
    CHECK_EQ(exe.cstring(0x57b2d8), std::string(kC1m1aReidLabel));
    CHECK_EQ(exe.cstring(0x57513c), std::string(kC1m1aLaunch));
    CHECK_EQ(exe.cstring(exe.u32(0x57a910)), std::string(kC1m1aWall4));
    CHECK_EQ(exe.cstring(exe.u32(0x57a914)), std::string(kC1m1aWall5));
    CHECK_EQ(exe.cstring(exe.u32(0x57a918)), std::string(kC1m1aWall7));
}

void check_marks(const test::ExeImage& exe) {
    // Logmarken, die das Skript wörtlich schreibt (ohne Zeilenumbruch; Formate mit Platzhaltern wie in der Exe).
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x57aef8, "C1M1A: Create"},
        {0x57af08, "C1M1A: Destroy"},
        {0x57aedc, "C1M1A: Play battle music"},
        {0x57b214, "C1M1A: Create in game units"},
        {0x57b46c, "C1M1A: Respawn Worker bug"},
        {0x57b2a0, "C1M1A: Find Special Units"},
        {0x57b2bc, "C1M1A: Special unit Reid"},
        {0x57b27c, "C1M1A: No Red   popup targets %d"},
        {0x57b258, "C1M1A: No Green popup targets %d"},
        {0x57b234, "C1M1A: No Blue  popup targets %d"},
        {0x57b2e0, "C1M1A: Initialise Event icons"},
        {0x57af70, "C1M1A: Begin mission"},
        {0x57ae20, "C1M1A: Dropship landed"},
        {0x57adf8, "C1M1A: Landing position  (%f,%f,%f)"},
        {0x57b410, "C1M1A: Enable Major Reid"},
        {0x57af50, "C1M1A: Dialog timer cleared"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
}

void check_marks_dialogues(const test::ExeImage& exe) {
    // Weitere Logmarken: Dialoge, Ziele, Modi, Ereignisse.
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x57b1f8, "C1M1A: Play SS1 dialogue"},
        {0x57b1dc, "C1M1A: Play SS2 dialogue"},
        {0x57b1c0, "C1M1A: Play SS4 dialogue"},
        {0x57b1a4, "C1M1A: Play SS5 dialogue"},
        {0x57b188, "C1M1A: Play SS7 dialogue"},
        {0x57b16c, "C1M1A: Play SS8 dialogue"},
        {0x57b134, "C1M1A: Play SS9 dialogue"},
        {0x57b150, "C1M1A: Play SS10 dialogue"},
        {0x57b118, "C1M1A: Play SS11 dialogue"},
        {0x57b0fc, "C1M1A: Play SS12 dialogue"},
        {0x57b0e0, "C1M1A: Play SS13 dialogue"},
        {0x57b094, "C1M1A: Play SS14 dialogue"},
        {0x57b0b0, "C1M1A: Play SS3 dialgoue. Stop issued (SS4)"},
        {0x57b064, "C1M1A: Play SS3 dialgoue. Stop issued (SS5)"},
        {0x57b01c, "C1M1A: Play SS3 dialgoue. Stop issued (SS7)"},
        {0x57b04c, "C1M1A: Stealth mode"},
        {0x57b004, "C1M1A: Aggressive mode"},
        {0x57afc8, "C1M1A: Berserk mode"},
        {0x57afe0, "C1M1A: PopUp targets 1 activated"},
        {0x57afa4, "C1M1A: PopUp targets 2 deactivated"},
        {0x57af88, "C1M1A: Mission completed"},
        {0x57aeac, "C1M1A: Mouse look checking disabled"},
        {0x57ae80, "C1M1A: Mouse look checking enabled"},
        {0x57ae60, "C1M1A: Worker bug killed ID=%d"},
        {0x57ae38, "C1M1A: Terran unit killed UnitID=%d"},
        {0x57adb0, "C1M1A: Terran awake UnitID=%d"},
        {0x57ad98, "C1M1A: Stop pressed"},
        {0x57b300, "C1M1A: Move pressed"},
        {0x57ad64, "C1M1A: Camera Control End (%d)"},
        {0x57ace0, "C1M1A: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x57acb4, "C1M1A: End dialog C1M1A_Dialogue_SS1 ()"},
        {0x57ac88, "C1M1A: End dialog C1M1A_Dialogue_SS2 ()"},
        {0x57aa00, "C1M1A: End dialog C1M1A_Dialogue_SS14 ()"},
        {0x57b330, "C1M1A: GetRMBEvent TRUE  (Hold=%f)"},
        {0x57b318, "C1M1A: Player stopped"},
        {0x57b3a4, "C1M1A: Player failed in objective %d (%s)"},
        {0x57b3f0, "C1M1A: Curr objective %d (%s)"},
        {0x57b3d0, "C1M1A: Next objective %d (%s)"},
        {0x57b42c, "C1M1A: Restart last objective %d (%s)"},
        {0x57b488, "C1M1A: Halt mission"},
        {0x57b374, "C1M1A: Open Bug cage"},
        {0x57b454, "C1M1A: Close Bug cage"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
}

void check_excerpts(const test::ExeImage& exe) {
    // Zeilen mit Dialogauszug in der Klammer (Entscheidung 13.15): nur bis zur Klammer vergleichen, der Auszug steht
    // nicht im Repo; das Skript schreibt "(...)".
    // clang-format off
    const std::vector<std::pair<uint32_t, std::string>> excerpts = {
        {0x57ac58, "C1M1A: End dialog C1M1A_Dialogue_SS3 ("},
        {0x57ac20, "C1M1A: End dialog C1M1A_Dialogue_SS4 ("},
        {0x57abec, "C1M1A: End dialog C1M1A_Dialogue_SS5 ("},
        {0x57abb4, "C1M1A: End dialog C1M1A_Dialogue_SS7 ("},
        {0x57ab68, "C1M1A: End dialog C1M1A_Dialogue_SS8 ("},
        {0x57ab38, "C1M1A: End dialog C1M1A_Dialogue_SS9 ("},
        {0x57ab04, "C1M1A: End dialog C1M1A_Dialogue_SS10 ("},
        {0x57aac4, "C1M1A: End dialog C1M1A_Dialogue_SS11 ("},
        {0x57aa7c, "C1M1A: End dialog C1M1A_Dialogue_SS12 ("},
        {0x57aa2c, "C1M1A: End dialog C1M1A_Dialogue_SS13 ("},
    };
    // clang-format on
    for (const auto& [addr, text] : excerpts) {
        const std::string s = exe.cstring(addr);
        CHECK_EQ(s.substr(0, text.size()), text);
        CHECK(s.size() > text.size() + 2 && s.substr(s.size() - 2) == ")\n");
    }
}

}  // namespace

TEST("mission: C1M1A Tabellen und Logmarken gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    check_tables(exe);
    check_values(exe);
    check_marks(exe);
    check_marks_dialogues(exe);
    check_excerpts(exe);
}

TEST("mission: C1M1A Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    // locale_get_string_offset(0x261, n) für die Ziele 1 bis 9 (Zeile 0x261 + 1 + n).
    for (int n = 1; n <= 9; ++n) CHECK(!loc->line(0x261, n).empty());
    // Mit Locale schreibt die Steuerung die Texte in die Logzeilen (Text nur zur Laufzeit, nicht im Repo).
    const LevelEntry level{5, "C1M1A"};
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    std::vector<std::string> lines;
    MissionController::Links l;
    l.log = [&](std::string_view s) { lines.emplace_back(s); };
    l.locale_text = [&](int line) { return std::string(loc->line(line)); };
    const MissionController c({level, units, events, rng}, std::move(l));
    CHECK_EQ(c.locale_text(0x263), std::string(loc->line(0x261, 1)));
}

TEST("mission: C1M1A Knotenauslöser im Wegnetz von c1m1a") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = navtest::load_mesh(dir, "c1m1a");
    // Jeder Knoten, auf den das Skript hört, hat Bit 25 und ist Saatknoten der Region unter seinem Punkt.
    for (const char* note : {"SS1", "SS2", "SS4", "SS5", "SS7", "SS8", "Look", "NoLook"}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        REQUIRE(n != nav::kNoIndex);
        CHECK((mesh.node(n).flags & MissionController::kTriggerNodeFlag) != 0);
        const auto r = mesh.region_at(mesh.node(n).pos);
        if (!r) {
            test::fail(__FILE__, __LINE__, std::string("keine Region unter ") + note);
            continue;
        }
        CHECK_EQ(mesh.region(*r).node, n);
    }
    // Mauern und RZone tragen kein Bit 25.
    CHECK((mesh.node(mesh.find_by_note("Wall4")).flags & MissionController::kTriggerNodeFlag) == 0);
    // Steuerung mit dem echten Netz: Einheit läuft von SS1 nach SS2 und löst "node:SS2" aus.
    const LevelEntry level{5, "C1M1A"};
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    MissionController::Links l;
    l.log = [](std::string_view) {};
    MissionController c({level, units, events, rng}, std::move(l));
    c.set_nav(&mesh);
    Unit u;
    u.side = Side::Human;
    u.place(mesh.node(mesh.find_by_note("SS1")).pos, 0);
    const UnitId id = units.add(u);
    c.create();
    uint64_t cursor = events.next_seq();
    std::vector<std::string> seen;
    const auto run = [&] {
        events.begin_tick(events.tick() + 1);
        c.tick(kTick);
        events.read(cursor, [&](const GameEvent& e) {
            if (e.kind == EventKind::ScriptSignal && e.unit == id) seen.push_back(e.text);
        });
    };
    run();
    units.find(id)->position = mesh.node(mesh.find_by_note("SS2")).pos;
    run();
    const std::vector<std::string> want = {"node:SS1", "node:SS2"};
    CHECK(seen == want);
}

namespace {

// Was der Weg zum Sieg mit Steuerung und Wegnetz braucht: die Spielfigur bewegen und Zeit laufen lassen.
struct Drive {
    MissionController& c;
    game::units::UnitList& units;
    game::EventQueue& events;
    const nav::NavMesh& mesh;
    const std::vector<std::string>& lines;
    Unit& u;
    UnitId id = kNoUnit;
    uint64_t tick = 0;

    vec3 at(const char* note) const { return mesh.node(mesh.find_by_note(note)).pos; }
    void run(double seconds) {
        for (int i = 0; i < static_cast<int>(std::lround(seconds * 30)); ++i) {
            events.begin_tick(++tick);
            c.tick(kTick);
        }
    }
    bool logged(std::string_view s) const { return std::find(lines.begin(), lines.end(), s) != lines.end(); }
    void go(const char* note, float speed) {
        u.velocity = {speed, 0, 0};
        u.position = at(note);
    }
};

// SS1 bis Ziel 8 (Berserk).
void drive_to_objective_8(Drive& d) {
    MissionController& c = d.c;
    Unit& u = d.u;
    d.run(5.5);  // SS1 nach 1 s, Ende nach 3 s, Dialogzeit 1 s
    CHECK_EQ(c.status().objective, 2);
    d.go("SS2", 3);
    d.run(4.5);
    CHECK(d.logged("C1M1A: Play SS2 dialogue"));
    d.go("Look", 3);
    d.run(0.1);
    d.events.push(EventKind::CameraRotated);
    d.run(4.5);
    CHECK(d.logged("C1M1A: Play SS9 dialogue"));
    d.go("SS4", 3);
    d.run(3.2);
    CHECK_EQ(c.status().objective, 3);
    u.velocity = {};
    d.run(4.5);
    CHECK_EQ(c.status().objective, 4);
    u.behaviour = Behaviour::Stealth;
    d.run(4.5);
    d.go("SS5", 3);
    d.run(3.2);
    CHECK_EQ(c.status().objective, 5);
    u.velocity = {};
    d.run(4.5);
    CHECK_EQ(c.status().objective, 6);
    u.behaviour = Behaviour::Aggressive;
    d.run(4.5);
    d.go("SS7", 3);
    d.run(0.1);
    CHECK_EQ(c.status().objective, 7);
    u.velocity = {};
    d.run(4.5);
    CHECK_EQ(c.status().objective, 8);
    u.behaviour = Behaviour::Berserk;
    d.run(4.5);
}

// Tod des Arbeiter-Bugs, SS8, Sieg.
void drive_to_win(Drive& d) {
    MissionController& c = d.c;
    const auto* script = dynamic_cast<const C1m1aScript*>(c.script());
    REQUIRE(script != nullptr);
    Unit* worker = d.units.find(script->worker_bug());
    REQUIRE(worker != nullptr);
    worker->flags |= game::units::UnitDead;
    d.events.push(EventKind::UnitKilled, worker->id, d.id, worker->type);
    d.run(4.5);
    CHECK_EQ(c.status().objective, 9);
    d.go("SS8", 0);
    d.run(4.5);
    CHECK(d.logged("C1M1A: Mission completed"));
    CHECK(c.outcome() == MissionOutcome::Won);
    CHECK_EQ(c.status().outcome_reason, std::string("Mission completed"));
    CHECK(!d.logged("C1M1A: Player failed in objective 3 ()"));
    CHECK_EQ(script->failed_count(), 0);
}

}  // namespace

TEST("mission: C1M1A mit Steuerung und Wegnetz von c1m1a bis zum Sieg (Vorgaben ohne Engine)") {
    // Ganze Kette ohne Attrappe: MissionController lädt das Skript nach der Klasse, Dialoge enden nach der Vorgabe
    // (13.11, 3 s), Knoten lösen über die Regionen des echten Wegnetzes aus. Der Test bewegt nur die Spielfigur
    // (Lage, Geschwindigkeit, Modus) und meldet den Tod des Arbeiter-Bugs wie Bewegung, HUD und Waffen im Spiel.
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    nav::NavMesh mesh = navtest::load_mesh(dir, "c1m1a");
    const LevelEntry* level = level_by_name(level_table(), "C1M1A");
    REQUIRE(level != nullptr);
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    std::vector<std::string> lines;
    MissionController::Links l;
    l.log = [&](std::string_view s) { lines.emplace_back(s); };
    MissionController c({*level, units, events, rng}, std::move(l));
    c.set_nav(&mesh);
    Unit cadet;
    cadet.side = Side::Human;
    cadet.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
    cadet.place(mesh.node(mesh.find_by_note("SS1")).pos, 0);
    const UnitId id = units.add(cadet);
    REQUIRE(c.load_script());
    c.create();
    Drive d{c, units, events, mesh, lines, *units.find(id), id};
    drive_to_objective_8(d);
    drive_to_win(d);
}
