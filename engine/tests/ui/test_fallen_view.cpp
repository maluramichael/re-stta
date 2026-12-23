// Tests for the marks over the fallen (ui/ingame/fallen_view.h).
#include "test.h"

#include "assets/b2d.h"
#include "ui/canvas.h"
#include "ui/ingame/fallen_view.h"

#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::ui;
using namespace restta::ui::ingame;

namespace {

constexpr std::string_view kIcons = R"([Document]
User=Test
Company=
Comment=
[T0]
F="icons.ppm"
UId=0
[F0]
D="unit_icons" 176 66
B0="Medevac" 0 14 110 22 22 22 0 0 0.1 0.2 0.1 0.1
B1="Death" 0 15 132 22 22 22 0 0 0.3 0.2 0.1 0.1
B2="Dogtag" 0 16 154 22 22 22 0 0 0.5 0.2 0.1 0.1
)";

struct Written {
    std::string text;
    float x, y, scale;
};

// Ten points per letter.
class Letters final : public TextRenderer {
public:
    int width(FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 10; }
    int line_height(FontId) const override { return 10; }
    std::vector<std::string_view> wrap(FontId, std::string_view text, float) const override { return {text}; }
    // NOLINTNEXTLINE(readability-function-size): signature of the interface ui::TextRenderer
    float draw(Canvas&, std::string_view text, float x, float y, const TextStyle& style) const override {
        written.push_back({std::string(text), x, y, style.scale});
        return 0.0f;
    }
    float draw_block(Canvas&, std::string_view, const RectF&, const TextStyle&) const override { return 0.0f; }

    mutable std::vector<Written> written;
};

}  // namespace

TEST("ui: marks over the fallen: skull with the count, dog tags, boat") {
    const auto doc = assets::parse_b2d(kIcons);
    REQUIRE(doc.ok());
    const FallenIcons icons = load_fallen_icons(*doc, [](std::string_view) { return TextureId{7}; });
    RecordingCanvas canvas;
    const Letters text;
    draw_fallen(canvas, text, icons,
                {{{100.0f, 100.0f}, game::Fate::Waiting, 30.0},
                 {{200.0f, 100.0f}, game::Fate::Lost, 0.0},
                 {{300.0f, 100.0f}, game::Fate::Evacuated, 12.0}});
    REQUIRE(canvas.quads().size() == 3);
    CHECK_NEAR(canvas.quads()[0].uv.x0, 0.3f, 1e-5f);
    CHECK_NEAR(canvas.quads()[0].dst.x0, 89.0f, 1e-4f);
    CHECK_NEAR(canvas.quads()[0].dst.y0, 75.0f, 1e-4f);
    CHECK_NEAR(canvas.quads()[1].uv.x0, 0.5f, 1e-5f);
    CHECK_NEAR(canvas.quads()[2].uv.x0, 0.1f, 1e-5f);
    REQUIRE(text.written.size() == 1);  // only while the limit runs
    CHECK_EQ(text.written[0].text, std::string("10"));
    CHECK_NEAR(text.written[0].x, 80.0f, 1e-4f);
    CHECK_NEAR(text.written[0].y, 65.0f, 1e-4f);
}
