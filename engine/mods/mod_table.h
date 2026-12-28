// One tables/<name>.ini of one mod: "key = value" in sections, ';' and '#' start a comment. A key that is unknown or
// out of its bounds goes to set.skipped with its line, the rest of the file still counts.
#pragma once

#include "mods/mod_set.h"

#include <functional>
#include <string>
#include <string_view>

namespace restta::mods {

struct TableEntry {
    std::string_view section, key, value;
};

struct ModTable {
    ModSet& set;
    const std::string& mod;
    const char* path = nullptr;
    const std::function<bool(const std::string& what)>& claim;  // true if no mod above has set the key
    int line = 0;

    void reject(const TableEntry& e, const std::string& why) const;
    // The value within its bounds; true if this mod is the one that sets the key.
    bool take(const TableEntry& e, double min, double max, double& out) const;
    void read(std::string_view content, const std::function<void(const TableEntry&)>& entry);
};

}  // namespace restta::mods
