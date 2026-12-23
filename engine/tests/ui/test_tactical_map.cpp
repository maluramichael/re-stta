// Tests of ui/ingame/tactical_map.h (geometry, with RESTTA_DATA the alignment of all maps) and ui/ingame/map_marks.h.
// Frames, clicks and keys: test_ingame_hud.cpp.
#include "test.h"

#include "assets/b2d.h"
#include "assets/image.h"
#include "core/files.h"
#include "game/events.h"
#include "mission/level_table.h"
#include "mission/scripts/c1m1b.h"
#include "mission/scripts/c2m4.h"
#include "mission/scripts/c3m1.h"
#include "mission/scripts/c3m4.h"
#include "nav/nav_file.h"
#include "ui/ingame/map_marks.h"
#include "ui/ingame/tactical_map.h"
#include "world/terrain_file.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace ingame = ui::ingame;
namespace sc = mission::scripts;

TEST("ui: tactical map puts the field in the middle of its picture, north up") {
    const ingame::MapField full{257, 257}, training{121, 81};
    CHECK_NEAR(ingame::map_pixel(full, {0, 0, 0}).x, 0.0f, 1e-4);
    CHECK_NEAR(ingame::map_pixel(full, {0, 0, 0}).y, 256.0f, 1e-4);
    CHECK_NEAR(ingame::map_pixel(training, {0, 0, 0}).x, 68.0f, 1e-4);
    CHECK_NEAR(ingame::map_pixel(training, {0, 0, 0}).y, 168.0f, 1e-4);
    CHECK_NEAR(ingame::map_pixel(training, {600, 400, 0}).x, 188.0f, 1e-4);
    CHECK_NEAR(ingame::map_pixel(training, {600, 400, 0}).y, 88.0f, 1e-4);
}

TEST("ui: tactical map big picture and the way back from a click") {
    const ui::RectF full = ingame::big_map_rect({257, 257}, 640.0f);
    CHECK_NEAR(full.x0, 309.0f, 1e-4);  // map_button of big_map: 640 - 360 + 29
    CHECK_NEAR(full.y0, 15.0f, 1e-4);
    CHECK_NEAR(full.width(), 320.0f, 1e-4);
    const ui::RectF cut = ingame::big_map_rect({121, 81}, 640.0f);
    CHECK_NEAR(cut.width(), 150.0f, 1e-4);
    CHECK_NEAR(cut.height(), 100.0f, 1e-4);
    CHECK_NEAR(cut.x1, 629.0f, 1e-4);
    const vec3 w = ingame::big_map_world(cut, cut.x0 + 25.0f, cut.y1 - 50.0f);
    CHECK_NEAR(w.x, 100.0f, 1e-3);
    CHECK_NEAR(w.y, 200.0f, 1e-3);
}

TEST("ui: tactical map small window stays on the field") {
    const ingame::MapField full{257, 257};
    CHECK_NEAR(ingame::small_map_origin(full, {0, 0}).x, 0.0f, 1e-4);
    CHECK_NEAR(ingame::small_map_origin(full, {256, 256}).x, 96.0f, 1e-4);
    CHECK_NEAR(ingame::small_map_origin(full, {256, 256}).y, 136.0f, 1e-4);
    CHECK_NEAR(ingame::small_map_origin(full, {128, 128}).x, 48.0f, 1e-4);
    // Smaller than the window: stays put.
    CHECK_NEAR(ingame::small_map_origin({121, 81}, {0, 0}).x, ingame::small_map_origin({121, 81}, {256, 256}).x, 1e-4);
}

game::GameEvent signal(std::string_view name, int a, int b) {
    game::GameEvent e;
    e.kind = game::EventKind::ScriptSignal;
    e.text = std::string(name);
    e.a = a;
    e.b = b;
    return e;
}

