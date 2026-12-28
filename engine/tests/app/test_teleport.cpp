// Teleporter for testers (app/teleport.h): the levels of the installation and the squad of the three equipment choices.
// Skipped without RESTTA_DATA.
#include "test.h"

#include "app/teleport.h"
#include "game/platoon_setup.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "game_data/platoon_layout.h"
#include "mission/level_table.h"

#include <algorithm>
#include <string>

using restta::app::TeleportKit;

namespace {

int strike_team(const restta::game_data::PlatoonFile& p) {
    int n = 0;
    for (const int slot : restta::game_data::kStrikeSlots)
        if (p.units[static_cast<size_t>(slot)].has_value()) ++n;
    return n;
}

void check_squad(const restta::files::FileSystem& fs, const restta::app::TeleportRequest& req) {
    const auto p = restta::app::teleport_platoon(fs, restta::game_data::LocaleTable{}, req);
    REQUIRE(p);
    CHECK_EQ(p->file.current_level, std::string(req.level.name));
    CHECK(strike_team(p->file) > 0);
    if (req.kit == TeleportKit::Everything) CHECK(!p->file.upgrades.empty());
    if (req.kit == TeleportKit::NewGame) CHECK(p->file.upgrades.empty());
}

}  // namespace

TEST("app: teleporter reaches every level of the installation with a squad for each equipment choice") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    const auto levels = restta::app::teleport_levels(fs);
    CHECK_EQ(levels.size(), restta::mission::level_table().size());
    for (const auto* level : levels) {
        for (const TeleportKit kit : {TeleportKit::Carried, TeleportKit::NewGame, TeleportKit::Everything})
            check_squad(fs, {*level, kit, 1});
    }
}

TEST("app: teleporter takes the saved campaign platoon as carried, a new one as new game") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    if (!restta::game_data::load_platoon(fs, restta::game_data::kSlotInPlay)) SKIP("platoons/inplay.plt fehlt");
    const auto* level = restta::mission::level_by_name(restta::mission::level_table(), "C2M1");
    REQUIRE(level != nullptr);
    const restta::game_data::LocaleTable locale;
    const auto carried = restta::app::teleport_platoon(fs, locale, {*level, TeleportKit::Carried, 1});
    const auto fresh = restta::app::teleport_platoon(fs, locale, {*level, TeleportKit::NewGame, 1});
    REQUIRE(carried);
    REQUIRE(fresh);
    CHECK(!carried->from_preset);
    CHECK(fresh->from_preset);
}
