// Maßstab der Oberfläche im Einsatz (ui/ingame/ui_scale.h).
#include "ui/ingame/ui_scale.h"

#include "re/scale.h"

#include <algorithm>

namespace restta::ui::ingame {

HudScale hud_scale(int screen_w, int screen_h, bool integer_scale, float max_scale) {
    HudScale s;
    if (screen_w <= 0 || screen_h <= 0) return s;
    s.factor =
        std::max(1.0f, re::fit(screen_w, screen_h, kHudBaseWidth, kHudBaseHeight, integer_scale, max_scale).scale);
    s.width = static_cast<float>(screen_w) / s.factor;
    s.height = static_cast<float>(screen_h) / s.factor;
    return s;
}

}  // namespace restta::ui::ingame
