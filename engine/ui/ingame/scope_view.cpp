// Picture of the sniper scope, see scope_view.h.
#include "ui/ingame/scope_view.h"

#include <cmath>
#include <cstdio>

namespace restta::ui::ingame {

namespace {

// In front of the world, behind the compass of the HUD (Hud::kLayerFrames).
constexpr int kLayerLines = 285;  // ticks and box vanish behind the black frame, as the video of C2M7 shows
constexpr int kLayerFrame = 290;
constexpr int kLayerPicture = 295;

constexpr Argb kRoundColour = render::argb(255, 255, 255, 255);
constexpr Argb kBlack = 0xff000000;
constexpr Argb kSightIdle = 0xffff0000;
constexpr Argb kSightEnemy = 0xff00ff00;
constexpr Argb kTickColour = 0xff60ff60;
constexpr Argb kBoxColour = 0xff00ff00;

constexpr float kSightHalfWidth = 60.0f / 640.0f;
constexpr float kSightHalfHeight = 50.0f / 480.0f;
constexpr float kBarInset = 0.1f;
constexpr float kBarHeight = 0.005f;
constexpr int kTicks = 9;
constexpr float kTickGap = 0.08f;
constexpr float kTickHalfHeight = 0.025f;
constexpr float kNumbersAt = 0.15f;
constexpr float kNumberLine = 12.0f;
constexpr float kZoomShown = 217.3214f;  // the number beside the zoom
constexpr float kRoundsWidth = 0.25f;    // of W, shared by the clip and three gaps
constexpr int kRoundGaps = 3;
constexpr float kRoundY = 0.95f;
constexpr float kRoundHalfWidth = 0.025f;
constexpr float kRoundHalfHeight = 0.0333f;
constexpr RectF kRoundUv{0.75f, 0.0f, 1.0f, 0.25f};

// Pulse of the bars: the red and blue channel run between 0x20 and 0xe0 with 160 steps per second.
constexpr float kPulseLow = 32.0f;
constexpr float kPulseHigh = 224.0f;
constexpr double kPulsePerSecond = 160.0;

Argb bar_colour(float share) {
    const auto side = static_cast<uint32_t>(kPulseLow + (kPulseHigh - kPulseLow) * share);
    const auto green = static_cast<uint32_t>(kPulseHigh + (255.0f - kPulseHigh) * share);
    return kBlack | (side << 16) | (green << 8) | side;
}

float pulse(double seconds) {
    const double way = seconds * kPulsePerSecond / static_cast<double>(kPulseHigh - kPulseLow);
    const double at = std::fmod(way, 2.0);
    return static_cast<float>(at < 1.0 ? at : 2.0 - at);
}

struct Painter {
    Canvas& canvas;
    float w, h;

    void fill(const RectF& r, Argb colour) const { canvas.quad(kNoTexture, r, {}, colour); }

    void sight(TextureId texture, Argb colour) const {
        const float half_w = kSightHalfWidth * w, half_h = kSightHalfHeight * h;
        canvas.quad(texture, {w * 0.5f - half_w, h * 0.5f - half_h, w * 0.5f + half_w, h * 0.5f + half_h},
                    {0.0f, 0.0f, 1.0f, 1.0f}, colour);
    }

    // Texture corner (1, 1) lies in the middle of the screen.
    void frame(TextureId texture) const {
        const float x = w * 0.5f, y = h * 0.5f;
        canvas.quad(texture, {0.0f, 0.0f, x, y}, {0.0f, 0.0f, 1.0f, 1.0f}, kBlack);
        canvas.quad(texture, {x, 0.0f, w, y}, {1.0f, 0.0f, 0.0f, 1.0f}, kBlack);
        canvas.quad(texture, {0.0f, y, x, h}, {0.0f, 1.0f, 1.0f, 0.0f}, kBlack);
        canvas.quad(texture, {x, y, w, h}, {1.0f, 1.0f, 0.0f, 0.0f}, kBlack);
    }

