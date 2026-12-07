#include "test.h"

#include "core/binary.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace restta;

// ---------------------------------------------------------------- Binär

TEST("binary: little endian feldweise") {
    const uint8_t d[] = {0x01, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x80, 0x3F};
    BinaryReader r(d, sizeof d);
    CHECK_EQ(r.u8(), 0x01);
    CHECK_EQ(r.u16(), 0x1234);
    CHECK_EQ(r.u32(), 0x12345678u);
    CHECK_EQ(r.i32(), -1);
    CHECK_EQ(r.f32(), 1.0f);
    CHECK(r.at_end());
    CHECK(r.ok());
}

TEST("binary: Lesen über das Ende") {
    const uint8_t d[] = {1, 2, 3};
    BinaryReader r(d, sizeof d);
    CHECK_EQ(r.u16(), 0x0201);
    CHECK_EQ(r.u32(), 0u);  // nur noch 1 Byte da
    CHECK(!r.ok());
    CHECK(r.at_end());
    CHECK_EQ(r.u8(), 0);  // bleibt im Fehlerzustand
    CHECK(!r.ok());

    BinaryReader r2(d, sizeof d);
    CHECK(!r2.skip(4));
    CHECK(!r2.ok());
    BinaryReader r3(d, sizeof d);
    CHECK(r3.seek(3));
    CHECK(r3.ok());
    CHECK(!r3.seek(4));
    BinaryReader r4(d, sizeof d);
    CHECK(r4.bytes(4).empty());
    CHECK(!r4.ok());
}

TEST("binary: Zeichenketten und Teilbereiche") {
    const uint8_t d[] = {'a', 'b', 0, 'x', 'h', 'i', 0, 7, 0, 0, 0, 9};
    BinaryReader r(d, sizeof d);
    CHECK_EQ(r.fixed_string(4), std::string("ab"));  // char[4], NUL nach 2 Zeichen, liest trotzdem 4
    CHECK_EQ(r.pos(), static_cast<size_t>(4));
    CHECK_EQ(r.cstring(), std::string("hi"));
    BinaryReader sub = r.sub(4);
    CHECK_EQ(sub.u32(), 7u);
    CHECK(sub.at_end());
    CHECK_EQ(r.u8(), 9);
    CHECK(r.ok());
    const uint8_t no_nul[] = {'a', 'b'};
    BinaryReader r2(no_nul, sizeof no_nul);
    CHECK_EQ(r2.cstring(), std::string());
    CHECK(!r2.ok());
    uint8_t buf[4];
    store_le32(buf, 0xA1B2C3D4u);
    CHECK_EQ(load_le32(buf), 0xA1B2C3D4u);
    CHECK_EQ(load_le16(buf), 0xC3D4);
}

// ---------------------------------------------------------------- Text

TEST("text: Zeilen mit \\r\\n, \\n und \\r") {
    text::LineReader r("a\r\nb\nc\rd\r\n\r\ne");
    std::string_view l;
    std::vector<std::string> lines;
    while (r.next(l)) lines.emplace_back(l);
    REQUIRE(lines.size() == 6);
    CHECK_EQ(lines[0], std::string("a"));
    CHECK_EQ(lines[3], std::string("d"));
    CHECK_EQ(lines[4], std::string(""));
    CHECK_EQ(lines[5], std::string("e"));
    CHECK_EQ(r.line_number(), 6);
}

TEST("text: Datenzeilen ohne Kommentare") {
    text::LineReader r("// Kopf,Spalten\r\n 0  4  0 \r\n\r\n   \r\n 1 x // auch weg\r\n 2 5\r\n");
    std::string_view l;
    REQUIRE(r.next_data(l));
    CHECK_EQ(text::trim(l), std::string_view("0  4  0"));
    CHECK_EQ(r.line_number(), 2);
    REQUIRE(r.next_data(l));
    CHECK_EQ(text::trim(l), std::string_view("2 5"));
    CHECK(!r.next_data(l));
}

TEST("text: Zahlen") {
    int32_t i = 0;
    CHECK(text::parse_int(" -42 ", i));
    CHECK_EQ(i, -42);
    CHECK(text::parse_int("+7", i));
    CHECK_EQ(i, 7);
    CHECK(!text::parse_int("7x", i));
    CHECK(!text::parse_int("", i));
    CHECK(!text::parse_int("2684420160", i));  // passt nicht in int32
    uint32_t u = 0;
    CHECK(text::parse_u32("2684420160", u));  // Wert aus units/st_db_attr.txt
    CHECK_EQ(u, 2684420160u);
    CHECK(!text::parse_u32("-1", u));
    float f = 0;
    CHECK(text::parse_float("3.14", f));
    CHECK_NEAR(f, 3.14, 1e-6);
    CHECK(text::parse_float("5.", f));
    CHECK(text::parse_float(".5", f));
    CHECK_NEAR(f, 0.5, 1e-9);
    CHECK(text::parse_float("-1.2e2", f));
    CHECK_NEAR(f, -120.0, 1e-4);
    CHECK(!text::parse_float("1,5", f));  // nur Dezimalpunkt
    CHECK(!text::parse_float("abc", f));
}

