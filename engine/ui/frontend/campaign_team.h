// What a change of the platoon on the campaign screen needs (campaign_team.cpp, mod_campaign.cpp). Not for other
// modules.
#pragma once

#include "game/campaign.h"
#include "game/platoon_setup.h"
#include "ui/frontend/campaign.h"

#include <utility>

namespace restta::ui::frontend {

// Alles, was die Regeln aus game/campaign.h lesen, für die Dauer einer Änderung.
struct CampaignScreen::Team {
    game::CampaignTables tables;
    game::units::LoadoutContext loadout;
    game::units::PlatoonUpgrades upgrades;
    game::units::PlatoonSoldiers soldiers;
    game::TeamContext ctx;

    Team(game::CampaignTables t, const game_data::PlatoonFile& platoon, const game_data::InterfaceTable& it,
         int max_units, int max_leaders)
        : tables(std::move(t)),
          loadout{tables.attr, tables.catalog, {}},
          upgrades(game::platoon_upgrades(platoon, tables.types, tables.research)),
          soldiers(game::units::soldiers_from_platoon(platoon, tables.types, nullptr, {tables.career, tables.layout})),
          ctx{loadout, it, upgrades, max_units, max_leaders, tables.equipment} {}
    // ctx und loadout zeigen in das eigene Objekt: weder kopieren noch verschieben.
    ~Team() = default;
    Team(const Team&) = delete;
    Team& operator=(const Team&) = delete;
    Team(Team&&) = delete;
    Team& operator=(Team&&) = delete;

    game::TechContext tech() const { return {soldiers, upgrades, ctx.it, tables.attr, tables.equipment}; }

    // Soldat auf dem Platz slot; nullptr ohne Platz (slot < 0) oder ohne Soldat.
    const game::units::Soldier* soldier_at(int slot) const {
        if (slot < 0 || !soldiers[static_cast<size_t>(slot)]) return nullptr;
        return &*soldiers[static_cast<size_t>(slot)];
    }
};

}  // namespace restta::ui::frontend
