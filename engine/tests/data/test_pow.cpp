// Tests für data::PowFile: synthetische Dateien (gültig und kaputt) und alle 25 export/terrain/*/terrain.ter.
#include "test.h"

#include "core/binary.h"
#include "core/files.h"
#include "data/pow.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using data::PowFile;

namespace {

struct SynEntry {
    std::string_view tag;
    std::vector<uint8_t> data;
};
struct SynBlock {
    std::string_view tag;
    std::vector<SynEntry> entries;
};

// Erzeugte Datei mit den Positionen der Köpfe, damit Fehlerfälle gezielt einzelne Felder verbiegen können.
struct Syn {
    std::vector<uint8_t> bytes;
    std::vector<size_t> block_pos;  // Position je Blockkopf
    std::vector<size_t> entry_pos;  // Position je Eintragskopf, über alle Blöcke
};

void put_tag(std::vector<uint8_t>& b, size_t at, std::string_view tag) {
    for (size_t i = 0; i < 4; ++i) b[at + i] = static_cast<uint8_t>(tag[i]);
}
void put32(std::vector<uint8_t>& b, size_t at, uint32_t v) {
    store_le32(b.data() + at, v);
}

// Baut eine POW-Datei wie der Exporter: Felder ohne Bedeutung mit Mustern gefüllt (wie die Zeigerreste der echten
// Dateien), alle Längen und Positionen stimmig.
Syn build(std::string_view name, const std::vector<SynBlock>& blocks) {
    Syn s;
    auto& b = s.bytes;
    b.assign(data::kPowHeaderSize, 0);
    for (size_t i = 0; i < name.size(); ++i) b[i] = static_cast<uint8_t>(name[i]);
    put32(b, 0x10c, 0xdeadbeef);
    put32(b, 0x128, 0x130);
    put32(b, 0x12c, 0x12345678);
    uint32_t entry_total = 0;
    for (const auto& blk : blocks) {
        const size_t bp = b.size();
        s.block_pos.push_back(bp);
        b.resize(bp + data::kPowBlockHeaderSize, 0xcc);
        put_tag(b, bp + 0x08, blk.tag);
        uint32_t len = 0;
        for (const auto& e : blk.entries) {
            const size_t ep = b.size();
            s.entry_pos.push_back(ep);
            b.resize(ep + data::kPowEntryHeaderSize, 0xaa);
            put_tag(b, ep + 0x04, e.tag);
            put32(b, ep + 0x08, static_cast<uint32_t>(e.data.size()));
            put32(b, ep + 0x0c, static_cast<uint32_t>(ep + data::kPowEntryHeaderSize));
            b.insert(b.end(), e.data.begin(), e.data.end());
            len += static_cast<uint32_t>(data::kPowEntryHeaderSize + e.data.size());
            ++entry_total;
        }
        put32(b, bp + 0x0c, len);
        put32(b, bp + 0x10, static_cast<uint32_t>(blk.entries.size()));
        put32(b, bp + 0x14, static_cast<uint32_t>(bp + data::kPowBlockHeaderSize));
    }
    put32(b, 0x100, static_cast<uint32_t>(b.size() - data::kPowHeaderSize));
    put32(b, 0x104, static_cast<uint32_t>(blocks.size()));
    put32(b, 0x108, entry_total);
    return s;
}

Syn sample() {
    return build("terrain.ter", {
                                    {"TERR", {{"TERI", {1, 2, 3}}, {"TZFD", {4, 5, 6, 7}}}},
                                    {"FOBF", {{"FOBJ", {8, 9}}}},
                                    {"FOBF", {{"FOBJ", {}}, {"FOBI", {10, 11, 12}}}},
                                    {"MATF", {{"MATS", {13, 14, 15, 16, 17}}}},
                                });
}

std::vector<uint8_t> bytes_of(std::span<const uint8_t> s) {
    return {s.begin(), s.end()};
}

// Parse muss scheitern, mit Fehlertext (kein Absturz, keine Ausnahme).
void expect_error(std::vector<uint8_t> bytes, const char* what) {
    auto r = PowFile::parse(std::move(bytes));
    if (r.ok())
        test::fail(__FILE__, __LINE__, std::string("kein Fehler bei: ") + what);
    else if (r.error().empty())
        test::fail(__FILE__, __LINE__, std::string("leerer Fehlertext bei: ") + what);
}

}  // namespace

