#include "mods/mod_career.h"

#include "core/text.h"
#include "game/units/career.h"
#include "game/units/rank_table.h"
#include "mods/mod_table.h"

#include <algorithm>

namespace restta::mods {
namespace {

namespace u = game::units;

constexpr double kMinPercent = -90, kMaxPercent = 500, kMaxArmour = 1000, kMaxXp = 2e9, kMaxNeed = 1e9;
constexpr size_t kMaxNameBytes = 80, kMaxNeeds = 4;
constexpr const char* kStatKeys[] = {"str", "acc", "range", "hp", "spd", "psi", "arm"};  // order of SoldierStat
constexpr std::pair<std::string_view, u::MedalNeed> kNeeds[] = {{"kills", u::MedalNeed::Kills},
                                                                {"sorties", u::MedalNeed::Sorties},
                                                                {"wins", u::MedalNeed::Wins},
                                                                {"xp", u::MedalNeed::Xp},
                                                                {"theatre_wins", u::MedalNeed::TheatreWins}};

// ModTable with the text and bonus keys of the career tables. number() leaves the claim to the caller.
struct Table : ModTable {
    const ModInfo& info;

    std::string where(const TableEntry& e) const {
        return std::string(path) + " [" + std::string(e.section) + "] " + std::string(e.key);
    }
    bool number(const TableEntry& e, double min, double max, double& out) const {
        if (text::parse_double(e.value, out) && out >= min && out <= max) return true;  // false for NaN
        reject(e, "not a number from " + std::to_string(static_cast<long long>(min)) + " to " +
                      std::to_string(static_cast<long long>(max)) + ": " + std::string(e.value));
        return false;
    }
    bool text_value(const TableEntry& e, std::string& out) const {
        if (e.value.empty() || e.value.size() > kMaxNameBytes) {
            reject(e, "empty or longer than 80 bytes");
            return false;
        }
        out = std::string(e.value);
        return true;
    }
    // The percent keys and armour_points; false: not one of them.
    bool bonus(const TableEntry& e, u::CareerBonus& to) const {
        double v = 0;
        if (e.key == "armour_points") {
            if (number(e, -kMaxArmour, kMaxArmour, v)) to.armour = static_cast<float>(v);
            return true;
        }
        for (size_t i = 0; i < std::size(kStatKeys); ++i) {
            if (e.key != kStatKeys[i]) continue;
            if (number(e, kMinPercent, kMaxPercent, v)) to.percent[i] = static_cast<float>(v);
            return true;
        }
        return false;
    }
};

// name, short and icon of a rank.
void rank_text(Table& t, const TableEntry& e, int n) {
    std::string s;
    if (!t.text_value(e, s) || !t.claim(t.where(e))) return;
    u::RankRule& rank = t.set.career.ranks[n];
    if (e.key == "name") rank.name = s;
    if (e.key == "short") rank.short_name = s;
    if (e.key == "icon") rank.icon = s;
}

// [level.<n>] of ranks.ini: the XP from which a soldier has the Grade n.
void level_entry(Table& t, const TableEntry& e) {
    int32_t n = 0;
    if (!text::parse_int(e.section.substr(6), n) || n < 1 || n > u::kLevelCount)
        return t.reject(e, "not a section [level.1] to [level.50]");
    if (e.key != "xp") return t.reject(e, "unknown key");
    double v = 0;
    if (t.number(e, 0, kMaxXp, v) && t.claim(t.where(e))) t.set.career.levels[n] = static_cast<int32_t>(v);
}

void rank_entry(Table& t, const TableEntry& e) {
    if (e.section.starts_with("level.")) return level_entry(t, e);
    int32_t n = -1;
    if (!e.section.starts_with("rank.") || !text::parse_int(e.section.substr(5), n) || n < 0 || n >= u::kMaxRanks)
        return t.reject(e, "not a section [rank.0] to [rank.31] or [level.1] to [level.50]");
    if (e.key == "name" || e.key == "short" || e.key == "icon") return rank_text(t, e, n);
    // Built aside first: a rejected value must not claim the key or create the rank.
    u::RankRule given;
    double v = 0;
    if (e.key == "xp") {
        if (t.number(e, 0, kMaxXp, v) && t.claim(t.where(e))) t.set.career.ranks[n].xp = static_cast<int32_t>(v);
    } else if (e.key == "per_platoon") {
        if (t.number(e, 0, u::kMaxPerPlatoon, v) && t.claim(t.where(e)))
            t.set.career.ranks[n].per_platoon = static_cast<int>(v);
    } else if (const size_t before = t.set.skipped.size(); t.bonus(e, given.bonus)) {
        if (before == t.set.skipped.size() && t.claim(t.where(e)))
            u::add_bonus(t.set.career.ranks[n].bonus, given.bonus);
    } else {
        t.reject(e, "unknown key");
    }
}

// "kills 500, wins 3"
bool parse_needs(std::string_view value, std::vector<std::pair<u::MedalNeed, int32_t>>& out) {
    out.clear();
    for (std::string_view part : text::split(value, ',')) {
        part = text::trim(part);
        const size_t space = part.find(' ');
        const auto* kind = std::find_if(std::begin(kNeeds), std::end(kNeeds),
                                        [&](const auto& k) { return k.first == part.substr(0, space); });
        double v = 0;
        const bool good = space != std::string_view::npos && kind != std::end(kNeeds) &&
                          text::parse_double(text::trim(part.substr(space)), v) && v >= 0 && v <= kMaxNeed;
        if (!good) return false;
        out.emplace_back(kind->second, static_cast<int32_t>(v));
    }
    return !out.empty() && out.size() <= kMaxNeeds;
}

// Index of "award1" to "award8", else -1.
int base_award(std::string_view id) {
    int32_t n = 0;
    return id.starts_with("award") && text::parse_int(id.substr(5), n) && n >= 1 && n <= u::kBaseMedals ? n - 1 : -1;
}

bool valid_id(std::string_view id) {
    return !id.empty() && id.size() <= u::kMaxMedalIdBytes && std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    });
}

