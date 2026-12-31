// Tests für ui/ingame/ui_scale.h und den Maßstab des HUD (Paket w10-hud): Faktor und Verankerung bei 640x480,
// 1280x720, 1600x900 und 2560x1440, Maus auf derselben Abbildung (Knöpfe, over_hud, Gesten), Zeichnen in der
// HUD-Fläche (Sprechkopf, Kinobalken, Zielzeile, Auswahlrahmen).
#include "test.h"

#include "assets/b2d.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "input/input_frame.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/ingame/gestures.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"
#include "ui/ingame/ui_scale.h"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;

constexpr bool kIntegerScale = true;  // Maßstab nur in ganzen Stufen
constexpr bool kFreeScale = false;    // beliebiger Maßstab

constexpr std::string_view kHudB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\n"
    "B0=\"bg\" 1 0 32 0 185 138 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\n"
    "B0=\"bg\" 1 0 0 76 89 256 0 0 0.0 0.0 0.5 1.0\r\n"
    "PB0=\"command_1\" \"my_button\" 0 12 80 32 32\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\n"
    "B0=\"bg\" 1 0 5 12 150 144 0 0 0.0 0.0 0.5 0.5\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\n"
    "B0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n";

constexpr std::string_view kHeadB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\"..\\Hud\\a.ppm\"\r\nUId=2\r\n"
    "[F0]\r\nD=\"TalkingHeadPanel\" 264 78\r\n"
    "B0=\"panel\" 2 0 0 0 264 78 0 0 0.0 0.0 0.5 0.3\r\n";

class TextAt final : public ui::TextRenderer {
public:
    struct Drawn {
        std::string text;
        float x, y;
    };
    mutable std::vector<Drawn> drawn;
    int width(ui::FontId, std::string_view t) const override { return static_cast<int>(t.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view t, float) const override { return {t}; }
    // Ein Quad je Text: zeigt, wohin ein Zeichenaufruf der HUD-Fläche auf dem Schirm geht.
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle ui::TextRenderer
    float draw(ui::Canvas& c, std::string_view t, float x, float y, const ui::TextStyle&) const override {
        drawn.push_back({std::string(t), x, y});
        c.quad(kTextTexture, ui::RectF::xywh(x, y, 6, 10), ui::RectF{}, 0xffffffffu);
        return 6;
    }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
    static constexpr ui::TextureId kTextTexture = 99;
};

constexpr ui::TextureId kTex = 7;

ui::TextureLookup textures() {
    return [](std::string_view) { return kTex; };
}

struct Built {
    assets::B2dDocument doc, head;
    ingame::Hud hud;
    units::UnitList list;
    game::EventQueue events;
    mission::DirectCommandSink sink{list, &events};
    mission::MissionStatus status;
    units::UnitId a = 0;

    Built(int w, int h) {
        auto d = assets::parse_b2d(kHudB2d);
        REQUIRE(d.ok());
        doc = d.take();
        doc.path = "hud/hud.b2d";
        auto t = assets::parse_b2d(kHeadB2d);
        REQUIRE(t.ok());
        head = t.take();
        head.path = "Common/TalkingHead.b2d";
        REQUIRE(hud.build({doc, &head}, textures(), w, h));
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = 36;
        a = list.add(u);
        hud.update(list, status);
    }
};

// Linke Taste an einem Punkt in logischen Pixeln: drücken, im nächsten Tick loslassen.
struct Mouse {
    input::InputSampler sampler;
    int x = 0, y = 0;
    explicit Mouse(int w, int h) { sampler.set_cursor_area(input::Rect{0, 0, w, h}), sampler.set_view(w, h); }
    void move(int nx, int ny) {
        x = nx;
        y = ny;
        platform::Event e;
        e.type = platform::EventType::MouseMove;
        e.x = nx;
        e.y = ny;
        sampler.on_event(e);
    }
    void button(bool down) {
        platform::Event e;
        e.type = down ? platform::EventType::MouseDown : platform::EventType::MouseUp;
        e.button = platform::MouseLeft;
        e.x = x;
        e.y = y;
        sampler.on_event(e);
    }
    input::InputFrame frame() { return sampler.end_tick(1.0 / 30.0); }
};

struct NoPicker final : ingame::WorldPicker {
    units::UnitId unit_at(int, int) const override { return units::kNoUnit; }
    std::vector<units::UnitId> units_in_rect(const ui::RectF&) const override { return {}; }
    std::optional<vec3> ground_at(int x, int y) const override {
        return vec3{static_cast<float>(x), static_cast<float>(y), 0.0f};
    }
};

struct Size {
    int w, h;
    float factor;
};

}  // namespace

