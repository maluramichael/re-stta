// Datentests des Missionsskripts C1M3 (mission/scripts/c1m3.h) mit RESTTA_DATA: Tabellen, Logmarken und
// Code-Konstanten gegen die Exe, Zieltexte in der Locale, Rückholzone und Plasma-Bugs von c1m3, Einträge und
// Kamerakomponenten der Sequenzen. Die Abläufe mit der Attrappe stehen in test_c1m3.cpp.
#include "dialogue_check.h"
#include "test.h"
#include "test_c1_files.h"
#include "test_c1_host.h"
#include "test_exe_code.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/scripts/c1m3.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace restta::mission::scripts;

namespace {

constexpr uint32_t kHandler = 0x4b2fe0;  // fn_4b2fe0
constexpr uint32_t kHandlerSize = 2944;
constexpr uint32_t kEvents = 0x4b3d30;  // fn_4b3d30
constexpr uint32_t kEventsSize = 671;

void check_dialogues(const test::ExeImage& exe) {
    const test_mission::CodeIn in_code{exe};
    const auto le32 = test_mission::le32;
    // Dialoge ab 0x56dec0, je push in fn_4b3d30 bzw. cmp in fn_4b2fe0.
    for (size_t i = 0; i < c1m3_dialogues().size(); ++i) {
        const C1m3Dialogue& d = c1m3_dialogues()[i];
        CHECK_EQ(d.address, 0x56dec0u + static_cast<uint32_t>(i) * 24);
        test_mission::check_dialogue_head(exe, d.address, d.def);
        CHECK(in_code(kEvents, kEventsSize, le32(0x68, d.address)));
        CHECK(in_code(kHandler, kHandlerSize, le32(0, d.address)));
        // Ende: "C1M3: End dialog <Name> (" (Beschreibung in der Klammer nicht im Repo, Entscheidung 13.15).
        const std::string end = exe.cstring(d.end_log);
        const std::string want = "C1M3: End dialog " + std::string(d.name) + " (";
        CHECK_EQ(end.substr(0, want.size()), want);
        CHECK(end.size() > want.size() + 2 && end.substr(end.size() - 2) == ")\n");
    }
    for (const C1m3Sequence& s : c1m3_sequences()) {
        CHECK_EQ(exe.cstring(s.address), std::string(s.path));
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, s.address)));
    }
}

void check_troopers(const test::ExeImage& exe) {
    const test_mission::CodeIn in_code{exe};
    const auto le32 = test_mission::le32;
    // Verwundete.
    for (size_t i = 0; i < c1m3_troopers().size(); ++i) {
        const C1m3Trooper& t = c1m3_troopers()[i];
        const uint32_t p = 0x56dfb0 + static_cast<uint32_t>(i) * 12, d = 0x56dff8 + static_cast<uint32_t>(i) * 12;
        CHECK_EQ(exe.f32(p), t.position.x);
        CHECK_EQ(exe.f32(p + 4), t.position.y);
        CHECK_EQ(exe.f32(p + 8), t.position.z);
        CHECK_EQ(exe.f32(d), t.direction.x);
        CHECK_EQ(exe.f32(d + 4), t.direction.y);
        CHECK_EQ(exe.f32(d + 8), t.direction.z);
        CHECK_EQ(exe.f32(0x56e040 + static_cast<uint32_t>(i) * 4), t.health);
        CHECK_EQ(exe.u32(0x56df94 + static_cast<uint32_t>(i) * 4), t.name_address);
        CHECK_EQ(exe.cstring(t.name_address), std::string(t.name));
        // fn_4b4c50: push face und push type je Fall; Lage und Richtung als push.
        CHECK(in_code(0x4b4c50, 539, {0x6a, static_cast<uint8_t>(t.face)}));
        CHECK(in_code(0x4b4c50, 539, {0x6a, static_cast<uint8_t>(t.type)}));
        CHECK(in_code(0x4b4c50, 539, le32(0x68, p)));
        CHECK(in_code(0x4b4c50, 539, le32(0x68, d)));
    }
    CHECK(in_code(0x4b4c50, 539, le32(0x68, 0x9c)));
    CHECK(in_code(0x4b4c50, 539, le32(0x68, 0xac)));
}

