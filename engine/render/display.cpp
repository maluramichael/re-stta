// Anzeige ohne OpenGL (Belege in display.h).
#include "render/display.h"

#include "render/blend_state.h"

#include <algorithm>

namespace restta::render {

DisplayRect letterbox_rect(int window_w, int window_h, int logical_w, int logical_h) {
    // Dieselbe Rechnung wie der GL-Viewport, nur y von oben gezählt.
    const ViewportRect gl = letterbox(window_w, window_h, logical_w, logical_h);
    return {gl.x, window_h - (gl.y + gl.height), gl.width, gl.height};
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