    // down: 1 grows downwards, -1 upwards.
    void bar(float y, float down, float share) const {
        const float half = kBarHeight * h * 0.5f * down;
        const float x0 = kBarInset * w, x1 = (1.0f - kBarInset) * w;
        const auto strip = [&](float a, float b, Argb colour) {
            fill({x0, std::fmin(a, b), x1, std::fmax(a, b)}, colour);
        };
        strip(y, y + half, bar_colour(share));
        strip(y + half, y + half * 2.0f, bar_colour(1.0f - share));
    }

    void ticks(float y) const {
        const float x0 = kBarInset * w;
        for (int k = 0; k < kTicks; ++k) {
            const float x = x0 + static_cast<float>(k) * kTickGap * w;
            fill({x, y - kTickHalfHeight * h, x + 1.0f, y + kTickHalfHeight * h}, kTickColour);
        }
    }

    void rounds(TextureId texture, const game::SniperRifle::Clip& clip) const {
        const float step = kRoundsWidth * w / static_cast<float>(clip.size + kRoundGaps);
        for (int i = 0; i < clip.rounds; ++i) {
            const float x = (1.0f - kRoundsWidth) * w + static_cast<float>(i + 2) * step;
            canvas.quad(texture,
                        {x - kRoundHalfWidth * w, kRoundY * h - kRoundHalfHeight * h, x + kRoundHalfWidth * w,
                         kRoundY * h + kRoundHalfHeight * h},
                        kRoundUv, kRoundColour);
        }
    }

    void box(const vec2& inset) const {
        const RectF r{inset.x * w, inset.y * w, (1.0f - inset.x) * w, h - inset.y * w};
        fill({r.x0, r.y0, r.x1, r.y0 + 1.0f}, kBoxColour);
        fill({r.x0, r.y1 - 1.0f, r.x1, r.y1}, kBoxColour);
        fill({r.x0, r.y0, r.x0 + 1.0f, r.y1}, kBoxColour);
        fill({r.x1 - 1.0f, r.y0, r.x1, r.y1}, kBoxColour);
    }
};

std::string number(const char* format, float value) {
    char buf[48];
    std::snprintf(buf, sizeof buf, format, static_cast<double>(value));
    return buf;
}

}  // namespace

ScopeTextures load_scope_textures(const TextureLookup& lookup) {
    return {lookup("sprites/effects/sight.ppm"), lookup("sprites/effects/sniper_frame.ppm"),
            lookup("sprites/effects/muzzlf03.ppm")};
}

std::vector<std::string> scope_numbers(const game::SniperSystem::Scope& scope) {
    constexpr const char* kFormat = "%04.04f";
    char target[16];
    std::snprintf(target, sizeof target, "%08u", scope.target);
    return {number(kFormat, scope.aim.z), number(kFormat, scope.aim.x), target,
            number(kFormat, scope.zoom * kZoomShown), number(kFormat, scope.aim.y)};
}

void draw_scope(Canvas& canvas, const TextRenderer& text, const ScopeTextures& textures, const ScopePicture& picture) {
    const Painter p{canvas, picture.width, picture.height};
    canvas.set_layer(kLayerLines);
    p.ticks(kBarInset * p.h);
    p.ticks((1.0f - kBarInset) * p.h);
    if (picture.scope.box) p.box(*picture.scope.box);
    canvas.set_layer(kLayerFrame);
    p.frame(textures.frame);
    canvas.set_layer(kLayerPicture);
    const bool enemy = picture.scope.crosshair == game::SniperSystem::Crosshair::Enemy;
    p.sight(textures.sight, enemy ? kSightEnemy : kSightIdle);
    const float share = pulse(picture.seconds);
    p.bar(kBarInset * p.h, 1.0f, share);
    p.bar((1.0f - kBarInset) * p.h, -1.0f, share);
    TextStyle style;
    style.font = FontId::TextBlocks;
    style.colour = kTickColour;
    float y = kNumbersAt * p.h + 1.0f;
    for (const std::string& line : scope_numbers(picture.scope)) {
        text.draw(canvas, line, kNumbersAt * p.w + 1.0f, y, style);
        y += kNumberLine;
    }
    p.rounds(textures.rounds, picture.clip);
}

}  // namespace restta::ui::ingame