TEST("text: Wörter über Zeilen hinweg") {
    text::TokenReader r(" 10  10\t10 \r\n 5\n-1.5  x");
    int32_t a = 0, b = 0, c = 0, d = 0;
    CHECK(r.next_int(a) && r.next_int(b) && r.next_int(c) && r.next_int(d));
    CHECK_EQ(a + b + c + d, 35);
    float f = 0;
    CHECK(r.next_float(f));
    CHECK_NEAR(f, -1.5, 1e-9);
    CHECK(!r.next_int(a));  // "x"
    CHECK(r.at_end());
    const auto parts = text::split_ws("  a b\t c ");
    REQUIRE(parts.size() == 3);
    CHECK_EQ(parts[2], std::string_view("c"));
    const auto csv = text::split("Type,Operator,,RANK", ',');
    REQUIRE(csv.size() == 4);
    CHECK(csv[2].empty());
}

TEST("text: INI-Form") {
    std::string_view name, key, value;
    CHECK(text::parse_section(" [LocaleStrings] ", name));
    CHECK_EQ(name, std::string_view("LocaleStrings"));
    CHECK(!text::parse_section("line0=", name));
    CHECK(text::parse_key_value("line14=Brain: Swarm", key, value));
    CHECK_EQ(key, std::string_view("line14"));
    CHECK_EQ(value, std::string_view("Brain: Swarm"));
    CHECK(text::parse_key_value("line0=", key, value));
    CHECK(value.empty());
    CHECK(text::parse_key_value("Name=\"Ab=c\"", key, value));
    CHECK_EQ(text::unquote(value), std::string_view("Ab=c"));  // erstes '=' trennt
    CHECK(!text::parse_key_value("kein Wert", key, value));
}

TEST("log: Senke und Stufen") {
    struct Seen {
        int count = 0;
        std::string last;
    } seen;
    log::set_sink(
        [](log::Level, const char* t, void* u) {
            auto* s = static_cast<Seen*>(u);
            ++s->count;
            s->last = t;
        },
        &seen);
    const log::Level before = log::level();
    log::set_level(log::Level::Info);
    log::set_echo(false);
    log::debug("unsichtbar");
    log::info("Wert %d", 42);
    log::set_echo(true);
    log::set_level(before);
    log::set_sink(nullptr, nullptr);
    CHECK_EQ(seen.count, 1);
    CHECK_EQ(seen.last, std::string("Wert 42"));
}

// ---------------------------------------------------------------- mit Spieldateien (RESTTA_DATA)

// units/st_promote.txt: 8 Zeilen à 7 Zahlen (promote_table_load 0x4aff40, docs/formate.md).
TEST("data: units/st_promote.txt") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    const auto t = fs.read_text("units/st_promote.txt");
    REQUIRE(t.has_value());
    text::TokenReader r(*t);
    int count = 0;
    float v = 0;
    while (r.next_float(v)) ++count;
    CHECK_EQ(count, 8 * 7);
    CHECK(r.at_end());
}

// units/st_db_attr.txt: Kopfzeile mit "//", dann je Einheit eine Zeile (Lader 0x4b0980, docs/formate.md).
TEST("data: units/st_db_attr.txt") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    const auto t = fs.read_text("UNITS/ST_DB_ATTR.TXT");
    REQUIRE(t.has_value());
    CHECK(t->rfind("// Type,Operator,RANK", 0) == 0);
    text::LineReader lines(*t);
    std::string_view line;
    int rows = 0, expected_type = 0;
    while (lines.next_data(line)) {
        const auto f = text::split_ws(line);
        REQUIRE(f.size() >= 28);
        int32_t type = -1;
        CHECK(text::parse_int(f[0], type));
        if (type == expected_type) ++expected_type;  // Typen zählen von 0 an hoch
        for (const auto& field : f) {
            double d;
            CHECK(text::parse_double(field, d));  // alle Felder Zahlen, auch die großen Masken über int32
        }
        ++rows;
    }
    CHECK(rows > 10);
    CHECK_EQ(expected_type, rows);
}

// Locale/LocaleData.eng: [LocaleStrings] mit lineN=Text (locale_load 0x4017e0, docs/locale.md).
TEST("data: Locale/LocaleData.eng") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    const auto t = fs.read_text("Locale/LocaleData.eng");
    REQUIRE(t.has_value());
    text::LineReader lines(*t);
    std::string_view line, name, key, value;
    REQUIRE(lines.next(line));
    CHECK(text::parse_section(line, name));
    CHECK_EQ(name, std::string_view("LocaleStrings"));
    int n = 0;
    while (lines.next(line)) {
        if (!text::parse_key_value(line, key, value)) continue;
        CHECK_EQ(std::string(key), "line" + std::to_string(n));  // fortlaufend ab line0
        ++n;
    }
    CHECK(n >= 1000);  // CD-Datei endet bei line1001 (docs/locale.md)
}

// Spielstand .plt: am Ende 4 Byte Prüfsumme = Summe aller Bytes davor (0x403550, docs/formate.md).
TEST("data: Prüfsumme der Spielstände platoons/*.plt") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    int checked = 0;
    for (const auto& name : fs.list("platoons")) {
        if (name.size() < 4 || !files::iequals(name.substr(name.size() - 4), ".plt")) continue;
        const auto d = fs.read_all("platoons/" + name);
        REQUIRE(d.has_value());
        REQUIRE(d->size() > 4);
        // checksum_bytes 0x403450 addiert die Bytes ohne Vorzeichen in einen int32 (Nachbau src/re/game/checksum.h).
        BinaryReader r(*d);
        uint32_t sum = 0;
        for (size_t i = 0; i + 4 < d->size(); ++i) sum += r.u8();
        const uint32_t stored = r.u32();
        CHECK(r.ok());
        CHECK(r.at_end());
        CHECK_EQ(stored, sum);
        ++checked;
    }
    CHECK(checked >= 1);
}
