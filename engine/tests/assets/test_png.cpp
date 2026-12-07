// PNG-Schreiber (assets/png.h): Prüfsummen gegen bekannte Werte, Aufbau der Datei, Rundlauf der Pixel durch die
// unkomprimierten Deflate-Blöcke.
#include "test.h"

#include "assets/png.h"
#include "core/binary.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace restta;

namespace {

uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

std::span<const uint8_t> bytes_of(const char* s) {
    return {reinterpret_cast<const uint8_t*>(s), std::strlen(s)};
}

// Rohdaten aus dem IDAT-Block zurückholen (nur unkomprimierte Blöcke, wie der Schreiber sie erzeugt).
std::vector<uint8_t> inflate_stored(const uint8_t* z, size_t n) {
    std::vector<uint8_t> raw;
    size_t pos = 2;  // zlib-Kopf
    for (;;) {
        if (pos + 5 > n) return {};
        const bool last = z[pos] & 1;
        const size_t len = size_t(z[pos + 1]) | (size_t(z[pos + 2]) << 8);
        pos += 5;
        if (pos + len > n) return {};
        raw.insert(raw.end(), z + pos, z + pos + len);
        pos += len;
        if (last) break;
    }
    return raw;
}

}  // namespace

TEST("assets: PNG Prüfsummen wie das Format") {
    CHECK_EQ(assets::png_crc32(bytes_of("IEND")), 0xae426082u);
    CHECK_EQ(assets::png_adler32(bytes_of("Wikipedia")), 0x11e60398u);
}

TEST("assets: PNG RGB und RGBA mit Kopf, Blöcken und Pixeln") {
    const int w = 300, h = 250;  // Rohdaten über 65535 Byte: mehrere Deflate-Blöcke
    std::vector<uint8_t> rgb(size_t(w) * h * 3);
    for (size_t i = 0; i < rgb.size(); ++i) rgb[i] = static_cast<uint8_t>(i * 7 + 3);
    const std::vector<uint8_t> png = assets::encode_png_rgb(w, h, rgb);
    REQUIRE(png.size() > 8 + 25 + 12);
    CHECK(std::memcmp(png.data(), "\x89PNG\r\n\x1a\n", 8) == 0);
    CHECK_EQ(be32(png.data() + 8), 13u);
    CHECK(std::memcmp(png.data() + 12, "IHDR", 4) == 0);
    CHECK_EQ(be32(png.data() + 16), uint32_t(w));
    CHECK_EQ(be32(png.data() + 20), uint32_t(h));
    CHECK_EQ(int(png[24]), 8);
    CHECK_EQ(int(png[25]), 2);
    CHECK_EQ(be32(png.data() + 29), assets::png_crc32({png.data() + 12, 17}));
    const size_t idat = 33;
    const uint32_t len = be32(png.data() + idat);
    CHECK(std::memcmp(png.data() + idat + 4, "IDAT", 4) == 0);
    const std::vector<uint8_t> raw = inflate_stored(png.data() + idat + 8, len);
    REQUIRE(raw.size() == (size_t(w) * 3 + 1) * h);
    bool same = true;
    for (int y = 0; y < h; ++y) {
        same = same && raw[size_t(y) * (w * 3 + 1)] == 0;
        same = same && std::memcmp(&raw[size_t(y) * (w * 3 + 1) + 1], &rgb[size_t(y) * w * 3], size_t(w) * 3) == 0;
    }
    CHECK(same);
    CHECK_EQ(be32(png.data() + idat + 8 + len - 4), assets::png_adler32(raw));
    CHECK(std::memcmp(png.data() + png.size() - 8, "IEND", 4) == 0);

    const std::vector<uint8_t> rgba(4 * 2 * 2, 0x80);
    const std::vector<uint8_t> p4 = assets::encode_png_rgba(2, 2, rgba);
    REQUIRE(p4.size() > 26);
    CHECK_EQ(int(p4[25]), 6);
    // Falsche Größe oder leeres Bild: nichts.
    CHECK(assets::encode_png_rgb(2, 2, rgba).empty());
    CHECK(assets::encode_png_rgba(0, 2, {}).empty());
}
