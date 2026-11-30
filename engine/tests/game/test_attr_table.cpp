// Tests für game/units/attr_table (units/st_db_attr.txt, Lader fn_4b0980 und 0x495990).
#include "test.h"

#include "core/files.h"
#include "core/text.h"
#include "game/units/attr_table.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

// Eine Datenzeile mit 29 Feldern, jede Spalte mit eigenem Wert: Kennung, Operator 1, RANK 2, Grade 3, Experience 4,
// NumClips 6, NumHarnessClips 7, ContextSensitiveValue 8.5, Class 9, ACC..ARRIVAL 10..28, dann Flags und Verweise.
std::string row(int id, const std::string& flags = "1", const std::string& links = "", int base = 10) {
    std::string s = std::to_string(id) + "           1  2 3 4 6 7 8.5 9";
    for (int k = 0; k < kAttrStatCount; ++k) s += " " + std::to_string(base + k);
    s += "  " + flags;
    if (!links.empty()) s += " " + links;
    return s + "  ";
}

bool has_text(const Diagnostics& d, const char* part) {
    for (const auto& x : d)
        if (x.text.find(part) != std::string::npos) return true;
    return false;
}

}  // namespace

TEST("game: st_db_attr Spaltenzuordnung nach Format 0x56b428") {
    Diagnostics d;
    auto t = parse_db_attr("// Type,Operator,...\n" + row(5, "4268374528", "3 4") + "\n", &d);
    REQUIRE(t.ok());
    const AttrRecord* r = t->find(5);
    REQUIRE(r != nullptr);
    CHECK_EQ(r->id, 5);
    CHECK_EQ(r->operator_kind, 1);
    CHECK_EQ(r->rank, 2);
    CHECK_EQ(r->grade_needed, 3);
    CHECK_EQ(r->experience_value, 4);
    CHECK_EQ(r->num_clips, 6);
    CHECK_EQ(r->num_harness_clips, 7);
    CHECK_EQ(r->context_value, 8.5f);
    CHECK_EQ(r->class_index, 9);
    const float expected[kAttrStatCount] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28};
    const float got[kAttrStatCount] = {r->stats.acc,  r->stats.mor,   r->stats.arm,   r->stats.hp,     r->stats.range,
                                       r->stats.psi,  r->stats.spd,   r->stats.str,   r->stats.ammo,   r->stats.mass,
                                       r->stats.force, r->stats.size, r->stats.ru,    r->stats.nhr,    r->stats.nhl,
                                       r->stats.intel, r->stats.gnt,  r->stats.ability, r->stats.arrival};
    for (int k = 0; k < kAttrStatCount; ++k) CHECK_EQ(got[k], expected[k]);
    CHECK_EQ(r->flags, 4268374528u);
    REQUIRE(r->links.size() == 2u);
    CHECK_EQ(r->links[0], 3);
    CHECK_EQ(r->links[1], 4);
    CHECK_EQ(t->count(), 1);
    CHECK(has_text(d, "nur 1 von 214"));
}

TEST("game: st_db_attr Zeilen mit // irgendwo werden übersprungen") {
    const std::string text = row(1) + "\n" + row(2) + " // Notiz\n" + "// " + row(3) + "\n" + row(4) + "\n";
    auto t = parse_db_attr(text);
    REQUIRE(t.ok());
    CHECK(t->find(1) != nullptr);
    CHECK(t->find(2) == nullptr);
    CHECK(t->find(3) == nullptr);
    CHECK(t->find(4) != nullptr);
}

TEST("game: st_db_attr CRLF, Leerzeile mit CR liest weiter, leere Zeile beendet") {
    // ORIGINAL: "\r\n" ergibt eine Zeile "\r" (ein Byte), sscanf liefert -1, das Lesen geht weiter.
    Diagnostics d;
    auto t = parse_db_attr(row(1) + "\r\n\r\n" + row(2) + "\r\n\n" + row(3) + "\r\n", &d);
    REQUIRE(t.ok());
    CHECK(t->find(1) != nullptr);
    CHECK(t->find(2) != nullptr);
    CHECK_EQ(t->find(2)->stats.arrival, 28.0f);  // letzte Wertespalte trotz '\r' am Zeilenende
    CHECK(t->find(3) == nullptr);                // nach "\n\n" (Zeile ohne Byte) ist Schluss
    CHECK(has_text(d, "leere Zeile beendet"));
    // Zeile nur aus Leerzeichen verhält sich wie "\r".
    auto u = parse_db_attr(row(1) + "\n   \t \n" + row(2));
    REQUIRE(u.ok());
    CHECK(u->find(2) != nullptr);
}

TEST("game: st_db_attr weniger als 29 Felder beenden das Lesen") {
    std::string short_row = row(2);
    short_row = short_row.substr(0, short_row.rfind("  1"));  // Flagspalte weg: 28 Felder
    Diagnostics d;
    auto t = parse_db_attr(row(1) + "\n" + short_row + "\n" + row(3) + "\n", &d);
    REQUIRE(t.ok());
    CHECK(t->find(1) != nullptr);
    CHECK(t->find(2) == nullptr);
    CHECK(t->find(3) == nullptr);
    CHECK(has_text(d, "nur 28 Felder"));
    // Keine Zahl am Anfang: 0 Treffer, ebenfalls Ende.
    auto u = parse_db_attr(row(1) + "\nabc\n" + row(3));
    REQUIRE(u.ok());
    CHECK(u->find(3) == nullptr);
}

