// PNG schreiben (assets/png.h).
#include "assets/png.h"

#include <algorithm>
#include <array>

namespace restta::assets {

namespace {

uint32_t crc32_update(uint32_t crc, const uint8_t* p, size_t n) {
    static const std::array<uint32_t, 256> table = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    crc = ~crc;
    for (size_t i = 0; i < n; ++i) crc = table[(crc ^ p[i]) & 0xff] ^ (crc >> 8);
    return ~crc;
}

uint32_t adler32(const uint8_t* p, size_t n) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < n; ++i) {
        a = (a + p[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

void put_be32(std::vector<uint8_t>& out, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<uint8_t>(v >> s));
}

void put_chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put_be32(out, static_cast<uint32_t>(data.size()));
    const size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    put_be32(out, crc32_update(0, out.data() + start, out.size() - start));
}

// zlib-Strom aus unkomprimierten Deflate-Blöcken (BTYPE 00, je höchstens 65535 Byte).
std::vector<uint8_t> zlib_stored(const std::vector<uint8_t>& raw) {
    std::vector<uint8_t> z{0x78, 0x01};
    size_t pos = 0;
    do {
        const size_t n = std::min<size_t>(raw.size() - pos, 65535);
        const bool last = pos + n == raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(static_cast<uint8_t>(n));
        z.push_back(static_cast<uint8_t>(n >> 8));
        z.push_back(static_cast<uint8_t>(~n));
        z.push_back(static_cast<uint8_t>(~n >> 8));
        z.insert(z.end(), raw.begin() + static_cast<std::ptrdiff_t>(pos),
                 raw.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
    } while (pos < raw.size());
    put_be32(z, adler32(raw.data(), raw.size()));
    return z;
}

// Kanäle je Pixel und PNG-Farbtyp.
struct PngLayout {
    int channels;
    uint8_t colour_type;
};

constexpr PngLayout kRgb{3, 2};
constexpr PngLayout kRgba{4, 6};

std::vector<uint8_t> encode(int w, int h, std::span<const uint8_t> pixels, PngLayout layout) {
    const uint8_t colour_type = layout.colour_type;
    if (w < 1 || h < 1) return {};
    const size_t row = static_cast<size_t>(w) * static_cast<size_t>(layout.channels);
    if (pixels.size() != row * static_cast<size_t>(h)) return {};
    std::vector<uint8_t> out{0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    std::vector<uint8_t> ihdr;
    put_be32(ihdr, static_cast<uint32_t>(w));
    put_be32(ihdr, static_cast<uint32_t>(h));
    ihdr.insert(ihdr.end(), {8, colour_type, 0, 0, 0});  // 8 Bit, Farbtyp, Deflate, Filter 0, ohne Zeilensprung
    put_chunk(out, "IHDR", ihdr);
    std::vector<uint8_t> raw;
    raw.reserve((row + 1) * static_cast<size_t>(h));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);  // Filter None
        const uint8_t* p = pixels.data() + row * static_cast<size_t>(y);
        raw.insert(raw.end(), p, p + row);
    }
    put_chunk(out, "IDAT", zlib_stored(raw));
    put_chunk(out, "IEND", {});
    return out;
}

}  // namespace

std::vector<uint8_t> encode_png_rgb(int w, int h, std::span<const uint8_t> rgb) {
    return encode(w, h, rgb, kRgb);
}

std::vector<uint8_t> encode_png_rgba(int w, int h, std::span<const uint8_t> rgba) {
    return encode(w, h, rgba, kRgba);
}

uint32_t png_crc32(std::span<const uint8_t> bytes) {
    return crc32_update(0, bytes.data(), bytes.size());
}

uint32_t png_adler32(std::span<const uint8_t> bytes) {
    return adler32(bytes.data(), bytes.size());
}

}  // namespace restta::assets
