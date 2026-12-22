// Abbildung Fenster auf Spielcursor, Tooltip-Verzögerung (cursor.h).
#include "input/cursor.h"

#include <algorithm>
#include <cstdint>

namespace restta::input {

Point window_to_game(int cx, int cy, int client_w, int client_h, const Rect& area) {
    client_w = std::max(client_w, 1);
    client_h = std::max(client_h, 1);
    const int w = std::max(area.w, 1);
    const int h = std::max(area.h, 1);
    // 64 Bit gegen Überlauf bei großen Fenstern und Punkten weit außerhalb.
    // Through the pixel centre: (cx + 0.5) * w / client_w, doubled to stay in integers.
    int64_t x = (2 * static_cast<int64_t>(cx) + 1) * w / (2 * static_cast<int64_t>(client_w));
    int64_t y = (2 * static_cast<int64_t>(cy) + 1) * h / (2 * static_cast<int64_t>(client_h));
    x = std::clamp<int64_t>(x, 0, w - 1);
    y = std::clamp<int64_t>(y, 0, h - 1);
    return {area.x + static_cast<int>(x), area.y + static_cast<int>(y)};
}

Point window_to_game(int cx, int cy, const Rect& view, const Rect& area) {
    return window_to_game(cx - view.x, cy - view.y, view.w, view.h, area);
}

void HoverTimer::on_mouse(const MouseFrame& m) {
    prev_x_ = cur_x_;
    prev_y_ = cur_y_;
    prev_buttons_ = cur_buttons_;
    cur_x_ = m.x;
    cur_y_ = m.y;
    cur_buttons_ = m.buttons;
}

void HoverTimer::tick(double dt) {
    if (prev_x_ != cur_x_ || prev_y_ != cur_y_ || prev_buttons_ != cur_buttons_) {
        hover_ = 0;
        visible_ = false;
        return;
    }
    hover_ += dt;
    if (!(hover_ > kDelay)) return;  // fcomp mit test ah, 0x41: weiter erst bei echt größer
    if (!visible_) {
        alpha_ = 0;
        visible_ = true;
        return;
    }
    alpha_ += static_cast<float>(dt) * kFadePerSecond;
    if (alpha_ > 1.0f) alpha_ = 1.0f;  // 0x55c30c
}

void HoverTimer::reset() {
    *this = HoverTimer{};
}

}  // namespace restta::input
