#include "game/research.h"

#include "game/debriefing.h"
#include "game/units/loadout_table.h"
#include "game_data/mod_save.h"

#include <algorithm>

namespace restta::game {

namespace u = units;

namespace {

constexpr std::string_view kSavePrefix = "research.";

size_t idx(int i) {
    return static_cast<size_t>(i);
}

bool base_row(int row) {
    return row >= 0 && row < u::kUpgradeCount;
}

bool in_range(const Research& r, int row) {
    return row >= 0 && idx(row) < r.entries.size();
}

// "<mod folder>:<id>" as the place in the mod data of the save.
struct SaveKey {
    std::string mod, key;
};
SaveKey save_key(const ResearchEntry& e) {
    const size_t colon = e.id.rfind(':');
    if (colon == std::string::npos) return {};
    return {e.id.substr(0, colon), std::string(kSavePrefix) + e.id.substr(colon + 1)};
}

// [UPGRADES] aus den Merkern neu, in Typreihenfolge.
void set_upgrade_names(game_data::PlatoonFile& p, const u::PlatoonUpgrades& up,
                       const game_data::UnitTypeLookup& types) {
    p.upgrades.clear();
    for (int t = 0; t < u::kTypeCount; ++t)
        if (up.unlocked[idx(t)]) p.upgrades.push_back(std::string(types.name_of(t)));
}

// false: the mod keeps as much as the save takes.
bool mark_researched(game_data::PlatoonFile& p, const SaveKey& at) {
    const std::string value = "b1";  // the boolean of store.platoon (mods/mod_store.cpp)
    const size_t grown = at.key.size() + value.size() + game_data::kModEntryBytes;
    const game_data::ModSave save = game_data::mod_save_of(p);
    if (game_data::mod_bytes(save, at.mod) + grown > game_data::kMaxModBytes ||
        game_data::mod_bytes(save, {}) + grown > game_data::kMaxAllModBytes)
        return false;
    p.mod_data.platoon[at.mod][at.key] = value;
    return true;
}

void unmark_researched(game_data::PlatoonFile& p, const SaveKey& at) {
    const auto mine = p.mod_data.platoon.find(at.mod);
    if (mine == p.mod_data.platoon.end()) return;
    mine->second.erase(at.key);
    if (mine->second.empty()) p.mod_data.platoon.erase(mine);
}

enum class Visit : uint8_t { New, Open, Done };

// Depth-first over the needs: sets depth, and collects the rows that need themselves over others.
struct Walk {
    Research& research;
    std::vector<Visit> state;
    std::vector<int> path;
    std::vector<int> circular;

