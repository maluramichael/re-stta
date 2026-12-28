#include "mods/mod_bugs.h"

#include "core/text.h"

namespace restta::mods {
namespace {

constexpr double kMaxBugRange = 500, kMaxAttackers = 1000;

struct Entry {
    std::string_view section, key, value;
};

struct Table {
    ModSet& set;
    const std::string& mod;
    const std::function<bool(const std::string&)>& claim;
    int line = 0;

    void reject(const Entry& e, const std::string& why) {
        set.skipped.push_back(mod + ": " + kBugTablePath + " line " + std::to_string(line) + " [" +
                              std::string(e.section) + "] " + std::string(e.key) + ": " + why);
    }
    // The value within its bounds; true if this mod is the one that sets the key.
    bool take(const Entry& e, double min, double max, double& out) {
        if (!text::parse_double(e.value, out) || !(out >= min && out <= max)) {
            reject(e, "not a number from " + std::to_string(static_cast<int>(min)) + " to " +
                          std::to_string(static_cast<int>(max)) + ": " + std::string(e.value));
            return false;
        }
        return claim(std::string(kBugTablePath) + " [" + std::string(e.section) + "] " + std::string(e.key));
    }

    void entry(const Entry& e) {
        int32_t type = -1;
        if (!e.section.starts_with("bug.") || !text::parse_int(e.section.substr(4), type) || type < 0 ||
            type >= game::units::kTypeCount)
            return reject(e, "section is not [bug.<unit type number>]");
        const auto id = static_cast<game::units::TypeId>(type);
        double v = 0;
        if (e.key == "detection") {
            if (take(e, 0, kMaxBugRange, v)) set.bugs[id].detection = static_cast<float>(v);
        } else if (e.key == "pursuit") {
            if (take(e, 0, kMaxBugRange, v)) set.bugs[id].pursuit = static_cast<float>(v);
        } else if (e.key == "attackers") {
            if (take(e, 1, kMaxAttackers, v)) set.bugs[id].attackers = static_cast<int>(v);
        } else {
            reject(e, "unknown key");
        }
    }
};

}  // namespace

void merge_bugs(ModSet& set, const std::string& mod, std::string_view content,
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
