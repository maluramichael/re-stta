// Widget-Bäume für die Debug-Schnittstelle (ui/debug_ui.h).
#include "ui/debug_ui.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "ui/button.h"
#include "ui/editbox.h"
#include "ui/frame_widget.h"

#include <cmath>

namespace restta::ui {

namespace {

void collect(const Widget& w, const UiRoot& root, int depth, bool parent_visible, bool parent_enabled,
             std::vector<DebugNode>& out) {
    DebugNode n;
    n.widget = &w;
    n.depth = depth;
    n.type = debug_type_name(w);
    n.id = w.id;
    n.name = debug_widget_name(w);
    n.rect = w.screen_rect();
    n.visible = parent_visible && w.visible();
    n.enabled = parent_enabled && w.enabled;
    n.focus = root.focus() == &w;
    n.hover = root.hover() == &w;
    if (const auto* b = dynamic_cast<const Button*>(&w)) {
        switch (b->state()) {
            case ButtonState::Normal:
                n.state = "normal";
                break;
            case ButtonState::Hover:
                n.state = "hover";
                break;
            case ButtonState::Pressed:
                n.state = "pressed";
                break;
        }
    }
    if (const auto* e = dynamic_cast<const EditBox*>(&w)) n.label = e->text();
    const bool vis = n.visible, en = n.enabled;
    out.push_back(std::move(n));
    for (const auto& c : w.children()) collect(*c, root, depth + 1, vis, en, out);
}

// Punkt im Rechteck, an dem der Treffertest target liefert; false, wenn keiner.
bool find_point(const UiRoot& root, const Widget& target, const RectF& r, int& x, int& y) {
    const auto test = [&](float fx, float fy) {
        const int ix = static_cast<int>(std::floor(fx)), iy = static_cast<int>(std::floor(fy));
        // Genau dieses Widget, nicht ein Kind: ein Rahmen (Group) ist so nie anklickbar, auch wenn ein Knopf darin
        // getroffen würde.
        if (root.hit_test(static_cast<float>(ix), static_cast<float>(iy)) != &target) return false;
        x = ix;
        y = iy;
        return true;
    };
    if (test((r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f)) return true;
    constexpr int kGrid = 7;
    for (int j = 0; j < kGrid; ++j)
        for (int i = 0; i < kGrid; ++i)
            if (test(r.x0 + (static_cast<float>(i) + 0.5f) * r.width() / kGrid,
                     r.y0 + (static_cast<float>(j) + 0.5f) * r.height() / kGrid))
                return true;
    return false;
}

}  // namespace

std::string debug_type_name(const Widget& w) {
    if (dynamic_cast<const Button*>(&w)) return "Button";
    if (dynamic_cast<const EditBox*>(&w)) return "EditBox";
    if (dynamic_cast<const FrameWidget*>(&w)) return "FrameWidget";
    if (dynamic_cast<const Group*>(&w)) return "Group";
    return "Widget";
}

std::string debug_widget_name(const Widget& w) {
    if (const auto* b = dynamic_cast<const Button*>(&w)) return b->control_name;
    if (const auto* f = dynamic_cast<const FrameWidget*>(&w)) return f->frame_name;
    return {};
}

std::vector<DebugNode> debug_nodes(const UiRoot& root) {
    std::vector<DebugNode> out;
    for (const auto& c : root.widgets().children()) collect(*c, root, 0, root.widgets().visible(), true, out);
    return out;
}

ClickPoint resolve_click(std::span<const DebugLayer> layers, std::string_view target) {
    ClickPoint result;
    int want_id = 0;
    const bool by_id = debug::parse_int(target, want_id);
    std::string first_error;
    bool found = false;
    for (size_t li = 0; li < layers.size(); ++li) {
        const DebugLayer& layer = layers[li];
        if (!layer.root) continue;
        for (const DebugNode& n : debug_nodes(*layer.root)) {
            const bool match =
                by_id ? (n.id != -1 && n.id == want_id) : (!n.name.empty() && files::iequals(n.name, target));
            if (!match) continue;
            found = true;
            std::string why;
            int x = 0, y = 0;
            if (!n.visible)
                why = "unsichtbar";
            else if (!n.enabled)
                why = "inaktiv";
            else if (!layer.input)
                why = "liegt auf einer Ebene ohne Eingabe (" + layer.title + ")";
            else if (layer.closing)
                why = "Bildschirm schließt gerade (" + layer.title + ")";
            else if (!find_point(*layer.root, *n.widget, n.rect, x, y))
                why = "verdeckt oder nicht anklickbar";
            if (why.empty()) {
                result.ok = true;
                result.x = x;
                result.y = y;
                result.widget = n.widget;
                result.layer = li;
                return result;
            }
            if (first_error.empty()) {
                first_error =
                    n.type + " " + (n.name.empty() ? std::string("id=") + std::to_string(n.id) : n.name) + ": " + why;
            }
        }
    }
    result.error = found ? first_error : "\"" + std::string(target) + "\" nicht gefunden";
    return result;
}

}  // namespace restta::ui
