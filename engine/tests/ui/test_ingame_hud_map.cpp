// Ingame HUD tests of the tactical map: views and buttons, orders and waypoints on the big map, drawing.
#include "test.h"

#include "exe_image.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "ingame_hud_fixture.h"
#include "input/bindings.h"
#include "input/camera_control.h"
#include "input/input_frame.h"
#include "input_feed.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/debug_ui.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;
using namespace test_hud;

// Invented frames of the tactical map with the names and places of the original's files. The picture frame carries an
// untextured icon box first, as some briefing maps do.
constexpr std::string_view kMapSmall =
    "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\a.ppm\"\r\nUId=0\r\n"
    "[F0]\r\nD=\"tacmap_on\" 238 141\r\n"
    "B0=\"on_timer_display\" -1 1 195 3 32 10 0 0 0.0 0.0 0.0 0.0\r\n"
    "PB0=\"sb\" \"sb_button\" 0 152 3 11 10\r\n"
    "PB1=\"h1\" \"hide_button\" 0 163 3 13 10\r\n"
    "PB2=\"p1\" \"pan_button\" 0 67 15 160 120\r\n"
    "[F1]\r\nD=\"tacmap_off\" 238 14\r\n"
    "B0=\"timer\" -1 1 195 3 32 10 0 0 0.0 0.0 0.0 0.0\r\n"
    "PB0=\"hb\" \"hb_button\" 0 152 3 11 10\r\n"
    "PB1=\"hs\" \"hs_button\" 0 165 3 11 10\r\n"
    "[F2]\r\nD=\"camera_icon\" 32 32\r\nB0=\"c\" 0 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F3]\r\nD=\"pointers\" 3 3\r\nB0=\"building\" 0 0 0 0 3 3 0 0 0.5 0.5 0.1 0.1\r\n"
    "[F4]\r\nD=\"radar_frame\" 32 32\r\nB0=\"r\" 0 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n";
constexpr std::string_view kMapBig =
    "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\a.ppm\"\r\nUId=0\r\n"
    "[F0]\r\nD=\"big_map\" 360 341\r\n"
    "B0=\"timer\" -1 1 317 3 32 10 0 0 0.0 0.0 0.0 0.0\r\n"
    "PB0=\"bh\" \"bh_button\" 0 285 3 13 10\r\n"
    "PB1=\"bs\" \"bs_button\" 0 274 3 11 10\r\n"
    "PB2=\"mb\" \"map_button\" 0 29 15 320 320\r\n"
    "[F1]\r\nD=\"pointers\" 84 63\r\n"
    "B0=\"trooper\" 0 2 28 0 5 5 0 0 0.0 0.0 0.1 0.1\r\n"
    "B1=\"camera\" 0 6 53 1 31 30 0 0 0.0 0.0 1.0 1.0\r\n";
constexpr std::string_view kMapPictures =
    "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\a.ppm\"\r\nUId=0\r\n"
    "[F0]\r\nD=\"tacmap_TEST\" 256 256\r\n"
    "B0=\"icon\" -1 2 10 10 8 8 0 0 0.0 0.0 0.0 0.0\r\n"
    "B1=\"map\" 0 0 0 0 256 256 0 0 0.0 0.0 1.0 1.0\r\n";

assets::B2dDocument parsed(std::string_view text, std::string_view path) {
    auto d = assets::parse_b2d(text);
    REQUIRE(d.ok());
    assets::B2dDocument doc = d.take();
    doc.path = std::string(path);
    return doc;
}

void add_test_map(ingame::Hud& hud) {
    const assets::B2dDocument small = parsed(kMapSmall, "hud/small_tactmap.b2d");
    const assets::B2dDocument big = parsed(kMapBig, "hud/big_tactmap.b2d");
    const assets::B2dDocument pictures = parsed(kMapPictures, "Interface/FrontEndTacMaps.b2d");
    REQUIRE(hud.add_map({small, big, pictures}, test_textures(), "TEST"));
    hud.tactical_map().set_field({257, 257});
    hud.set_ground([](float, float) { return std::optional<float>(7.0f); });
}

// Left click at a point of the HUD area (times factor = logical pixels of a w x h screen).
void click_hud(ingame::Hud& hud, World& w, float x, float y) {
    const float f = hud.scale().factor;
    const int width = static_cast<int>(hud.scale().width * f), height = static_cast<int>(hud.scale().height * f);
    Feed feed;
    feed.sampler.set_view(width, height);
    feed.sampler.set_cursor_area({0, 0, width, height});
    feed.move(static_cast<int>(x * f), static_cast<int>(y * f));
    feed.press(platform::MouseLeft);
    ingame::HudContext ctx = w.ctx();
    hud.tick_input(feed.frame(), ctx);
    feed.release(platform::MouseLeft);
    hud.tick_input(feed.frame(), ctx);
}

