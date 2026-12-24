// Anzeige ohne OpenGL (Belege in display.h).
#include "render/display.h"

#include "re/scale.h"

#include <algorithm>
#include <cmath>

namespace restta::render {

namespace {

// Ohne Beschnitt (allow_crop von re::fit, Handbuch 5, Entscheidung 13.71): Menü und HUD liegen in der einen logischen
// Fläche und tragen Knöpfe am Rand, nichts ist am Schirmrand verankert.
constexpr bool kAllowCrop = false;

}  // namespace

DisplayRect image_rect(PixelSize window, PixelSize logical, const DisplayOptions& options) {
    const int window_w = window.width, window_h = window.height;
    const int logical_w = logical.width, logical_h = logical.height;
    if (window_w <= 0 || window_h <= 0 || logical_w <= 0 || logical_h <= 0) return {0, 0, window_w, window_h};
    const re::Fit f =
        re::fit(window_w, window_h, logical_w, logical_h, options.integer_scale, options.max_scale, kAllowCrop);
    // re::fit rechnet in float: gerundet statt abgeschnitten, damit eine Achse, die das Fenster füllt, nicht um ein
    // Pixel zu kurz wird. Die Ecke folgt wie in re::fit aus der Größe (floor).
    const int w = static_cast<int>(std::lround(static_cast<float>(logical_w) * f.scale));
    const int h = static_cast<int>(std::lround(static_cast<float>(logical_h) * f.scale));
    const int x = static_cast<int>(std::floor(static_cast<float>(window_w - w) * 0.5f));
    const int y = static_cast<int>(std::floor(static_cast<float>(window_h - h) * 0.5f));
    return {x, y, w, h};
}

bool Display::set_logical_size(int width, int height) {
    if (width < 1 || height < 1) return false;
    logical_w_ = width;
    logical_h_ = height;
    // modify_100033f0: Kehrwert 1.0f / Breite, als float abgelegt.
    inv_w_ = static_cast<float>(1.0 / static_cast<double>(width));
    inv_h_ = static_cast<float>(1.0 / static_cast<double>(height));
    return true;
}

void Display::set_window_size(int width, int height) {
    window_w_ = width > 0 ? width : 0;
    window_h_ = height > 0 ? height : 0;
}

float Display::scale_x() const {
    const DisplayRect r = viewport();
    return static_cast<float>(r.width) / static_cast<float>(logical_w_);
}

float Display::scale_y() const {
    const DisplayRect r = viewport();
    return static_cast<float>(r.height) / static_cast<float>(logical_h_);
}

vec2 Display::logical_to_window(vec2 p) const {
    const DisplayRect r = viewport();
    return {static_cast<float>(r.x) + p.x * static_cast<float>(r.width) / static_cast<float>(logical_w_),
            static_cast<float>(r.y) + p.y * static_cast<float>(r.height) / static_cast<float>(logical_h_)};
}

vec2 Display::window_to_logical(vec2 p) const {
    const DisplayRect r = viewport();
    const float w = r.width > 0 ? static_cast<float>(r.width) : 1.0f;
    const float h = r.height > 0 ? static_cast<float>(r.height) : 1.0f;
    return {(p.x - static_cast<float>(r.x)) * static_cast<float>(logical_w_) / w,
            (p.y - static_cast<float>(r.y)) * static_cast<float>(logical_h_) / h};
}

bool Display::in_viewport(int window_x, int window_y) const {
    const DisplayRect r = viewport();
    return window_x >= r.x && window_x < r.x + r.width && window_y >= r.y && window_y < r.y + r.height;
}

bool mode_less_original(const platform::DisplayMode& a, const platform::DisplayMode& b) {
    // display_mode_compare_10006670: Felder +0xc (Tiefe), +4 (Breite), +8 (Höhe), vorzeichenlos verglichen.
    const auto u = [](int v) { return static_cast<unsigned>(v); };
    if (a.bits != b.bits) return u(a.bits) < u(b.bits);
    if (a.width != b.width) return u(a.width) < u(b.width);
    if (a.height != b.height) return u(a.height) < u(b.height);
    return u(a.hz) < u(b.hz);
}

void sort_modes_original(std::vector<platform::DisplayMode>& modes) {
    std::stable_sort(modes.begin(), modes.end(), mode_less_original);
    const auto same = [](const platform::DisplayMode& a, const platform::DisplayMode& b) {
        return a.bits == b.bits && a.width == b.width && a.height == b.height;
    };
    modes.erase(std::unique(modes.begin(), modes.end(), same), modes.end());
}

std::optional<platform::DisplayMode> mode_at(std::span<const platform::DisplayMode> modes, int index) {
    if (index < 0 || static_cast<size_t>(index) >= modes.size()) return std::nullopt;
    return modes[static_cast<size_t>(index)];
}

}  // namespace restta::render