    int depth(int row) {
        ResearchEntry& e = research.entries[idx(row)];
        if (state[idx(row)] == Visit::Done) return e.depth;
        if (state[idx(row)] == Visit::Open) {
            const auto from = std::find(path.begin(), path.end(), row);
            circular.insert(circular.end(), from, path.end());
            return 0;
        }
        state[idx(row)] = Visit::Open;
        path.push_back(row);
        int deepest = 0;
        for (const std::string& need : e.needs) deepest = std::max(deepest, depth(research.row_of(need)) + 1);
        path.pop_back();
        state[idx(row)] = Visit::Done;
        return e.depth = deepest;
    }
};

// The depth of every entry; returns the rows that need themselves over others.
std::vector<int> set_depths(Research& research) {
    Walk walk{research, std::vector<Visit>(research.entries.size(), Visit::New), {}, {}};
    for (size_t row = 0; row < research.entries.size(); ++row) walk.depth(static_cast<int>(row));
    return walk.circular;
}

}  // namespace

Research::Research() {
    for (int row = 0; row < u::kUpgradeCount; ++row) {
        ResearchEntry e;
        e.id = "base_" + std::to_string(row + 1);
        e.cost = u::upgrade_table()[idx(row)].cost;
        entries.push_back(std::move(e));
    }
}

int Research::row_of(std::string_view id) const {
    for (size_t i = 0; i < entries.size(); ++i)
        if (entries[i].id == id) return static_cast<int>(i);
    return -1;
}

const Research& base_research() {
    static const Research base;
    return base;
}

void order_research(Research& research, std::vector<std::string>& rejected) {
    for (ResearchEntry& e : research.entries)
        std::erase_if(e.needs, [&](const std::string& need) {
            if (research.row_of(need) >= 0) return false;
            rejected.push_back("research " + e.id + ": requires unknown entry " + need);
            return true;
        });
    if (const std::vector<int> circular = set_depths(research); !circular.empty()) {
        for (const int row : circular) {
            ResearchEntry& e = research.entries[idx(row)];
            if (e.needs.empty()) continue;  // named twice
            rejected.push_back("research " + e.id + ": requires itself over other entries");
            e.needs.clear();
        }
        set_depths(research);
    }
    std::stable_sort(research.entries.begin() + u::kUpgradeCount, research.entries.end(),
                     [](const ResearchEntry& a, const ResearchEntry& b) { return a.depth < b.depth; });
}

bool researched(const Research& research, int row, const game_data::PlatoonFile& p,
                const game_data::UnitTypeLookup& types) {
    if (!in_range(research, row)) return false;
    if (base_row(row)) return u::upgrade_unlocked(platoon_upgrades(p, types), u::upgrade_table()[idx(row)].base);
    const SaveKey at = save_key(research.entries[idx(row)]);
    const auto mine = p.mod_data.platoon.find(at.mod);
    return mine != p.mod_data.platoon.end() && mine->second.contains(at.key);
}

std::vector<int> missing_needs(const Research& research, int row, const game_data::PlatoonFile& p,
                               const game_data::UnitTypeLookup& types) {
    std::vector<int> out;
    if (!in_range(research, row)) return out;
    for (const std::string& need : research.entries[idx(row)].needs) {
        const int other = research.row_of(need);
        if (other >= 0 && !researched(research, other, p, types)) out.push_back(other);
    }
    return out;
}

std::array<bool, u::kTypeCount> locked_types(const Research& research, const game_data::PlatoonFile& p,
                                             const game_data::UnitTypeLookup& types) {
    std::array<bool, u::kTypeCount> gated{}, open{};
    for (size_t row = 0; row < research.entries.size(); ++row) {
        const std::vector<u::TypeId>& unlocks = research.entries[row].unlocks;
        if (unlocks.empty()) continue;
        const bool have = researched(research, static_cast<int>(row), p, types);
        for (const u::TypeId t : unlocks)
            if (u::valid_type(t)) (have ? open : gated)[idx(t)] = true;
    }
    for (size_t t = 0; t < gated.size(); ++t) gated[t] = gated[t] && !open[t];
    return gated;
}

std::map<AttrCell, std::string> research_cells(const Research& research, const game_data::PlatoonFile& p,
                                               const game_data::UnitTypeLookup& types) {
    std::vector<const ResearchEntry*> have;
    for (size_t row = 0; row < research.entries.size(); ++row) {
        const ResearchEntry& e = research.entries[row];
        if (!e.cells.empty() && researched(research, static_cast<int>(row), p, types)) have.push_back(&e);
    }
    std::stable_sort(have.begin(), have.end(),
                     [](const ResearchEntry* a, const ResearchEntry* b) { return a->depth < b->depth; });
    std::map<AttrCell, std::string> out;
    for (const ResearchEntry* e : have)
        for (const auto& [cell, value] : e->cells) out.insert_or_assign(cell, value);
    return out;
}

UpgradeRow upgrade_row(const UpgradePage& page, int row, const game_data::UnitTypeLookup& types,
                       const ResearchRules& rules) {
    const Research& research = rules.research;
    if (!in_range(research, row) || researched(research, row, page.before, types) || !page.allowed)
        return UpgradeRow::Locked;
    if (researched(research, row, page.after, types)) return UpgradeRow::Bought;
    if (!missing_needs(research, row, page.after, types).empty()) return UpgradeRow::Locked;
    if (rules.loadout.switch_3 == 1 || research.entries[idx(row)].cost <= page.after.upgrade_points)
        return UpgradeRow::Affordable;
    return UpgradeRow::TooExpensive;
}

bool toggle_upgrade(game_data::PlatoonFile& after, int row, const game_data::UnitTypeLookup& types,
                    const ResearchRules& rules) {
    const Research& research = rules.research;
    if (!in_range(research, row)) return false;
    const ResearchEntry& e = research.entries[idx(row)];
    const bool bought = researched(research, row, after, types);
    if (bought) {
        for (size_t other = 0; other < research.entries.size(); ++other)
            if (std::ranges::find(research.entries[other].needs, e.id) != research.entries[other].needs.end() &&
                researched(research, static_cast<int>(other), after, types))
                return false;
    } else if (!missing_needs(research, row, after, types).empty() ||
               (rules.loadout.switch_3 != 1 && e.cost > after.upgrade_points)) {
        return false;
    }
    if (base_row(row)) {
        const u::TypeId base = u::upgrade_table()[idx(row)].base;
        if (!u::valid_type(base)) return false;
        u::PlatoonUpgrades up = platoon_upgrades(after, types);
        // 0x51ebb8: Rückgabe setzt den Merker des Grundtyps auf 0.
        up.unlocked[idx(base)] = !bought;
        set_upgrade_names(after, up, types);
    } else if (bought) {
        unmark_researched(after, save_key(e));
    } else if (!mark_researched(after, save_key(e))) {
        return false;
    }
    after.upgrade_points += bought ? e.cost : -e.cost;
    return true;
}

}  // namespace restta::game
