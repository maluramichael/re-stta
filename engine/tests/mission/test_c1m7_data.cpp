// Datentests des Missionsskripts C1M7 (mission/scripts/c1m7.h) mit RESTTA_DATA: Tabellen, Logmarken und
// Code-Konstanten gegen die Exe, Knoten und Kanten im Wegnetz von c1m7 und Labels in der Platzierung. Die Abläufe mit
// der Attrappe stehen in test_c1m7.cpp.
#include "dialogue_check.h"
#include "test.h"
#include "test_exe_code.h"
#include "test_nav_load.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/scripts/c1m7.h"
#include "nav/nav_mesh.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;

namespace {

// Logmarken, die das Skript wörtlich schreibt (Formate mit Platzhaltern wie in der Exe), ohne Zeilenumbruch.
constexpr std::pair<uint32_t, const char*> kMarks[] = {
    {0x5752b8, "C1M7: Create"},
    {0x57522c, "C1M7: Destroy"},
    {0x575374, "C1M7: Set retrieval zone"},
    {0x57523c, "C1M7: Play battle music"},
    {0x5752c8, "C1M7: Create in game units"},
    {0x5752e4, "C1M7: Found Escort trooper UnitID=%d"},
    {0x575314, "C1M7: Found Sigma5 trooper <%s> UnitID=%d"},
    {0x575354, "C1M7: Initialise Event icons"},
    {0x575780, "C1M7: Protect Sigma 5"},
    {0x575798, "C1M7: Protect escorts"},
    {0x575a7c, "C1M7: %s Wall links"},
    {0x5753e4, "C1M7: Begin mission"},
    {0x575168, "C1M7: Dropship landed"},
    {0x575148, "C1M7: Landing point (%f,%f,%f)"},
    {0x575a44, "C1M7: Find Drip Nodes"},
    {0x575a5c, "C1M7: Drip Node found"},
    {0x575884, "C1M7: Make Strike team non-passive"},
    {0x575850, "C1M7: Squad1 Slot=%d UnitID=%d set to non-passive"},
    {0x57581c, "C1M7: Squad2 Slot=%d UnitID=%d set to non-passive"},
    {0x5757e8, "C1M7: Squad3 Slot=%d UnitID=%d set to non-passive"},
    {0x5757b0, "C1M7: Specialist Slot=%d UnitID=%d set to non-passive"},
    {0x575210, "C1M7: Dialog timer cleared"},
    {0x57574c, "C1M7: Play SS1 dialogue"},
    {0x575730, "C1M7: Play SS2 dialogue"},
    {0x575714, "C1M7: Play SS3 crash sound"},
    {0x5756f8, "C1M7: Play SS4 dialogue"},
    {0x5756d8, "C1M7: Tanker triggered (SS5)"},
    {0x5756b0, "C1M7: Rescue DeSilva triggered (SS6)"},
    {0x57568c, "C1M7: DeSilva deactivates beacon"},
    {0x575618, "C1M7: Play SS7 dialogue (Zim distress call)"},
    {0x575648, "C1M7: Play SS7B dialogue (Barrie responds to Zim distress call)"},
    {0x5755ec, "C1M7: Spitters attacking Sigma5 triggered"},
    {0x575b18, "C1M7: Left  spitters attack Sigma5 = %d"},
    {0x575aec, "C1M7: Right spitters attack Sigma5 = %d"},
    {0x5755c4, "C1M7: Found Zima and Sigma5 troopers"},
    {0x5755a4, "C1M7: Zim deactivates beacon"},
    {0x575584, "C1M7: Prepare to haul brain"},
    {0x575768, "C1M7: Enable Sigma5"},
    {0x575aac, "C1M7: Make Sigma5 non-passive"},
    {0x575acc, "C1M7: Make Escorts non-passive"},
    {0x575530, "C1M7: Haul the brain away (SS8)"},
    {0x5758e8, "C1M7: Sigma5 begins hauling brain to exit"},
    {0x575554, "C1M7: Set 2nd camera shot for hauling sequence"},
    {0x5754fc, "C1M7: Camera shot for hauling sequence finished"},
    {0x575964, "C1M7: Send Zim to exit"},
    {0x5754a4, "C1M7: Play SS8 dialogue (Cleared for retrieval)"},
    {0x575484, "C1M7: Retrieval boat landed"},
    {0x5758a8, "C1M7: Enable escorts"},
    {0x5754d8, "C1M7: Create flares for retrieval"},
    {0x575454, "C1M7: Play SS9 dialogue (Rouch necks dialogue)"},
    {0x5753bc, "C1M7: Player troopers retrieved"},
    {0x575434, "C1M7: Retrieval escort leave"},
    {0x5758c0, "C1M7: Send escorts to retrieval zone"},
    {0x575418, "C1M7: Play victory music"},
    {0x5751ec, "C1M7: Escort retrieved UnitID=%d"},
    {0x575390, "C1M7: Retrieval escort troopers retrieved"},
    {0x5753fc, "C1M7: Mission completed"},
    {0x5750c4, "C1M7: Terran unit killed UnitID=%d"},
    {0x575090, "C1M7: Mission failed - special character killed."},
    {0x575120, "C1M7: Lieutenant killed."},
    {0x5750e8, "C1M7: Spit bug killed"},
    {0x575100, "C1M7: Terran awake UnitID=%d"},
    {0x5751c8, "C1M7: Bug hole destroyed wave=%d"},
    {0x5751a4, "C1M7: Bug hole wave 1 destroyed"},
    {0x575180, "C1M7: Bug hole wave 2 destroyed"},
    {0x575b9c, "C1M7: Halt mission"},
    {0x575038, "C1M7: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
    {0x575000, "C1M7: End dialog C1M7_Dialogue_SS1 (DeSilva report)"},
    {0x574fcc, "C1M7: End dialog C1M7_Dialogue_SS2 (Barrie report)"},
    {0x574f90, "C1M7: End dialog C1M7_Dialogue_SS4 (DeSilva distress call)"},
    {0x574f70, "C1M7: DeSilva activates beacon"},
    {0x574f38, "C1M7: End dialog C1M7_Dialogue_SS6 (DeSilva rescued)"},
    {0x574f00, "C1M7: End dialog C1M7_Dialogue_SS7 (Zim distress call)"},
    {0x574eb4, "C1M7: End dialog C1M7_Dialogue_SS7B (Barrie responds to Zim distress call)"},
    {0x574e94, "C1M7: Barrie activates beacon"},
    {0x574e58, "C1M7: End dialog C1M7_Dialogue_SS8 (Cleared for retrieval)"},
    {0x574dec, "C1M7: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
};

void check_point(const test::ExeImage& exe, const C1m7Point& p) {
    CHECK_EQ(exe.f32(p.address + 0), p.p.x);
    CHECK_EQ(exe.f32(p.address + 4), p.p.y);
    CHECK_EQ(exe.f32(p.address + 8), p.p.z);
}

// Dialoge, Punkte und Kamerahalte am Stück.
void check_dialogues_and_points(const test::ExeImage& exe) {
    const auto dialogues = c1m7_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m7DialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m7Dialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i) + 1);
        CHECK_EQ(d.address, 0x5749c8u + static_cast<uint32_t>(i) * 24);
        test_mission::check_dialogue_head(exe, d.address, d.def);
    }
    for (size_t i = 0; i < c1m7_flares().size(); ++i) {
        CHECK_EQ(c1m7_flares()[i].address, 0x574a88u + static_cast<uint32_t>(i) * 12);
        check_point(exe, c1m7_flares()[i]);
    }
    for (size_t i = 0; i < c1m7_escort_targets().size(); ++i) {
        CHECK_EQ(c1m7_escort_targets()[i].address, 0x574ab8u + static_cast<uint32_t>(i) * 12);
        check_point(exe, c1m7_escort_targets()[i]);
    }
    for (size_t i = 0; i < c1m7_sigma5_targets().size(); ++i) {
        CHECK_EQ(c1m7_sigma5_targets()[i].address, 0x574b28u + static_cast<uint32_t>(i) * 12);
        check_point(exe, c1m7_sigma5_targets()[i]);
    }
    const auto keys = c1m7_camera_keys();
    for (size_t i = 0; i < keys.size(); ++i) {
        const C1m7CameraKey& k = keys[i];
        CHECK_EQ(k.eye_address, 0x574cc8u + static_cast<uint32_t>(i) * 12);
        CHECK_EQ(k.rotation_address, 0x574d10u + static_cast<uint32_t>(i) * 16);
        CHECK_EQ(exe.f32(k.eye_address + 0), k.eye.x);
        CHECK_EQ(exe.f32(k.eye_address + 4), k.eye.y);
        CHECK_EQ(exe.f32(k.eye_address + 8), k.eye.z);
        CHECK_EQ(exe.f32(k.rotation_address + 0), k.rotation.x);
        CHECK_EQ(exe.f32(k.rotation_address + 4), k.rotation.y);
        CHECK_EQ(exe.f32(k.rotation_address + 8), k.rotation.z);
        CHECK_EQ(exe.f32(k.rotation_address + 12), k.rotation.w);
    }
}

