// Made up mods for the tests of the Lua panels and menus.
#pragma once

#include "core/files.h"
#include "mods/mod_set.h"
#include "test.h"

#include <algorithm>
#include <string>
#include <vector>

namespace mod_test {

// Some line of the output or messages contains part.
inline bool has(const std::vector<std::string>& lines, const std::string& part) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return l.find(part) != std::string::npos; });
}

// Writes one file of a made up mod below root.
inline void put(const std::string& root, const std::string& path, const std::string& content) {
    REQUIRE(restta::files::FileSystem(root).write_text(path, content));
}

// A mod set of one mod "test" with this script.
inline restta::mods::ModSet one_mod(const std::string& source) {
    restta::mods::ModSet set;
    restta::mods::ModInfo info;
    info.name = info.folder = "test";
    info.script = "main.lua";
    info.script_ok = true;
    info.source = source;
    set.mods.push_back(std::move(info));
    return set;
}

}  // namespace mod_test
