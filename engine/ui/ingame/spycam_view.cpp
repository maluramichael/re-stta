// Picture of the flying spy cam, see spycam_view.h.
#include "ui/ingame/spycam_view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::ui::ingame {

namespace {

constexpr int kLayer = 295;  // in front of the world, like the picture of the sniper scope

constexpr Argb kGreen = 0xff00ff00;
constexpr Argb kRed = 0xffff0000;
constexpr Argb kBarBack = 0x30e0e0e0;  // as in the original

constexpr float kBarAt = 0.89375f;          // 0x55c400, of H
constexpr float kBarHalfWidth = 0.38f;      // 0x55c3fc, of W
constexpr float kBarHalfHeight = 0.00625f;  // 0x55c3f8, of H
constexpr float kRingAt = 0.2f;             // from the left and from the bottom, of H
constexpr float kRingRadius = 0.1f;         // of H
constexpr float kBracketInset = 0.05f;      // of H
constexpr float kBracketArm = 0.1f;         // of H
constexpr float kCrossArm = 0.05f;          // of H, ASSUMPTION
constexpr float kTextAt = 0.7f;             // of W
constexpr float kTitleAt = 0.1f;            // of H
constexpr float kNumbersAt = 0.8f;          // of H
constexpr float kTextLine = 12.0f;

// Red with an empty battery, green with a full one.
Argb bar_colour(float share) {
    const auto green = static_cast<uint32_t>(255.0f * share);
    return 0xff000000 | ((255 - green) << 16) | (green << 8);
}

std::string numbers(float a, float b, float c) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%04.06f %04.06f %04.06f", static_cast<double>(a), static_cast<double>(b),
                  static_cast<double>(c));
    return buf;
}

}  // namespace

std::vector<std::string> spycam_lines(const game::SpyCamSystem::Camera& camera) {
    // The first numbers are the angles of the original: x = 90 degrees + pitch, y + x, z = heading - 90 degrees.
    const float x = kPi * 0.5f + camera.pitch;
    return {"Snooper", "MI Tactical Recon Unit 1.017.36", numbers(x, x, camera.yaw - kPi * 0.5f),
            numbers(camera.position.x, camera.position.y, camera.position.z)};
}

void draw_spycam(Canvas& canvas, const TextRenderer& text, TextureId ring, const SpyCamPicture& picture) {
    const float w = picture.width, h = picture.height;
    const float line = std::max(1.0f, h / 480.0f);
    const auto fill = [&](float x0, float y0, float x1, float y1, Argb colour) {
        canvas.quad(kNoTexture, {std::min(x0, x1), std::min(y0, y1), std::max(x0, x1), std::max(y0, y1)}, {}, colour);
    };
    canvas.set_layer(kLayer);

    const float left = w * (0.5f - kBarHalfWidth), right = w * (0.5f + kBarHalfWidth);
    const float top = h * (kBarAt - kBarHalfHeight), bottom = h * (kBarAt + kBarHalfHeight);
    const float share =
        picture.capacity > 0.0f ? std::clamp(picture.camera.battery / picture.capacity, 0.0f, 1.0f) : 0.0f;
    fill(left, top, right, bottom, kBarBack);
    fill(left, top, left + (right - left) * share, bottom, bar_colour(share));

    // A ring around the upright axis narrows with the heading, one around the level axis flattens with the pitch.
    const float cx = h * kRingAt, cy = h - h * kRingAt, r = h * kRingRadius;
    const auto ring_at = [&](float half_w, float half_h, Argb colour) {
        canvas.quad(ring, {cx - half_w, cy - half_h, cx + half_w, cy + half_h}, {0.0f, 0.0f, 1.0f, 1.0f}, colour);
    };
    ring_at(std::abs(std::sin(picture.camera.yaw)) * r, r, kGreen);
    ring_at(r, std::abs(std::sin(picture.camera.pitch)) * r, kRed);

    const float in = h * kBracketInset, arm = h * kBracketArm;
    for (const float sx : {1.0f, -1.0f})
        for (const float sy : {1.0f, -1.0f}) {
            const float x = sx > 0.0f ? in : w - in, y = sy > 0.0f ? in : h - in;
            fill(x, y, x + sx * arm, y + sy * line, kGreen);
            fill(x, y, x + sx * line, y + sy * arm, kGreen);
        }
    const float cross = h * kCrossArm;
    fill(w * 0.5f - cross, h * 0.5f, w * 0.5f + cross, h * 0.5f + line, kGreen);
    fill(w * 0.5f, h * 0.5f - cross, w * 0.5f + line, h * 0.5f + cross, kGreen);

    TextStyle style;
    style.font = FontId::TextBlocks;
    style.colour = kGreen;
    const std::vector<std::string> lines = spycam_lines(picture.camera);
    const float x = w * kTextAt + 1.0f;
    for (size_t i = 0; i < lines.size(); ++i) {
        const float first = i < 2 ? kTitleAt : kNumbersAt;
        text.draw(canvas, lines[i], x, h * first + 1.0f + static_cast<float>(i % 2) * kTextLine, style);
    }
}

}  // namespace restta::ui::ingame