// Zahlen in .data und der Eintrag der Leveltabelle.
void check_values(const test::ExeImage& exe, const C1m7Values& v) {
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c3b0), v.camera2_seconds);
    CHECK_EQ(exe.f32(0x55c890), v.camera_end_seconds);
    CHECK_EQ(exe.f32(0x55c4e0), v.ss1_seconds);
    CHECK_EQ(exe.f32(0x55c310), v.ss2_seconds);
    CHECK_EQ(exe.f32(0x55c4e4), v.ss4_seconds);
    CHECK_EQ(exe.f32(0x55c4c4), v.ss7_seconds);
    CHECK_EQ(exe.f32(0x55c6b8), v.ss7b_seconds);
    CHECK_EQ(exe.f32(0x55c30c), v.zone_timer_seconds);
    CHECK_EQ(exe.f32(0x55c570), v.second_shot_seconds);
    CHECK_EQ(exe.f32(0x55c3bc), v.shot_end_seconds);
    CHECK_EQ(exe.f32(0x55c344), v.flares_seconds);
    CHECK_EQ(exe.f32(0x55c3b0), v.complete_seconds);
    CHECK_EQ(exe.f32(0x55c55c), v.stop_speed_sq);
    CHECK_EQ(exe.f32(0x55c568), v.target_dist_sq);
    CHECK_EQ(exe.f32(0x55c8b0), v.escort_near_dist_sq);
    CHECK_EQ(exe.f32(0x55c8b4), v.spitter_dist_sq);
    CHECK_EQ(exe.f32(0x55c740), v.scatter_dist_sq);
    CHECK_EQ(exe.f32(0x55c89c), v.exit_y);
    CHECK_EQ(exe.f32(0x55c6d4), v.fade_scale);
    CHECK_EQ(exe.f32(0x55c898), v.exit_sound_y);
    CHECK_EQ(exe.f32(0x55c8a4), v.brain_exit_y);
    CHECK_EQ(exe.f32(0x55c354), v.drip_z);
    CHECK_EQ(exe.i32(0x596478 + 9 * 200 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + 9 * 200 + 4)), std::string("C1M7"));
    for (const C1m7Point* p : {&v.desilva_position, &v.desilva_facing, &v.haul_direction, &v.zim_target, &v.zim_exit,
                               &v.brain_position, &v.rockwall_position, &v.rockwall_facing, &v.flare_direction,
                               &v.zone_a, &v.zone_b, &v.spitter_centre, &v.zim_beacon, &v.scatter_centre})
        check_point(exe, *p);
    for (int zone = 0; zone < 2; ++zone)
        for (const C1m7Point& p : c1m7_scatter_points(zone)) check_point(exe, p);
}

