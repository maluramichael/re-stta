// Datentest der Exe-Tabellen des Front Ends (ui/frontend/frontend_table.h, architektur.md 15): Knopfnamen 0x58bb28
// und Rahmenliste 0x58b948 Zeile für Zeile gegen StarshipTroopers.exe (Nvidia-Stand).
#include "../exe_image.h"
#include "../test.h"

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
    for (const std::string_view name : {fe::kUnitTypeIcons, fe::kRankIcons, fe::kMiscIcons})
        CHECK(common->find_frame(name) != nullptr);
}

TEST("ui: frontend_table Seit Welle 8: Medaillen, Teilrahmen der Ausrüstung und DBOverlays") {
    // Plätze der Rahmenliste (ohne Exe, gegen die eigene Tabelle).
    const auto list = fe::frame_list();
    CHECK_EQ(std::string(list[fe::kFrameUnitEquipFront].name), std::string("UnitEquipFront"));
    CHECK_EQ(std::string(list[fe::kFrameUnitEquipSuit].name), std::string("UnitEquipSuit"));
    CHECK_EQ(std::string(list[fe::kFrameUnitEquipWeapon].name), std::string("UnitEquipWeapon"));
    CHECK_EQ(std::string(list[fe::kFrameUnitEquipTech].name), std::string("UnitEquipTech"));
    CHECK_EQ(std::string(list[fe::kFrameUnitEquipWeaponInv].name), std::string("UnitEquipWeaponInventory"));
    CHECK_EQ(std::string(list[fe::kFrameUnitEquipTechInv].name), std::string("UnitEquipTechInventory"));
    CHECK_EQ(std::string(list[fe::kFrameDbOverlays].name), std::string("DBOverlays"));
    CHECK_EQ(fe::button_id("UG0"), static_cast<int>(fe::kUpgrade0));
    CHECK_EQ(fe::button_id("UG13"), static_cast<int>(fe::kUpgrade13));
    CHECK_EQ(fe::button_id("UEWeaponUp"), static_cast<int>(fe::kWeaponUp));
    CHECK_EQ(fe::button_id("SetDefaultTech"), static_cast<int>(fe::kDefaultTech));
    CHECK_EQ(fe::button_id("eqw1"), static_cast<int>(fe::kEquipWeapon1));
    CHECK_EQ(fe::button_id("eqt1"), static_cast<int>(fe::kEquipTech1));
    CHECK_EQ(fe::button_id("eqi1"), static_cast<int>(fe::kEquipSlot1));
    CHECK_EQ(fe::button_id("s21"), static_cast<int>(fe::kStrikeSlot21));
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto common = assets::load_b2d(fs, fe::kCommonB2d);
    REQUIRE(common.ok());
    const assets::B2dFrame* medals = common->find_frame(fe::kMedalIcons);
    REQUIRE(medals != nullptr);
    for (int i = 0; i < 8; ++i) CHECK(medals->find_id(i) != nullptr);  // icon_tables_load_4ae7e0: 8 ab Kennung 0
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x56d400), std::string(fe::kMedalIcons));
    // Lagentabelle 0x58af28 (table_resolve_4037b0, 12 Byte: Zeiger, Rahmen, Bild): Medaillen an 29/10..17, Name an
    // 29/18, Beförderung an 29/50, Bild der Gefallenen an 29/60 aus 30/1..3.
    for (int i = 0; i < 8; ++i) {
        CHECK_EQ(exe.i32(0x58af4c + static_cast<uint32_t>(i) * 12 + 4), static_cast<int32_t>(fe::kFrameMissionResults));
        CHECK_EQ(exe.i32(0x58af4c + static_cast<uint32_t>(i) * 12 + 8), 10 + i);
    }
    CHECK_EQ(exe.i32(0x58afac + 8), 18);
    CHECK_EQ(exe.i32(0x58b03c + 8), 50);
    CHECK_EQ(exe.i32(0x58b048 + 8), 60);
    for (int i = 0; i < 3; ++i) {
        CHECK_EQ(exe.i32(0x58b054 + static_cast<uint32_t>(i) * 12 + 4), static_cast<int32_t>(fe::kFrameDbOverlays));
        CHECK_EQ(exe.i32(0x58b054 + static_cast<uint32_t>(i) * 12 + 8), 1 + i);
    }
}

TEST("ui: frontend_table Seit Welle 9: Abzeichen, Soldatenblatt, Formate des Kastens der Pflichtausrüstung") {
    CHECK_EQ(fe::button_id("AutoSelect"), static_cast<int>(fe::kAutoSelect));
    CHECK_EQ(fe::button_id("p1"), static_cast<int>(fe::kRosterSlot1));
    CHECK_EQ(fe::button_id("p36"), static_cast<int>(fe::kRosterSlot36));
    CHECK_EQ(fe::button_id("MedalLeft"), static_cast<int>(fe::kMedalLeft));
    CHECK_EQ(fe::button_id("MedalRight"), static_cast<int>(fe::kMedalRight));
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto common = assets::load_b2d(fs, fe::kCommonB2d);
    REQUIRE(common.ok());
    const assets::B2dFrame* insignia = common->find_frame(fe::kInsigniaIcons);
    REQUIRE(insignia != nullptr);
    for (int i = 1; i <= 9; ++i) CHECK(insignia->find_id(i) != nullptr);  // Abzeichen 0..8
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x56d420), std::string(fe::kInsigniaIcons));
    CHECK_EQ(exe.cstring(0x58b808), std::string("%d/%d %s%s"));  // slot_list_draw_529020
    CHECK_EQ(exe.cstring(0x563c38), std::string("s"));
    // Lagentabelle 0x58b4c0 des Soldatenblatts (Zeiger, Rahmen, Bild): Überschrift, Name, die Werte ab 320.
    CHECK_EQ(exe.i32(0x58b4c0 + 4), static_cast<int32_t>(fe::kFrameUnitDescription));
    CHECK_EQ(exe.i32(0x58b4c0 + 8), 1000);
    CHECK_EQ(exe.i32(0x58b4cc + 8), 400);
    CHECK_EQ(exe.i32(0x58b5d4 + 8), 320);
}
