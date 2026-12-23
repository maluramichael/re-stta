// Kleiner Schreiber für selbst gebaute Modelle (.pdo) der Tests: Werte anhängen, Offsets nachträglich eintragen.
#pragma once

#include "core/binary.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace test::pdo {

struct Writer {
    std::vector<uint8_t> b;

    size_t here() const { return b.size(); }
    void u32(uint32_t v) {
        b.resize(b.size() + 4);
        restta::store_le32(b.data() + b.size() - 4, v);
    }
    void f32(float v) { u32(std::bit_cast<uint32_t>(v)); }
    void f32s(std::initializer_list<float> values) {
        for (const float v : values) f32(v);
    }
    // Name in einem Feld von n Byte, mit Nullbytes aufgefüllt.
    void name(const char* s, size_t n) {
        const size_t at = b.size();
        b.resize(at + n, 0);
        std::memcpy(b.data() + at, s, std::strlen(s));
    }
    void set(size_t at, uint32_t v) { restta::store_le32(b.data() + at, v); }
};

}  // namespace test::pdo
