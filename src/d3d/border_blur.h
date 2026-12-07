// Unscharfe Ränder (#3321, re-playbook HANDBUCH.md Abschnitt 6): Bild auf 32x24 mitteln, bilinear auf die Randfläche
// strecken, auf die Hälfte abdunkeln. Reine Pixelrechnung für DirectDraw-Oberflächen beliebiger RGB-Formate (16 und
// 32 Bit, Masken aus DDPIXELFORMAT), getestet in tests/tests.cpp. Die Oberflächen dazu legt present_10004110 an.
#pragma once
#include <cstdint>
#include <cstring>

namespace d3d::blur {

constexpr int kGridW = 32, kGridH = 24;

struct Channel {
    uint32_t mask = 0;
    int shift = 0, bits = 0;
    explicit Channel(uint32_t m = 0) : mask(m) {
        if (!m) return;
        while (!((m >> shift) & 1)) ++shift;
        while ((m >> (shift + bits)) & 1) ++bits;
    }
    int get(uint32_t p) const {
        const uint32_t max = (1u << bits) - 1;
        return bits ? static_cast<int>((((p & mask) >> shift) * 255 + max / 2) / max) : 0;
    }
    uint32_t put(int v) const {
        const uint32_t max = (1u << bits) - 1;
        return bits ? (((static_cast<uint32_t>(v) * max + 127) / 255) << shift) & mask : 0;
    }
};

struct Format {
    Channel r, g, b;
    int bytes = 4;
    Format(uint32_t rm, uint32_t gm, uint32_t bm, int bits_per_pixel)
        : r(rm), g(gm), b(bm), bytes(bits_per_pixel / 8) {}
    uint32_t read(const uint8_t* p) const {
        uint32_t v = 0;
        std::memcpy(&v, p, bytes == 2 ? 2 : 4);
        return bytes == 2 ? (v & 0xffff) : v;
    }
    void write(uint8_t* p, uint32_t v) const { std::memcpy(p, &v, bytes == 2 ? 2 : 4); }
};

struct Grid {
    int rgb[kGridH][kGridW][3];
};

// Quelle w x h (Zeilenabstand pitch) auf 32x24 mitteln (Kastenfilter, jede Zelle über ihren Bereich).
inline void downsample(const uint8_t* src, int w, int h, int pitch, const Format& f, Grid& out) {
    for (int gy = 0; gy < kGridH; ++gy) {
        const int y0 = gy * h / kGridH, y1 = (gy + 1) * h / kGridH > y0 ? (gy + 1) * h / kGridH : y0 + 1;
        for (int gx = 0; gx < kGridW; ++gx) {
            const int x0 = gx * w / kGridW, x1 = (gx + 1) * w / kGridW > x0 ? (gx + 1) * w / kGridW : x0 + 1;
            long long s[3] = {0, 0, 0};
            int n = 0;
            for (int y = y0; y < y1 && y < h; ++y) {
                for (int x = x0; x < x1 && x < w; ++x) {
                    const uint32_t p = f.read(src + y * pitch + x * f.bytes);
                    s[0] += f.r.get(p);
                    s[1] += f.g.get(p);
                    s[2] += f.b.get(p);
                    ++n;
                }
            }
            for (int c = 0; c < 3; ++c) out.rgb[gy][gx][c] = n ? static_cast<int>(s[c] / n) : 0;
        }
    }
}

// Ziel w x h bilinear aus dem Raster füllen, abgedunkelt auf die Hälfte.
inline void upsample_dark(const Grid& g, uint8_t* dst, int w, int h, int pitch, const Format& f) {
    for (int y = 0; y < h; ++y) {
        const float fy = (y + 0.5f) * kGridH / h - 0.5f;
        const int y0 = fy < 0 ? 0 : static_cast<int>(fy), y1 = y0 + 1 < kGridH ? y0 + 1 : kGridH - 1;
        const float ty = fy < 0 ? 0.0f : fy - static_cast<float>(y0);
        for (int x = 0; x < w; ++x) {
            const float fx = (x + 0.5f) * kGridW / w - 0.5f;
            const int x0 = fx < 0 ? 0 : static_cast<int>(fx), x1 = x0 + 1 < kGridW ? x0 + 1 : kGridW - 1;
            const float tx = fx < 0 ? 0.0f : fx - static_cast<float>(x0);
            int c[3];
            for (int k = 0; k < 3; ++k) {
                const float top = g.rgb[y0][x0][k] + (g.rgb[y0][x1][k] - g.rgb[y0][x0][k]) * tx;
                const float bottom = g.rgb[y1][x0][k] + (g.rgb[y1][x1][k] - g.rgb[y1][x0][k]) * tx;
                c[k] = static_cast<int>((top + (bottom - top) * ty) * 0.5f);
            }
            f.write(dst + y * pitch + x * f.bytes, f.r.put(c[0]) | f.g.put(c[1]) | f.b.put(c[2]));
        }
    }
}

}  // namespace d3d::blur
