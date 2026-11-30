#include "game/units/weapon_mods.h"

#include <string>

namespace restta::game::units {

namespace {

void note(Diagnostics* diag, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, "st_weaponmods", std::move(text)});
}

}  // namespace

float WeaponMods::lookup(TypeId source, TypeId target) const {
    if (source < 0 || source >= kTypeCount || target < 0 || target >= kTypeCount) return 1.0f;  // ABWEICHUNG
    const int32_t row = source_row[static_cast<size_t>(source)];
    const int32_t col = target_col[static_cast<size_t>(target)];
    if (row < 0 || col < 0) return 1.0f;                                   // ORIGINAL: fn_4a5280
    if (row >= kWeaponModRows || col >= kWeaponModCols) return 1.0f;       // ABWEICHUNG
    return factor[static_cast<size_t>(row)][static_cast<size_t>(col)];
}

Result<WeaponMods> parse_weapon_mods(std::string_view text, Diagnostics* diag) {
    WeaponMods m;
    // fscanf überspringt Leerraum vor jeder Zahl, file_skip_whitespace_495e00 danach; beides deckt CrtScanner ab.
    detail::CrtScanner sc(text);
    int index = 0;  // Nummer der Zahl, 0-basiert
    auto missing = [&](const char* part) {
        return Error{"st_weaponmods.txt: Zahl " + std::to_string(index + 1) + " fehlt oder ist keine Zahl (" + part +
                     ")"};
    };
    for (auto& row : m.factor) {
        for (float& v : row) {
            if (sc.scan_float(v) != detail::CrtScanner::Got::Value) return missing("Faktoren");
            ++index;
        }
    }
    const auto read_indices = [&](std::array<int32_t, kTypeCount>& out, int limit, const char* part) -> bool {
        for (size_t t = 0; t < out.size(); ++t) {
            uint32_t v = 0;
            if (sc.scan_int(v) != detail::CrtScanner::Got::Value) return false;
            out[t] = static_cast<int32_t>(v);
            if (out[t] >= limit || out[t] < -1)
                note(diag, std::string(part) + " für Typ " + std::to_string(t) + " ist " + std::to_string(out[t]) +
                               ", außerhalb -1.." + std::to_string(limit - 1));
            ++index;
        }
        return true;
    };
    if (!read_indices(m.source_row, kWeaponModRows, "Zeile")) return missing("Zeilen je Quelltyp");
    if (!read_indices(m.target_col, kWeaponModCols, "Spalte")) return missing("Spalten je Zieltyp");
    if (!sc.at_end()) note(diag, "Text nach Zahl " + std::to_string(index) + " ignoriert");
    return m;
}

Result<WeaponMods> load_weapon_mods(const files::FileSystem& fs, Diagnostics* diag) {
    const auto text = fs.read_text("units/ST_WeaponMods.txt");  // 0x56b4c8, Modus "r"
    if (!text) return Error{"units/ST_WeaponMods.txt fehlt"};
    return parse_weapon_mods(*text, diag);
}

}  // namespace restta::game::units