TEST("ui: tactical map takes marks from the script signals and drops them again") {
    ingame::MapMarks marks;
    const ingame::NodePosition nodes = [](std::string_view note) -> std::optional<vec3> {
        if (note == "HPad3e") return vec3{10, 20, 0};
        return std::nullopt;
    };
    marks.on_signal(signal(sc::kSignalC2m4Icon, 9, 1), nodes);
    REQUIRE(marks.marks().size() == 1u);
    CHECK(marks.marks()[0].icon == ingame::MapIcon::Destination);
    CHECK_NEAR(marks.marks()[0].pos.y, 20.0f, 1e-4);
    CHECK(marks.marks()[0].ping != 0u);
    marks.on_signal(signal(sc::kSignalC2m4Icon, 9, 0), nodes);
    CHECK(marks.marks().empty());

    // C3M1: the flashing mode marks several units in one slot, the off signal clears them all.
    for (const game::units::UnitId id : {3, 4}) {
        game::GameEvent e = signal(sc::kSignalC3m1Marker, sc::kC3m1MarkerFlash, 1);
        e.unit = id;
        e.pos = {static_cast<float>(id), 0, 0};
        marks.on_signal(e, nodes);
    }
    CHECK_EQ(marks.marks().size(), 2u);
    marks.on_signal(signal(sc::kSignalC3m1Marker, sc::kC3m1MarkerFlash, 0), nodes);
    CHECK(marks.marks().empty());

    game::GameEvent ramp = signal(sc::kSignalC3m4Marker, 1, 1);
    ramp.pos = sc::kC3m4RampMark;
    marks.on_signal(ramp, nodes);
    REQUIRE(marks.marks().size() == 1u);
    CHECK_NEAR(marks.marks()[0].pos.x, sc::kC3m4RampMark.x, 1e-4);
}

TEST("ui: tactical map clock counts down as the script starts it") {
    ingame::MapMarks marks;
    CHECK_EQ(marks.clock(), std::string("00:00"));
    game::GameEvent e = signal(sc::kSignalC1m1bTimer, 0, 0);
    e.value = 90.0f;
    marks.on_signal(e, {});
    CHECK_EQ(marks.clock(), std::string("01:30"));
    marks.tick(31.0);
    CHECK_EQ(marks.clock(), std::string("00:59"));
    marks.tick(100.0);
    CHECK_EQ(marks.clock(), std::string("00:00"));
}

// The picture of a map as the engine shows it: the box with a texture of the frame tacmap_<level>.
std::optional<assets::Image> picture(const files::FileSystem& fs, const assets::B2dDocument& doc,
                                     const assets::B2dFrame& frame) {
    for (const assets::B2dBitmap& b : frame.bitmaps) {
        const assets::B2dTexture* t = b.texture_uid >= 0 ? doc.find_texture(b.texture_uid) : nullptr;
        if (!t) continue;
        const auto bytes = fs.read_all(doc.texture_path(*t));
        if (!bytes) return std::nullopt;
        auto img = assets::decode_ppm(*bytes);
        return img ? std::optional(img.take()) : std::nullopt;
    }
    return std::nullopt;
}

// Correlation of the picture's brightness with the brightness of the terrain (dobjsample.dat) when grid point (x, y)
// is looked up at its own place (variant 0) or mirrored (bit 0: east-west, bit 1: north-south).
double correlation(const world::TerrainFile& t, const assets::Image& img, int variant) {
    const ingame::MapField field{t.points_x(), t.points_y()};
    double n = 0, sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
    for (uint32_t gy = 0; gy < field.points_y; gy += 2)
        for (uint32_t gx = 0; gx < field.points_x; gx += 2) {
            const uint32_t mx = (variant & 1) ? field.points_x - 1 - gx : gx;
            const uint32_t my = (variant & 2) ? field.points_y - 1 - gy : gy;
            const ingame::MapPixel p =
                ingame::map_pixel(field, {static_cast<float>(mx) * 5.0f, static_cast<float>(my) * 5.0f, 0});
            const int px = std::min(255, static_cast<int>(p.x)), py = std::min(255, static_cast<int>(p.y));
            const uint8_t* c = &img.pixels[static_cast<size_t>((py * img.width + px) * img.channels())];
            const uint32_t col = t.colours[static_cast<size_t>(gy) * field.points_x + gx];
            const double x = c[0] + c[1] + c[2];
            const double y = ((col >> 16) & 255) + ((col >> 8) & 255) + (col & 255);
            n += 1;
            sx += x;
            sy += y;
            sxx += x * x;
            syy += y * y;
            sxy += x * y;
        }
    const double d = std::sqrt((n * sxx - sx * sx) * (n * syy - sy * sy));
    return d > 0 ? (n * sxy - sx * sy) / d : 0;
}