TEST("ui: ingame HUD Maßstab: re::fit gegen 1024x768, nie unter 1, nichts abgeschnitten") {
    for (const Size s : {Size{640, 480, 1.0f}, Size{800, 600, 1.0f}, Size{1024, 768, 1.0f}, Size{1280, 720, 1.0f},
                         Size{1600, 900, 1.0f}, Size{1920, 1080, 1.40625f}, Size{2560, 1440, 2.0f},
                         Size{3840, 2160, 3.0f}, Size{320, 240, 1.0f}}) {
        const ingame::HudScale f = ingame::hud_scale(s.w, s.h);
        CHECK_NEAR(f.factor, s.factor, 1e-5);
        CHECK_NEAR(f.width * f.factor, s.w, 1e-2);
        CHECK_NEAR(f.height * f.factor, s.h, 1e-2);
    }
    CHECK_NEAR(ingame::hud_scale(2560, 1440, kFreeScale).factor, 1.875f, 1e-5);
    CHECK_NEAR(ingame::hud_scale(3840, 2160, kIntegerScale, 2.0f).factor, 2.0f, 1e-5);
    CHECK_NEAR(ingame::hud_scale(0, 0).factor, 1.0f, 1e-6);
}

TEST("report_wide_screen: 3440x1440 and 5120x1440 scale and map both screen edges") {
    for (const Size s : {Size{3440, 1440, 2.0f}, Size{5120, 1440, 2.0f}}) {
        const ingame::HudScale scale = ingame::hud_scale(s.w, s.h);
        CHECK_NEAR(scale.factor, s.factor, 1e-6);
        CHECK_NEAR(scale.width * scale.factor, static_cast<float>(s.w), 1e-2);
        CHECK_NEAR(scale.height * scale.factor, static_cast<float>(s.h), 1e-2);
        const ui::RectF right_bottom =
            scale.to_screen(ui::RectF{scale.width - 1, scale.height - 1, scale.width, scale.height});
        const ui::RectF logical = scale.to_hud(right_bottom);
        CHECK_NEAR(right_bottom.x1, static_cast<float>(s.w), 1e-3);
        CHECK_NEAR(right_bottom.y1, static_cast<float>(s.h), 1e-3);
        CHECK_NEAR(logical.x1, scale.width, 1e-3);
        CHECK_NEAR(logical.y1, scale.height, 1e-3);
    }
}

TEST("ui: ingame HUD Tafeln, Knöpfe und Treffer bei vier Auflösungen an den Rändern") {
    for (const Size s : {Size{640, 480, 1.0f}, Size{1280, 720, 1.0f}, Size{1600, 900, 1.0f}, Size{2560, 1440, 2.0f}}) {
        Built b(s.w, s.h);
        const float f = s.factor, w = static_cast<float>(s.w), h = static_cast<float>(s.h);
        CHECK_NEAR(b.hud.scale().factor, f, 1e-6);
        // slot_1 liegt bei (54, 12) in StrikeTeam 321 x 138 rechts unten, command_1 bei (12, 80) in Command 89 x 332.
        const ui::RectF slot = b.hud.button(ingame::kSlotButtonFirst)->screen_rect();
        CHECK_NEAR(slot.x0, w - (321.0f - 54.0f) * f, 1e-3);
        CHECK_NEAR(slot.y0, h - (138.0f - 12.0f) * f, 1e-3);
        CHECK_NEAR(slot.width(), 32.0f * f, 1e-3);
        const ui::RectF command = b.hud.button(ingame::kCommandButtonFirst)->screen_rect();
        CHECK_NEAR(command.x0, 12.0f * f, 1e-3);
        CHECK_NEAR(command.y0, h - (332.0f - 80.0f) * f, 1e-3);

        // over_hud rechnet in logischen Pixeln: Tafel ja, Bildmitte nein.
        CHECK(b.hud.over_hud(static_cast<int>(slot.x0) + 1, static_cast<int>(slot.y0) + 1));
        CHECK(b.hud.over_hud(s.w - 1, s.h - 1));
        CHECK(!b.hud.over_hud(s.w / 2, s.h / 2));

        // Klick in die Mitte des Platzknopfs wählt die Einheit.
        Mouse m(s.w, s.h);
        m.move(static_cast<int>((slot.x0 + slot.x1) / 2), static_cast<int>((slot.y0 + slot.y1) / 2));
        m.button(true);
        ingame::HudContext ctx{b.list, b.sink, b.events};
        b.hud.tick_input(m.frame(), ctx);
        m.button(false);
        b.hud.tick_input(m.frame(), ctx);
        CHECK(b.list.find(b.a)->selected());
        const std::string line = f == 2.0f ? "massstab: 2.000 hud 1280x720 ganzzahlig ja" : "massstab: 1.000 hud ";
        const auto lines = b.hud.debug_lines();
        CHECK(std::any_of(lines.begin(), lines.end(),
                          [&](const std::string& l) { return l.find(line) != std::string::npos; }));
    }
}

