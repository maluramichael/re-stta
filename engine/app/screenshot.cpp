// Bildschirmfoto für --shot (app/screenshot.h).
#include "app/screenshot.h"

#include "assets/png.h"
#include "core/files.h"

namespace restta::app {

std::vector<uint8_t> capture_rgb(int w, int h, const PixelReader& read) {
    std::vector<uint8_t> out;
    if (w < 1 || h < 1 || !read) return out;
    out.reserve(static_cast<size_t>(w) * static_cast<size_t>(h) * 3);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const render::Argb c = read(x, y);
            out.push_back(static_cast<uint8_t>(c >> 16));
            out.push_back(static_cast<uint8_t>(c >> 8));
            out.push_back(static_cast<uint8_t>(c));
        }
    }
    return out;
}

std::string shot_file_name(uint64_t frame) {
    return "restta_shot_" + std::to_string(static_cast<unsigned long long>(frame)) + ".png";
}

std::string write_shot(const std::string& dir, uint64_t frame, int w, int h, std::span<const uint8_t> rgb) {
    const std::vector<uint8_t> png = assets::encode_png_rgb(w, h, rgb);
    if (png.empty()) return {};
    files::FileSystem fs(dir);
    const std::string name = shot_file_name(frame);
    if (!fs.write_all(name, png)) return {};
    return fs.find(name).value_or(std::string());
}

}  // namespace restta::app
