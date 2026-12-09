// Zeichnung der Endsequenz (Kopf in end_view.h).
#include "ui/ingame/end_view.h"

#include "mission/scripts/endgame.h"

#include <algorithm>
#include <cmath>

namespace restta::ui::ingame {

namespace {

using mission::scripts::kEndgameFinalTextLine;

constexpr float kShadowOffset = 1.5f;

TextStyle list_style(Argb colour) {
    TextStyle st;
    st.font = FontId::Verdana20;
    st.colour = colour;
    st.align = TextAlign::Center;
    st.shadow = true;
    st.shadow_offset = kShadowOffset;
    return st;
}

void draw_credits(Canvas& canvas, const TextRenderer& text, const mission::EndView& v,
                  const std::function<std::string(int line)>& locale, float width, float height) {
    const std::span<const mission::scripts::EndgameCreditGroup> groups = mission::scripts::endgame_credit_groups();
    for (const mission::scripts::EndgameCreditRow& row :
         mission::scripts::endgame_credit_rows(v.group, v.line, v.scroll, height)) {
        if (row.line >= 0) continue;  // Namen: nur in der Exe (Kopf)
        const std::string title = locale ? locale(groups[static_cast<size_t>(row.group)].title_line) : std::string();
        if (!title.empty()) text.draw(canvas, title, width * 0.5f, row.y, list_style(kEndTitleColour));
    }
}

}  // namespace

uint8_t end_fade_alpha(float fade) {
    const float a = (1.0f - std::clamp(fade, 0.0f, 1.0f)) * 255.0f;
    return static_cast<uint8_t>(a);
}

void draw_end_view(Canvas& canvas, const TextRenderer& text, const mission::EndView& view,
                   const std::function<std::string(int line)>& locale, float width, float height) {
    canvas.set_layer(kEndLayerText);
    if (view.credits) draw_credits(canvas, text, view, locale, width, height);
    if (view.final_text && locale) {
        const std::string line = locale(kEndgameFinalTextLine);
        const auto alpha = static_cast<uint32_t>(std::clamp(view.text_alpha, 0.0f, 1.0f) * 255.0f);
        if (!line.empty() && alpha > 0)
            text.draw(canvas, line, width * 0.5f, height * 0.5f, list_style(kEndTextColour | (alpha << 24)));
    }
    const uint8_t black = end_fade_alpha(view.fade);
    if (black > 0) {
        canvas.set_layer(kEndLayerFade);
        canvas.quad(render::kNoTexture, RectF{0.0f, 0.0f, width, height}, RectF{}, static_cast<Argb>(black) << 24);
    }
}

}  // namespace restta::ui::ingame