TEST("data: pow gültige synthetische Datei") {
    const Syn s = sample();
    const size_t n = s.bytes.size();
    auto r = PowFile::parse(s.bytes);
    REQUIRE(r.ok());
    const PowFile& pow = *r;
    CHECK_EQ(pow.name(), std::string("terrain.ter"));
    REQUIRE(pow.blocks().size() == size_t{4});
    CHECK(fourcc_is(pow.blocks()[0].tag, "TERR"));
    CHECK_EQ(pow.blocks()[0].offset, static_cast<uint32_t>(0x150));
    CHECK_EQ(pow.blocks()[0].size, static_cast<uint32_t>(2 * 0x18 + 3 + 4));
    REQUIRE(pow.blocks()[0].entries.size() == size_t{2});
    CHECK(fourcc_is(pow.blocks()[0].entries[1].tag, "TZFD"));
    CHECK_EQ(pow.blocks()[0].entries[0].offset, static_cast<uint32_t>(0x150 + 0x18));
    CHECK_EQ(bytes_of(pow.data(pow.blocks()[0].entries[0])), (std::vector<uint8_t>{1, 2, 3}));
    CHECK_EQ(bytes_of(pow.data(pow.blocks()[0].entries[1])), (std::vector<uint8_t>{4, 5, 6, 7}));

    // Gleiche Kennungen in Dateireihenfolge (Kette über Knoten +0x1c im Original).
    const auto fobf = pow.find("FOBF");
    REQUIRE(fobf.size() == size_t{2});
    CHECK(fobf[0] == &pow.blocks()[1]);
    CHECK(fobf[1] == &pow.blocks()[2]);
    CHECK(pow.data(fobf[1]->entries[0]).empty());  // Eintrag ohne Daten
    CHECK_EQ(bytes_of(pow.data(fobf[1]->entries[1])), (std::vector<uint8_t>{10, 11, 12}));
    REQUIRE(pow.find("MATF").size() == size_t{1});
    CHECK_EQ(bytes_of(pow.data(pow.find("MATF")[0]->entries[0])), (std::vector<uint8_t>{13, 14, 15, 16, 17}));
    CHECK(pow.find("XYZW").empty());
    CHECK(pow.find("TER").empty());  // falsche Länge
    CHECK(pow.find("TERRA").empty());
    CHECK(pow.find("terr").empty());  // Kennungen exakt

    // Letzter Eintrag endet genau am Dateiende.
    const auto& last = pow.blocks().back().entries.back();
    CHECK_EQ(size_t{last.offset} + last.size, n);

    // data() prüft fremde Einträge erneut.
    data::PowEntry fremd;
    fremd.offset = static_cast<uint32_t>(n - 2);
    fremd.size = 3;
    CHECK(pow.data(fremd).empty());
    fremd.offset = 0xfffffff0u;
    fremd.size = 0x20;
    CHECK(pow.data(fremd).empty());
    fremd.offset = static_cast<uint32_t>(n);
    fremd.size = 0;
    CHECK(pow.data(fremd).empty());
}

TEST("data: pow ohne Blöcke und mit leerem Block") {
    auto leer = PowFile::parse(build("leer", {}).bytes);
    REQUIRE(leer.ok());
    CHECK(leer->blocks().empty());
    CHECK_EQ(leer->name(), std::string("leer"));

    auto ohne = PowFile::parse(build("x", {{"TERR", {}}}).bytes);
    REQUIRE(ohne.ok());
    REQUIRE(ohne->blocks().size() == size_t{1});
    CHECK(ohne->blocks()[0].entries.empty());
    CHECK_EQ(ohne->blocks()[0].size, 0u);
}