void check_values(const test::ExeImage& exe) {
    const test_mission::CodeIn in_code{exe};
    const auto le32 = test_mission::le32;
    const auto lef = test_mission::le32f;
    // Lagerfeuer und Landung.
    for (size_t i = 0; i < c1m3_fires().size(); ++i) {
        const uint32_t a = 0x56df38 + static_cast<uint32_t>(i) * 16;
        CHECK_EQ(exe.f32(a), c1m3_fires()[i].x);
        CHECK_EQ(exe.f32(a + 4), c1m3_fires()[i].y);
        CHECK_EQ(exe.f32(a + 8), c1m3_fires()[i].z);
    }
    const C1m3Values& v = c1m3_values();
    CHECK_EQ(exe.f32(0x56df38), v.landing_point.x);
    CHECK_EQ(exe.f32(0x56df88), v.landing_direction.x);
    CHECK_EQ(exe.f32(0x56df8c), v.landing_direction.y);
    CHECK_EQ(exe.f32(0x56df90), v.landing_direction.z);
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c3b0), v.ss1a_seconds);
    CHECK_EQ(exe.f32(0x55c844), v.completed_seconds);
    CHECK_EQ(exe.f32(0x55c848), v.timer_min_seconds);
    CHECK_EQ(exe.f32(0x55c4ac), v.rand_scale);
    CHECK_EQ(exe.f32(0x55c3ec), v.effect_period_min);
    CHECK_EQ(exe.f32(0x55c310), v.explosion_height);
    CHECK_EQ(exe.f32(0x55c640), v.far_offset);
    CHECK_EQ(exe.f32(0x55c47c), v.full_turn);
    CHECK_EQ(exe.f32(0x55c52c), v.near_offset);
    CHECK_EQ(exe.f32(0x55c318), v.wake_distance_sq);
    CHECK(in_code(kEvents, kEventsSize, lef(0x68, static_cast<float>(v.retrieval_seconds))));
    CHECK(in_code(kEvents, kEventsSize, {0x6a, static_cast<uint8_t>(v.retrieval_music)}));
    CHECK(in_code(0x4b4f60, 1020, lef(0, v.flare_height)));
    CHECK(in_code(0x4b4490, 1054, lef(0x68, v.fire_light_radius)));
    CHECK(in_code(0x4b4490, 1054, lef(0x68, v.fire_light_range)));
    CHECK(in_code(0x4b4490, 1054, le32(0x68, static_cast<uint32_t>(v.fire_sound))));
    CHECK(in_code(0x4b4200, 100, {0x83, 0x78, 0x1c, static_cast<uint8_t>(v.plasma_type)}) ||
          in_code(0x4b4200, 100, {0x83, 0x79, 0x1c, static_cast<uint8_t>(v.plasma_type)}) ||
          in_code(0x4b4200, 100, {0x83, 0x7e, 0x1c, static_cast<uint8_t>(v.plasma_type)}) ||
          in_code(0x4b4200, 100, {0x83, 0x7f, 0x1c, static_cast<uint8_t>(v.plasma_type)}));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.awake_sound))));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.sound_group))));
    const int level = level_index(level_table(), "C1M3");
    REQUIRE(level >= 0);
    CHECK_EQ(exe.i32(0x596478 + static_cast<uint32_t>(level) * 200 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + static_cast<uint32_t>(level) * 200 + 4)), std::string("C1M3"));
    CHECK_EQ(exe.cstring(0x56e900), std::string(kC1m3TrooperEntry));
    CHECK_EQ(exe.cstring(0x56e440), std::string("%s (%d %s)"));
    // Klasse 10 mit diesem Handler und 0x170 Byte Daten.
    CHECK(in_code(0x4b2f80, 0x53, le32(0, kHandler)));
    CHECK(in_code(0x4b2f80, 0x53, le32(0, 0x170)));
}

void check_marks(const test::ExeImage& exe) {
    // Logmarken, die das Skript wörtlich schreibt.
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x56e5e8, "C1M3: Create"},
        {0x56e5f8, "C1M3: Destroy"},
        {0x56e870, "C1M3: Set retrieval zone"},
        {0x56e574, "C1M3: Play battle music"},
        {0x56e784, "C1M3: Create in game units"},
        {0x56e7e0, "C1M3: Find Special Units"},
        {0x56e7fc, "C1M3: Found plasma bug UnitID=%3d"},
        {0x56e820, "C1M3: ERROR - increment C1M3_MAX_PLASMA_BUGS"},
        {0x56e7bc, "C1M3: Found %d wounded troopers"},
        {0x56e7a0, "C1M3: Found %d plasma bugs"},
        {0x56e850, "C1M3: Initialise Event icons"},
        {0x56e608, "C1M3: Begin mission"},
        {0x56e540, "C1M3: Dropship landed"},
        {0x56e508, "C1M3: Landing point (%f,%f,%f) direction (%f %f %f) "},
        {0x56e91c, "C1M3: Begin camp fire scene"},
        {0x56e93c, "C1M3: Smoke created (%12.6f %12.6f %12.6f)"},
        {0x56e8d8, "C1M3: Setting unit position for <%s>"},
        {0x56e558, "C1M3: Dialog timer cleared"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
}