TEST("game: st_db_attr höchstens 8 Verweise je Zeile") {
    Diagnostics d;
    auto t = parse_db_attr(row(7, "0", "10 11 12 13 14 15 16 17 18"), &d);
    REQUIRE(t.ok());
    const AttrRecord& r = (*t)[7];
    REQUIRE(r.links.size() == 8u);
    CHECK_EQ(r.links.front(), 10);
    CHECK_EQ(r.links.back(), 17);
    CHECK(has_text(d, "Text nach Feld 37"));
}

TEST("game: st_db_attr gleiche Kennung wie die Vorzeile hängt Verweise an") {
    // ORIGINAL: Werte kommen aus der letzten Zeile, Flags aus der ersten, Verweise aus allen.
    auto t = parse_db_attr(row(9, "17", "1") + "\n" + row(9, "99", "2 3", 40) + "\n");
    REQUIRE(t.ok());
    const AttrRecord& r = (*t)[9];
    CHECK_EQ(r.flags, 17u);
    CHECK_EQ(r.stats.acc, 40.0f);
    REQUIRE(r.links.size() == 3u);
    CHECK_EQ(r.links[0], 1);
    CHECK_EQ(r.links[2], 3);
    // ORIGINAL: nur der Vergleich mit der Vorzeile zählt. 9, 8, 9 belegt Satz 9 neu.
    Diagnostics d;
    auto u = parse_db_attr(row(9, "17", "1") + "\n" + row(8) + "\n" + row(9, "99", "2", 40) + "\n", &d);
    REQUIRE(u.ok());
    CHECK_EQ((*u)[9].flags, 99u);
    REQUIRE((*u)[9].links.size() == 1u);
    CHECK_EQ((*u)[9].links[0], 2);
    CHECK(has_text(d, "kommt erneut vor"));
}

TEST("game: st_db_attr Flagspalte als uint32 wie %d der MSVC-CRT") {
    auto t = parse_db_attr(row(0, "2684420160") + "\n" + row(1, "4294967295") + "\n" + row(2, "-1") + "\n" +
                           row(3, "4294967301") + "\n" + row(4, "+12") + "\n");
    REQUIRE(t.ok());
    CHECK_EQ((*t)[0].flags, 0xa0010040u);
    CHECK_EQ(static_cast<int32_t>((*t)[0].flags), -1610547136);  // was das Original als int in +0x94 hat
    CHECK_EQ((*t)[1].flags, 0xffffffffu);
    CHECK_EQ((*t)[2].flags, 0xffffffffu);
    CHECK_EQ((*t)[3].flags, 5u);  // ORIGINAL: kein Überlauf erkannt, Rechnung modulo 2^32
    CHECK_EQ((*t)[4].flags, 12u);
}

TEST("game: st_db_attr Kennung und Verweis außerhalb 0..213") {
    // ABWEICHUNG: das Original schreibt bzw. verweist außerhalb der Tabelle.
    Diagnostics d;
    auto t = parse_db_attr(row(214) + "\n" + row(-1) + "\n" + row(213, "0", "300 5") + "\n", &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->count(), 1);
    REQUIRE((*t)[213].links.size() == 1u);
    CHECK_EQ((*t)[213].links[0], 5);
    CHECK(has_text(d, "Kennung 214"));
    CHECK(has_text(d, "Verweis 300"));
    CHECK_EQ((*t)[214].id, -1);  // leerer Satz statt Zugriff außerhalb
    CHECK_EQ((*t)[-1].id, -1);
    CHECK(t->find(100) == nullptr);
}

TEST("game: st_db_attr ohne Datensatz ist ein Fehler") {
    CHECK(!parse_db_attr("").ok());
    CHECK(!parse_db_attr("// Type,Operator\r\n").ok());
    CHECK(!parse_db_attr("\n" + row(1)).ok());  // erste Zeile leer: sofort Ende
}

