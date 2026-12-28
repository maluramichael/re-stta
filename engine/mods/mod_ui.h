// What Lua mods put on the picture, in the menus and in the HUD (ui.text, ui.bar, ui.panel, ui.image, ui.button,
// ui.tooltip, ui.preview, docs/modding.md), and the mouse on it. Immediate mode: every tick drops the draws of the tick
// before, a button answers true in the tick after it was clicked. Coordinates are logical pixels. Drawn by
// ui/mod_layer.h, the soldier previews by app/soldier_preview.h.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace restta::mods {

enum class ModDrawKind : uint8_t { Text, Bar, Panel, Image, Button, Tooltip, Preview };

struct ModDraw {
    ModDrawKind kind = ModDrawKind::Text;
    int x = 0, y = 0, w = 0, h = 0;
    float fraction = 0.0f;  // Bar: filled share 0..1
    std::string text;       // Text, Button label, Tooltip (cp1252); Image: game path
    std::string button;     // Button: "<mod>:<id>"
    int slot = -1;          // Preview: platoon slot 0..56

    bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

inline constexpr size_t kMaxModDraws = 256;
inline constexpr size_t kMaxModTextBytes = 200;

// Mouse of one tick as the mods' draws see it (left button only).
struct ModPointer {
    int x = 0, y = 0;
    bool pressed = false, released = false, held = false;
};

class ModUi {
public:
    void begin_tick() { draws_.clear(); }
    void add(ModDraw d);  // dropped beyond kMaxModDraws
    const std::vector<ModDraw>& draws() const { return draws_; }

    // Call once per tick before the handlers, on the draws of the tick before. True: the click belongs to a mod (it
    // started on a panel or button), what lies below must not see the mouse button.
    bool pointer(const ModPointer& p);
    // True once for a button clicked in this tick (pressed and released on it).
    bool take_click(const std::string& button);
    bool hovered(const ModDraw& d) const { return d.contains(x_, y_); }
    // The tooltip under the mouse (empty: clear it) when the mouse pointer has to change it, else nullptr, so that
    // the tooltips of the game stay as they are.
    const std::string* tooltip_update();

private:
    std::vector<ModDraw> draws_;
    std::string pressed_, clicked_, tooltip_;
    bool captured_ = false, tooltip_shown_ = false;
    int x_ = -1, y_ = -1;
};

}  // namespace restta::mods