TEST("data: pow Name ohne NUL nach 256 Zeichen") {
    const std::string lang(300, 'n');
    Syn s = build("", {});
    for (size_t i = 0; i < 0x100; ++i) s.bytes[i] = 'n';
    auto r = PowFile::parse(s.bytes);
    REQUIRE(r.ok());
    CHECK_EQ(r->name(), lang.substr(0, 0x100));
}

TEST("data: pow zu kurz") {
    expect_error({}, "leere Datei");
    Syn s = sample();
    expect_error(std::vector<uint8_t>(s.bytes.begin(), s.bytes.begin() + 0x12f), "0x12f Byte");
    // Kopf da, Daten abgeschnitten: +0x100 passt nicht mehr.
    expect_error(std::vector<uint8_t>(s.bytes.begin(), s.bytes.end() - 1), "letztes Byte fehlt");
    // Abgeschnitten und +0x100 angepasst: der Lauf endet im letzten Eintrag.
    auto cut = std::vector<uint8_t>(s.bytes.begin(), s.bytes.end() - 3);
    put32(cut, 0x100, static_cast<uint32_t>(cut.size() - 0x130));
    expect_error(cut, "Daten des letzten Eintrags abgeschnitten");
    // Nur der Kopf, aber Blöcke angekündigt.
    auto head = std::vector<uint8_t>(s.bytes.begin(), s.bytes.begin() + 0x130);
    put32(head, 0x100, 0);
    expect_error(head, "nur Kopf");
    // Mitten im Blockkopf zu Ende.
    auto mid = std::vector<uint8_t>(s.bytes.begin(), s.bytes.begin() + 0x130 + 0x10);
    put32(mid, 0x100, 0x10);
    expect_error(mid, "halber Blockkopf");
    // Mitten im Eintragskopf zu Ende.
    auto mid2 =
        std::vector<uint8_t>(s.bytes.begin(), s.bytes.begin() + static_cast<std::ptrdiff_t>(s.entry_pos[0] + 8));
    put32(mid2, 0x100, static_cast<uint32_t>(mid2.size() - 0x130));
    expect_error(mid2, "halber Eintragskopf");
}

TEST("data: pow falsche Längen und Zahlen") {
    const Syn s = sample();
    auto with = [&](size_t at, uint32_t v) {
        auto b = s.bytes;
        put32(b, at, v);
        return b;
    };
    expect_error(with(0x100, 0), "+0x100 null");
    expect_error(with(0x100, 0xffffffffu), "+0x100 riesig");
    expect_error(with(0x104, 5), "eine Blockzahl zu viel");
    expect_error(with(0x104, 3), "eine Blockzahl zu wenig (Rest hinter dem letzten Block)");
    expect_error(with(0x104, 0xffffffffu), "Blockzahl 0xffffffff");
    expect_error(with(0x108, 5), "+0x108 falsch");
    expect_error(with(s.block_pos[0] + 0x0c, 0x30), "Blocklänge +0x0c falsch");
    expect_error(with(s.block_pos[0] + 0x10, 3), "Eintragszahl zu groß");
    expect_error(with(s.block_pos[0] + 0x10, 0xffffffffu), "Eintragszahl 0xffffffff");
    expect_error(with(s.block_pos[3] + 0x10, 2), "Eintragszahl im letzten Block zu groß");
    expect_error(with(s.entry_pos[0] + 0x08, 0x7fffffffu), "Datenlänge hinter dem Ende");
    expect_error(with(s.entry_pos[0] + 0x08, 0xffffffffu), "Datenlänge 0xffffffff");
    expect_error(with(s.entry_pos[0] + 0x08, 2), "Datenlänge zu kurz");

    // Rest hinter dem letzten Block, +0x100 passend gemacht.
    auto tail = s.bytes;
    tail.insert(tail.end(), {0, 0, 0, 0});
    put32(tail, 0x100, static_cast<uint32_t>(tail.size() - 0x130));
    expect_error(tail, "4 Byte hinter dem letzten Block");
}

