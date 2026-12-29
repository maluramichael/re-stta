#include "mods/mod_limits.h"

#include "core/text.h"
#include "mods/mod_table.h"

#include <algorithm>

namespace restta::mods {
namespace {

using namespace game_data;

constexpr std::string_view kLimits = "limits", kMission = "mission.";

struct Key {
    std::string_view name;
    int min, max;
};

constexpr Key kPlatoonKeys[] = {
    {"platoon", kPlatoonUnitSlots, kMaxPlatoon},
    {"strike_team", kStrikeTeamSlots, kMaxStrikeTeam},
    {"specialists", kSpecialistSlotCount, kMaxSpecialists},
    {"squads", 3, kMaxSquads},
};
constexpr Key kMissionKeys[] = {
    {"troopers", 0, kMaxStrikeTeam - kSpecialistSlotCount},
    {"specialists", 0, kMaxSpecialists},
};

template <class T>
struct SwarmKey {
    std::string_view name;
    int min = 0, max = 0;
    std::optional<T> game::SwarmRules::* member = nullptr;
};

constexpr SwarmKey<int32_t> kSwarmCounts[] = {
    {"bugs_total", 0, 800, &game::SwarmRules::bugs_total},
    {"nest_passive", 0, 120, &game::SwarmRules::nest_passive},
    {"nest_alert", 0, 120, &game::SwarmRules::nest_alert},
    {"nest_total", -1, 100000, &game::SwarmRules::nest_total},
};
constexpr SwarmKey<double> kSwarmValues[] = {
    {"passive_seconds", 0, 600, &game::SwarmRules::passive_seconds},
    {"alert_seconds", 0, 600, &game::SwarmRules::alert_seconds},
    {"wake_radius", 0, 500, &game::SwarmRules::wake_radius},
};

// True if the key is one of the nests; section is "mission.<LEVEL>" or "mission.*".
bool swarm_entry(const ModTable& t, const TableEntry& e) {
    const std::string level(e.section.substr(kMission.size()));
    double v = 0;
    for (const SwarmKey<int32_t>& k : kSwarmCounts) {
        if (k.name != e.key) continue;
        int32_t n = 0;
        if (!text::parse_int(e.value, n))
            t.reject(e, "not a whole number: " + std::string(e.value));
        else if (t.take(e, k.min, k.max, v))
            t.set.swarm[level].*k.member = n;
        return true;
    }
    for (const SwarmKey<double>& k : kSwarmValues) {
        if (k.name != e.key) continue;
        if (t.take(e, k.min, k.max, v)) t.set.swarm[level].*k.member = v;
        return true;
    }
    return false;
}

void limits_entry(const ModTable& t, const TableEntry& e) {
    std::string section(e.section);
    std::span<const Key> keys = kPlatoonKeys;
    if (section.starts_with(kMission) && section.size() > kMission.size()) {
        section = std::string(kMission) + text::upper(section.substr(kMission.size()));
        if (swarm_entry(t, {section, e.key, e.value})) return;
        keys = section.ends_with('*') ? std::span<const Key>() : std::span<const Key>(kMissionKeys);
    } else if (section != kLimits) {
        return t.reject(e, "unknown key");
    }
    const auto key = std::find_if(keys.begin(), keys.end(), [&](const Key& k) { return k.name == e.key; });
    if (key == keys.end()) return t.reject(e, "unknown key");
    int32_t n = 0;
    if (!text::parse_int(e.value, n)) return t.reject(e, "not a whole number: " + std::string(e.value));
    double v = 0;
    if (!t.take({section, e.key, e.value}, key->min, key->max, v)) return;
    t.set.limit_values[{section, std::string(e.key)}] = {n, t.mod + ": " + t.path + " line " + std::to_string(t.line) +
                                                                " [" + std::string(e.section) + "] " +
                                                                std::string(e.key)};
}

const LimitValue* find(const ModSet& set, const std::string& key) {
    const auto it = set.limit_values.find({std::string(kLimits), key});
    return it == set.limit_values.end() ? nullptr : &it->second;
}

// [limits]: what no mod sets follows from the rest, so "platoon = 64" or "specialists = 4" alone are enough.
PlatoonLayout layout_of(ModSet& set) {
    const LimitValue* platoon_key = find(set, "platoon");
    const LimitValue* strike_key = find(set, "strike_team");
    const LimitValue* specialists_key = find(set, "specialists");
    const LimitValue* squads_key = find(set, "squads");
    const auto reject = [&](const LimitValue* at, const char* why) {
        set.skipped.push_back(at->where + ": " + why + ": " + std::to_string(at->value));
    };

    PlatoonLayout out;
    if (squads_key) out.squads = squads_key->value;
    if (specialists_key) out.specialists = specialists_key->value;
    const int smallest = kTrooperSlotCount + out.specialists;
    int strike = strike_key ? strike_key->value : smallest;
    if (strike < smallest) {
        reject(strike_key, "leaves fewer than 18 troopers beside the specialists");
        strike = smallest;
    }
    int platoon = platoon_key ? platoon_key->value : kReserveSlotCount + strike;
    if (platoon < kReserveSlotCount + strike) {
        if (strike_key && platoon >= kReserveSlotCount + smallest) {
            reject(strike_key, "leaves fewer than 36 in reserve");
            strike = platoon - kReserveSlotCount;
        } else {
            // Without a platoon key the platoon follows the strike team, so there is one here.
            reject(platoon_key, "leaves fewer than 36 in reserve");
            platoon = kReserveSlotCount + strike;
        }
    }
    out.troopers = strike - out.specialists;
    out.reserve = platoon - strike;
    return out;
}

}  // namespace

void merge_limits(ModSet& set, const std::string& mod, std::string_view content,
                  const std::function<bool(const std::string& what)>& claim) {
    ModTable table{set, mod, kLimitsTablePath, claim};
    table.read(content, [&](const TableEntry& e) { limits_entry(table, e); });
}

void finish_limits(ModSet& set) {
    set.platoon.layout = layout_of(set);
    set.equipment.squads = set.platoon.layout.squads;
    for (const auto& [name, value] : set.limit_values) {
        const auto& [section, key] = name;
        if (section == kLimits) continue;
        const bool troopers = key == "troopers";
        const int most = troopers ? set.platoon.layout.troopers : set.platoon.layout.specialists;
        if (value.value > most) {
            set.skipped.push_back(value.where + ": more than the platoon has places for (" + std::to_string(most) +
                                  "): " + std::to_string(value.value));
            continue;
        }
        game::SquadSize& level = set.platoon.levels[section.substr(kMission.size())];
        (troopers ? level.troopers : level.specialists) = value.value;
    }
}

game::SwarmRules swarm_for(const ModSet& set, std::string_view level) {
    game::SwarmRules out;
    for (const std::string& name : {std::string(kAllLevels), text::upper(level)}) {
        const auto it = set.swarm.find(name);
        if (it == set.swarm.end()) continue;
        const auto take = [&](const auto& key) {
            if (it->second.*key.member) out.*key.member = it->second.*key.member;
        };
        for (const auto& k : kSwarmCounts) take(k);
        for (const auto& k : kSwarmValues) take(k);
    }
    return out;
}

}  // namespace restta::mods
