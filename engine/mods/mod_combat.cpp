#include "mods/mod_combat.h"

#include "core/text.h"

#include <type_traits>

namespace restta::mods {
namespace {

using game::CombatRules;
using game::WeaponRule;

template <auto Member>
void assign(CombatRules& rules, double v) {
    rules.*Member = static_cast<std::remove_reference_t<decltype(rules.*Member)>>(v);
}

struct Key {
    std::string_view section, name;
    double min, max;
    void (*set)(CombatRules&, double);
};

constexpr Key kKeys[] = {
    {"targeting", "retain_seconds", 0, 60, assign<&CombatRules::retain_seconds>},
    {"targeting", "stealth_engage", 0, 500, assign<&CombatRules::stealth_engage>},
    {"targeting", "aggressive_engage", 0, 500, assign<&CombatRules::aggressive_engage>},
    {"targeting", "hit_chance_base", 0, 100, assign<&CombatRules::hit_chance_base>},
    {"targeting", "in_range_margin", 0, 50, assign<&CombatRules::in_range_margin>},
    {"abilities", "heal_per_second", 0, 1000, assign<&CombatRules::heal_per_second>},
    {"abilities", "repair_per_second", 0, 1000, assign<&CombatRules::repair_per_second>},
    {"abilities", "treat_range", 1, 100, assign<&CombatRules::treat_range>},
    {"abilities", "cloak_seconds", 0, 3600, assign<&CombatRules::cloak_seconds>},
    {"abilities", "cloak_recharge", 0, 100, assign<&CombatRules::cloak_recharge>},
    {"abilities", "sense_range", 0, 1000, assign<&CombatRules::sense_range>},
    {"abilities", "control_range", 0, 1000, assign<&CombatRules::control_range>},
    {"abilities", "shadow_range", 0, 1000, assign<&CombatRules::shadow_range>},
    {"abilities", "medevac_boat_seconds", 0, 600, assign<&CombatRules::medevac_boat_seconds>},
    {"abilities", "fallen_seconds", 1, 3600, assign<&CombatRules::fallen_seconds>},
    {"abilities", "nova_radius", 0, 1000, assign<&CombatRules::nova_radius>},
    {"mines", "line_width", 0, 100, assign<&CombatRules::mine_line_width>},
    {"mines", "scatter", 0, 50, assign<&CombatRules::mine_scatter>},
    {"mines", "trigger", 0, 2, assign<&CombatRules::mine_trigger>},
    {"resupply", "reach", 0, 100, assign<&CombatRules::refill_reach>},
};

constexpr double kMaxWeaponRange = 500, kMaxAccuracy = 100, kMaxFactor = 1000;

// "weapon.170" with prefix "weapon." -> 170.
bool type_of(std::string_view section, std::string_view prefix, game::units::TypeId& out) {
    int32_t n = -1;
    if (!section.starts_with(prefix) || !text::parse_int(section.substr(prefix.size()), n)) return false;
    out = static_cast<game::units::TypeId>(n);
    return n >= 0 && n < game::units::kTypeCount;
}

struct Entry {
    std::string_view section, key, value;
};

struct Table {
    ModSet& set;
    const std::string& mod;
    const std::function<bool(const std::string&)>& claim;
    int line = 0;

    void reject(const Entry& e, const std::string& why) {
        set.skipped.push_back(mod + ": " + kCombatTablePath + " line " + std::to_string(line) + " [" +
                              std::string(e.section) + "] " + std::string(e.key) + ": " + why);
    }
    // The value within its bounds; true if this mod is the one that sets the key.
    bool take(const Entry& e, double min, double max, double& out) {
        const bool inside = text::parse_double(e.value, out) && out >= min && out <= max;  // false for NaN
        if (!inside) {
            reject(e, "not a number from " + std::to_string(static_cast<int>(min)) + " to " +
                          std::to_string(static_cast<int>(max)) + ": " + std::string(e.value));
            return false;
        }
        return claim(std::string(kCombatTablePath) + " [" + std::string(e.section) + "] " + std::string(e.key));
    }

    void weapon(const Entry& e, game::units::TypeId type) {
        std::optional<float> WeaponRule::* member = nullptr;
        double max = 0;
        if (e.key == "min_range") member = &WeaponRule::min_range, max = kMaxWeaponRange;
        if (e.key == "accuracy") member = &WeaponRule::accuracy, max = kMaxAccuracy;
        if (!member) return reject(e, "unknown key");
        double v = 0;
        if (take(e, 0, max, v)) set.combat.weapons[type].*member = static_cast<float>(v);
    }

    void damage(const Entry& e, game::units::TypeId source) {
        int32_t target = -1;
        if (!text::parse_int(e.key, target) || target < 0 || target >= game::units::kTypeCount)
            return reject(e, "not a unit type number");
        double v = 0;
        if (take(e, 0, kMaxFactor, v))
            set.combat.damage[{source, static_cast<game::units::TypeId>(target)}] = static_cast<float>(v);
    }

    void entry(const Entry& e) {
        game::units::TypeId type = 0;
        if (type_of(e.section, "weapon.", type)) return weapon(e, type);
        if (type_of(e.section, "damage.", type)) return damage(e, type);
        for (const Key& k : kKeys) {
            if (k.section != e.section || k.name != e.key) continue;
            double v = 0;
            if (take(e, k.min, k.max, v)) k.set(set.combat, v);
            return;
        }
        reject(e, "unknown key");
    }
};

}  // namespace

void merge_combat(ModSet& set, const std::string& mod, std::string_view content,
                  const std::function<bool(const std::string& what)>& claim) {
    Table table{set, mod, claim};
    if (content.starts_with("\xEF\xBB\xBF")) content.remove_prefix(3);
    text::LineReader reader(content);
    std::string_view line, section, key, value;
    while (reader.next(line)) {
        line = text::trim(line.substr(0, line.find_first_of(";#")));
        if (line.empty() || text::parse_section(line, section)) continue;
        table.line = reader.line_number();
        if (text::parse_key_value(line, key, value))
            table.entry({section, key, value});
        else
            table.reject({section, line, {}}, "line without key = value");
    }
}

}  // namespace restta::mods
