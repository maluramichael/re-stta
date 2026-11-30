#include "game/units/promote_table.h"

#include "game/units/attr_table.h"

#include <string>

namespace restta::game::units {

const std::array<float, kPromoteColumns>& PromoteTable::gain(int rank) const {
    static const std::array<float, kPromoteColumns> kNone{};
    if (rank < 0 || rank > kPromoteRanks) return kNone;
    return rows[static_cast<size_t>(rank)];
}

Result<PromoteTable> parse_promote(std::string_view text, Diagnostics* diag) {
    PromoteTable t;
    detail::CrtScanner sc(text);
    for (int r = 1; r <= kPromoteRanks; ++r) {
        for (int c = 0; c < kPromoteColumns; ++c) {
            if (sc.scan_float(t.rows[static_cast<size_t>(r)][static_cast<size_t>(c)]) !=
                detail::CrtScanner::Got::Value) {
                return Error{"st_promote.txt: Rang " + std::to_string(r) + " hat nur " + std::to_string(c) +
                             " von 7 Zahlen (Original: \"Error reading promotion file!\")"};
            }
        }
    }
    if (!sc.at_end() && diag)
        diag->push_back(Diagnostic{0, "st_promote", "Text nach der 56. Zahl ignoriert"});
    return t;
}

Result<PromoteTable> load_promote(const files::FileSystem& fs, Diagnostics* diag) {
    const auto text = fs.read_text("units/st_promote.txt");
    if (!text) return Error{"units/st_promote.txt fehlt"};  // ABWEICHUNG: Original stürzt ab (siehe Header)
    return parse_promote(*text, diag);
}

}  // namespace restta::game::units
