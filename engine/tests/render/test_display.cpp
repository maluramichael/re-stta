// Anzeige ohne OpenGL (render/display.h): Skalierung nach Handbuch 5 und 22 (Pflichtfälle 1 und 2), Bildrechteck,
// Umrechnung logisch zu Fenster, Modusliste.
#include "test.h"

#include "render/display.h"

#include <string>
#include <vector>

using namespace restta;
using namespace restta::render;

namespace {

Display display_for(int window_w, int window_h, DisplayOptions options = {}) {
    Display d;
    d.set_options(options);
    d.set_window_size(window_w, window_h);
    return d;
}

// Erstes Fenster (in der Reihenfolge der Prüfung), in dem das Bildrechteck übersteht, als "BxH"; sonst leer.
std::string first_clipped_window(int logical_w, int logical_h) {
    for (int w = 320; w <= 3840; w += 31) {
        for (int h = 240; h <= 2160; h += 29) {
            const DisplayRect r = image_rect(PixelSize{w, h}, PixelSize{logical_w, logical_h}, {});
            if (r.x < 0 || r.y < 0 || r.x + r.width > w || r.y + r.height > h)
                return std::to_string(w) + "x" + std::to_string(h);
        }
    }
    return {};
}

}  // namespace

TEST("render: Anzeige beginnt mit 640x480 wie das Front End") {
    const Display d;
    CHECK_EQ(d.logical_width(), 640);
    CHECK_EQ(d.logical_height(), 480);
    CHECK_EQ(d.inv_logical_width(), 1.0f / 640.0f);
    CHECK_EQ(d.inv_logical_height(), 1.0f / 480.0f);
    CHECK(d.viewport() == (DisplayRect{0, 0, 640, 480}));
    CHECK(d.options() == (DisplayOptions{true, 0.0f, Borders::Blur}));  // Vorgaben aus 13.44
}

TEST("render: Anzeige lehnt logische Größe unter 1 ab") {
    Display d;
    CHECK(d.set_logical_size(800, 600));
    CHECK(!d.set_logical_size(0, 600));
    CHECK(!d.set_logical_size(800, -1));
    CHECK_EQ(d.logical_width(), 800);
    CHECK_EQ(d.logical_height(), 600);
    d.set_front_end_size();
    CHECK_EQ(d.logical_width(), 640);
    CHECK_EQ(d.logical_height(), 480);
}

TEST("render: Skalierung 640x480 ohne Beschnitt (25-%-Grenze, Handbuch 5)") {
    struct Case {
        int w{}, h{};
        float factor{};
        DisplayRect rect;
    };
    // clang-format off
    const Case cases[] = {
        {800, 600, 1.0f, {80, 60, 640, 480}},          // roh 1,25: abrunden
        {1280, 720, 1.5f, {160, 0, 960, 720}},         // abrunden verlöre 33 %: gebrochen
        {1366, 768, 1.6f, {171, 0, 1024, 768}},        // gebrochen
        {1600, 900, 1.875f, {200, 0, 1200, 900}},      // roh 1,875: 2 schnitte ab, 1 wäre zu klein: gebrochen
        {1920, 1080, 2.0f, {320, 60, 1280, 960}},      // roh 2,25: abrunden
        {2000, 855, 1.78125f, {430, 0, 1140, 855}},    // weder auf- noch abrunden: gebrochen
        {2560, 1080, 2.0f, {640, 60, 1280, 960}},
        {2560, 1440, 3.0f, {320, 0, 1920, 1440}},
        {3440, 1440, 3.0f, {760, 0, 1920, 1440}},
        {3840, 2160, 4.0f, {640, 120, 2560, 1920}},    // roh 4,5: 5 ragte 11 % über
    };
    // clang-format on
    for (const Case& c : cases) {
        const Display d = display_for(c.w, c.h);
        CHECK_NEAR(d.scale_x(), c.factor, 1e-4);
        CHECK_NEAR(d.scale_y(), c.factor, 1e-4);
        if (!(d.viewport() == c.rect))
            test::fail(__FILE__, __LINE__,
                       std::to_string(c.w) + "x" + std::to_string(c.h) + ": Bildrechteck " +
                           std::to_string(d.viewport().x) + "," + std::to_string(d.viewport().y));
    }
}

TEST("render: unter Faktor 1 gebrochen, MaxScale und ohne ganzzahlig") {
    CHECK(display_for(333, 250).viewport() == (DisplayRect{0, 0, 333, 250}));
    CHECK(display_for(320, 480).viewport() == (DisplayRect{0, 120, 320, 240}));
    // MaxScale begrenzt den Faktor, das Bild bleibt mittig.
    CHECK(display_for(1920, 1080, {true, 1.0f, Borders::Blur}).viewport() == (DisplayRect{640, 300, 640, 480}));
    CHECK(display_for(1920, 1080, {false, 1.5f, Borders::Blur}).viewport() == (DisplayRect{480, 180, 960, 720}));
    // IntegerScale aus: so groß wie möglich ohne Verzerrung.
    CHECK(display_for(1920, 1080, {false, 0.0f, Borders::Blur}).viewport() == (DisplayRect{240, 0, 1440, 1080}));
    CHECK(display_for(800, 600, {false, 0.0f, Borders::Blur}).viewport() == (DisplayRect{0, 0, 800, 600}));
    // Einsatz in Fenstergröße: Faktor 1, keine Ränder.
    Display d = display_for(1920, 1080);
    d.set_logical_size(1920, 1080);
    CHECK(d.viewport() == (DisplayRect{0, 0, 1920, 1080}));
}

