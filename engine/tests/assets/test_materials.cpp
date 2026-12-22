#include "test.h"

#include "assets/materials.h"
#include "core/binary.h"
#include "core/files.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::assets;

namespace {

std::vector<uint8_t> materials_file(const std::vector<std::string>& paths) {
    std::vector<uint8_t> f(4 + paths.size() * kMaterialPathBytes, 0);
    store_le32(f.data(), static_cast<uint32_t>(f.size()));
    for (size_t i = 0; i < paths.size(); ++i)
        std::memcpy(f.data() + 4 + i * kMaterialPathBytes, paths[i].data(), paths[i].size());
    return f;
}

// "<pfad>.ppm" zu "<pfad>_l.ppm" (Low-Res-Zwilling, Regel des Texturregisters, docs/engine/grafik-assets.md 3.1).
std::string low_res(const std::string& p) {
    const size_t dot = p.rfind('.');
    return dot == std::string::npos ? p + "_l" : p.substr(0, dot) + "_l" + p.substr(dot);
}

}  // namespace

TEST("assets: materials aus eigenen Bytes") {
    auto m = parse_materials(materials_file({"EXPORT/Pows/tsource\\a.ppm", "", "b.ppm"}));
    REQUIRE(m.ok());
    REQUIRE(m->paths.size() == 3);
    CHECK_EQ(m->paths[0], std::string("EXPORT/Pows/tsource\\a.ppm"));
    CHECK_EQ(m->paths[1], std::string());
    CHECK_EQ(m->paths[2], std::string("b.ppm"));

    // Feld ohne Nullbyte endet nach 0x104 Zeichen und läuft nicht in den nächsten Eintrag.
    auto full = materials_file({std::string(kMaterialPathBytes, 'x'), "y"});
    auto f = parse_materials(full);
    REQUIRE(f.ok());
    CHECK_EQ(f->paths[0].size(), kMaterialPathBytes);
    CHECK_EQ(f->paths[1], std::string("y"));

    auto bad = materials_file({"a"});
    bad.push_back(0);
    store_le32(bad.data(), static_cast<uint32_t>(bad.size()));
    CHECK(!parse_materials(bad).ok());
    CHECK(!parse_materials(std::vector<uint8_t>{4, 0, 0, 0}).ok());
}

TEST("assets: materials.dat der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto m = load_materials(fs);
    REQUIRE(m.ok());
    CHECK_EQ(m->paths.size(), size_t{407});
    int missing = 0, missing_low = 0;
    for (const std::string& p : m->paths) {
        if (!fs.exists(p)) {
            ++missing;
            test::fail(__FILE__, __LINE__, "fehlt: " + p);
        }
        if (!fs.exists(low_res(p))) {
            ++missing_low;
            test::fail(__FILE__, __LINE__, "ohne _l: " + p);
        }
    }
    CHECK_EQ(missing, 0);
    CHECK_EQ(missing_low, 0);
}
