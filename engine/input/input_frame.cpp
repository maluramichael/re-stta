// Takt-Abtastung der Eingabe (input_frame.h).
#include "input/input_frame.h"

#include <algorithm>
#include <cmath>

#include "input/cursor.h"

namespace restta::input {

namespace {

bool is_modifier(uint8_t k) {
    switch (static_cast<Key>(k)) {
        case Key::LeftShift:
        case Key::RightShift:
        case Key::LeftCtrl:
        case Key::RightCtrl:
        case Key::LeftAlt:
        case Key::RightAlt:
            return true;
        default:
            return false;
    }
}

uint8_t mods_of(const std::array<bool, 256>& down) {
    auto d = [&](Key k) { return down[key_index(k)]; };
    uint8_t m = 0;
    if (d(Key::LeftShift) || d(Key::RightShift)) m |= ModShift;  // shift_down_533860
    if (d(Key::LeftCtrl) || d(Key::RightCtrl)) m |= ModCtrl;     // ctrl_down_533890
    if (d(Key::LeftAlt) || d(Key::RightAlt)) m |= ModAlt;        // alt_down_5338d0
    return m;
}

}  // namespace

InputSampler::InputSampler() {
    clamp_cursor();
}

void InputSampler::set_cursor_area(const Rect& area) {
    area_ = area;
    area_.w = std::max(area_.w, 1);
    area_.h = std::max(area_.h, 1);
    clamp_cursor();
}

void InputSampler::set_view(int client_w, int client_h, const Rect* letterbox) {
    client_w_ = client_w;
    client_h_ = client_h;
    has_letterbox_ = letterbox != nullptr;
    if (letterbox) letterbox_ = *letterbox;
}

void InputSampler::set_relative_cursor(bool on, double scale) {
    relative_ = on;
    scale_ = scale;
}

void InputSampler::set_cursor(int x, int y) {
    cursor_x_ = x;
    cursor_y_ = y;
    clamp_cursor();
}

void InputSampler::clamp_cursor() {
    cursor_x_ = std::clamp(cursor_x_, static_cast<double>(area_.x), static_cast<double>(area_.x + area_.w - 1));
    cursor_y_ = std::clamp(cursor_y_, static_cast<double>(area_.y), static_cast<double>(area_.y + area_.h - 1));
}

void InputSampler::remember_yz() {
    // Stand von Y und Z so, wie ihn der nächste Takt als "vorher" sehen soll (für die Kanten beim Umschalten).
    const bool swapped = swap_active();
    const bool y = down_[key_index(Key::Y)], z = down_[key_index(Key::Z)];
    last_out_y_ = swapped ? z : y;
    last_out_z_ = swapped ? y : z;
    last_swapped_ = swapped;
}

void InputSampler::on_event(const platform::Event& e) {
    using platform::EventType;
    switch (e.type) {
        case EventType::KeyDown: {
            const uint8_t k = key_index(e.key);
            if (k == 0) break;
            if (muted_[k]) {
                if (e.repeat) break;  // weiter gehalten seit clear_keys
                muted_[k] = false;    // neuer Druck ohne gemeldetes Loslassen
            }
            if (down_[k]) break;
            down_[k] = true;
            if (e.repeat) {
                // Taste war schon gehalten, bevor wir sie sahen (z.B. beim Fokusgewinn): gehalten ohne Kante.
                if (k == key_index(Key::Y) || k == key_index(Key::Z)) remember_yz();
                break;
            }
            pressed_[k] = true;
            presses_.push_back(e.key);
            break;
        }
        case EventType::KeyUp: {
            const uint8_t k = key_index(e.key);
            if (k == 0) break;
            if (muted_[k]) {
                muted_[k] = false;
                break;
            }
            if (!down_[k]) break;
            down_[k] = false;
            released_[k] = true;
            break;
        }
        case EventType::Text: {
            const uint8_t c = cp1252_from_unicode(e.codepoint);
            if (c != 0) text_.push_back(static_cast<char>(c));
            break;
        }
        case EventType::MouseMove:
            window_x_ = e.x;
            window_y_ = e.y;
            break;
        case EventType::MouseDown: {
            window_x_ = e.x;
            window_y_ = e.y;
            const uint8_t b = static_cast<uint8_t>(e.button & ~buttons_);
            buttons_ = static_cast<uint8_t>(buttons_ | b);
            button_pressed_ = static_cast<uint8_t>(button_pressed_ | b);
            break;
        }
        case EventType::MouseUp: {
            window_x_ = e.x;
            window_y_ = e.y;
            const uint8_t b = static_cast<uint8_t>(e.button & buttons_);
            buttons_ = static_cast<uint8_t>(buttons_ & ~b);
            button_released_ = static_cast<uint8_t>(button_released_ | b);
            break;
        }
        case EventType::MouseWheel:
            wheel_ += e.wheel;
            break;
        case EventType::MouseDelta:
            dx_ += e.dx;
            dy_ += e.dy;
            if (relative_) {
                // Original 0x532e30: Cursor += Rohbewegung, geklemmt auf [min, min + Größe - 1].
                cursor_x_ += e.dx * scale_;
                cursor_y_ += e.dy * scale_;
                clamp_cursor();
            }
            break;
        case EventType::FocusGained:
            focused_ = true;
            break;
        case EventType::FocusLost:
            // Ohne Fokus kommen keine Loslass-Ereignisse mehr: alles los, ohne Loslass-Kanten, weil die meisten Befehle
            // auf Loslassen reagieren (eingabe.md 3.2) und Alt+Tab sonst Befehle auslöste oder Ziehen beendete.
            // Das Original liest ohne aktives Fenster gar nicht (app_is_active 0x533b10 in 0x532e30).
            focused_ = false;
            focus_lost_ = true;
            down_.fill(false);
            pressed_.fill(false);
            released_.fill(false);
            muted_.fill(false);
            presses_.clear();
            text_.clear();
            buttons_ = button_pressed_ = button_released_ = 0;
            remember_yz();
            break;
        case EventType::Resized:
            client_w_ = e.x;
            client_h_ = e.y;
            break;
        case EventType::Quit:
            break;
        case EventType::DisplayToggle:
            break;  // Alt+Enter gehört der Anzeige (app/display_control.h), keine Taste
    }
}

InputFrame InputSampler::end_tick(double dt) {
    InputFrame f;
    f.down_ = down_;
    f.pressed_ = pressed_;
    f.released_ = released_;
    f.presses_ = presses_;
    const bool swapped = swap_active();
    if (swapped) {
        // Wie input_swap_keys_2c_15_401a90 nach jedem Lesen der Tastatur.
        swap_yz(f.down_);
        swap_yz(f.pressed_);
        swap_yz(f.released_);
        for (Key& k : f.presses_) k = swap_yz(k);
    }
    if (swapped != last_swapped_) {
        // Tausch umgeschaltet: Y und Z wechseln die Bedeutung. Kanten wie beim Puffervergleich des Originals.
        const uint8_t y = key_index(Key::Y), z = key_index(Key::Z);
        if (f.down_[y] && !last_out_y_) f.pressed_[y] = true;
        if (!f.down_[y] && last_out_y_) f.released_[y] = true;
        if (f.down_[z] && !last_out_z_) f.pressed_[z] = true;
        if (!f.down_[z] && last_out_z_) f.released_[z] = true;
    }
    last_out_y_ = f.down_[key_index(Key::Y)];
    last_out_z_ = f.down_[key_index(Key::Z)];
    last_swapped_ = swapped;
    f.yz_swapped_ = swapped;
    f.mods_ = mods_of(f.down_);
    f.text_ = std::move(text_);

    if (!relative_) {
        const Point p = has_letterbox_ ? window_to_game(window_x_, window_y_, letterbox_, area_)
                                       : window_to_game(window_x_, window_y_, client_w_, client_h_, area_);
        cursor_x_ = p.x;
        cursor_y_ = p.y;
    }
    clamp_cursor();
    MouseFrame& m = f.mouse_;
    m.x = static_cast<int>(std::floor(cursor_x_));
    m.y = static_cast<int>(std::floor(cursor_y_));
    m.dx = dx_;
    m.dy = dy_;
    m.wheel = wheel_;
    m.buttons = buttons_;
    m.pressed = button_pressed_;
    m.released = button_released_;
    f.dt_ = dt;
    f.area_ = area_;
    f.focus_lost_ = focus_lost_;
    f.focused_ = focused_;

    pressed_.fill(false);
    released_.fill(false);
    presses_.clear();
    text_.clear();
    button_pressed_ = button_released_ = 0;
    dx_ = dy_ = wheel_ = 0;
    focus_lost_ = false;
    return f;
}

void InputSampler::clear_keys() {
    for (int k = 1; k < 256; ++k) {
        if (down_[k] && !is_modifier(static_cast<uint8_t>(k))) {
            down_[k] = false;
            muted_[k] = true;
        }
    }
    pressed_.fill(false);
    released_.fill(false);
    presses_.clear();
    text_.clear();
    remember_yz();
}

}  // namespace restta::input
