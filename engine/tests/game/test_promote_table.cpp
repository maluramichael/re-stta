// Tests für game/units/promote_table (units/st_promote.txt, Lader promote_table_load 0x4aff40).
#include "test.h"

#include "core/files.h"
#include "game/units/attr_table.h"
#include "game/units/promote_table.h"
#include "game/units/weapon_mods.h"

#include <string>

using namespace restta;
using namespace restta::game::units;

namespace {

// Erfundene Werte: Rang r, Spalte c = r * 10 + c; Leerzeichen am Zeilenende und CRLF wie in der Installation.
std::string sample(int count = kPromoteRanks * kPromoteColumns) {
    std::string s;
    int n = 0;
    for (int r = 1; r <= kPromoteRanks; ++r) {
        for (int c = 0; c < kPromoteColumns; ++c) {
            if (n++ < count) s += " " + std::to_string(r * 10 + c) + " ";
        }
        s += "\r\n";
    }
    return s;
}

}  // namespace

TEST("game: st_promote erfundene Tabelle, Zeile 0 bleibt 0") {
    Diagnostics d;
    auto t = parse_promote(sample(), &d);
    REQUIRE(t.ok());
    CHECK(d.empty());
    for (const float v : t->rows[0]) CHECK_EQ(v, 0.0f);
    CHECK_EQ(t->rows[1][0], 10.0f);
    CHECK_EQ(t->rows[8][6], 86.0f);
    CHECK_EQ(t->gain(3, PromoteColumn::Hp), 33.0f);
    CHECK_EQ(t->gain(9)[0], 0.0f);  // außerhalb 0..8
    CHECK_EQ(t->gain(-1)[0], 0.0f);
}

TEST("game: st_promote liest über Zeilengrenzen wie fscanf") {
    std::string one_line;
    for (int i = 0; i < 56; ++i) one_line += std::to_string(i) + " ";
    auto t = parse_promote(one_line);
    REQUIRE(t.ok());
    CHECK_EQ(t->rows[2][0], 7.0f);
    CHECK_EQ(t->rows[8][6], 55.0f);
}

TEST("game: st_promote fehlende Zahl ist ein Fehler, Rest eine Diagnose") {
    const auto t = parse_promote(sample(55));
    CHECK(!t.ok());
    CHECK(t.error().find("Rang 8") != std::string::npos);
    CHECK(!parse_promote("").ok());
    CHECK(!parse_promote("1 2 3 x").ok());
    Diagnostics d;
    CHECK(parse_promote(sample() + "99\r\n", &d).ok());
    CHECK_EQ(d.size(), 1u);
}

TEST("game: st_promote fehlende Datei ergibt Fehler statt Absturz") {
    // ABWEICHUNG: das Original ruft fscanf mit NULL auf.
    const files::FileSystem fs(test::temp_dir("promote_missing"));
    const auto t = load_promote(fs);
    CHECK(!t.ok());
    CHECK(!t.error().empty());
    CHECK(!load_db_attr(fs).ok());
    CHECK(!load_weapon_mods(fs).ok());
    const PromoteTable fallback;  // Vorgabe des Aufrufers: kein Zuwachs
    CHECK_EQ(fallback.gain(1, PromoteColumn::Str), 0.0f);
}

TEST("game: st_promote der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    Diagnostics d;
    auto t = load_promote(fs, &d);
    REQUIRE(t.ok());
    for (const auto& x : d) test::fail(__FILE__, __LINE__, "Diagnose: " + x.text);
    // objekte-einheiten.md 2.4: Zeile 1 = 10 10 10 10 0 10 0 (STR, ACC, RANGE, HP, SPD, PSI, ARM).
    const float rank1[kPromoteColumns] = {10, 10, 10, 10, 0, 10, 0};
    for (int c = 0; c < kPromoteColumns; ++c) CHECK_EQ(t->rows[1][static_cast<size_t>(c)], rank1[c]);
    for (const float v : t->rows[0]) CHECK_EQ(v, 0.0f);
    CHECK_EQ(t->gain(8, PromoteColumn::Hp), 20.0f);
    CHECK_EQ(t->gain(8, PromoteColumn::Str), 0.0f);
}
