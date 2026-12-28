#include "mods/mod_table.h"

#include "core/text.h"

namespace restta::mods {

void ModTable::reject(const TableEntry& e, const std::string& why) const {
    set.skipped.push_back(mod + ": " + path + " line " + std::to_string(line) + " [" + std::string(e.section) + "] " +
                          std::string(e.key) + ": " + why);
}

bool ModTable::take(const TableEntry& e, double min, double max, double& out) const {
    const bool inside = text::parse_double(e.value, out) && out >= min && out <= max;  // false for NaN
    if (!inside) {
        reject(e, "not a number from " + std::to_string(static_cast<int>(min)) + " to " +
                      std::to_string(static_cast<int>(max)) + ": " + std::string(e.value));
        return false;
    }
    return claim(std::string(path) + " [" + std::string(e.section) + "] " + std::string(e.key));
}

void ModTable::read(std::string_view content, const std::function<void(const TableEntry&)>& entry) {
    if (content.starts_with("\xEF\xBB\xBF")) content.remove_prefix(3);
    text::LineReader reader(content);
    std::string_view text_line, section, key, value;
    while (reader.next(text_line)) {
        text_line = text::trim(text_line.substr(0, text_line.find_first_of(";#")));
        if (text_line.empty() || text::parse_section(text_line, section)) continue;
        line = reader.line_number();
        if (text::parse_key_value(text_line, key, value))
            entry({section, key, value});
        else
            reject({section, text_line, {}}, "line without key = value");
    }
}

}  // namespace restta::mods