void f10(ingame::Hud& hud, World& w) {
    input::ActionEvent e;
    e.action = input::Action::TacMapCycle;
    ingame::HudContext ctx = w.ctx();
    CHECK(hud.on_action(e, ctx));
}

}  // namespace

TEST("ui: ingame HUD tactical map cycles with F10 and follows its buttons, also scaled") {
    for (const int screen : {640, 1280}) {
        Built b(screen, screen * 3 / 4);
        World w;
        add_test_map(b.hud);
        const ingame::TacticalMap& map = b.hud.tactical_map();
        const float right = b.hud.scale().width;
        const float f = b.hud.scale().factor;
        CHECK(map.view() == ingame::MapView::Clock);
        f10(b.hud, w);
        CHECK(map.view() == ingame::MapView::Big);
        CHECK(b.hud.over_hud(static_cast<int>((right - 100) * f), static_cast<int>(200 * f)));
        f10(b.hud, w);
        CHECK(map.view() == ingame::MapView::Small);
        CHECK(!b.hud.over_hud(static_cast<int>((right - 100) * f), static_cast<int>(200 * f)));
        f10(b.hud, w);
        CHECK(map.view() == ingame::MapView::Clock);
        Feed key;  // T, the engine's second key (F10 opens the internal menu by default)
        key.key_down(platform::Key::T);
        ingame::HudContext ctx = w.ctx();
        b.hud.tick_input(key.frame(), ctx);
        key.key_up(platform::Key::T);
        b.hud.tick_input(key.frame(), ctx);
        CHECK(map.view() == ingame::MapView::Big);
        b.hud.tactical_map().set_view(ingame::MapView::Clock);

        click_hud(b.hud, w, right - 238 + 170, 8);  // hs
        CHECK(map.view() == ingame::MapView::Small);
        click_hud(b.hud, w, right - 238 + 157, 8);  // sb
        CHECK(map.view() == ingame::MapView::Big);
        click_hud(b.hud, w, right - 360 + 279, 8);  // bs
        CHECK(map.view() == ingame::MapView::Small);
        click_hud(b.hud, w, right - 238 + 169, 8);  // h1
        CHECK(map.view() == ingame::MapView::Clock);
        click_hud(b.hud, w, right - 238 + 157, 8);  // hb
        CHECK(map.view() == ingame::MapView::Big);
        click_hud(b.hud, w, right - 360 + 291, 8);  // bh
        CHECK(map.view() == ingame::MapView::Clock);
    }
}

TEST("ui: ingame HUD tactical map orders the selection to a click on the big map") {
    for (const int screen : {640, 1280}) {
        Built b(screen, screen * 3 / 4);
        World w;
        add_test_map(b.hud);
        const float left = b.hud.scale().width - 331;  // picture of the big map: (width - 331, 15), 320 x 320
        f10(b.hud, w);
        click_hud(b.hud, w, left + 100, 215);
        CHECK_EQ(w.count(game::EventKind::OrderIssued), 0);  // nobody selected
        w.list.select(w.a);
        click_hud(b.hud, w, left + 100, 215);
        const units::UnitOrder& order = w.list.find(w.a)->order;
        CHECK(order.kind == units::OrderKind::Move);
        CHECK_NEAR(order.point.x, 400.0f, 1.0f);
        CHECK_NEAR(order.point.y, 480.0f, 1.0f);
        CHECK_NEAR(order.point.z, 7.0f, 1e-4);
        CHECK(w.list.find(w.b)->order.kind == units::OrderKind::None);
    }
}

TEST("ui: ingame HUD tactical map draws picture, units and camera where they are") {
    Built b;
    World w;
    add_test_map(b.hud);
    w.list.find(w.a)->position = {400, 480, 0};
    b.hud.tactical_map().set_camera({640, 590, 30}, {640, 640, 0});
    f10(b.hud, w);
    b.hud.update(w.list, w.status);
    ui::RecordingCanvas canvas;
    RecordingText text;
    b.hud.draw(canvas, text);
    const auto quads = canvas.quads();
    const auto drawn = [&](const ui::RectF& r) {
        return std::any_of(quads.begin(), quads.end(), [&](const ui::DrawCall& c) { return c.dst == r; });
    };
    CHECK(drawn(ui::RectF::xywh(309, 15, 320, 320)));  // picture
    CHECK(drawn(ui::RectF::xywh(406, 212, 5, 5)));     // trooper piece centred on (409, 215)
    CHECK(drawn(ui::RectF::xywh(453, 160, 31, 30)));   // camera centred on (469, 175)
    CHECK_EQ(canvas.clip_depth(), 0);
    CHECK_EQ(canvas.unbalanced_pops(), 0);
    CHECK(std::any_of(text.drawn.begin(), text.drawn.end(), [](const auto& t) { return t.text == "00:00"; }));
    // Small map: the window of 160 x 120 picture pixels around the camera, at (width - 238 + 67, 15).
    f10(b.hud, w);
    ui::RecordingCanvas small;
    b.hud.draw(small, text);
    const auto q = small.quads();
    CHECK(std::any_of(q.begin(), q.end(), [](const ui::DrawCall& c) {
        return c.dst == ui::RectF::xywh(469, 15, 160, 120) && c.uv.x0 == 48.0f / 256 && c.uv.y0 == 68.0f / 256;
    }));
    // A cinematic hides the map and F10 does nothing then.
    b.hud.set_letterbox(true);
    b.hud.update(w.list, w.status);
    f10(b.hud, w);
    CHECK(b.hud.tactical_map().view() == ingame::MapView::Small);
    CHECK(!b.hud.over_hud(500, 50));
}