TEST("ui: tactical map pictures match the terrain under the computed pixels (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto doc = assets::load_b2d(fs, "Interface/FrontEndTacMaps.b2d");
    REQUIRE(doc.ok());
    int clear = 0, checked = 0;
    for (const mission::LevelEntry& level : mission::level_table()) {
        const assets::B2dFrame* f = doc->find_frame("tacmap_" + std::string(level.name));
        CHECK(f != nullptr);
        auto map = world::load_map_file(fs, level.name, nullptr);
        REQUIRE(f != nullptr);
        REQUIRE(map.ok());
        const std::optional<assets::Image> img = picture(fs, *doc, *f);
        REQUIRE(img);
        REQUIRE(img->width == 256);
        REQUIRE(img->height == 256);
        CHECK(map->terrain.points_x() <= 257u && map->terrain.points_y() <= 257u);
        ++checked;
        const double own = correlation(map->terrain, *img, 0);
        // Where the picture follows the terrain's colours at all, it does so at the computed pixels only. The training
        // halls and a few maps painted from other light do not; the icons below cover two of those.
        if (own <= 0.2) continue;
        ++clear;
        for (int variant = 1; variant < 4; ++variant) CHECK(own > correlation(map->terrain, *img, variant) + 0.05);
    }
    CHECK_EQ(checked, 25);
    CHECK(clear >= 16);
}

// Known points: the briefing map draws icons (untextured boxes with the icon number) at places the mission scripts name
// with network nodes. 2 is the retrieval zone, 3 a target.
TEST("ui: tactical map known points lie on the briefing icons (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto doc = assets::load_b2d(fs, "Interface/FrontEndTacMaps.b2d");
    REQUIRE(doc.ok());
    struct Known {
        std::string_view level;
        int icon;
        std::string_view node;
    };
    static constexpr std::array<Known, 13> kKnown = {{{"C1M3", 2, "RDoor"},
                                                      {"C1M4", 2, "RZone"},
                                                      {"C1M5", 2, "RZone"},
                                                      {"C2M1", 2, "RDoor"},
                                                      {"C2M2", 2, "RWall"},
                                                      {"C2M4", 2, "RDoor"},
                                                      {"C2M4", 3, "HPad3e"},
                                                      {"C2M6", 2, "RDoor"},
                                                      {"C2M6", 3, "SS5"},
                                                      {"C3M1", 2, "RZone"},
                                                      {"C3M2", 2, "RDoor"},
                                                      {"C3M4", 1, "SS5"},
                                                      {"C3M7", 1, "SS1"}}};
    for (const Known& k : kKnown) {
        const assets::B2dFrame* f = doc->find_frame("tacmap_" + std::string(k.level));
        auto map = world::load_map_file(fs, k.level, nullptr);
        auto nav = nav::load_nav_file(fs, k.level);
        REQUIRE(f != nullptr);
        REQUIRE(map.ok());
        REQUIRE(nav.ok());
        const ingame::MapField field{map->terrain.points_x(), map->terrain.points_y()};
        float best = 1000.0f;
        for (const auto& node : nav->nodes) {
            if (node.note != k.node) continue;
            const ingame::MapPixel p = ingame::map_pixel(field, node.pos);
            for (const assets::B2dBitmap& b : f->bitmaps)
                if (b.texture_uid < 0 && b.id == k.icon)
                    best = std::min(best, std::hypot(p.x - (static_cast<float>(b.x) + static_cast<float>(b.w) / 2),
                                                     p.y - (static_cast<float>(b.y) + static_cast<float>(b.h) / 2)));
        }
        if (best > 13.0f)
            std::printf("  %s %s: %.1f picture pixels\n", std::string(k.level).c_str(), std::string(k.node).c_str(),
                        best);
        CHECK(best <= 13.0f);  // the icons are up to 14 wide
    }
}

}  // namespace
}  // namespace restta
