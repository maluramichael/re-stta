// Gemeinsames der Kampagnentests mit Spieldaten: st_db_attr.txt, st_promote.txt und die Kataloge der Installation.
#pragma once

#include "test.h"

#include "core/files.h"
#include "game/campaign.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"

#include <string>

namespace restta::game {

// Die Tabellen der Installation für die Tests, die die echten Daten brauchen; bei Ladefehlern bricht der Test ab.
struct InstalledCampaign {
    files::FileSystem fs;
    units::AttrTable attr;
    units::PromoteTable promote;
    units::LoadoutCatalog catalog = units::loadout_catalog(units::type_table());
    units::TypeCatalog types{units::type_table()};

    explicit InstalledCampaign(const std::string& dir) : fs(dir) {
        auto a = units::load_db_attr(fs);
        auto p = units::load_promote(fs);
        REQUIRE(a.ok());
        REQUIRE(p.ok());
        attr = *a;
        promote = *p;
    }
    CampaignTables tables() const { return CampaignTables{attr, promote, catalog, types, {}}; }
    units::PresetContext presets() const { return units::PresetContext{attr, promote, catalog, types, {}}; }
    units::LoadoutContext loadout() const { return units::LoadoutContext{attr, catalog, {}}; }
    // Die Soldaten des Zuges für den Einsatz level mit der Zusammenstellung der Oberfläche in it.
    units::PlatoonSoldiers team_of(const game_data::PlatoonFile& file, const char* level,
                                   game_data::InterfaceTable& it) const {
        auto mi = game_data::load_mission_interface(fs, level);
        REQUIRE(mi.ok());
        it = game_data::resolve_mission_interface(*mi, types, nullptr);
        return units::soldiers_from_platoon(file, types);
    }
};

}  // namespace restta::game
