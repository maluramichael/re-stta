// Widget-Bäume für die Debug-Schnittstelle (ui/debug_ui.h).
#include "ui/debug_ui.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "ui/button.h"
#include "ui/editbox.h"
#include "ui/frame_widget.h"

#include <cmath>
#include <optional>

namespace restta::ui {

namespace {

// Was ein Knoten von seinen Eltern erbt: Tiefe, Sichtbarkeit und Aktivität.
struct Inherited {
    int depth = 0;
    bool visible = true;
    bool enabled = true;
};

const char* button_state_name(ButtonState state) {
    switch (state) {
        case ButtonState::Normal:
            return "normal";
        case ButtonState::Hover:
            return "hover";
        case ButtonState::Pressed:
            return "pressed";
    }
    return "";
}

void collect(const Widget& w, const UiRoot& root, const Inherited& parent, std::vector<DebugNode>& out) {
    DebugNode n;
    n.widget = &w;
    n.depth = parent.depth;
    n.type = debug_type_name(w);
    n.id = w.id;
    n.name = debug_widget_name(w);
    n.rect = w.screen_rect();
    n.visible = parent.visible && w.visible();
    n.enabled = parent.enabled && w.enabled;
    n.focus = root.focus() == &w;
    n.hover = root.hover() == &w;
    if (const auto* b = dynamic_cast<const Button*>(&w)) n.state = button_state_name(b->state());
    if (const auto* e = dynamic_cast<const EditBox*>(&w)) n.label = e->text();
    const Inherited child{parent.depth + 1, n.visible, n.enabled};
    out.push_back(std::move(n));
    for (const auto& c : w.children()) collect(*c, root, child, out);
}

// Ganzzahliger Punkt (logische Pixel) für einen Klick.
struct GridPoint {
    int x = 0, y = 0;
};

// (fx, fy) abgerundet, wenn der Treffertest dort target liefert.
std::optional<GridPoint> hit_point(const UiRoot& root, const Widget& target, float fx, float fy) {
    const int ix = static_cast<int>(std::floor(fx)), iy = static_cast<int>(std::floor(fy));
    // Genau dieses Widget, nicht ein Kind: ein Rahmen (Group) ist so nie anklickbar, auch wenn ein Knopf darin
    // getroffen würde.
    if (root.hit_test(static_cast<float>(ix), static_cast<float>(iy)) != &target) return std::nullopt;
    return GridPoint{ix, iy};
}

// Punkt im Rechteck, an dem der Treffertest target liefert; nullopt, wenn keiner.
std::optional<GridPoint> find_point(const UiRoot& root, const Widget& target, const RectF& r) {
    if (const auto p = hit_point(root, target, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f)) return p;
    constexpr int kGrid = 7;
    for (int j = 0; j < kGrid; ++j) {
        for (int i = 0; i < kGrid; ++i) {
            const auto p = hit_point(root, target, r.x0 + (static_cast<float>(i) + 0.5f) * r.width() / kGrid,
                                     r.y0 + (static_cast<float>(j) + 0.5f) * r.height() / kGrid);
            if (p) return p;
        }
    }
    return std::nullopt;
}

bool node_matches(const DebugNode& n, std::string_view target, bool by_id, int want_id) {
    return by_id ? (n.id != -1 && n.id == want_id) : (!n.name.empty() && files::iequals(n.name, target));
}

// Warum n auf layer nicht klickbar ist; leer, wenn doch, dann steht der Klickpunkt in at.
std::string click_blocker(const DebugLayer& layer, const DebugNode& n, GridPoint& at) {
    if (!n.visible) return "unsichtbar";
    if (!n.enabled) return "inaktiv";
    if (!layer.input) return "liegt auf einer Ebene ohne Eingabe (" + layer.title + ")";
    if (layer.closing) return "Bildschirm schließt gerade (" + layer.title + ")";
    const std::optional<GridPoint> p = find_point(*layer.root, *n.widget, n.rect);
    if (!p) return "verdeckt oder nicht anklickbar";
    at = *p;
    return {};
}

std::string blocked_message(const DebugNode& n, const std::string& why) {
    return n.type + " " + (n.name.empty() ? std::string("id=") + std::to_string(n.id) : n.name) + ": " + why;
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
    if (const auto* b = dynamic_cast<const Button*>(&w)) return b->control_name();
    if (const auto* f = dynamic_cast<const FrameWidget*>(&w)) return f->frame_name();
    return {};
}

std::vector<DebugNode> debug_nodes(const UiRoot& root) {
    std::vector<DebugNode> out;
    for (const auto& c : root.widgets().children())
        collect(*c, root, Inherited{0, root.widgets().visible(), true}, out);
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
            if (!node_matches(n, target, by_id, want_id)) continue;
            found = true;
            GridPoint at;
            const std::string why = click_blocker(layer, n, at);
            if (why.empty()) {
                result.ok = true;
                result.x = at.x;
                result.y = at.y;
                result.widget = n.widget;
                result.layer = li;
                return result;
            }
            if (first_error.empty()) first_error = blocked_message(n, why);
        }
    }
    result.error = found ? first_error : "\"" + std::string(target) + "\" nicht gefunden";
    return result;
}

}  // namespace restta::ui
