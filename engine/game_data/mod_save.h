// The mod data (game_data/mod_data.h) of a whole platoon: as a section of the .plt and as the copy a mission or a menu
// works on.
#pragma once

#include "data/ini.h"
#include "game_data/platoon_file.h"

#include <array>
#include <string>
#include <string_view>

namespace restta::game_data {

// The soldiers by their slot in the file (Unit<slot>).
struct ModSave {
    ModData data;
    std::array<ModValues, kPlatoonFileSlots> soldiers;

    bool operator==(const ModSave&) const = default;
};

ModSave mod_save_of(const PlatoonFile& p);
// Slots without a soldier in p are skipped.
void apply_mod_save(const ModSave& save, PlatoonFile& p);
// What the mod uses of kMaxModBytes; an empty name: all mods together.
size_t mod_bytes(const ModSave& save, std::string_view mod);

// [MODDATA] of the file: appends nothing without mod data. Lines the reader cannot take are dropped with the diagnostic
// kPltDiagModData, the rest of the save stays readable.
void write_mod_section(std::string& text, const PlatoonFile& p);
void read_mod_section(const data::Ini& ini, PlatoonFile& p, Diagnostics* diag);

}  // namespace restta::game_data
