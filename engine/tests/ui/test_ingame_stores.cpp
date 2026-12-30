// The bar of the shield and cloak store in the UnitInfo panel of the HUD.
#include "ingame_hud_fixture.h"

#include <cmath>
#include <optional>
#include <string>
#include <utility>

namespace restta {
namespace {

using namespace test_hud;

// The invented HUD of the fixture with Box 1000 of UnitInfo, the place of the ammunition bar (as in hud.b2d).
struct StoreHud {
    assets::B2dDocument doc;
    ingame::Hud hud;
    StoreHud() {
        std::string b2d(kTestB2d);
        const std::string frame = "D=\"UnitInfo\" 155 156\r\n";
        b2d.insert(b2d.find(frame) + frame.size(), "B1=\"ammo\" -1 1000 42 47 40 6 0 0 0.0 0.0 0.0 0.0\r\n");
        auto d = assets::parse_b2d(b2d);
        REQUIRE(d.ok());
        doc = d.take();
        doc.path = "hud/hud.b2d";
        REQUIRE(hud.build({doc, nullptr}, test_textures(), 640, 480));
    }
    // The solid quad of this colour that starts right of the ammunition bar, after one update.
    std::optional<ui::RectF> bar(World& w, ui::Argb colour) {
        hud.update(w.list, w.status);
        ui::RecordingCanvas canvas;
        const RecordingText text;
        hud.draw(canvas, text);
        for (const ui::DrawCall& q : canvas.quads())
            if (q.texture == ui::kNoTexture && q.colour == colour && std::abs(q.dst.x0 - 83.0f) < 1e-4f &&
                std::abs(q.dst.y0 - 47.0f) < 1e-4f)
                return q.dst;
        return std::nullopt;
    }
};

}  // namespace

TEST("ui: ingame HUD store bar of the shield dome and the cloak: full, half, empty, none") {
    StoreHud s;
    World w;
    w.list.find(w.a)->type = 92;   // command suit
    w.list.find(w.b)->type = 124;  // MISt
    float share = 1.0f;
    s.hud.set_store_source([&](const units::Unit&) { return std::optional(share); });
    w.list.select(w.a);
    // Full orange, half, empty yellow: the colour of the original's dot over the suit, red 255, green 255 - 100 *
    // share.
    for (const auto& [left, colour] : {std::pair{1.0f, 0xffff9b00u}, {0.5f, 0xffffcd00u}, {0.0f, 0xffffff00u}}) {
        share = left;
        const auto ground = s.bar(w, ingame::kStoreGroundColour);
        REQUIRE(ground.has_value());
        CHECK_NEAR(ground->width(), 36.0, 1e-4);
        CHECK_NEAR(ground->height(), 6.0, 1e-4);
        const auto fill = s.bar(w, colour);
        CHECK_EQ(fill.has_value(), left > 0.0f);
        if (fill) CHECK_NEAR(fill->width(), 36.0 * left, 1e-4);
    }
    share = 0.5f;
    w.list.clear_selection();
    w.list.select(w.b);
    const auto cloak = s.bar(w, ingame::kCloakStoreColour);
    REQUIRE(cloak.has_value());
    CHECK_NEAR(cloak->width(), 18.0, 1e-4);
    // Without a store: no bar, no ground.
    s.hud.set_store_source([](const units::Unit&) { return std::optional<float>(); });
    CHECK(!s.bar(w, ingame::kStoreGroundColour));
    CHECK(!s.bar(w, ingame::kCloakStoreColour));
}

}  // namespace restta
