#include "test.h"

#include "core/binary.h"
#include "core/files.h"
#include "data/blob.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace restta;

namespace {

std::vector<uint8_t> with_word(uint32_t word, std::vector<uint8_t> payload) {
    std::vector<uint8_t> f(4);
    store_le32(f.data(), word);
    f.insert(f.end(), payload.begin(), payload.end());
    return f;
}

bool ends_with_ci(const std::string& s, const char* suffix) {
    const std::string_view x(suffix);
    return s.size() >= x.size() && files::iequals(std::string_view(s).substr(s.size() - x.size()), x);
}

}  // namespace

TEST("data: sized_payload liefert genau Wort - 4 Byte") {
    const auto f = with_word(7, {1, 2, 3});
    auto p = data::sized_payload(f);
    REQUIRE(p.ok());
    REQUIRE(p->size() == 3);
    CHECK_EQ((*p)[0], 1);
    CHECK_EQ((*p)[2], 3);

    // Bytes hinter dem Wort bleiben unbeachtet (das Original liest nur Wort - 4 Byte).
    const auto longer = with_word(6, {9, 8, 7, 6});
    auto q = data::sized_payload(longer);
    REQUIRE(q.ok());
    CHECK_EQ(q->size(), size_t{2});
    CHECK_EQ((*q)[1], 8);
}

TEST("data: sized_payload Fehlerfälle") {
    const std::vector<uint8_t> tiny = {1, 0, 0};
    CHECK(!data::sized_payload(tiny).ok());
    CHECK(!data::sized_payload(with_word(3, {1, 2})).ok());   // Wort kleiner als 4
    CHECK(!data::sized_payload(with_word(9, {1, 2})).ok());   // Wort größer als die Datei
    CHECK(!data::sized_payload(std::span<const uint8_t>()).ok());
}

TEST("data: sized_payload ohne Nutzdaten scheitert wie das Original") {
    // ORIGINAL: fread(buf, 0, 1, f) liefert 0, 0x534780 und 0x5346f0 geben dann keinen Block zurück.
    auto p = data::sized_payload(with_word(4, {}));
    CHECK(!p.ok());
}

TEST("data: pdo_path_for ersetzt die Endung") {
    CHECK_EQ(data::pdo_path_for("Export/Pows/box.pow"), std::string("Export/Pows/box.pdo"));
    CHECK_EQ(data::pdo_path_for("EXPORT\\Pows\\brain.POW"), std::string("EXPORT\\Pows\\brain.pdo"));
    CHECK_EQ(data::pdo_path_for("export/pows/box"), std::string("export/pows/box.pdo"));
    CHECK_EQ(data::pdo_path_for("a.b/box"), std::string("a.b/box.pdo"));          // Punkt im Ordner ist keine Endung
    CHECK_EQ(data::pdo_path_for("box.tar.pow"), std::string("box.tar.pdo"));     // nur die letzte Endung
    CHECK_EQ(data::pdo_path_for("C:box.pow"), std::string("C:box.pdo"));
    CHECK_EQ(data::pdo_path_for("x.pdo"), std::string("x.pdo"));
}

TEST("data: model_name_for nimmt den Dateinamen ohne Endung") {
    CHECK_EQ(data::model_name_for("Export/Pows/box.pow"), std::string("box"));
    CHECK_EQ(data::model_name_for("EXPORT\\Pows\\Brain.pdo"), std::string("Brain"));
    CHECK_EQ(data::model_name_for("box"), std::string("box"));
    CHECK_EQ(data::model_name_for("a.b/c"), std::string("c"));
    CHECK_EQ(data::model_name_for("C:x.pow"), std::string("x"));
}

TEST("data: Längenwort aller Dateien der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    int sized = 0, pdo = 0;
    for (const char* name : {"tset.dat", "qtset.dat", "materials.dat"}) {
        const auto f = fs.read_all(std::string("export/pows/") + name);
        REQUIRE(f.has_value());
        auto p = data::sized_payload(*f);
        REQUIRE(p.ok());
        CHECK_EQ(p->size() + 4, f->size());  // Wort = Dateigröße
        ++sized;
    }
    for (const std::string& name : fs.list("export/pows")) {
        if (!ends_with_ci(name, ".pdo")) continue;
        const auto f = fs.read_all("export/pows/" + name);
        REQUIRE(f.has_value());
        auto p = data::sized_payload(*f);
        if (!p.ok() || p->size() + 4 != f->size()) test::fail(__FILE__, __LINE__, name + ": Längenwort passt nicht");
        ++pdo;
    }
    CHECK_EQ(sized, 3);
    CHECK_EQ(pdo, 322);
}
