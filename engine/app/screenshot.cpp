// Bildschirmfoto für --shot (app/screenshot.h).
#include "app/screenshot.h"

#include "assets/png.h"
#include "core/files.h"
#include "platform/platform.h"

#include <fstream>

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

std::string write_shot(const std::string& dir, uint64_t frame, const RgbView& image) {
    const std::vector<uint8_t> png = assets::encode_png_rgb(image.width, image.height, image.rgb);
    if (png.empty()) return {};
    files::FileSystem fs(dir);
    const std::string name = shot_file_name(frame);
    if (!fs.write_all(name, png)) return {};
    return fs.find(name).value_or(std::string());
}

bool write_native_file(const std::string& native_path, std::span<const uint8_t> bytes) {
    if (native_path.empty()) return false;
    // Ordner davor anlegen, Ebene für Ebene (make_dir ist auch bei vorhandenem Ordner erfolgreich).
    for (size_t i = 1; i < native_path.size(); ++i) {
        if (native_path[i] != '/' && native_path[i] != '\\') continue;
        const std::string dir = native_path.substr(0, i);
        if (dir.size() == 2 && dir[1] == ':') continue;  // Laufwerk
        if (platform::path_kind(dir) == platform::PathKind::None) platform::make_dir(dir);
    }
    const std::string tmp = native_path + ".tmp";
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f.is_open()) return false;
    if (!bytes.empty())
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    f.close();  // wie fclose: schreibt den Puffer aus, ein Fehler setzt failbit
    if (f.fail()) {
        platform::remove_file(tmp);
        return false;
    }
    if (!platform::rename_file(tmp, native_path)) {
        platform::remove_file(tmp);
        return false;
    }
    return true;
}

std::optional<std::string> read_native_file(const std::string& native_path) {
    files::Stream f(native_path);
    if (!f.is_open()) return std::nullopt;
    std::string text;
    char buf[4096];
    size_t n = 0;
    do {
        n = f.read(buf, sizeof buf);
        text.append(buf, n);
    } while (n == sizeof buf);
    return text;
}

bool write_png_file(const std::string& native_path, int w, int h, std::span<const uint8_t> rgb) {
    const std::vector<uint8_t> png = assets::encode_png_rgb(w, h, rgb);
    if (png.empty()) return false;
    return write_native_file(native_path, png);
}

}  // namespace restta::app
