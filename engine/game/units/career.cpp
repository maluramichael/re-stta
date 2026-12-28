#include "game/units/career.h"

#include "core/files.h"
#include "core/text.h"
#include "game/units/rank_table.h"

#include <algorithm>

namespace restta::game::units {
namespace {

constexpr std::string_view kRankKey = "rank";
constexpr int kArm = 6;  // SoldierStat::Arm

// Values carry a type letter like those of the Lua store (mods/mod_store.cpp): a script reads them as its own.
std::string_view value_of(const game_data::ModValues& data, std::string_view folder, const std::string& key) {
    const auto mine = data.find(std::string(folder));
    if (mine == data.end()) return {};
    const auto v = mine->second.find(key);
    return v == mine->second.end() ? std::string_view() : std::string_view(v->second);
}

int32_t number_of(std::string_view value) {
    int32_t n = 0;
    return !value.empty() && value.front() == 'i' && text::parse_int(value.substr(1), n) ? n : 0;
}

std::string medal_key(const MedalRule& m) {
    return "medal." + m.id;
}

bool earned(const MedalRule& m, const CareerTotals& t, int32_t theatre_wins) {
    return !m.needs.empty() && std::all_of(m.needs.begin(), m.needs.end(), [&](const auto& need) {
        switch (need.first) {
            case MedalNeed::Kills:
                return t.kills >= need.second;
            case MedalNeed::Xp:
                return t.experience >= need.second;
            case MedalNeed::TheatreWins:
                return theatre_wins >= need.second;
            default:  // sorties and wins: the game only counts missions that were won
                return t.missions >= need.second;
        }
    });
}

}  // namespace

void add_bonus(CareerBonus& to, const CareerBonus& more) {
    for (size_t i = 0; i < to.percent.size(); ++i) to.percent[i] += more.percent[i];
    to.armour += more.armour;
}

void apply_bonus(std::array<float, 7>& stats, const CareerBonus& bonus) {
    for (size_t i = 0; i < stats.size(); ++i)
        if (bonus.percent[i] != 0) stats[i] *= std::max(0.1f, 1.0f + bonus.percent[i] / 100.0f);
    if (bonus.armour != 0) stats[kArm] = std::max(0.0f, stats[kArm] + bonus.armour);
}

int rank_count(const CareerRules* rules) {
    if (!rules || rules->ranks.empty()) return kRankCount;
    return std::max(kRankCount, rules->ranks.rbegin()->first + 1);
}

const RankRule* rank_rule(int rank, const CareerRules* rules) {
    if (!rules) return nullptr;
    const auto it = rules->ranks.find(rank);
    return it == rules->ranks.end() ? nullptr : &it->second;
}

int32_t level_xp(int level, const CareerRules* rules) {
    if (rules) {
        const auto it = rules->levels.find(level);
        if (it != rules->levels.end()) return it->second;
    }
    return level_table()[static_cast<size_t>(level - 1)].xp_threshold;
}

int level_of(int32_t xp, const CareerRules* rules) {
    if (!rules || rules->levels.empty()) return level_for_experience(xp).level;
    for (int level = kLevelCount; level > 1; --level)
        if (xp >= level_xp(level, rules)) return level;
    return 1;
}

int32_t rank_xp(int rank, const CareerRules* rules) {
    const RankRule* r = rank_rule(rank, rules);
    return r && r->xp ? *r->xp : level_xp(first_level_of_rank(rank).level, rules);
}

int rank_capacity(int rank, const CareerRules* rules) {
    if (const RankRule* r = rank_rule(rank, rules); r && r->per_platoon) return *r->per_platoon;
    return rank < kRankCount ? rank_limit(rank) : kMaxPerPlatoon;
}

int rank_for_experience(int32_t xp, const CareerRules* rules) {
    if (!rules || (rules->ranks.empty() && rules->levels.empty())) return level_for_experience(xp).rank;
    for (int rank = rank_count(rules) - 1; rank > 0; --rank)
        if (xp >= rank_xp(rank, rules)) return rank;
    return 0;
}

int career_rank(int stored, const game_data::ModValues& data, const CareerRules* rules) {
    if (stored != kRankCount - 1) return stored;
    const int32_t higher = number_of(value_of(data, kCareerFolder, std::string(kRankKey)));
    return higher > stored && higher < rank_count(rules) ? higher : stored;
}

void set_career_rank(game_data::ModValues& data, int rank) {
    const std::string folder(kCareerFolder);
    if (rank >= kRankCount)
        data[folder][std::string(kRankKey)] = "i" + std::to_string(rank);
    else
        data.erase(folder);
}

int medal_count(const CareerRules* rules) {
    return kBaseMedals + (rules ? static_cast<int>(rules->medals.size()) : 0);
}

bool has_medal(const CareerRecord& r, int index, const CareerRules* rules) {
    if (index < 0 || index >= medal_count(rules)) return false;
    if (index < kBaseMedals) return r.awards[static_cast<size_t>(index)] == 1;
    const MedalRule& m = rules->medals[static_cast<size_t>(index - kBaseMedals)];
    const std::string_view v = value_of(r.data, m.mod, medal_key(m));
    return !v.empty() && v != "b0";
}

CareerBonus bonus_of(const CareerRecord& r, const CareerRules* rules) {
    CareerBonus out;
    if (!rules) return out;
    if (const RankRule* rank = rank_rule(career_rank(r.rank, r.data, rules), rules)) add_bonus(out, rank->bonus);
    for (int i = 0; i < medal_count(rules); ++i) {
        if (!has_medal(r, i, rules)) continue;
        add_bonus(out, i < kBaseMedals ? rules->award_bonus[static_cast<size_t>(i)]
                                       : rules->medals[static_cast<size_t>(i - kBaseMedals)].bonus);
    }
    return out;
}

void award_medals(game_data::ModValues& data, const CareerTotals& totals, std::string_view level,
                  const CareerRules* rules) {
    if (!rules) return;
    for (const MedalRule& m : rules->medals) {
        const std::string key = medal_key(m);
        if (const std::string_view v = value_of(data, m.mod, key); !v.empty() && v != "b0") continue;
        const std::string counter = key + ".wins";
        int32_t wins = number_of(value_of(data, m.mod, counter));
        if (std::any_of(m.theatre.begin(), m.theatre.end(),
                        [&](const std::string& l) { return files::iequals(l, level); }))
            data[m.mod][counter] = "i" + std::to_string(++wins);
        if (earned(m, totals, wins)) data[m.mod][key] = "b1";
    }
}

}  // namespace restta::game::units
