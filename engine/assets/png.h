// PNG of the engine and its tools: anvil's writer behind a check of the buffer size.
#pragma once
#include <span>
#include "re/png.h"
namespace restta::assets {
// Rows from the top. Empty for w or h below 1 or a buffer that is not w * h * 3 (RGBA: 4) bytes.
inline std::vector<uint8_t> encode_png_rgb(int w, int h, std::span<const uint8_t> px) {
    return w > 0 && h > 0 && px.size() == 3ull * w * h ? re::encode_png_rgb(px.data(), w, h) : std::vector<uint8_t>{};
}
inline std::vector<uint8_t> encode_png_rgba(int w, int h, std::span<const uint8_t> px) {
    return w > 0 && h > 0 && px.size() == 4ull * w * h ? re::encode_png_rgba(px.data(), w, h) : std::vector<uint8_t>{};
}
}  // namespace restta::assets
