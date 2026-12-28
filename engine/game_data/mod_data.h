// Data of Lua mods in the save game (docs/modding.md, "Saved data"). The engine's own addition: a section [MODDATA] in
// platoons/*.plt that the original skips. Without mod data no section is written, so such a file is as the original
// writes it. The data of a mod that is off or missing is read and written like any other.
//
//   d<n>=<mod> v <version>              <mod> the mod folder
//   d<n>=<mod> c <key> <value>          c campaign, p platoon, u<slot> the soldier on that slot (Unit<slot>)
//
// Every token but the scope and the version is percent encoded; the engine does not look into a value.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

namespace restta::game_data {

// mod folder -> key -> value
using ModValues = std::map<std::string, std::map<std::string, std::string>>;

struct ModData {
    std::map<std::string, int32_t> versions;  // per mod, set by the mod itself
    ModValues campaign, platoon;

    bool operator==(const ModData&) const = default;
};

inline constexpr size_t kMaxModFolderBytes = 255;
inline constexpr size_t kMaxModKeyBytes = 64;
inline constexpr size_t kMaxModValueBytes = 1025;  // a type letter and 1024 bytes of text
// What one mod may keep in a file, and all mods together: keys and values plus kModEntryBytes per entry.
inline constexpr size_t kModEntryBytes = 8;
inline constexpr size_t kMaxModBytes = 64 * 1024;
inline constexpr size_t kMaxAllModBytes = 256 * 1024;

}  // namespace restta::game_data