void check_code(const test::ExeImage& exe, const C1m7Values& v) {
    // Zahlen im Code: Bytefolge innerhalb der Funktion.
    const test_mission::CodeIn in_code{exe};
    const auto le = test_mission::le32;
    const auto lef = test_mission::le32f;
    CHECK(in_code(0x4d1380, 227, lef(0x68, static_cast<float>(v.landing_camera_seconds))));
    CHECK(in_code(0x4d1380, 227, le(0x68, static_cast<uint32_t>(v.landing_sound))));
    CHECK(in_code(0x4d0f80, 995, lef(0x68, static_cast<float>(v.second_camera_seconds))));
    CHECK(in_code(0x4d3390, 73, lef(0x68, static_cast<float>(v.haul_camera_seconds))));
    CHECK(in_code(0x4d3460, 56, lef(0x68, static_cast<float>(v.haul_camera_seconds))));
    CHECK(in_code(0x4d1f90, 173, lef(0x68, v.zone_radius)));
    CHECK(in_code(0x4d1470, 1576, lef(0x68, v.flare_net_radius)));
    CHECK(in_code(0x4d1470, 1576, le(0x68, static_cast<uint32_t>(v.crash_sound))));
    CHECK(in_code(0x4d3620, 95, le(0x68, static_cast<uint32_t>(v.desilva_type))));
    CHECK(in_code(0x4d0bc0, 265, le(0, static_cast<uint32_t>(v.rockwall_type))));
    CHECK(in_code(0x4cffb0, 3047, {0x83, 0xfb, static_cast<uint8_t>(v.spitbug_type)}));
    CHECK(in_code(0x4cffb0, 3047, le(0x68, static_cast<uint32_t>(v.beacon_sound))));
    CHECK(in_code(0x4cffb0, 3047, le(0x68, static_cast<uint32_t>(v.objective_base))));
    CHECK(in_code(0x4cffb0, 3047, le(0x68, static_cast<uint32_t>(v.fail_line))));
    CHECK(in_code(0x4d22b0, 127, le(0, static_cast<uint32_t>(v.haul_sound_a))));
    CHECK(in_code(0x4d22b0, 127, le(0, static_cast<uint32_t>(v.haul_sound_b))));
    CHECK(in_code(0x4d3200, 104, le(0x68, static_cast<uint32_t>(v.drip_sound))));
}