TEST("game: CrtScanner liest wie %d und %f") {
    detail::CrtScanner a("3.5  -.5e1 1e +7 1e-1x");
    uint32_t i = 0;
    float f = 0;
    CHECK(a.scan_int(i) == detail::CrtScanner::Got::Value);
    CHECK_EQ(i, 3u);
    CHECK(a.scan_float(f) == detail::CrtScanner::Got::Value);  // ".5" nach der 3
    CHECK_EQ(f, 0.5f);
    CHECK(a.scan_float(f) == detail::CrtScanner::Got::Value);
    CHECK_EQ(f, -5.0f);
    CHECK(a.scan_float(f) == detail::CrtScanner::Got::Value);  // "1e": 'e' verbraucht, Wert 1
    CHECK_EQ(f, 1.0f);
    CHECK(a.scan_int(i) == detail::CrtScanner::Got::Value);
    CHECK_EQ(i, 7u);
    CHECK(a.scan_float(f) == detail::CrtScanner::Got::Value);
    CHECK_NEAR(f, 0.1, 1e-7);
    CHECK(a.scan_int(i) == detail::CrtScanner::Got::Mismatch);  // 'x'
    detail::CrtScanner b("  \r\n");
    CHECK(b.scan_int(i) == detail::CrtScanner::Got::End);
    CHECK(b.at_end());
    detail::CrtScanner c("-");
    CHECK(c.scan_int(i) == detail::CrtScanner::Got::End);
    detail::CrtScanner e(".x");
    CHECK(e.scan_float(f) == detail::CrtScanner::Got::Mismatch);
}

// ---------------------------------------------------------------- mit Spieldateien (RESTTA_DATA)

TEST("game: st_db_attr der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    Diagnostics d;
    auto t = load_db_attr(fs, &d);
    REQUIRE(t.ok());
    for (const auto& x : d) test::fail(__FILE__, __LINE__, "Diagnose: " + x.text);
    CHECK_EQ(t->count(), kTypeCount);
    for (int i = 0; i < kTypeCount; ++i) CHECK_EQ((*t)[static_cast<TypeId>(i)].id, i);  // lückenlos 0 bis 213

    // Stichprobe Waffe 167 (objekte-einheiten.md 2.2): ARM -5, HP -7.5, RANGE 30, SPD 0, Flags 0xea011009, Verweis 0.
    const AttrRecord& w = (*t)[167];
    CHECK_EQ(w.stats.arm, -5.0f);
    CHECK_EQ(w.stats.hp, -7.5f);
    CHECK_EQ(w.stats.range, 30.0f);
    CHECK_EQ(w.stats.spd, 0.0f);
    CHECK_EQ(w.flags, 0xea011009u);
    REQUIRE(w.links.size() == 1u);
    CHECK_EQ(w.links[0], 0);
    // Stichprobe Terraner 123: STR 20, ACC 20, RANGE 80, HP 50, SPD 30, PSI 20, ARM 0.
    const AttrRecord& m = (*t)[123];
    CHECK_EQ(m.stats.str, 20.0f);
    CHECK_EQ(m.stats.acc, 20.0f);
    CHECK_EQ(m.stats.range, 80.0f);
    CHECK_EQ(m.stats.hp, 50.0f);
    CHECK_EQ(m.stats.spd, 30.0f);
    CHECK_EQ(m.stats.psi, 20.0f);
    CHECK_EQ(m.stats.arm, 0.0f);
    // Flagwert über INT_MAX (Typ 0) kommt bitgleich an.
    CHECK_EQ((*t)[0].flags, 2684420160u);
    // Verweise laut 2.2: Bug 15 auf 144, Munition 2 auf 80.
    REQUIRE((*t)[15].links.size() == 1u);
    CHECK_EQ((*t)[15].links[0], 144);
    REQUIRE((*t)[2].links.size() == 1u);
    CHECK_EQ((*t)[2].links[0], 80);
    // 169 Zeilen mit 29, 40 mit 30, 5 mit 31 Feldern (dateien-formate.md 2.6): 50 Verweise.
    int links = 0, two = 0;
    for (int i = 0; i < kTypeCount; ++i) {
        const auto n = static_cast<int>((*t)[static_cast<TypeId>(i)].links.size());
        links += n;
        two += n == 2 ? 1 : 0;
    }
    CHECK_EQ(links, 50);
    CHECK_EQ(two, 5);
}

// Datenfluss 0x4b1430/0x4b04e0: Soldat Unit1 in platoons/inplay.plt hat Typ 123 und die Werte der Zeile 123 mal 0.97
// in der Reihenfolge STR, ACC, RANGE, HP, SPD, PSI, ARM (objekte-einheiten.md 2.2). Bestätigt die Spaltennamen.
TEST("game: st_db_attr Werte von Unit1 in inplay.plt sind 0.97 mal Zeile 123") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    auto t = load_db_attr(fs);
    REQUIRE(t.ok());
    const auto plt = fs.read_text("platoons/inplay.plt");
    REQUIRE(plt.has_value());
    const size_t at = plt->find("\nUnit1=\"");
    REQUIRE(at != std::string::npos);
    const size_t name_end = plt->find('"', at + 8);
    REQUIRE(name_end != std::string::npos);
    const size_t eol = plt->find('\n', name_end);
    text::TokenReader tok(std::string_view(*plt).substr(name_end + 1, eol - name_end - 1));
    int32_t flags = -1;
    REQUIRE(tok.next_int(flags));
    float v[7] = {};
    for (float& x : v) REQUIRE(tok.next_float(x));
    const AttrStats& s = (*t)[123].stats;
    const float base[7] = {s.str, s.acc, s.range, s.hp, s.spd, s.psi, s.arm};
    for (int k = 0; k < 7; ++k) CHECK_NEAR(v[k], 0.97 * base[k], 1e-4);
}
