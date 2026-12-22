#include "test.h"

#include "assets/anim_keys.h"
#include "core/binary.h"
#include "core/files.h"

#include <bit>
#include <cstdint>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::assets;

namespace {

void put32(std::vector<uint8_t>& b, uint32_t v) {
    const size_t o = b.size();
    b.resize(o + 4);
    store_le32(b.data() + o, v);
}
void putf(std::vector<uint8_t>& b, float v) {
    put32(b, std::bit_cast<uint32_t>(v));
}

// Rechnung des Originals in anim_track_sample_53f5d0 (pos_key_w161): Byte-Offset off * 1.5 mit
// off = (packed >> 13) & 0x7fff8, in ganzen Zahlen off + off / 2.
uint32_t original_pos_offset(uint32_t packed) {
    const uint32_t off = (packed >> 13) & 0x7fff8u;
    return off + (off >> 1);
}

}  // namespace

TEST("assets: pos_index wie das Original") {
    CHECK_EQ(0x7fff8u, 0xffffu << 3);  // 16 Bit, nicht 12
    // Alle Werte der Bits 13..31 (nur die gehen in die Rechnung des Originals ein) mit verschiedenen unteren Bits.
    int bad = 0;
    for (uint32_t hi = 0; hi < (1u << 19); ++hi) {
        for (const uint32_t lo : {0u, 0x1fffu, 0x1234u}) {
            const uint32_t p = (hi << 13) | lo;
            if (pos_index(p) != ((p >> 13) & 0x7fff8u) / 8) ++bad;
            if (pos_index(p) * kPosKeyBytes != original_pos_offset(p)) ++bad;
        }
    }
    CHECK_EQ(bad, 0);
    // Stichprobe über alle 32 Bit.
    uint32_t x = 0x12345678u;
    for (int i = 0; i < 1000000; ++i) {
        x = x * 1664525u + 1013904223u;
        if (pos_index(x) != ((x >> 13) & 0x7fff8u) / 8) ++bad;
    }
    CHECK_EQ(bad, 0);
    CHECK_EQ(pos_index(0xffffffffu), 0xffffu);
    CHECK_EQ(pos_index(0x1b000000u), 0x1b00u);  // 6912: braucht mehr als 12 Bit
    CHECK_EQ(rot_index(0x1b00aeefu), 0xaeefu);
    CHECK_EQ(pack_key(6912, 44767), 0x1b00aedfu);
    CHECK_EQ(kTicksPerSecond, 4800);
}

TEST("assets: tset und qtset aus eigenen Bytes") {
    std::vector<uint8_t> t;
    put32(t, 4 + 2 * 12);
    for (const float v : {1.0f, 2.0f, 3.0f, -1.0f, -2.0f, -3.5f}) putf(t, v);
    auto pos = parse_pos_keys(t);
    REQUIRE(pos.ok());
    REQUIRE(pos->size() == 2);
    CHECK_EQ((*pos)[1].p.z, -3.5f);

    std::vector<uint8_t> q;
    put32(q, 4 + 2 * 24);
    for (const float v : {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 2.0f, 0.0f}) putf(q, v);
    auto rot = parse_rot_keys(q);
    REQUIRE(rot.ok());
    REQUIRE(rot->size() == 2);
    CHECK_EQ((*rot)[0].q.w, 1.0f);
    CHECK_EQ((*rot)[0].inv_duration, 0.5f);
    CHECK_EQ((*rot)[1].time, 2.0f);

    // Rest, der keinen ganzen Satz ergibt, und falsches Längenwort.
    std::vector<uint8_t> bad = t;
    bad.push_back(0);
    store_le32(bad.data(), static_cast<uint32_t>(bad.size()));
    CHECK(!parse_pos_keys(bad).ok());
    std::vector<uint8_t> shortw = q;
    store_le32(shortw.data(), 1000);
    CHECK(!parse_rot_keys(shortw).ok());
    std::vector<uint8_t> empty;
    put32(empty, 4);
    CHECK(!parse_pos_keys(empty).ok());
}

TEST("assets: Schlüsselpools der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto pools = load_key_pools(fs);
    REQUIRE(pools.ok());
    CHECK_EQ(pools->pos.size(), size_t{6913});
    CHECK_EQ(pools->rot.size(), size_t{44768});
    // Satz 0 ist der Einheitsschlüssel (belegt die Reihenfolge x, y, z, w).
    CHECK_NEAR(pools->rot[0].q.x, 0.0, 1e-6);
    CHECK_NEAR(pools->rot[0].q.w, 1.0, 1e-6);
    CHECK_EQ(pools->rot[0].time, 0.0f);
}
