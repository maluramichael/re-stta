// The research tree behind the upgrade screen of the debriefing. The first units::kUpgradeCount entries are the
// upgrades of the original (units::upgrade_table, what is bought stands in [UPGRADES] of the save). The entries after
// them come from mods (tables/research.ini, mods/mod_research.h) and are kept in [MODDATA]: the engine's own addition.
// Without a mod screen, rules and save are the original's.
//
// Seite Upgrades des Originals (rows_14_draw_51fdd0, Klick auf UG0 bis UG13 in 0x51e550 bei 0x51eb9a): Zeile i ist
// Eintrag i der Tabelle 0x56d318. Farben und Sichtbarkeit des Knopfs:
//   gesperrt (0xff646464, Knopf aus): schon im alten Zug freigeschaltet oder +0x300 == 0;
//   gekauft (0xff008000, an): im neuen Zug freigeschaltet;   bezahlbar (0xff00e600, an): table_entry_match_4b1830;
//   zu teuer (0xffc80000, aus).
// Klick: im neuen Zug freigeschaltet -> Kosten zurück, Merker 0; sonst entry_56d318_take_4b1880 (kaufen, wenn
// bezahlbar).
#pragma once

#include "game/units/loadout.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::game {

inline constexpr int kMaxResearchEntries = 64;

// One cell of units/st_db_attr.txt: unit type and column.
using AttrCell = std::pair<int, int>;

struct ResearchEntry {
    std::string id;    // "base_1" ... "base_14", or "<mod folder>:<id>"
    std::string name;  // cp1252 or "@line<n>"; empty: an upgrade of the original shows the name of its type
    int32_t cost = 0;
    std::vector<std::string> needs;         // ids that have to be researched first
    std::vector<units::TypeId> unlocks;     // types and mod devices, offered for equipment only once researched
    std::map<AttrCell, std::string> cells;  // attribute cells in force in missions once researched
    int depth = 0;                          // longest chain of needs below it (order_research)
};

struct Research {
    Research();                             // the upgrades of the original
    std::vector<ResearchEntry> entries;     // row of the screen; rows 0 to 13 are the original's
    int row_of(std::string_view id) const;  // -1: unknown
};

const Research& base_research();

// Drops references to unknown entries and the needs of entries in a circle (each named in rejected), then orders the
// entries of the mods so that each stands behind what it needs.
void order_research(Research& research, std::vector<std::string>& rejected);

// The research state of one platoon.
bool researched(const Research& research, int row, const game_data::PlatoonFile& p,
                const game_data::UnitTypeLookup& types);
// Rows that row needs and p has not researched.
std::vector<int> missing_needs(const Research& research, int row, const game_data::PlatoonFile& p,
                               const game_data::UnitTypeLookup& types);
// Types and mod devices some entry unlocks and no researched one does.
std::set<units::TypeId> locked_types(const Research& research, const game_data::PlatoonFile& p,
                                     const game_data::UnitTypeLookup& types);
// Cells of all researched entries; an entry wins over what it needs.
std::map<AttrCell, std::string> research_cells(const Research& research, const game_data::PlatoonFile& p,
                                               const game_data::UnitTypeLookup& types);

enum class UpgradeRow : int { Locked = 0, Bought = 1, Affordable = 2, TooExpensive = 3 };
inline constexpr uint32_t kUpgradeRowColours[4] = {0xff646464, 0xff008000, 0xff00e600, 0xffc80000};

// Stand der Seite: alter Zug (Block +0x18), neuer Zug (+0x304), Aufrüstungen erlaubt (+0x300).
struct UpgradePage {
    const game_data::PlatoonFile& before;
    const game_data::PlatoonFile& after;
    bool allowed = false;
};
// What a purchase follows: the tree (of the mods, else the game's upgrades) and the switches of the loadout rules.
struct ResearchRules {
    const Research& research = base_research();
    units::LoadoutRules loadout{};
};
// A row with unmet needs is Locked too.
UpgradeRow upgrade_row(const UpgradePage& page, int row, const game_data::UnitTypeLookup& types,
                       const ResearchRules& rules = {});
// Kauf oder Rückgabe; true, wenn sich der Zug geändert hat. [UPGRADES] bleibt bei einer Änderung nach Typnummer
// geordnet (fn_4afa00 schreibt die Merker in Typreihenfolge). An entry that another researched one needs is not given
// back.
bool toggle_upgrade(game_data::PlatoonFile& after, int row, const game_data::UnitTypeLookup& types,
                    const ResearchRules& rules = {});

}  // namespace restta::game
