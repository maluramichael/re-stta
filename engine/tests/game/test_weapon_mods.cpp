// Tests für game/units/weapon_mods (units/st_weaponmods.txt, Lader weapon_mods_load_495d00).
#include "test.h"

#include "core/files.h"
#include "core/text.h"
#include "game/units/weapon_mods.h"

#include <array>
#include <string>

using namespace restta;
using namespace restta::game::units;

namespace {

// Erfundene Datei: Faktor[r][c] = r * 51 + c, Quelltyp t < 48 hat Zeile t, Zieltyp t < 51 hat Spalte 50 - t.
// Abschnitte wie in der Installation durch drei Leerzeilen getrennt, CRLF.
std::string sample(int drop_last = 0, const std::string& tail = "") {
    std::string s;
    for (int r = 0; r < kWeaponModRows; ++r) {
        for (int c = 0; c < kWeaponModCols; ++c) s += std::to_string(r * kWeaponModCols + c) + ".0000000 ";
        s += "\r\n";
    }
    s += "\r\n\r\n\r\n";
    for (int t = 0; t < kTypeCount; ++t) s += std::to_string(t < kWeaponModRows ? t : -1) + "\r\n";
    s += "\r\n\r\n\r\n";
    for (int t = 0; t < kTypeCount - drop_last; ++t) s += std::to_string(t < kWeaponModCols ? 50 - t : -1) + "\r\n";
    return s + tail;
}

}  // namespace

TEST("game: st_weaponmods erfundene Tabelle") {
    Diagnostics d;
    auto m = parse_weapon_mods(sample(), &d);
    REQUIRE(m.ok());
    CHECK(d.empty());
    CHECK_EQ(m->factor[2][3], 2.0f * 51 + 3);
    CHECK_EQ(m->factor[47][50], 47.0f * 51 + 50);
    CHECK_EQ(m->source_row[47], 47);
    CHECK_EQ(m->source_row[48], -1);
    CHECK_EQ(m->target_col[0], 50);
    CHECK_EQ(m->target_col[51], -1);
    CHECK_EQ(m->lookup(2, 0), 2.0f * 51 + 50);
    CHECK_EQ(m->lookup(2, 50), 2.0f * 51 + 0);
}

TEST("game: st_weaponmods lookup ergibt 1.0 bei -1 und außerhalb") {
    auto m = parse_weapon_mods(sample());
    REQUIRE(m.ok());
    CHECK_EQ(m->lookup(100, 0), 1.0f);  // Quelle ohne Zeile (ORIGINAL: fn_4a5280)
    CHECK_EQ(m->lookup(0, 100), 1.0f);  // Ziel ohne Spalte
    CHECK_EQ(m->lookup(-1, 0), 1.0f);   // ABWEICHUNG: Typ außerhalb
    CHECK_EQ(m->lookup(0, 214), 1.0f);
    const WeaponMods empty;  // Vorgabe ohne Datei
    CHECK_EQ(empty.lookup(0, 0), 1.0f);
    CHECK_EQ(empty.source_row[0], -1);
}

TEST("game: st_weaponmods fehlende Zahl ist ein Fehler, Rest eine Diagnose") {
    CHECK(!parse_weapon_mods(sample(1)).ok());
    CHECK(!parse_weapon_mods("").ok());
    std::string bad = sample();
    bad.replace(bad.find("5.0000000"), 1, "x");
    CHECK(!parse_weapon_mods(bad).ok());
    Diagnostics d;
    CHECK(parse_weapon_mods(sample(0, "7\r\n"), &d).ok());
    REQUIRE(d.size() == 1u);
    CHECK(d[0].text.find("nach Zahl 2876") != std::string::npos);
}

TEST("game: st_weaponmods Index über der Tabelle") {
    std::string s = sample();
    // Zeile von Quelltyp 0 auf 48 setzen (eine Zeile zu weit): Diagnose, lookup 1.0 (ABWEICHUNG).
    const size_t sec2 = s.find("\r\n\r\n\r\n\r\n") + 8;  // Zeilenende der letzten Faktorzeile, drei Leerzeilen
    s.replace(sec2, 1, "48");
    Diagnostics d;
    auto m = parse_weapon_mods(s, &d);
    REQUIRE(m.ok());
    CHECK_EQ(m->source_row[0], 48);
    CHECK_EQ(d.size(), 1u);
    CHECK_EQ(m->lookup(0, 0), 1.0f);
}

TEST("game: st_weaponmods der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    Diagnostics d;
    auto m = load_weapon_mods(fs, &d);
    REQUIRE(m.ok());
    for (const auto& x : d) test::fail(__FILE__, __LINE__, "Diagnose: " + x.text);  // vollständig, ohne Rest

    // 2876 Zahlen (objekte-einheiten.md 2.3), unabhängig vom Parser gezählt.
    const auto text = fs.read_text("units/st_weaponmods.txt");
    REQUIRE(text.has_value());
    CHECK_EQ(text::split_ws(*text).size(), static_cast<size_t>(kWeaponModValueCount));

    // 48 Quelltypen mit Zeile, jede Zeile genau einmal.
    std::array<int, kWeaponModRows> row_use{};
    int sources = 0;
    for (const int32_t r : m->source_row) {
        if (r < 0) continue;
        REQUIRE(r < kWeaponModRows);
        ++row_use[static_cast<size_t>(r)];
        ++sources;
    }
    CHECK_EQ(sources, 48);
    for (const int n : row_use) CHECK_EQ(n, 1);
    // 50 Zieltypen mit Spalte, jede genau einmal, Spalte 14 von keinem Typ.
    std::array<int, kWeaponModCols> col_use{};
    int targets = 0;
    for (const int32_t c : m->target_col) {
        if (c < 0) continue;
        REQUIRE(c < kWeaponModCols);
        ++col_use[static_cast<size_t>(c)];
        ++targets;
    }
    CHECK_EQ(targets, 50);
    for (int c = 0; c < kWeaponModCols; ++c) CHECK_EQ(col_use[static_cast<size_t>(c)], c == 14 ? 0 : 1);
    for (const auto& row : m->factor)
        for (const float f : row) CHECK(f >= 0.0f);
    // Waffe 167 hat eine Zeile, Munition 0 keine; Bug 15 hat eine Spalte.
    CHECK(m->source_row[167] >= 0);
    CHECK_EQ(m->source_row[0], -1);
    CHECK(m->target_col[15] >= 0);
    CHECK_EQ(m->lookup(0, 15), 1.0f);
    CHECK_EQ(m->lookup(167, 15),
             m->factor[static_cast<size_t>(m->source_row[167])][static_cast<size_t>(m->target_col[15])]);
}