void check_marks_retrieval(const test::ExeImage& exe) {
    // Weitere Logmarken: Dialoge, Rückholung, Ereignisse.
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x56e768, "C1M3: Play SS1A dialogue"},
        {0x56e744, "C1M3: Found all wounded troopers"},
        {0x56e728, "C1M3: Play SS1B dialogue"},
        {0x56e70c, "C1M3: Play SS3 dialogue"},
        {0x56e6f0, "C1M3: Play SS4 dialogue"},
        {0x56e6d4, "C1M3: Play SS2 dialogue"},
        {0x56e6b4, "C1M3: Cleared for retrieval"},
        {0x56e674, "C1M3: Start retrieval sequence"},
        {0x56e694, "C1M3: Retrieval boat landed"},
        {0x56e658, "C1M3: Play retrieval out"},
        {0x56e63c, "C1M3: Play victory music"},
        {0x56e620, "C1M3: Mission completed"},
        {0x56e3e0, "C1M3: Terran awake UnitID=%d"},
        {0x56e4e4, "C1M3: Terran unit killed UnitID=%d"},
        {0x56e4c0, "C1M3: Wounded trooper <%s> killed"},
        {0x56e400, "C1M3: Lieutenant killed."},
        {0x56e41c, "C1M3: Bug hole destroyed wave=%d"},
        {0x56e494, "C1M3: Plasma bug killed ID=%d (%d left)"},
        {0x56e46c, "C1M3: Hide pointer %d for unitID=%d"},
        {0x56e44c, "C1M3: All plasma bugs killed"},
        {0x56e20c, "C1M3: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x56e28c, "C1M3: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
        {0x56e264, "C1M3: Final Retrieval sequence ended."},
        {0x56e250, "C1M3: Flyby ended."},
        {0x56e3b0, "C1M3: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL."},
        {0x56e37c, "C1M3:   SGF_C1M3_RETRIEVAL_START %s."},
        {0x56e350, "C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL %s."},
        {0x56e31c, "C1M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."},
        {0x56e2f4, "C1M3: Mission failed - time elapsed."},
        {0x56e9b4, "C1M3: Halt mission"},
        {0x56e994, "C1M3: Timer stopped at %8.4f"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
    CHECK_EQ(exe.cstring(0x56e3ac), std::string("set"));
    CHECK_EQ(exe.cstring(0x56e3a4), std::string("cleared"));
}

}  // namespace

TEST("mission: C1M3 Tabellen und Logmarken gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    check_dialogues(exe);
    check_troopers(exe);
    check_values(exe);
    check_marks(exe);
    check_marks_retrieval(exe);
}

TEST("mission: C1M3 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    for (int n = 0; n <= 3; ++n) CHECK(!loc->line(kC1m3TextBase, n).empty());
    CHECK(!loc->line(kC1m3TextCountSuffix).empty());
    CHECK(!loc->line(kC1m3TextFailed).empty());
}

TEST("mission: C1M3 Rückholzone, drei Plasma-Bugs und Plätze der Sequenz c1m3init") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m3");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    CHECK(mesh.find_by_note(kC1m3RZone) != nav::kNoIndex);
    // Platzierung: genau drei Plasma-Bugs (Typ 0x15, C1M3_MAX_PLASMA_BUGS).
    const LevelEntry* level = level_by_name(level_table(), "C1M3");
    REQUIRE(level != nullptr);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    int plasma = 0;
    for (const PlacementUnit& u : files->placement->units) plasma += u.type == c1m3_values().plasma_type ? 1 : 0;
    CHECK_EQ(plasma, c1m3_values().max_plasma);
    // Sequenzen liegen vor; c1m3init hat Trooper01 bis Trooper18, Fire01 und Fire02.
    for (const C1m3Sequence& s : c1m3_sequences()) CHECK(fs.read_all(s.path).has_value());
    const auto init = fs.read_all(c1m3_sequences()[kC1m3SequenceInit].path);
    REQUIRE(init.has_value());
    const std::string text(init->begin(), init->end());
    for (int i = 1; i <= 18; ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "Name=Trooper%02d", i);
        CHECK(text.find(name) != std::string::npos);
    }
    CHECK(text.find("Name=Trooper19") == std::string::npos);
    CHECK(text.find("Name=Fire01") != std::string::npos);
    CHECK(text.find("Name=Fire02") != std::string::npos);
    // Kamera: kSequenceCamera genau dann, wenn eine Komponente den Befehl 1 hat (Zeile "N<k>C<j>=1 ..."): nur ret_out;
    // ret_in trägt eine Komponente "Camera" ohne Befehl.
    for (const C1m3Sequence& q : c1m3_sequences()) {
        const auto bytes = fs.read_all(q.path);
        REQUIRE(bytes.has_value());
        const std::string t(bytes->begin(), bytes->end());
        CHECK_EQ(c1test::sequence_has_camera(t), (q.flags & game::kSequenceCamera) != 0);
    }
}
