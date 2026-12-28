#include "ui/mod_layer.h"

namespace restta::ui {
namespace {

constexpr Argb kPanel = 0xd0101820u;
constexpr Argb kPreview = 0xff05080cu;
constexpr Argb kButton = 0xff2a3a4cu;
constexpr Argb kButtonHovered = 0xff47627fu;
constexpr Argb kEdge = 0xff7f9fbfu;

void frame(Canvas& canvas, const RectF& r, Argb fill) {
    canvas.quad(kNoTexture, r, {}, kEdge);
    canvas.quad(kNoTexture, {r.x0 + 1, r.y0 + 1, r.x1 - 1, r.y1 - 1}, {}, fill);
}

void bar(Canvas& canvas, const RectF& r, float fraction) {
    canvas.quad(kNoTexture, r, {}, 0xc0000000u);
    const auto red = static_cast<uint32_t>((1.0f - fraction) * 255.0f);
    const auto green = static_cast<uint32_t>(fraction * 255.0f);
    canvas.quad(kNoTexture, {r.x0, r.y0, r.x0 + r.width() * fraction, r.y1}, {},
                0xff000000u | (red << 16) | (green << 8));
}

}  // namespace

mods::ModPointer mod_pointer(const input::InputFrame& in) {
    const input::MouseFrame& m = in.mouse();
    return {m.x, m.y, (m.pressed & platform::MouseLeft) != 0, (m.released & platform::MouseLeft) != 0,
            (m.buttons & platform::MouseLeft) != 0};
}

input::InputFrame without_left_button(const input::InputFrame& in) {
    input::InputFrameData d = in.data();
    const auto others = static_cast<uint8_t>(~static_cast<unsigned>(platform::MouseLeft));
    d.mouse.buttons &= others;
    d.mouse.pressed &= others;
    d.mouse.released &= others;
    return input::InputFrame::from_data(d);
}

void draw_mod_ui(Canvas& canvas, const TextRenderer& text, const mods::ModUi& mods, const ModImages& images) {
    TextStyle style;
    style.font = FontId::TextBlocks;
    style.shadow = true;
    for (const mods::ModDraw& d : mods.draws()) {
        const RectF r = RectF::xywh(static_cast<float>(d.x), static_cast<float>(d.y), static_cast<float>(d.w),
                                    static_cast<float>(d.h));
        switch (d.kind) {
            case mods::ModDrawKind::Text:
                (void)text.draw(canvas, d.text, r.x0, r.y0, style);
                break;
            case mods::ModDrawKind::Bar:
                bar(canvas, r, d.fraction);
                break;
            case mods::ModDrawKind::Panel:
                frame(canvas, r, kPanel);
                break;
            case mods::ModDrawKind::Image:
                if (const TextureId id = images ? images(d.text) : kNoTexture; id != kNoTexture)
                    canvas.quad(id, r, {0, 0, 1, 1}, 0xffffffffu);
                break;
            case mods::ModDrawKind::Button: {
                frame(canvas, r, mods.hovered(d) ? kButtonHovered : kButton);
                const float x = r.x0 + (r.width() - static_cast<float>(text.width(style.font, d.text))) * 0.5f;
                const float y = r.y0 + (r.height() - static_cast<float>(text.line_height(style.font))) * 0.5f;
                (void)text.draw(canvas, d.text, x, y, style);
                break;
            }
            case mods::ModDrawKind::Preview:
                frame(canvas, r, kPreview);
                break;
            case mods::ModDrawKind::Tooltip:
                break;  // shown at the mouse pointer
        }
    }
}

}  // namespace restta::ui
