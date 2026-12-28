#include "mods/mod_ui.h"

#include <algorithm>
#include <utility>

namespace restta::mods {

void ModUi::add(ModDraw d) {
    if (draws_.size() < kMaxModDraws) draws_.push_back(std::move(d));
}

bool ModUi::pointer(const ModPointer& p) {
    x_ = p.x;
    y_ = p.y;
    clicked_.clear();
    tooltip_.clear();
    // Later draws lie on top.
    const ModDraw* top = nullptr;
    std::string under;
    for (const ModDraw& d : draws_) {
        if (!d.contains(p.x, p.y)) continue;
        if (d.kind == ModDrawKind::Tooltip) tooltip_ = d.text;
        if (d.kind == ModDrawKind::Panel || d.kind == ModDrawKind::Button) top = &d;
    }
    if (top && top->kind == ModDrawKind::Button) under = top->button;
    if (p.pressed) {
        captured_ = top != nullptr;
        pressed_ = under;
    }
    const bool taken = captured_;
    if (p.released) {
        if (!under.empty() && under == pressed_) clicked_ = under;
        pressed_.clear();
    }
    if (!p.held) captured_ = false;
    return taken;
}

const std::string* ModUi::tooltip_update() {
    const bool had = tooltip_shown_;
    tooltip_shown_ = !tooltip_.empty();
    return had || tooltip_shown_ ? &tooltip_ : nullptr;
}

bool ModUi::take_click(const std::string& button) {
    if (clicked_.empty() || clicked_ != button) return false;
    clicked_.clear();
    return true;
}

}  // namespace restta::mods
