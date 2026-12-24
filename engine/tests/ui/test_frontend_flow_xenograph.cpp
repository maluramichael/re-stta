// Xenograph of the briefing page (campaign_xenograph.cpp).
#include "../test.h"

#include "frontend_flow_rig.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"
#include "mission/level_table.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/frontend_table.h"

#include <set>
#include <string>

using namespace restta;
using namespace frontend_flow;
namespace fe = restta::ui::frontend;

namespace {

int type_of(std::string_view name) {
    const game::units::TypeCatalog types{game::units::type_table()};
    for (int i = 0; i < game_data::kUnitTypeCount; ++i)
        if (types.name_of(i) == name) return i;
    return -1;
}

// Enough ticks for the 1/3 s fade at the rig's 30 ticks a second.
void finish_fade(Rig& r) {
    for (int i = 0; i < 15; ++i) r.tick();
}

std::string frontend_lines(const debug::Registry& reg) {
    const debug::Handler* h = reg.find("frontend");
    if (!h) return {};
    debug::Output out;
    (*h)(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    return all;
}

// Every bug from the first to the last by XenographBugDown: the types shown. Each must have a picture and both texts.
std::set<int> walk_bugs(Rig& r, const fe::CampaignScreen& camp, const debug::Registry& reg) {
    std::set<int> seen;
    while (camp.xeno_type() >= 0 && seen.insert(camp.xeno_type()).second) {
        const std::string lines = frontend_lines(reg);
        CHECK(lines.find("\", picture") != std::string::npos);
        const game_data::ColonSplit text = r.host.locale_table.split_colon(camp.xeno_type() + 1);
        CHECK(!text.name.empty());
        CHECK(!text.description.empty());
        if (!r.click(fe::kXenographBugDown)) break;
        finish_fade(r);
    }
    return seen;
}

}  // namespace

TEST("ui: frontend Xenograph steps through the mission's bugs and cross-fades") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    const std::string root = fake_root("frontend_xenograph");
    const std::string saves = test::temp_dir("frontend_xenograph_saves");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, campaign_platoon("C1M1A")));
    const bool data = false;  // the invented files, also where game data is present
    Rig r(root, data, saves);
    const int warrior = type_of("ST_UNIT_TYPE_BUG_WARRIOR"), worker = type_of("ST_UNIT_TYPE_BUG_WORKER");
    REQUIRE(warrior >= 0);
    REQUIRE(worker > warrior);
    r.host.locale_table.set_line(warrior + 1, "Warrior: claws");
    r.host.locale_table.set_line(worker + 1, "Worker: mandibles");
    fe::CampaignScreen* camp = continue_to_briefing(r);
    REQUIRE(camp != nullptr);
    CHECK_EQ(camp->xeno_type(), warrior);
    REQUIRE(r.click(fe::kXenograph));
    CHECK(frontend_lines(reg).find("xenograph: 1/2 ST_UNIT_TYPE_BUG_WARRIOR \"Warrior\", picture") !=
          std::string::npos);

    r.draw();
    const DrawnText* name = r.host.text_renderer.find("Warrior");
    REQUIRE(name != nullptr);
    CHECK_EQ(name->colour, 0xffff0000u);
    CHECK(name->font == ui::FontId::TextBlocks);
    const DrawnText* info = r.host.text_renderer.find(" claws");
    REQUIRE(info != nullptr);
    CHECK_EQ(info->colour, 0xffcfe1ffu);

    REQUIRE(r.click(fe::kXenographBugUp));  // nothing before the first
    finish_fade(r);
    CHECK_EQ(camp->xeno_type(), warrior);

    REQUIRE(r.click(fe::kXenographBugDown));
    r.draw();  // during the fade both are drawn, each with part of the opacity
    const DrawnText* old_name = r.host.text_renderer.find("Warrior");
    const DrawnText* new_name = r.host.text_renderer.find("Worker");
    REQUIRE(old_name != nullptr);
    REQUIRE(new_name != nullptr);
    CHECK((old_name->colour >> 24) < 0xffu);
    CHECK((new_name->colour >> 24) > 0u);
    finish_fade(r);
    CHECK_EQ(camp->xeno_type(), worker);
    REQUIRE(r.click(fe::kXenographBugDown));  // nothing after the last
    finish_fade(r);
    CHECK_EQ(camp->xeno_type(), worker);
}

// 24 missions have a briefing; missions/endgame has no interface.txt.
TEST("ui: frontend Xenograph shows every bug of all 24 briefings with picture and text") {
    bool data = false;
    const std::string root = game_root("frontend_xenograph_data", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (interface.txt, Interface.b2d, Locale)");
    const files::FileSystem fs(root);
    const auto inplay = game_data::load_platoon(fs, game_data::kSlotInPlay);
    REQUIRE(inplay.ok());
    int briefings = 0, with_bugs = 0;
    for (const mission::LevelEntry& level : mission::level_table()) {
        const std::string file = "missions/" + std::string(level.name) + "/interface.txt";
        if (!fs.exists(file)) continue;
        ++briefings;
        debug::Registry reg;
        const ActiveRegistry active(reg);
        const std::string saves = test::temp_dir("frontend_xenograph_data_saves");
        game_data::PlatoonFile p = *inplay;
        p.current_level = std::string(level.name);
        REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
        Rig r(root, data, saves);
        fe::CampaignScreen* camp = continue_to_briefing(r);
        REQUIRE(camp != nullptr);
        REQUIRE(r.click(fe::kXenograph));
        // The types under [bugs], counted from the file itself.
        const auto text = fs.read_text(file);
        REQUIRE(text.has_value());
        std::set<int> listed;
        const size_t from = text->find("[bugs]");
        const size_t to = from == std::string::npos ? 0 : text->find('[', from + 1);
        for (size_t at = from; at != std::string::npos && (at = text->find("=ST_", at)) < to;) {
            ++at;
            const size_t end = text->find_first_of(" \r\n", at);
            listed.insert(type_of(text->substr(at, end - at)));
        }
        with_bugs += listed.empty() ? 0 : 1;
        CHECK(walk_bugs(r, *camp, reg) == listed);
    }
    CHECK_EQ(briefings, 24);
    CHECK(with_bugs > 20);
}