TEST("ui: ingame HUD zeichnet bei 2560x1440 alles doppelt so groß: Leiste, Sprechkopf, Kinobalken, Zielzeile") {
    Built b(2560, 1440);
    b.hud.set_locale([](int) { return std::string("Ziel"); });
    b.status.objective_line = 611;
    b.hud.set_talking_head_source([] { return std::optional(ingame::Hud::TalkingHeadView{3, -1, 1.0f}); });
    b.hud.set_letterbox(true);
    for (int i = 0; i < 40; ++i) b.hud.update(b.list, b.status);
    b.hud.set_letterbox(false);  // the view is free again: the HUD is back while the bars still stand
    TextAt text;
    ui::RecordingCanvas canvas;
    b.hud.draw(canvas, text);
    const auto quads = canvas.quads();
    const auto has = [&](const ui::RectF& r) {
        return std::any_of(quads.begin(), quads.end(), [&](const ui::DrawCall& q) { return q.dst == r; });
    };
    // Kinobalken oben und unten, 2 · 64 hoch über die ganze Breite.
    CHECK(has(ui::RectF{0, 0, 2560, 128}));
    CHECK(has(ui::RectF{0, 1440 - 128, 2560, 1440}));
    // Sprechkopf rechtsbündig unter dem Balken.
    CHECK(has(ui::RectF::xywh(2560 - 528, 128, 528, 156)));
    // Hintergrund der Leiste (Box 32,0 185x138 in StrikeTeam).
    CHECK(has(ui::RectF::xywh(2560 - (321 - 32) * 2, 1440 - 276, 370, 276)));
    // Platzknopf.
    CHECK(has(ui::RectF::xywh(2560 - (321 - 54) * 2, 1440 - (138 - 12) * 2, 64, 64)));
    // Zielzeile bei (1, 1) der HUD-Fläche, ihr Zeichen also bei (2, 2) und doppelt so groß.
    REQUIRE(text.drawn.size() == 1);
    CHECK_NEAR(text.drawn[0].x, 1.0, 1e-6);
    CHECK(has(ui::RectF::xywh(2, 2, 12, 20)));
}

TEST("ui: ingame Gesten bei 2560x1440: Klickschwelle und Rahmenstrich wachsen mit, Zeiger bleibt in Pixeln") {
    Built b(2560, 1440);
    NoPicker picker;
    ingame::MissionGestures g(picker);
    g.set_hud(&b.hud);
    b.list.select(b.a);

    // 6 x 6 Pixel sind 9 HUD-Punkte: noch ein Klick (kein Rahmen).
    Mouse m(2560, 1440);
    m.move(1000, 600);
    m.button(true);
    g.tick(m.frame(), b.list, b.sink, b.events);
    m.move(1006, 606);
    g.tick(m.frame(), b.list, b.sink, b.events);
    CHECK(!g.drag_rect().has_value());
    m.button(false);
    g.tick(m.frame(), b.list, b.sink, b.events);
    CHECK_EQ(g.last(), std::string("linksklick bewegen"));
    // Das Ziel ist der Punkt in logischen Pixeln (die Welt liegt in voller Auflösung).
    CHECK_NEAR(b.list.find(b.a)->order.point.x, 1006.0, 1e-3);

    // 10 x 10 Pixel (25 HUD-Punkte): Rahmen, zwei Pixel breit.
    m.move(1200, 700);
    m.button(true);
    g.tick(m.frame(), b.list, b.sink, b.events);
    m.move(1210, 710);
    g.tick(m.frame(), b.list, b.sink, b.events);
    REQUIRE(g.drag_rect().has_value());
    ui::RecordingCanvas canvas;
    g.draw(canvas);
    const auto quads = canvas.quads();
    REQUIRE(quads.size() == 4);
    CHECK_EQ(quads[0].dst, (ui::RectF{1200, 700, 1210, 702}));
    CHECK_EQ(quads[3].dst, (ui::RectF{1208, 700, 1210, 710}));
}

TEST("ui: ingame HUD MaxScale und IntegerScale der Anzeige setzen den Maßstab neu") {
    Built b(2560, 1440);
    CHECK_NEAR(b.hud.scale().factor, 2.0, 1e-6);
    b.hud.set_scale_options(kFreeScale, 0.0f);
    CHECK_NEAR(b.hud.scale().factor, 1.875, 1e-5);
    const ui::RectF slot = b.hud.button(ingame::kSlotButtonFirst)->screen_rect();
    CHECK_NEAR(slot.width(), 60.0, 1e-3);
    CHECK_NEAR(slot.x0, 2560.0 - 267.0 * 1.875, 1e-2);
    b.hud.set_scale_options(kIntegerScale, 1.0f);
    CHECK_NEAR(b.hud.scale().factor, 1.0, 1e-6);
    CHECK_NEAR(b.hud.button(ingame::kSlotButtonFirst)->screen_rect().width(), 32.0, 1e-4);
}

}  // namespace restta
