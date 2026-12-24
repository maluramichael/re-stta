// Unscharfe Ränder ohne OpenGL (border_blur.h).
#include "render/border_blur.h"

#include <algorithm>
#include <cmath>

namespace restta::render {

namespace {

// Bereich [begin, end) einer Zelle in Einheiten von 1/32 (waagrecht) bzw. 1/24 (senkrecht) Quellpixel.
struct CellRange {
    int64_t begin = 0, end = 0;
};

// Quellzeile row über die Zelle cell, jedes Pixel mit Anteil wx · wy, auf sum addiert.
void add_row(const uint8_t* row, CellRange cell, int64_t wy, uint64_t (&sum)[3]) {
    const int64_t x0 = cell.begin, x1 = cell.end;
    for (int64_t x = x0 / kBlurWidth; x * kBlurWidth < x1; ++x) {
        const int64_t wx = std::min((x + 1) * kBlurWidth, x1) - std::max(x * kBlurWidth, x0);
        const uint64_t area = static_cast<uint64_t>(wx * wy);
        for (int c = 0; c < 3; ++c) sum[c] += area * row[x * 4 + c];
    }
}

}  // namespace

void blur_downsample(const uint8_t* top, PixelSize size, std::ptrdiff_t stride, BlurGrid& out) {
    const int w = size.width, h = size.height;
    out.rgba.fill(0);
    for (size_t i = 3; i < out.rgba.size(); i += 4) out.rgba[i] = 255;
    if (!top || w < 1 || h < 1) return;
    // Flächenanteile ganzzahlig: In Einheiten von 1/32 Quellpixel (waagrecht) deckt eine Zelle [gx*w, (gx+1)*w), ein
    // Quellpixel [x*32, (x+1)*32); senkrecht ebenso mit 24. Die Anteile je Zelle summieren sich zu w * h.
    const uint64_t total = static_cast<uint64_t>(w) * static_cast<uint64_t>(h);
    for (int gy = 0; gy < kBlurHeight; ++gy) {
        const int64_t y0 = static_cast<int64_t>(gy) * h, y1 = y0 + h;
        for (int gx = 0; gx < kBlurWidth; ++gx) {
            const int64_t x0 = static_cast<int64_t>(gx) * w, x1 = x0 + w;
            uint64_t sum[3] = {0, 0, 0};
            for (int64_t y = y0 / kBlurHeight; y * kBlurHeight < y1; ++y) {
                const int64_t wy = std::min((y + 1) * kBlurHeight, y1) - std::max(y * kBlurHeight, y0);
                add_row(top + static_cast<std::ptrdiff_t>(y) * stride, CellRange{x0, x1}, wy, sum);
            }
            uint8_t* cell = out.rgba.data() + (gy * kBlurWidth + gx) * 4;
            // Mittel und Abdunkeln auf die Hälfte in einem Schritt.
            for (int c = 0; c < 3; ++c) cell[c] = static_cast<uint8_t>((sum[c] + total) / (total * 2));
        }
    }
}

int blur_source_level(int w, int h) {
    int level = 0;
    while ((w >> (level + 1)) >= kBlurWidth && (h >> (level + 1)) >= kBlurHeight) ++level;
    return level;
}

std::array<DisplayRect, 4> border_rects(int window_w, int window_h, const DisplayRect& image) {
    const int left = std::clamp(image.x, 0, window_w), top = std::clamp(image.y, 0, window_h);
    const int right = std::clamp(image.x + image.width, 0, window_w);
    const int bottom = std::clamp(image.y + image.height, 0, window_h);
    return {DisplayRect{0, 0, window_w, top}, DisplayRect{0, bottom, window_w, window_h - bottom},
            DisplayRect{0, top, left, bottom - top}, DisplayRect{right, top, window_w - right, bottom - top}};
}

bool has_borders(int window_w, int window_h, const DisplayRect& image) {
    if (window_w <= 0 || window_h <= 0) return false;
    for (const DisplayRect& r : border_rects(window_w, window_h, image))
        if (r.width > 0 && r.height > 0) return true;
    return false;
}

std::array<uint8_t, 3> blur_sample(const BlurGrid& grid, PixelSize window, int x, int y) {
    const int window_w = window.width, window_h = window.height;
    if (window_w <= 0 || window_h <= 0) return {0, 0, 0};
    // Pixelmitte im Fenster auf Texelkoordinaten des Rasters (Texelmitte i + 0,5).
    const float fx = std::clamp((static_cast<float>(x) + 0.5f) * kBlurWidth / static_cast<float>(window_w) - 0.5f, 0.0f,
                                static_cast<float>(kBlurWidth - 1));
    const float fy = std::clamp((static_cast<float>(y) + 0.5f) * kBlurHeight / static_cast<float>(window_h) - 0.5f,
                                0.0f, static_cast<float>(kBlurHeight - 1));
    const int x0 = static_cast<int>(fx), y0 = static_cast<int>(fy);
    const int x1 = std::min(x0 + 1, kBlurWidth - 1), y1 = std::min(y0 + 1, kBlurHeight - 1);
    const float tx = fx - static_cast<float>(x0), ty = fy - static_cast<float>(y0);
    std::array<uint8_t, 3> out{};
    for (int c = 0; c < 3; ++c) {
        const float a = grid.at(x0, y0)[c] + (grid.at(x1, y0)[c] - grid.at(x0, y0)[c]) * tx;
        const float b = grid.at(x0, y1)[c] + (grid.at(x1, y1)[c] - grid.at(x0, y1)[c]) * tx;
        out[static_cast<size_t>(c)] = static_cast<uint8_t>(std::lround(a + (b - a) * ty));
    }
    return out;
}

}  // namespace restta::render