namespace {

// The invented HUD has four command buttons: this one also has COM7 to COM9, and the big map is open.
struct Waypoints {
    Built b;
    World w;
    float left = 0;  // picture of the big map

    explicit Waypoints(int screen) {
        std::string b2d(kTestB2d);
        b2d.insert(b2d.find("[F2]"),
                   "PB4=\"command_7\" \"my_button\" 0 12 152 32 32\r\n"
                   "PB5=\"command_8\" \"my_button\" 0 47 152 32 32\r\n"
                   "PB6=\"command_9\" \"my_button\" 0 12 188 32 32\r\n");
        const assets::B2dDocument doc = parsed(b2d, "hud/hud.b2d");
        REQUIRE(b.hud.build({doc, &b.head}, test_textures(), screen, screen * 3 / 4));
        add_test_map(b.hud);
        w.list.select(w.a);
        b.hud.update(w.list, w.status);
        left = b.hud.scale().width - 331;
        f10(b.hud, w);
    }
    void com(ingame::StdCommand c) {
        const ui::RectF r = rect_of(b.hud, ingame::kCommandButtonFirst + static_cast<int>(c));
        const float f = b.hud.scale().factor;
        click_hud(b.hud, w, (r.x0 + r.x1) / 2 / f, (r.y0 + r.y1) / 2 / f);
    }
    void point(float x) { click_hud(b.hud, w, left + x, 215); }
    const units::Unit& leader() { return *w.list.find(w.a); }
    int marks() {
        b.hud.update(w.list, w.status);
        int n = 0;
        for (const ingame::MapPoint& p : b.hud.tactical_map().points()) n += p.icon == ingame::MapIcon::Waypoint;
        return n;
    }
};

}  // namespace

TEST("ui: ingame HUD waypoints are placed on the big map and patrolled, also scaled") {
    for (const int screen : {640, 1280}) {
        Waypoints t(screen);
        t.com(ingame::StdCommand::AssignWaypoints);
        CHECK(t.b.hud.pending() == ingame::PendingCommand::Waypoints);
        t.point(100);
        t.point(140);
        REQUIRE(t.b.hud.waypoints().size() == 2);
        CHECK_NEAR(t.b.hud.waypoints()[0].x, 400.0f, 1.0f);
        CHECK_NEAR(t.b.hud.waypoints()[0].y, 480.0f, 1.0f);
        CHECK_NEAR(t.b.hud.waypoints()[0].z, 7.0f, 1e-4);
        CHECK(t.leader().order.kind == units::OrderKind::None);  // placing is no order
        CHECK_EQ(t.marks(), 2);

        t.com(ingame::StdCommand::PatrolWaypoints);
        CHECK(t.b.hud.pending() == ingame::PendingCommand::None);
        CHECK(t.b.hud.waypoints().empty());
        CHECK(t.leader().order.route);
        CHECK(!t.leader().route.once);
        CHECK_EQ(t.leader().route.points.size(), size_t{2});
        CHECK(t.w.list.find(t.w.b)->route.points.empty());  // only the selection

        t.com(ingame::StdCommand::GotoWaypoints);  // nothing new placed: the stored route once
        CHECK(t.leader().order.route);
        CHECK(t.leader().route.once);
    }
}

TEST("ui: ingame HUD waypoints are cancelled by COM7 again and end after eight points") {
    Waypoints t(640);
    t.com(ingame::StdCommand::AssignWaypoints);
    t.point(100);
    t.com(ingame::StdCommand::AssignWaypoints);
    CHECK(t.b.hud.pending() == ingame::PendingCommand::None);
    CHECK(t.leader().route.points.empty());
    t.com(ingame::StdCommand::AssignWaypoints);
    for (int i = 0; i < 9; ++i) t.point(60 + 20 * static_cast<float>(i));  // the ninth click stores, without starting
    CHECK(t.b.hud.pending() == ingame::PendingCommand::None);
    CHECK_EQ(t.leader().route.points.size(), size_t{8});
    CHECK(!t.leader().order.route);
}

}  // namespace restta
