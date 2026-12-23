// Marks over the fallen, see fallen_view.h.
#include "ui/ingame/fallen_view.h"

#include <string>

namespace restta::ui::ingame {

namespace {

constexpr int kLayer = 280;  // over the world, under every panel (Hud::kLayerFrames)
constexpr float kIconLeft = 11.0f;
constexpr float kIconUp = 25.0f;
constexpr float kNumberUp = 35.0f;
constexpr int kSecondsPerStep = 3;
constexpr float kNumberScale = 2.0f;
constexpr Argb kNumberColour = render::kPureBlue;

// Box of a fate in the frame "unit_icons".
constexpr int box_of(game::Fate fate) {
    switch (fate) {
        case game::Fate::Evacuated:
            return 14;
        case game::Fate::Lost:
            return 16;
        case game::Fate::Waiting:
            break;
    }
    return 15;
}

}  // namespace

FallenIcons load_fallen_icons(const assets::B2dDocument& doc, const TextureLookup& textures) {
    FallenIcons out;
    const assets::B2dFrame* frame = doc.find_frame("unit_icons");
    if (!frame) return out;
    for (const game::Fate fate : {game::Fate::Waiting, game::Fate::Evacuated, game::Fate::Lost})
        for (const assets::B2dBitmap& b : frame->bitmaps) {
            const assets::B2dTexture* t = b.id == box_of(fate) ? doc.find_texture(b.texture_uid) : nullptr;
            if (!t) continue;
            out[static_cast<size_t>(fate)] = {textures(doc.texture_path(*t)),
                                              {b.u, b.v, b.u + b.du, b.v + b.dv},
                                              static_cast<float>(b.w),
                                              static_cast<float>(b.h)};
        }
    return out;
}

void draw_fallen(Canvas& canvas, const TextRenderer& text, const FallenIcons& icons,
                 const std::vector<FallenMark>& marks) {
    canvas.set_layer(kLayer);
    for (const FallenMark& m : marks) {
        if (m.fate == game::Fate::Waiting) {
            TextStyle style;
            style.font = FontId::TextBlocks;
            style.colour = kNumberColour;
            style.scale = kNumberScale;
            const std::string number = std::to_string(static_cast<int>(m.left) / kSecondsPerStep);
            const float half = static_cast<float>(text.width(style.font, number)) * kNumberScale * 0.5f;
            text.draw(canvas, number, m.at.x - half, m.at.y - kNumberUp, style);
        }
        const FallenIcon& icon = icons[static_cast<size_t>(m.fate)];
        if (icon.texture != kNoTexture)
            canvas.quad(icon.texture, RectF::xywh(m.at.x - kIconLeft, m.at.y - kIconUp, icon.width, icon.height),
                        icon.uv, 0xffffffff);
    }
}

}  // namespace restta::ui::ingame
