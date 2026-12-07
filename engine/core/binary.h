// Binär-Leser: little endian, feldweise, Grenzen geprüft. Nie memcpy in Strukturen mit Compiler-Auffüllung
// (docs/engine.md, Bytereihenfolge).
//
// Fehlermodell: Ein Lesen über das Ende hinaus liefert 0 bzw. leere Werte, setzt die Position ans Ende und schaltet
// ok() dauerhaft auf false. Parser lesen ihre Felder am Stück und prüfen ok() einmal am Ende.
#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>

namespace restta {

class BinaryReader {
public:
    BinaryReader() = default;
    explicit BinaryReader(std::span<const uint8_t> data) : data_(data) {}
    BinaryReader(const void* data, size_t size) : data_(static_cast<const uint8_t*>(data), size) {}

    bool ok() const { return ok_; }
    size_t pos() const { return pos_; }
    size_t size() const { return data_.size(); }
    size_t remaining() const { return data_.size() - pos_; }
    bool at_end() const { return pos_ >= data_.size(); }
    bool has(size_t n) const { return n <= remaining(); }

    bool seek(size_t pos) {
        if (pos > data_.size()) return fail();
        pos_ = pos;
        return true;
    }
    bool skip(size_t n) {
        if (!has(n)) return fail();
        pos_ += n;
        return true;
    }

    uint8_t u8() { return static_cast<uint8_t>(le(1)); }
    uint16_t u16() { return static_cast<uint16_t>(le(2)); }
    uint32_t u32() { return static_cast<uint32_t>(le(4)); }
    uint64_t u64() { return le(8); }
    int8_t i8() { return static_cast<int8_t>(u8()); }
    int16_t i16() { return static_cast<int16_t>(u16()); }
    int32_t i32() { return static_cast<int32_t>(u32()); }
    int64_t i64() { return static_cast<int64_t>(u64()); }
    float f32() { return std::bit_cast<float>(u32()); }
    double f64() { return std::bit_cast<double>(u64()); }

    // n Byte als Ausschnitt der Daten (kein Kopieren); leer bei Fehler.
    std::span<const uint8_t> bytes(size_t n) {
        if (!has(n)) {
            fail();
            return {};
        }
        auto s = data_.subspan(pos_, n);
        pos_ += n;
        return s;
    }
    bool read(void* dst, size_t n) {
        auto s = bytes(n);
        if (s.size() != n) return false;
        if (n) std::memcpy(dst, s.data(), n);
        return true;
    }

    // Feld fester Länge (char[n]), endet am ersten NUL; liest immer n Byte.
    std::string fixed_string(size_t n) {
        auto s = bytes(n);
        size_t len = 0;
        while (len < s.size() && s[len] != 0) ++len;
        return std::string(reinterpret_cast<const char*>(s.data()), len);
    }
    // NUL-terminierte Zeichenkette; ohne NUL bis zum Ende ist das ein Fehler.
    std::string cstring() {
        size_t end = pos_;
        while (end < data_.size() && data_[end] != 0) ++end;
        if (end >= data_.size()) {
            fail();
            return {};
        }
        std::string s(reinterpret_cast<const char*>(data_.data() + pos_), end - pos_);
        pos_ = end + 1;
        return s;
    }

    // Unabhängiger Leser auf einem Teilbereich ab der aktuellen Stelle (n Byte); rückt diesen Leser weiter.
    BinaryReader sub(size_t n) {
        BinaryReader r(bytes(n));
        if (!ok_) r.ok_ = false;
        return r;
    }

private:
    uint64_t le(size_t n) {
        if (!has(n)) {
            fail();
            return 0;
        }
        uint64_t v = 0;
        for (size_t i = 0; i < n; ++i) v |= static_cast<uint64_t>(data_[pos_ + i]) << (8 * i);
        pos_ += n;
        return v;
    }
    bool fail() {
        ok_ = false;
        pos_ = data_.size();
        return false;
    }

    std::span<const uint8_t> data_;
    size_t pos_ = 0;
    bool ok_ = true;
};

// Kleine Helfer für Werte mitten in einem Puffer (ohne Leser), Grenzen prüft der Aufrufer.
inline uint16_t load_le16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (p[1] << 8));
}
inline uint32_t load_le32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}
inline void store_le32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v);
    p[1] = static_cast<uint8_t>(v >> 8);
    p[2] = static_cast<uint8_t>(v >> 16);
    p[3] = static_cast<uint8_t>(v >> 24);
}

}  // namespace restta
