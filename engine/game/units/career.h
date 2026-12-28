// Career tables of mods (tables/ranks.ini, tables/medals.ini; docs/modding.md, "Careers"): ranks beyond the nine of the
// game, XP thresholds, limits per platoon, bonuses and new medals. The engine's own addition; without a table every
// function answers as the compiled tables (rank_table.h) do.
//
// The save game keeps a soldier's rank 0 to 8 as before. A higher rank and the new medals are mod data of the soldier
// (game_data/mod_data.h), so the save loads without the mod and gets them back with it.
#pragma once

#include "game_data/mod_data.h"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::game::units {

inline constexpr int kMaxRanks = 32;
inline constexpr int kMaxMedals = 64;
inline constexpr int kMaxPerPlatoon = 96;
inline constexpr size_t kMaxMedalIdBytes = 32;
inline constexpr int kBaseMedals = 8;  // kAwardCount (soldier.h)
// Mod data folder of the merged rank ladder; no mod folder can have this name (no dot at the start).
inline constexpr std::string_view kCareerFolder = ".career";

// Passive effect on the effective stats of a soldier: percent per stat (order of SoldierStat) and flat armour points.
struct CareerBonus {
    std::array<float, 7> percent{};
    float armour = 0;
    bool operator==(const CareerBonus&) const = default;
};
void add_bonus(CareerBonus& to, const CareerBonus& more);
// stats in the order of SoldierStat. No effect of an empty bonus, not even a rounding one.
void apply_bonus(std::array<float, 7>& stats, const CareerBonus& bonus);

struct RankRule {
    std::string name, short_name, icon;  // empty: as the game has it
    std::optional<int32_t> xp;
    std::optional<int> per_platoon;
    CareerBonus bonus;
};

enum class MedalNeed { Kills, Sorties, Wins, Xp, TheatreWins };

struct MedalRule {
    std::string mod, id;  // the mod folder and the id of its section
    std::string name, icon;
    std::vector<std::pair<MedalNeed, int32_t>> needs;  // all must hold; empty: only a script awards it
    std::vector<std::string> theatre;                  // levels that count for theatre_wins
    CareerBonus bonus;
};

struct CareerRules {
    std::map<int, RankRule> ranks;  // beyond rank 8 without gaps
    std::map<int, int32_t> levels;  // XP of a level (Grade) 1 to 50
    std::array<CareerBonus, kBaseMedals> award_bonus{};
    std::vector<MedalRule> medals;
};

// The functions below take nullptr for "no mod".
int32_t level_xp(int level, const CareerRules* rules);  // level 1 to 50
int level_of(int32_t xp, const CareerRules* rules);
int rank_count(const CareerRules* rules);  // 9, more with a mod
int32_t rank_xp(int rank, const CareerRules* rules);
int rank_capacity(int rank, const CareerRules* rules);  // soldiers of the rank in a platoon
int rank_for_experience(int32_t xp, const CareerRules* rules);
const RankRule* rank_rule(int rank, const CareerRules* rules);  // nullptr: no table entry

// The rank of a soldier with the stored rank 0 to 8: above 8 only with a mod that has that rank.
int career_rank(int stored, const game_data::ModValues& data, const CareerRules* rules);
// Remembers a rank above 8; a lower one removes the entry.
void set_career_rank(game_data::ModValues& data, int rank);

// A soldier as far as medals and bonuses need one.
struct CareerRecord {
    int rank = 0;  // stored, 0 to 8
    const std::array<int32_t, kBaseMedals>& awards;
    const game_data::ModValues& data;
};
// Medals by one index: 0 to 7 the awards of the game, then rules->medals.
int medal_count(const CareerRules* rules);
bool has_medal(const CareerRecord& r, int index, const CareerRules* rules);
// Rank bonus of the current rank plus the bonuses of all medals.
CareerBonus bonus_of(const CareerRecord& r, const CareerRules* rules);

// After a won mission on level: counts theatre wins and awards the medals whose needs hold.
struct CareerTotals {
    int32_t kills = 0, missions = 0, experience = 0;
};
void award_medals(game_data::ModValues& data, const CareerTotals& totals, std::string_view level,
                  const CareerRules* rules);

}  // namespace restta::game::units