// Sequenzen, Namen und Notizen der Knoten.
void check_names(const test::ExeImage& exe) {
    REQUIRE(c1m7_sequences().size() == static_cast<size_t>(kC1m7SequenceCount));
    for (size_t i = 0; i < c1m7_sequences().size(); ++i) {
        const C1m7Sequence& s = c1m7_sequences()[i];
        CHECK_EQ(s.index, static_cast<int32_t>(i));
        CHECK_EQ(exe.cstring(s.path_address), std::string(s.path));
    }
    CHECK_EQ(c1m7_sequence(kC1m7SeqInit)->path_address, 0x575298u);
    CHECK_EQ(c1m7_sequence(kC1m7SeqSs5)->path_address, 0x575278u);
    CHECK_EQ(c1m7_sequence(kC1m7SeqSs6)->path_address, 0x575258u);
    // c1m7_set_retrieval_zone_4d0f30: push 1, push 1, push esi vor table_add_entry_4f2a80 (Schalter 0x3).
    const test_mission::CodeIn in_code{exe};
    CHECK(in_code(0x4d0f30, 74, {0x6a, 0x01, 0x6a, 0x01, 0x56}));
    CHECK_EQ(exe.cstring(0x564a20), std::string(kC1m7BrainPath));
    CHECK_EQ(exe.cstring(0x575914), std::string(kC1m7FlarePath));
    CHECK_EQ(exe.cstring(0x575350), std::string(kC1m7Zim));
    CHECK_EQ(exe.cstring(0x575348), std::string(kC1m7Troop));
    CHECK_EQ(exe.cstring(0x57530c), std::string(kC1m7Escort));
    CHECK_EQ(exe.cstring(0x575b54), std::string(kC1m7DeSilva));
    CHECK_EQ(exe.cstring(0x5753e0), std::string(kC1m7LandingZone));
    CHECK_EQ(exe.cstring(0x575a3c), std::string(kC1m7Drip));
    CHECK_EQ(exe.cstring(0x575a74), std::string(kC1m7Wall));
    CHECK_EQ(exe.cstring(0x575b4c), std::string(kC1m7Left));
    CHECK_EQ(exe.cstring(0x575b44), std::string(kC1m7Right));
    CHECK_EQ(exe.cstring(0x56ddcc), std::string(kC1m7RZone));
    CHECK_EQ(exe.cstring(0x57513c), std::string(kC1m7Launch));
    for (const auto& [addr, note] : std::vector<std::pair<uint32_t, std::string>>{{0x5690b8, "SS1"},
                                                                                  {0x56ddb8, "SS2"},
                                                                                  {0x56dd80, "SS3"},
                                                                                  {0x56dd68, "SS4"},
                                                                                  {0x56fc4c, "SS5"},
                                                                                  {0x570d4c, "SS6"},
                                                                                  {0x56dd50, "SS7"},
                                                                                  {0x56fc48, "SS8"}})
        CHECK_EQ(exe.cstring(addr), note);
}

// Knoten, auf die das Skript hört bzw. die es sucht. Bit 25 (0x2000000, MissionController::kTriggerNodeFlag)
// tragen die Auslöser SS1 bis SS8 und RZone.
void check_nodes(const nav::NavMesh& mesh) {
    for (const char* note : {"SS1", "SS2", "SS5", "SS6", "SS7", "SS8", "RZone"}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        if (n == nav::kNoIndex) {
            test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + note);
            continue;
        }
        CHECK((mesh.node(n).flags & 0x2000000u) != 0);
    }
    for (const char* note : {"LZ", "Left", "Right", "Drip", "Wall"}) {
        if (mesh.find_by_note(note) == nav::kNoIndex)
            test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + note);
    }
    int drips = 0;
    mesh.for_each_by_note("Drip", [&](nav::NodeIndex) {
        ++drips;
        return true;
    });
    CHECK(drips > 0);
}

