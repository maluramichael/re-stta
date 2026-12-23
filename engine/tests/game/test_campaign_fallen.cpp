// The fallen after a mission: lost, or kept because the medevac boat fetched them (game/campaign.h, game/medevac.h).
#include "test.h"

#include "game/campaign.h"
#include "game/units/platoon_presets.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"

using namespace restta;
namespace u = restta::game::units;

TEST("game: campaign keeps a fallen soldier the medevac boat fetched, drops the other") {
    u::PlatoonSoldiers soldiers;
    soldiers[37] = u::Soldier{};
    soldiers[38] = u::Soldier{};
    game::CampaignResult r;
    r.dead[1] = r.dead[2] = true;
    r.evacuated[2] = true;
    const u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    const u::AttrTable attr;
    const u::LoadoutContext ctx{attr, catalog};
    game::mark_dead(soldiers, r);
    REQUIRE(soldiers[37].has_value());
    REQUIRE(soldiers[38].has_value());
    CHECK_EQ(soldiers[37]->flags & (u::kSoldierDead | u::kSoldierFlag8), static_cast<uint32_t>(u::kSoldierDead));
    CHECK_EQ(soldiers[37]->awards[7], 0);
    CHECK_EQ(soldiers[38]->awards[7], 2);  // "wounded", the debriefing makes 1 of it
    CHECK_EQ(game::free_unrevalidated(soldiers, {}, ctx), 1);
    CHECK(!soldiers[37].has_value());
    REQUIRE(soldiers[38].has_value());
    CHECK_EQ(soldiers[38]->flags & (u::kSoldierDead | u::kSoldierFlag8), 0u);  // fit for the next mission
}
