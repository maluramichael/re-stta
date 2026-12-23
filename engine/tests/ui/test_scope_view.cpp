// Tests for the picture of the sniper scope (ui/ingame/scope_view.h): colours, places and counts at 640 x 480.
#include "test.h"

#include "ui/canvas.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/scope_view.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::ui;
using namespace restta::ui::ingame;
using Scope = game::SniperSystem::Scope;

namespace {

constexpr float kWidth = 640.0f, kHeight = 480.0f;
constexpr ScopeTextures kTextures{1, 2, 3};

class Lines final : public TextRenderer {
public:
    mutable std::vector<std::string> drawn;
    int width(FontId, std::string_view text) const override { return static_cast<int>(text.size()); }
    int line_height(FontId) const override { return 10; }
    std::vector<std::string_view> wrap(FontId, std::string_view text, float) const override { return {text}; }
    float draw(Canvas&, std::string_view text, float, float, const TextStyle&) const override {
        drawn.emplace_back(text);
        return 0.0f;
    }
    float draw_block(Canvas&, std::string_view, const RectF&, const TextStyle&) const override { return 0.0f; }
};

std::vector<DrawCall> with_texture(const RecordingCanvas& canvas, TextureId id) {
    std::vector<DrawCall> out;
    for (const DrawCall& c : canvas.quads())
        if (c.texture == id) out.push_back(c);
    return out;
}

RecordingCanvas drawn(const Scope& scope, int rounds, Lines& text) {
    RecordingCanvas canvas;
    draw_scope(canvas, text, kTextures, {scope, {rounds, 12}, 0.0, kWidth, kHeight});
    return canvas;
}

}  // namespace

TEST("ui: sniper scope covers the screen with the mirrored frame, crosshair red or green, one cartridge per round") {
    Scope scope;
    scope.target = 42;
    scope.aim = {1.5f, 2.5f, 3.5f};
    Lines text;
    const RecordingCanvas idle = drawn(scope, 5, text);
    const auto frame = with_texture(idle, kTextures.frame);
    REQUIRE(frame.size() == 4);
    CHECK_NEAR(frame.front().dst.x0, 0.0f, 1e-4f);
    CHECK_NEAR(frame.back().dst.x1, kWidth, 1e-4f);
    CHECK_NEAR(frame.back().dst.y1, kHeight, 1e-4f);
    const auto sight = with_texture(idle, kTextures.sight);
    REQUIRE(sight.size() == 1);
    CHECK_EQ(sight.front().colour, 0xffff0000u);
    CHECK_NEAR(sight.front().dst.x0, 260.0f, 1e-3f);
    CHECK_NEAR(sight.front().dst.y1, 290.0f, 1e-3f);
    CHECK_EQ(with_texture(idle, kTextures.rounds).size(), size_t{5});
    REQUIRE(text.drawn.size() == 5);
    CHECK_EQ(text.drawn[0], std::string("3.5000"));
    CHECK_EQ(text.drawn[2], std::string("00000042"));
    const size_t without_box = idle.quads().size();
    scope.crosshair = game::SniperSystem::Crosshair::Enemy;
    scope.box = vec2{0.25f, 0.1f};
    const RecordingCanvas enemy = drawn(scope, 5, text);
    CHECK_EQ(with_texture(enemy, kTextures.sight).front().colour, 0xff00ff00u);
    CHECK_EQ(enemy.quads().size(), without_box + 4);
}

TEST("ui: sniper scope opens at once, no click on a target") {
    CHECK(special_aim(SpecialCommand::Snipe) == SpecialAim::None);
    CHECK(special_aim(SpecialCommand::Heal) == SpecialAim::Unit);
}
