// Textfeld-Logik nach text_field_keys_406ac0 0x406ac0 (text_edit.h).
#include "input/text_edit.h"

#include <algorithm>

namespace restta::input {

TextEdit::TextEdit(int limit) : limit_(std::max(limit, 1)) {}

void TextEdit::set_text(std::string_view cp1252) {
    text_.assign(cp1252.substr(0, static_cast<size_t>(limit_ - 1)));
    cursor_ = anchor_ = length();
}

void TextEdit::set_cursor(int pos, bool keep_anchor) {
    cursor_ = std::clamp(pos, 0, length());
    if (!keep_anchor) anchor_ = cursor_;
}

void TextEdit::reset_keys() {
    held_ = Key::Unknown;
    held_time_ = 0;
}

void TextEdit::erase_selection() {
    const int lo = std::min(cursor_, anchor_), hi = std::max(cursor_, anchor_);
    text_.erase(static_cast<size_t>(lo), static_cast<size_t>(hi - lo));
    cursor_ = anchor_ = lo;
}

void TextEdit::insert(uint8_t c) {
    text_.insert(text_.begin() + cursor_, static_cast<char>(c));
    ++cursor_;
    anchor_ = cursor_;
}

TextEditResult TextEdit::update(const InputFrame& in, Layout layout) {
    // Gehaltene Taste: los -> vergessen; sonst Zeit += Takt, über 0.03 s einmal wiederholen und Zeit 0. Mit dem
    // Startwert -0.3 kommt die erste Wiederholung nach 0.33 s, danach höchstens einmal je Takt.
    bool repeat = false;
    if (held_ != Key::Unknown) {
        if (!in.down(held_)) {
            held_ = Key::Unknown;
        } else {
            held_time_ += in.dt();
            if (held_time_ > kRepeatInterval) {
                repeat = true;
                held_time_ = 0;
            }
        }
    }
    if (repeat) {
        if (const TextEditResult r = key(held_, in, layout); r != TextEditResult::None) return r;
    }
    // ORIGINAL: Loslassen einer anderen als der gehaltenen Taste beendet die Wiederholung (0x406ac0, Zweig mit
    // table_284_not_280_5334a0: +0x320 = 0, Zeit 0). Auch Umschalt loslassen stoppt sie also.
    for (int i = 1; i < 256; ++i) {
        const Key k = static_cast<Key>(i);
        if (in.released(k) && k != held_) reset_keys();
    }
    // ABWEICHUNG: Das Original prüft je Bild alle Codes aufsteigend (Schleife 0 bis 255). Ein 30-Hz-Takt sammelt
    // öfter mehrere Drücke als ein Bild des Originals; damit getippte Zeichen nicht nach Scancode umsortiert werden
    // und ein doppelter Tipper zwei Zeichen ergibt, gelten die Drücke in der Reihenfolge des Eintreffens. Jeder Druck
    // wird zur gehaltenen Taste mit Zeit -0.3 (0xbe99999a).
    for (const Key k : in.presses()) {
        held_ = k;
        held_time_ = kRepeatDelay;
        if (const TextEditResult r = key(k, in, layout); r != TextEditResult::None) return r;
    }
    if (source_ == CharSource::System) {
        for (const char ch : in.text()) {
            if (cursor_ >= limit_) continue;
            if (has_selection()) erase_selection();
            if (length() + 1 >= limit_) continue;
            insert(static_cast<uint8_t>(ch));
        }
    }
    return TextEditResult::None;
}

TextEditResult TextEdit::key(Key k, const InputFrame& in, Layout layout) {
    if (k == Key::Enter || k == Key::KpEnter) return TextEditResult::Confirm;  // 0x1c, 0x9c
    if (k == Key::Escape) return TextEditResult::Cancel;                       // 0x01
    // Ziffernblock-Codes zählen mit (DIK-Positionen, unabhängig von NumLock).
    const bool shift = in.shift();
    switch (k) {
        case Key::Left:
        case Key::Kp4:
            if (cursor_ != 0) {
                --cursor_;
                if (!shift) anchor_ = cursor_;
            }
            break;
        case Key::Right:
        case Key::Kp6:
            if (cursor_ < length() && cursor_ < limit_) {
                ++cursor_;
                if (!shift) anchor_ = cursor_;
            }
            break;
        case Key::Home:
        case Key::Kp7:
            cursor_ = 0;
            if (!shift) anchor_ = 0;
            break;
        case Key::End:
        case Key::Kp1:
            cursor_ = std::min(length(), limit_);
            if (!shift) anchor_ = cursor_;
            break;
        case Key::Backspace:
            if (has_selection()) {
                erase_selection();
            } else if (cursor_ != 0) {
                text_.erase(static_cast<size_t>(cursor_ - 1), 1);
                --cursor_;
                anchor_ = cursor_;
            }
            break;
        case Key::Delete:
        case Key::KpPeriod: {
            // Ohne Markierung ein Zeichen hinter dem Cursor; am Ende nichts.
            const int lo = std::min(cursor_, anchor_);
            const int hi = has_selection() ? std::max(cursor_, anchor_) : lo + 1;
            if (lo < length()) text_.erase(static_cast<size_t>(lo), static_cast<size_t>(hi - lo));
            cursor_ = anchor_ = lo;
            break;
        }
        default:
            break;
    }
    if (source_ != CharSource::Layout) return TextEditResult::None;
    // Zeichen: Tabellen sind positionsgerecht (keyboard_layout.h), darum den Y/Z-Tausch des Takts zurücknehmen.
    const Key pos = in.yz_swapped() ? swap_yz(k) : k;
    if (!types_char(layout, pos)) return TextEditResult::None;
    if (cursor_ >= limit_) return TextEditResult::None;
    if (in.ctrl()) return TextEditResult::None;  // Strg sperrt Zeichen (ctrl_down_533890)
    if (has_selection()) erase_selection();      // Markierung wird ersetzt
    if (length() + 1 >= limit_) return TextEditResult::None;
    insert(char_for(layout, pos, shift));
    return TextEditResult::None;
}

}  // namespace restta::input
