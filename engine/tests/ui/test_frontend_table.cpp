// Datentest der Exe-Tabellen des Front Ends (ui/frontend/frontend_table.h, architektur.md 15): Knopfnamen 0x58bb28
// und Rahmenliste 0x58b948 Zeile für Zeile gegen StarshipTroopers.exe (Nvidia-Stand).
#include "../test.h"
#include "../exe_image.h"

#include "assets/b2d.h"
#include "core/files.h"
#include "ui/frontend/frontend_table.h"

#include <set>
#include <string>

using namespace restta;
namespace fe = restta::ui::frontend;

namespace {

constexpr uint32_t kButtonNamesVa = 0x58bb28;
constexpr uint32_t kFrameListVa = 0x58b948;

}  // namespace

TEST("ui: frontend_table Aufbau ohne Exe") {
    const auto names = fe::button_names();
    CHECK_EQ(names.size(), static_cast<size_t>(fe::kButtonNameCount));
    CHECK_EQ(fe::frame_list().size(), static_cast<size_t>(fe::kFrameListCount));
    // Kennungen eindeutig, Namen eindeutig.
    std::set<int> ids;
    std::set<std::string> seen;
    for (const ui::NameId& n : names) {
        CHECK(ids.insert(n.id).second);
        CHECK(seen.insert(std::string(n.name)).second);
    }
    // Belege aus oberflaeche.md 2.6 und den Bildschirmen.
    CHECK_EQ(fe::button_id("ContinueGame"), 0);
    CHECK_EQ(fe::button_id("training"), 5);  // _strcmpi
    CHECK_EQ(fe::button_id("LaunchTeam"), static_cast<int>(fe::kLaunchTeam));
    CHECK_EQ(fe::button_id("TR_CANCEL"), 0x92);
    CHECK_EQ(fe::button_id("TR_4"), 0x96);
    CHECK_EQ(fe::button_id("OP_32COLUP"), 0xb9);
    CHECK_EQ(fe::button_id("OP_32TEXTUP"), 0xb7);
    CHECK_EQ(fe::button_id("c5"), static_cast<int>(fe::kOverviewLaunch));
    CHECK_EQ(fe::button_id("LS_SAVE_CANCEL"), static_cast<int>(fe::kSaveCancel));
    CHECK_EQ(fe::button_id("OP_CANCEL"), 0xcc);
    CHECK_EQ(fe::button_id("nicht da"), -1);
    // Rahmenplätze, die die Bildschirme benutzen.
    const auto frames = fe::frame_list();
    CHECK_EQ(frames[fe::kFrameSelectOption].name, std::string_view("SelectOption"));
    CHECK_EQ(frames[fe::kFrameTerranSpacePanel].name, std::string_view("TerranSpacePanel"));
    CHECK_EQ(frames[fe::kFrameBackground].name, std::string_view("StarshipTroopersBackground"));
    CHECK_EQ(frames[fe::kFrameControlPanel].name, std::string_view("PlatoonManagerControlPanel"));
    CHECK_EQ(frames[fe::kFrameTrainingSelect].name, std::string_view("TrainingSelect"));
    CHECK_EQ(frames[fe::kFrameTrainingSelectIcons].name, std::string_view("TrainingSelectIcons"));
    CHECK_EQ(frames[fe::kFrameStrikeTeam].b, 3);
    CHECK_EQ(frames[fe::kFramePlatoonSetup].a, 1);
}

TEST("ui: frontend_table Knopfnamen 0x58bb28 gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto names = fe::button_names();
    for (size_t i = 0; i < names.size(); ++i) {
        const uint32_t va = kButtonNamesVa + static_cast<uint32_t>(i) * 8;
        const uint32_t ptr = exe.u32(va);
        REQUIRE(ptr != 0);
        CHECK_EQ(exe.cstring(ptr), std::string(names[i].name));
        CHECK_EQ(exe.i32(va + 4), names[i].id);
    }
    // Ende bei Name 0 direkt nach dem letzten Eintrag (0x58c180).
    CHECK_EQ(exe.u32(kButtonNamesVa + static_cast<uint32_t>(names.size()) * 8), 0u);
    CHECK_EQ(kButtonNamesVa + static_cast<uint32_t>(names.size()) * 8, 0x58c180u);
}

TEST("ui: frontend_table Rahmenliste 0x58b948 gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto frames = fe::frame_list();
    for (size_t i = 0; i < frames.size(); ++i) {
        const uint32_t va = kFrameListVa + static_cast<uint32_t>(i) * 12;
        const uint32_t ptr = exe.u32(va);
        REQUIRE(ptr != 0);
        CHECK_EQ(exe.cstring(ptr), std::string(frames[i].name));
        CHECK_EQ(exe.i32(va + 4), frames[i].a);
        CHECK_EQ(exe.i32(va + 8), frames[i].b);
    }
    // Die Liste endet nach 40 Einträgen: dahinter beginnt die Knopftabelle (Zeiger auf "ContinueGame").
    CHECK_EQ(kFrameListVa + static_cast<uint32_t>(frames.size()) * 12, kButtonNamesVa);
}

