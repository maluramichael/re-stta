#include "mods/mod_research.h"

#include "core/text.h"
#include "game/units/loadout_table.h"
#include "mods/mod_table.h"

#include <algorithm>
#include <optional>
#include <vector>

namespace restta::mods {
namespace {

using game::ResearchEntry;
namespace units = game::units;

constexpr std::string_view kSectionPrefix = "research.";
constexpr size_t kMaxIdBytes = 32;  // with "research." within the key of the save (game_data::kMaxModKeyBytes)
constexpr size_t kMaxNameBytes = 64;
constexpr int32_t kMaxCost = 1000000;
constexpr int32_t kNoCost = -1;  // a new entry until its cost is read

bool valid_id(std::string_view id) {
    return !id.empty() && id.size() <= kMaxIdBytes &&
           std::ranges::all_of(id, [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

bool base_id(std::string_view id) {
    return game::base_research().row_of(id) >= 0;
}

bool valid_number(std::string_view v) {
    double n = 0;
    return text::parse_double(v, n) && n >= -1000000 && n <= 1000000;  // false for NaN and "inf"
}

struct Table {
    const ModTable& table;
    const ModInfo& mod;
    TableEntry at{};                          // the line being read, for messages
    std::optional<std::string_view> section;  // of the line before
    int row = -1;                             // the entry of the section, -1: the section is left out

    ModSet& set() const { return table.set; }
    void reject(const std::string& why) const { table.reject(at, why); }
    ResearchEntry& entry() const { return set().research.entries[static_cast<size_t>(row)]; }

    // "base_3" and "other:id" as written, a plain id is an entry of this mod.
    std::string full_id(std::string_view id) const {
        if (base_id(id) || id.find(':') != std::string_view::npos) return std::string(id);
        return mod.folder + ":" + std::string(id);
    }

    void open(std::string_view name) {
        section = name;
        row = -1;
        if (!name.starts_with(kSectionPrefix)) return reject("unknown section");
        const std::string_view id = name.substr(kSectionPrefix.size());
        if (!valid_id(id)) return reject("an id is 1 to 32 characters of a-z, 0-9 and _");
        const std::string full = full_id(id);
        row = set().research.row_of(full);
        if (row >= 0) return;
        if (id.starts_with("base_")) return reject("the game has base_1 to base_14");
        if (set().research.entries.size() >= static_cast<size_t>(game::kMaxResearchEntries))
            return reject("more than " + std::to_string(game::kMaxResearchEntries) + " entries");
        ResearchEntry e;
        e.id = full;
        e.name = std::string(id);
        e.cost = kNoCost;
        set().research.entries.push_back(std::move(e));
        row = static_cast<int>(set().research.entries.size()) - 1;
    }

    // true if this mod is the one that sets the key.
    bool take(std::string_view key) {
        return table.claim(std::string(kResearchTablePath) + " [research." + entry().id + "] " + std::string(key));
    }

    void name(std::string_view v) {
        if (v.empty() || v.size() > kMaxNameBytes) return reject("name: 1 to 64 characters");
        if (take("name")) entry().name = std::string(v);
    }

    void cost(std::string_view v) {
        int32_t n = 0;
        if (!text::parse_int(v, n) || n < 0 || n > kMaxCost)
            return reject("cost: not a number from 0 to 1000000: " + std::string(v));
        if (take("cost")) entry().cost = n;
    }

    void needs(std::string_view v) {
        std::vector<std::string> ids;
        for (const std::string_view part : text::split(v, ',')) {
            const std::string_view id = text::trim(part);
            if (id.empty()) continue;
            const size_t colon = id.rfind(':');
            if (!valid_id(colon == std::string_view::npos ? id : id.substr(colon + 1)))
                return reject("requires: not an id: " + std::string(id));
            ids.push_back(full_id(id));
        }
        if (take("requires")) entry().needs = std::move(ids);
    }

    // "comm" (of this mod) or "other:comm"; kNoType if no mod that is on defines it.
    units::TypeId device(std::string_view id) const {
        const std::string key =
            id.find(':') == std::string_view::npos ? mod.folder + ":" + std::string(id) : std::string(id);
        for (const units::ModDevice& d : set().equipment.devices)
            if (units::mod_item_key(d.id) == key) return d.id;
        return units::kNoType;
    }

    void unlocks(std::string_view v) {
        std::vector<units::TypeId> types;
        for (const std::string_view part : text::split(v, ',')) {
            const std::string_view word = text::trim(part);
            int32_t n = -1;
            if (word.empty()) continue;
            if (word.starts_with("device:")) {
                const units::TypeId d = device(word.substr(7));
                if (d == units::kNoType) return reject("unknown device: " + std::string(word));
                types.push_back(d);
                continue;
            }
            if (!word.starts_with("type:") || !text::parse_int(word.substr(5), n) || !units::valid_type(n))
                return reject("not type:<unit type number> or device:<id>: " + std::string(word));
            types.push_back(static_cast<units::TypeId>(n));
        }
        if (take("unlocks")) entry().unlocks = std::move(types);
    }

    // "190.HP = -40": one cell of units/st_db_attr.txt.
    void cell(std::string_view key, std::string_view v) {
        const size_t dot = key.find('.');
        int32_t type = -1;
        const bool typed =
            dot != std::string_view::npos && text::parse_int(key.substr(0, dot), type) && units::valid_type(type);
        const int column = typed ? attr_column(key.substr(dot + 1)) : -1;
        if (column < 0) return reject(std::string(key) + ": unknown key");
        if (!valid_number(v)) return reject(std::string(key) + ": not a number: " + std::string(v));
        if (take(std::to_string(type) + " " + std::to_string(column))) entry().cells[{type, column}] = std::string(v);
    }

    void value(const TableEntry& e) {
        at = e;
        if (section != e.section) open(e.section);
        if (row < 0) return;  // the section was named when it was left out
        const std::string_view key = e.key, v = e.value;
        if (key == "name") return name(v);
        if (key == "cost") return cost(v);
        if (key == "requires") return needs(v);
        if (key == "unlocks") return unlocks(v);
        cell(key, v);
    }
};

}  // namespace

void merge_research(ModSet& set, const ModInfo& mod, std::string_view content,
                    const std::function<bool(const std::string& what)>& claim) {
    ModTable table{set, mod.name, kResearchTablePath, claim};
    Table research{table, mod};
    table.read(content, [&](const TableEntry& e) { research.value(e); });
    std::erase_if(set.research.entries, [&](const ResearchEntry& e) {
        if (e.cost != kNoCost) return false;
        set.skipped.push_back(mod.name + ": " + kResearchTablePath + " " + e.id + ": no cost, left out");
        return true;
    });
}

}  // namespace restta::mods
