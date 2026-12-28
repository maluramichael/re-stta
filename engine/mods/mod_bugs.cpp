#include "mods/mod_bugs.h"

#include "core/text.h"
#include "mods/mod_table.h"

namespace restta::mods {
namespace {

constexpr double kMaxBugRange = 500, kMaxAttackers = 1000;

void bug_entry(const ModTable& t, const TableEntry& e) {
    int32_t type = -1;
    if (!e.section.starts_with("bug.") || !text::parse_int(e.section.substr(4), type) || type < 0 ||
        type >= game::units::kTypeCount)
        return t.reject(e, "section is not [bug.<unit type number>]");
    const auto id = static_cast<game::units::TypeId>(type);
    double v = 0;
    if (e.key == "detection") {
        if (t.take(e, 0, kMaxBugRange, v)) t.set.bugs[id].detection = static_cast<float>(v);
    } else if (e.key == "pursuit") {
        if (t.take(e, 0, kMaxBugRange, v)) t.set.bugs[id].pursuit = static_cast<float>(v);
    } else if (e.key == "attackers") {
        if (t.take(e, 1, kMaxAttackers, v)) t.set.bugs[id].attackers = static_cast<int>(v);
    } else {
        t.reject(e, "unknown key");
    }
}

}  // namespace

void merge_bugs(ModSet& set, const std::string& mod, std::string_view content,
                const std::function<bool(const std::string& what)>& claim) {
    ModTable table{set, mod, kBugTablePath, claim};
    table.read(content, [&](const TableEntry& e) { bug_entry(table, e); });
}

}  // namespace restta::mods