// Platzierung: Zim, "Troop01" bis "Troop05", vier Begleiter; DeSilva legt das Skript an.
void check_placement(const std::string& dir) {
    const LevelEntry* level = level_by_name(level_table(), "C1M7");
    REQUIRE(level != nullptr);
    CHECK_EQ(level->script_class, 14);
    const game::units::TypeCatalog types(game::units::type_table());
    const files::FileSystem fs(dir);
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    std::map<std::string, int> labels;
    for (const PlacementUnit& u : files->placement->units) {
        if (u.data_file < 0) continue;
        const auto& label = files->data_files[static_cast<size_t>(u.data_file)].unit.label;
        if (!label) continue;
        ++labels[*label];
        // c1m7_check_velocity_distance_4d2470 misst räumlich (z zählt) gegen Ziele mit z = 0 (0x574b28): die
        // Sigma-5-Soldaten stehen in der Platzierung höchstens 4 m darüber, das Bergen ist also erreichbar.
        if (label->size() == 7 && files::iequals(std::string_view(*label).substr(0, 5), kC1m7Troop)) {
            const int i = (*label)[6] - '1';
            if (i >= 0 && i < 5)
                CHECK(std::abs(u.position.z - c1m7_sigma5_targets()[static_cast<size_t>(i)].p.z) < 4.0f);
        }
    }
    int zim = 0, escorts = 0;
    for (const auto& [l, n] : labels) {
        if (files::iequals(l, kC1m7Zim)) zim += n;
        if (files::iequals(l, kC1m7Escort)) escorts += n;
    }
    CHECK_EQ(zim, 1);
    CHECK_EQ(escorts, 4);
    for (int i = 1; i <= 5; ++i) {
        char l[16];
        std::snprintf(l, sizeof l, "Troop%02d", i);
        CHECK_EQ(labels[l], 1);
    }
    // Spucker der Platzierung um 0x574c98: Typ 0x18 ist ST_UNIT_TYPE_BUG_SPITBUG.
    CHECK_EQ(types.name_of(c1m7_values().spitbug_type), std::string_view("ST_UNIT_TYPE_BUG_SPITBUG"));
    CHECK_EQ(types.name_of(c1m7_values().desilva_type), std::string_view("ST_UNIT_TYPE_TERRAN_MI_ENSIGN_DESILVA"));
    CHECK_EQ(types.name_of(c1m7_values().rockwall_type), std::string_view("ST_UNIT_TYPE_PE_ROCKWALL_C1M7"));
    CHECK_EQ(types.name_of(c1m7_values().bughole_type), std::string_view("ST_UNIT_TYPE_PE_BUGHOLE"));
}

}  // namespace

TEST("mission: C1M7 Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    check_dialogues_and_points(exe);
    const C1m7Values& v = c1m7_values();
    check_values(exe, v);
    check_code(exe, v);
    check_names(exe);
    for (const auto& [addr, text] : kMarks) CHECK_EQ(exe.cstring(addr), std::string(text) + "\n");
    CHECK_EQ(exe.cstring(0x575aa0), std::string("Enabling"));
    CHECK_EQ(exe.cstring(0x575a94), std::string("Disabling"));
}

TEST("mission: C1M7 Knoten im Wegnetz und Labels in der Platzierung von c1m7") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const nav::NavMesh mesh = navtest::load_mesh(dir, "c1m7");
    check_nodes(mesh);
    check_placement(dir);
}

TEST("mission: C1M7 Grube von Sigma 5 nur über Kanten der Kostenklasse 3 (0x20 mit 4)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const nav::NavMesh mesh = navtest::load_mesh(dir, "c1m7");
    // Ziel von Sigma-5-Soldat 4 und Startplatz von "Troop05" liegen in verschiedenen Regionen; die Kanten dazwischen
    // haben Kostenklasse 3, die Vorgabe der Wegsuche ist 1: ohne die Wirkung der Marke findet die Bewegung keinen Weg.
    const auto to = mesh.region_at(c1m7_sigma5_targets()[4].p);
    const auto from = mesh.region_at(vec3{903.5f, 1207.7f, 0.8f});
    REQUIRE(to.has_value());
    REQUIRE(from.has_value());
    REQUIRE(*to != *from);
    const nav::NodeIndex a = mesh.region(*from).node, b = mesh.region(*to).node;
    int links = 0;
    for (const nav::LinkIndex l : mesh.node(a).links) {
        const nav::NavLink& link = mesh.links()[l];
        if (link.other(a) != b) continue;
        ++links;
        CHECK_EQ(link.cost_class, 3);
    }
    CHECK_EQ(links, 1);
}