TEST("render: Skalierung schneidet nie ab, Bildrechteck immer im Fenster") {
    for (const int logical_w : {640, 800, 1024}) {
        const std::string clipped = first_clipped_window(logical_w, logical_w * 3 / 4);
        if (!clipped.empty()) {
            test::fail(__FILE__, __LINE__, clipped);
            return;
        }
    }
}

TEST("render: Bildrechteck bei ungültigen Größen ist das ganze Fenster") {
    CHECK(image_rect(PixelSize{800, 600}, PixelSize{0, 480}, {}) == (DisplayRect{0, 0, 800, 600}));
    Display d;
    d.set_window_size(-5, 0);
    CHECK_EQ(d.window_width(), 0);
    CHECK_EQ(d.window_height(), 0);
}

TEST("render: logische Koordinaten zu Fensterpixeln und zurück (Pflichtfall 2)") {
    // 1280x1024: Faktor 2, 1280x960 mit je 32 Zeilen Rand oben und unten.
    Display d = display_for(1280, 1024);
    vec2 w = d.logical_to_window(vec2{0, 0});
    CHECK_NEAR(w.x, 0.0, 1e-4);
    CHECK_NEAR(w.y, 32.0, 1e-4);
    w = d.logical_to_window(vec2{640, 480});
    CHECK_NEAR(w.x, 1280.0, 1e-4);
    CHECK_NEAR(w.y, 992.0, 1e-4);
    w = d.logical_pixel_centre(100, 50);
    CHECK_NEAR(w.x, 201.0, 1e-4);
    CHECK_NEAR(w.y, 133.0, 1e-4);
    vec2 l = d.window_to_logical(vec2{201.0f, 133.0f});
    CHECK_NEAR(l.x, 100.5, 1e-4);
    CHECK_NEAR(l.y, 50.5, 1e-4);
    // Ränder liegen außerhalb der Fläche.
    CHECK(!d.in_viewport(640, 31));
    CHECK(d.in_viewport(640, 32));
    CHECK(d.in_viewport(640, 991));
    CHECK(!d.in_viewport(640, 992));

    // 1600x900: Faktor 1,875 statt 2, nichts fällt weg; die Knöpfe am unteren Rand (bis Zeile 478) bleiben im Fenster.
    d = display_for(1600, 900);
    l = d.window_to_logical(vec2{200.0f + 100.0f * 1.875f, 50.0f * 1.875f});
    CHECK_NEAR(l.x, 100.0, 1e-4);
    CHECK_NEAR(l.y, 50.0, 1e-4);
    CHECK_NEAR(d.logical_to_window(vec2{0, 0}).y, 0.0, 1e-4);
    CHECK_NEAR(d.logical_to_window(vec2{640, 478}).y, 896.25, 1e-3);

    // Hin und zurück bei gebrochenem Faktor.
    d = display_for(1024, 768);
    const vec2 back = d.window_to_logical(d.logical_to_window(vec2{123.25f, 456.5f}));
    CHECK_NEAR(back.x, 123.25, 1e-3);
    CHECK_NEAR(back.y, 456.5, 1e-3);

    // Benutzermodus 800x600 in 1920x1080: roh 1,8, aufgerundet 2 (1200 ragen 11 % über), abrunden 1 verlöre 44 %:
    // gebrochen 1,8.
    d = display_for(1920, 1080);
    d.set_logical_size(800, 600);
    w = d.logical_to_window(vec2{0, 0});
    CHECK_NEAR(w.x, 240.0, 1e-4);
    CHECK_NEAR(w.y, 0.0, 1e-4);
    w = d.logical_to_window(vec2{800, 600});
    CHECK_NEAR(w.x, 1680.0, 1e-4);
    CHECK_NEAR(w.y, 1080.0, 1e-4);
}

TEST("render: Modusliste nach Tiefe, Breite, Höhe wie display_mode_compare_10006670") {
    using platform::DisplayMode;
    std::vector<DisplayMode> modes = {
        {1024, 768, 32, 60}, {640, 480, 16, 60},  {800, 600, 32, 60}, {640, 480, 32, 60},
        {800, 600, 16, 60},  {1024, 768, 32, 75}, {640, 400, 32, 60}, {800, 600, 32, 60},
    };
    sort_modes_original(modes);
    REQUIRE(modes.size() == 6u);
    const int want[][3] = {{16, 640, 480}, {16, 800, 600}, {32, 640, 400},
                           {32, 640, 480}, {32, 800, 600}, {32, 1024, 768}};
    for (size_t i = 0; i < modes.size(); ++i) {
        CHECK_EQ(modes[i].bits, want[i][0]);
        CHECK_EQ(modes[i].width, want[i][1]);
        CHECK_EQ(modes[i].height, want[i][2]);
    }
    // Bei gleichen Tiefe, Breite und Höhe bleibt der erste nach Sortierung (kleinste Rate).
    CHECK_EQ(modes[5].hz, 60);
    // SPPD_GetDisplayMode: i-ter Eintrag, außerhalb nichts.
    const auto m3 = mode_at(modes, 3);
    REQUIRE(m3.has_value());
    CHECK_EQ(m3->width, 640);
    CHECK_EQ(m3->height, 480);
    CHECK(!mode_at(modes, 6).has_value());
    CHECK(!mode_at(modes, -1).has_value());
}
