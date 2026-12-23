// Gemeinsames der Tests mit erfundenen PDO-Modellen: Bytes little endian anhängen und nachtragen.
#pragma once

#include "core/binary.h"
#include "core/math.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

namespace restta::test_pdo {

struct PdoWriter {
    std::vector<uint8_t> b;
    size_t here() const { return b.size(); }
    void u32(uint32_t v) {
        const size_t o = b.size();
        b.resize(o + 4);
        store_le32(b.data() + o, v);
    }
    void f32(float v) { u32(std::bit_cast<uint32_t>(v)); }
    void v3(vec3 v) {
        f32(v.x);
        f32(v.y);
        f32(v.z);
    }
    // Feld mit n Bytes, mit Nullen aufgefüllt; der Name wird höchstens auf n - 1 Bytes gekürzt.
    void name(std::string_view s, size_t n) {
        const size_t o = b.size();
        b.resize(o + n, 0);
        std::memcpy(b.data() + o, s.data(), std::min(s.size(), n - 1));
    }
    void set(size_t at, uint32_t v) { store_le32(b.data() + at, v); }
};

}  // namespace restta::test_pdo
