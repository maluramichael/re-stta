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