TEST("data: pow Positionen außerhalb") {
    const Syn s = sample();
    const uint32_t n = static_cast<uint32_t>(s.bytes.size());
    auto with = [&](size_t at, uint32_t v) {
        auto b = s.bytes;
        put32(b, at, v);
        return b;
    };
    expect_error(with(s.entry_pos[0] + 0x0c, n + 4), "Datenposition hinter dem Ende");
    expect_error(with(s.entry_pos[0] + 0x0c, n - 1), "Datenposition knapp vor dem Ende, Daten reichen hinaus");
    expect_error(with(s.entry_pos[0] + 0x0c, 0xfffffff0u), "Datenposition mit Überlauf");
    expect_error(with(s.entry_pos[0] + 0x0c, 0), "Datenposition auf den Kopf");
    expect_error(with(s.entry_pos[0] + 0x0c, static_cast<uint32_t>(s.entry_pos[0] + 0x19)),
                 "Datenposition um 1 daneben");
    expect_error(with(s.block_pos[0] + 0x14, 0xffffffffu), "Blockposition hinter dem Ende");
    expect_error(with(s.block_pos[1] + 0x14, static_cast<uint32_t>(s.block_pos[1])), "Blockposition auf den Blockkopf");
}

// Alle Karten der Installation (docs/engine/welt-terrain.md 2.2): bis genau zum Dateiende lesbar, alle Invarianten.
TEST("data: pow alle terrain.ter") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto maps = fs.list("export/terrain");
    size_t files_read = 0;
    for (const auto& m : maps) {
        const std::string path = "export/terrain/" + m + "/terrain.ter";
        auto bytes = fs.read_all(path);
        if (!bytes) continue;  // Ordner ohne terrain.ter zählen nicht
        ++files_read;
        const size_t n = bytes->size();

        // Kopf selbst lesen (die Schnittstelle gibt +0x100 und +0x108 nicht heraus).
        BinaryReader h(*bytes);
        h.seek(0x100);
        const uint32_t rest = h.u32();
        const uint32_t block_count = h.u32();
        const uint32_t entry_total = h.u32();
        REQUIRE(h.ok());

        auto r = PowFile::parse(std::move(*bytes));
        if (!r.ok()) {
            test::fail(__FILE__, __LINE__, path + ": " + r.error());
            continue;
        }
        const PowFile& pow = *r;
        CHECK_EQ(size_t{rest} + 0x130, n);
        CHECK_EQ(pow.blocks().size(), size_t{block_count});
        CHECK_EQ(pow.name(), std::string("terrain.ter"));

        // Positionen nachrechnen: Blockkopf, dann je Eintrag Kopf und Daten, bis genau zum Dateiende.
        size_t pos = data::kPowHeaderSize;
        size_t entries = 0;
        bool ok = true;
        for (const auto& b : pow.blocks()) {
            pos += data::kPowBlockHeaderSize;
            ok = ok && b.offset == pos;  // +0x14: Position des ersten Eintragskopfs
            size_t sum = 0;
            for (const auto& e : b.entries) {
                ok = ok && e.offset == pos + data::kPowEntryHeaderSize;
                ok = ok && pow.data(e).size() == e.size;
                sum += data::kPowEntryHeaderSize + e.size;
                pos += data::kPowEntryHeaderSize + e.size;
                ++entries;
            }
            ok = ok && b.size == sum;
        }
        if (!ok) test::fail(__FILE__, __LINE__, path + ": Positionen oder Blocklängen passen nicht");
        CHECK_EQ(pos, n);
        CHECK_EQ(entries, size_t{entry_total});
        if (pow.find("TERR").size() != 1 || pow.find("MATF").size() != 1)
            test::fail(__FILE__, __LINE__, path + ": nicht genau ein TERR und ein MATF");
        CHECK(!pow.find("FOBF").empty());
    }
    CHECK_EQ(files_read, size_t{25});
}
