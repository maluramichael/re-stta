// assets/png.h: the size check in front of anvil's PNG writer.
#include "test.h"

#include "assets/png.h"

#include <cstdint>
#include <vector>

using namespace restta;

TEST("assets: PNG RGB und RGBA, falsche Größe gibt nichts") {
    const std::vector<uint8_t> rgba(4 * 2 * 2, 0x80);
    const std::vector<uint8_t> png = assets::encode_png_rgba(2, 2, rgba);
    re::Pixels out;
    REQUIRE(re::decode_png({png.data(), png.size()}, &out));
    CHECK(out.width == 2 && out.height == 2);
    CHECK_EQ(out.argb[3], 0x80808080u);
    // One byte short, wrong format, empty picture.
    const std::vector<uint8_t> shorter(3 * 2 * 2 - 1);
    CHECK(assets::encode_png_rgb(2, 2, shorter).empty());
    CHECK(assets::encode_png_rgb(2, 2, rgba).empty());
    CHECK(assets::encode_png_rgba(0, 2, {}).empty());
}