// The medal of this mod and section, appended on its first key; nullptr beyond the limit.
u::MedalRule* medal_of(Table& t, std::string_view id) {
    auto& medals = t.set.career.medals;
    for (u::MedalRule& m : medals)
        if (m.mod == t.info.folder && m.id == id) return &m;
    if (static_cast<int>(medals.size()) >= u::kMaxMedals) return nullptr;
    u::MedalRule& m = medals.emplace_back();
    m.mod = t.info.folder;
    m.id = std::string(id);
    return &m;
}

void medal_entry(Table& t, const TableEntry& e) {
    const std::string_view id = e.section.starts_with("medal.") ? e.section.substr(6) : std::string_view();
    if (!valid_id(id)) return t.reject(e, "not a section [medal.<a-z0-9_>]");
    if (const int award = base_award(id); award >= 0) {
        u::CareerBonus given;
        const size_t before = t.set.skipped.size();
        if (!t.bonus(e, given)) return t.reject(e, "an award of the game only takes bonus keys");
        if (before == t.set.skipped.size() && t.claim(t.where(e)))
            u::add_bonus(t.set.career.award_bonus[static_cast<size_t>(award)], given);
        return;
    }
    u::MedalRule* m = medal_of(t, id);
    if (!m) return t.reject(e, "more than 64 medals");
    if (e.key == "name") {
        (void)t.text_value(e, m->name);
    } else if (e.key == "icon") {
        (void)t.text_value(e, m->icon);
    } else if (e.key == "needs") {
        if (!parse_needs(e.value, m->needs)) {
            m->needs.clear();
            t.reject(e, "up to 4 of kills, sorties, wins, xp, theatre_wins with a number, comma separated");
        }
    } else if (e.key == "theatre") {
        m->theatre.clear();
        for (const std::string_view level : text::split(e.value, ',')) m->theatre.emplace_back(text::trim(level));
    } else if (!t.bonus(e, m->bonus)) {
        t.reject(e, "unknown key");
    }
}

// The first rank whose XP does not grow, or 0.
int first_wrong_xp(const u::CareerRules& c) {
    for (int n = 1; n < u::rank_count(&c); ++n)
        if (u::rank_xp(n, &c) <= u::rank_xp(n - 1, &c)) return n;
    return 0;
}

// Drops level keys until the XP grows from level to level. Every round drops one, so this ends.
void order_levels(ModSet& set) {
    auto& levels = set.career.levels;
    for (int n = 2; n <= u::kLevelCount; ++n) {
        if (u::level_xp(n, &set.career) > u::level_xp(n - 1, &set.career)) continue;
        const int drop = levels.contains(n) ? n : n - 1;
        set.skipped.push_back(std::string(kRanksTablePath) + " [level." + std::to_string(drop) +
                              "] xp: must grow from level to level");
        levels.erase(drop);
        n = 1;  // from the start again
    }
}

// Drops rank n and all above it.
void cut_ranks(ModSet& set, int n, const std::string& why) {
    set.skipped.push_back(std::string(kRanksTablePath) + " [rank." + std::to_string(n) + "] and above: " + why);
    set.career.ranks.erase(set.career.ranks.lower_bound(n), set.career.ranks.end());
}

}  // namespace

void merge_ranks(ModSet& set, const ModInfo& mod, std::string_view content,
                 const std::function<bool(const std::string& what)>& claim) {
    Table table{{set, mod.name, kRanksTablePath, claim}, mod};
    table.read(content, [&](const TableEntry& e) { rank_entry(table, e); });
}

void merge_medals(ModSet& set, const ModInfo& mod, std::string_view content,
                  const std::function<bool(const std::string& what)>& claim) {
    Table table{{set, mod.name, kMedalsTablePath, claim}, mod};
    table.read(content, [&](const TableEntry& e) { medal_entry(table, e); });
}

void finish_career(ModSet& set) {
    order_levels(set);
    auto& ranks = set.career.ranks;
    for (int n = u::kRankCount; n < u::rank_count(&set.career); ++n) {
        const auto it = ranks.find(n);
        if (it == ranks.end() || !it->second.xp) {
            cut_ranks(set, n, "a rank above 8 needs xp, and the ranks have no gaps");
            break;
        }
    }
    // Every round drops one xp key or ranks, so this ends.
    while (const int n = first_wrong_xp(set.career)) {
        if (n >= u::kRankCount) {
            cut_ranks(set, n, "xp must be more than that of the rank below");
            continue;
        }
        const int drop = ranks.contains(n) && ranks[n].xp ? n : n - 1;
        set.skipped.push_back(std::string(kRanksTablePath) + " [rank." + std::to_string(drop) +
                              "] xp: must grow from rank to rank");
        ranks[drop].xp.reset();
    }
}

}  // namespace restta::mods