TEST("ui: frontend_table Rahmen der Liste stehen in Interface.b2d") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto doc = assets::load_b2d(fs, fe::kInterfaceB2d);
    REQUIRE(doc.ok());
    // list_4_find_by_name_539ed0 findet jeden der 40 Namen.
    for (const fe::FrameListEntry& f : fe::frame_list()) CHECK(doc->find_frame(f.name) != nullptr);
}
TEST("ui: frontend_table Seit Welle 6: Leveltabelle +0x90, +0x94 ohne Exe") {
    CHECK_EQ(fe::level_team_limits().size(), static_cast<size_t>(fe::kLevelTeamLimitCount));
    const fe::LevelTeamLimit* a = fe::level_team_limit("c1m1a");  // ohne Groß-/Kleinschreibung
    REQUIRE(a != nullptr);
    CHECK_EQ(a->max_units, 1);
    CHECK_EQ(a->leader_94, 0);
    CHECK(fe::level_team_limit("gibtsnicht") == nullptr);
    CHECK_EQ(fe::kTrainingPresets[0], 0);
    CHECK_EQ(fe::kTrainingPresets[1], 3);
    CHECK_EQ(fe::kTrainingPresets[2], 1);
    CHECK_EQ(fe::kTrainingPresets[3], 2);
    CHECK_EQ(fe::kTrainingPresetVa, 0x58bf4cu + static_cast<uint32_t>(fe::kTraining1) * 4u);
}

TEST("ui: frontend_table Seit Welle 6: Zeichenketten, Vorlagen und Leveltabelle gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x586fb4), std::string(fe::kTacMapsB2d));
    CHECK_EQ(exe.cstring(0x586fa8), std::string(fe::kTacMapFormat));
    CHECK_EQ(exe.cstring(0x58ae6c), std::string(fe::kTacMapIcons));
    CHECK_EQ(exe.cstring(0x56665c), std::string(fe::kCommonB2d));
    CHECK_EQ(exe.cstring(0x56d448), std::string(fe::kUnitTypeIcons));
    CHECK_EQ(exe.cstring(0x56d43c), std::string(fe::kRankIcons));
    CHECK_EQ(exe.cstring(0x56d430), std::string(fe::kMiscIcons));
    CHECK_EQ(exe.cstring(0x58b2e0), std::string(fe::kTeamCountFormat));
    CHECK_EQ(exe.cstring(0x58b900), std::string(fe::kVersionFormat));
    CHECK_EQ(exe.cstring(0x560bb0), std::string(fe::kBuildVersion));
    // build_version 0x4042c0: mov eax, 0x560bb0; ret.
    const auto code = exe.bytes(0x4042c0, 6);
    REQUIRE(code.size() == 6);
    CHECK(code[0] == 0xb8 && restta::load_le32(code.data() + 1) == 0x560bb0u && code[5] == 0xc3);
    for (size_t k = 0; k < fe::kTrainingPresets.size(); ++k)
        CHECK_EQ(exe.i32(fe::kTrainingPresetVa + static_cast<uint32_t>(k) * 4), fe::kTrainingPresets[k]);
    const auto limits = fe::level_team_limits();
    for (size_t i = 0; i < limits.size(); ++i) {
        const uint32_t e = fe::kLevelTableVa + static_cast<uint32_t>(i) * fe::kLevelEntrySize;
        CHECK_EQ(exe.cstring(exe.u32(e + 0x04)), std::string(limits[i].level));
        CHECK_EQ(exe.i32(e + 0x90), limits[i].max_units);
        CHECK_EQ(exe.i32(e + 0x94), limits[i].leader_94);
    }
}

TEST("ui: frontend_table Seit Welle 6: Karten und Symbole der Kampagnenseiten in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto maps = assets::load_b2d(fs, fe::kTacMapsB2d);
    REQUIRE(maps.ok());
    CHECK(maps->find_frame(fe::kTacMapIcons) != nullptr);
    // Jeder Level hat eine Karte "tacmap_<Level>" mit Bild 0 (tacmap_load_51d660 kopiert es ungeprüft).
    for (const fe::LevelTeamLimit& l : fe::level_team_limits()) {
        const assets::B2dFrame* f = maps->find_frame("tacmap_" + std::string(l.level));
        REQUIRE(f != nullptr);
        CHECK(f->find_id(0) != nullptr);
    }
    const auto common = assets::load_b2d(fs, fe::kCommonB2d);
    REQUIRE(common.ok());
    for (std::string_view name : {fe::kUnitTypeIcons, fe::kRankIcons, fe::kMiscIcons})
        CHECK(common->find_frame(name) != nullptr);
}
