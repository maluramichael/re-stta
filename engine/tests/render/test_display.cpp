// Anzeige ohne OpenGL (render/display.h): Briefkasten, Umrechnung logisch zu Fenster, Modusliste.
#include "test.h"

#include "render/blend_state.h"
#include "render/display.h"

#include <vector>

using namespace restta;
using namespace restta::render;

TEST("render: Anzeige beginnt mit 640x480 wie das Front End") {
    Display d;
    CHECK_EQ(d.logical_width(), 640);
    CHECK_EQ(d.logical_height(), 480);
    CHECK_EQ(d.inv_logical_width(), 1.0f / 640.0f);
    CHECK_EQ(d.inv_logical_height(), 1.0f / 480.0f);
    CHECK(d.viewport() == (DisplayRect{0, 0, 640, 480}));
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

TEST("render: Briefkasten 640x480 in 800x600, 1024x768 und 1280x1024") {
    Display d;
    d.set_window_size(800, 600);
    CHECK(d.viewport() == (DisplayRect{0, 0, 800, 600}));
    CHECK_NEAR(d.scale_x(), 1.25, 1e-6);
    CHECK_NEAR(d.scale_y(), 1.25, 1e-6);

    d.set_window_size(1024, 768);
    CHECK(d.viewport() == (DisplayRect{0, 0, 1024, 768}));
    CHECK_NEAR(d.scale_x(), 1.6, 1e-6);

    // 5:4: volle Breite, 960 Zeilen hoch, je 32 Zeilen Rand oben und unten.
    d.set_window_size(1280, 1024);
    CHECK(d.viewport() == (DisplayRect{0, 32, 1280, 960}));
    CHECK_NEAR(d.scale_x(), 2.0, 1e-6);
    CHECK_NEAR(d.scale_y(), 2.0, 1e-6);

    // 16:9: volle Höhe, Ränder links und rechts.
    d.set_window_size(1920, 1080);
    CHECK(d.viewport() == (DisplayRect{240, 0, 1440, 1080}));
}

TEST("render: Briefkasten stimmt mit dem GL-Viewport überein") {
    // Gleiche Fläche wie render::letterbox (y von unten), nur y von oben gezählt; auch bei ungeradem Rand.
    const int sizes[][4] = {{800, 600, 640, 480}, {1280, 1024, 640, 480}, {1920, 1080, 640, 480},
                            {641, 480, 640, 480}, {640, 481, 640, 480}, {1000, 333, 640, 480}, {640, 480, 640, 360}};
    for (const auto& s : sizes) {
        const ViewportRect gl = letterbox(s[0], s[1], s[2], s[3]);
        const DisplayRect r = letterbox_rect(s[0], s[1], s[2], s[3]);
        CHECK_EQ(r.x, gl.x);
        CHECK_EQ(r.width, gl.width);
        CHECK_EQ(r.height, gl.height);
        CHECK_EQ(r.y + r.height + gl.y, s[1]);
    }
    // Ungerader Rand: im GL-Viewport liegt das übrige Pixel unten, also hier oben 0, unten 1.
    CHECK(letterbox_rect(640, 481, 640, 480) == (DisplayRect{0, 0, 640, 480}));
}

TEST("render: Briefkasten bei ungültigen Größen ist das ganze Fenster") {
    CHECK(letterbox_rect(800, 600, 0, 480) == (DisplayRect{0, 0, 800, 600}));
    Display d;
    d.set_window_size(-5, 0);
    CHECK_EQ(d.window_width(), 0);
    CHECK_EQ(d.window_height(), 0);
}

TEST("render: logische Koordinaten zu Fensterpixeln") {
    Display d;
    d.set_window_size(1280, 1024);
    // Ecken der logischen Fläche liegen auf den Ecken des Briefkastens.
    vec2 w = d.logical_to_window(vec2{0, 0});
    CHECK_NEAR(w.x, 0.0, 1e-4);
    CHECK_NEAR(w.y, 32.0, 1e-4);
    w = d.logical_to_window(vec2{640, 480});
    CHECK_NEAR(w.x, 1280.0, 1e-4);
    CHECK_NEAR(w.y, 992.0, 1e-4);
    // Mitte des logischen Pixels (100, 50): Fenster (201, 133).
    w = d.logical_pixel_centre(100, 50);
    CHECK_NEAR(w.x, 201.0, 1e-4);
    CHECK_NEAR(w.y, 133.0, 1e-4);
    // Zurück.
    const vec2 l = d.window_to_logical(vec2{201.0f, 133.0f});
    CHECK_NEAR(l.x, 100.5, 1e-4);
    CHECK_NEAR(l.y, 50.5, 1e-4);
    // Ränder liegen außerhalb der Fläche.
    CHECK(!d.in_viewport(640, 31));
    CHECK(d.in_viewport(640, 32));
    CHECK(d.in_viewport(640, 991));
    CHECK(!d.in_viewport(640, 992));

    d.set_window_size(800, 600);
    w = d.logical_pixel_centre(639, 479);
    CHECK_NEAR(w.x, 799.375, 1e-4);
    CHECK_NEAR(w.y, 599.375, 1e-4);
    w = d.logical_to_window(vec2{320, 240});
    CHECK_NEAR(w.x, 400.0, 1e-4);
    CHECK_NEAR(w.y, 300.0, 1e-4);

    d.set_window_size(1024, 768);
    const vec2 back = d.window_to_logical(d.logical_to_window(vec2{123.25f, 456.5f}));
    CHECK_NEAR(back.x, 123.25, 1e-3);
    CHECK_NEAR(back.y, 456.5, 1e-3);

    // Benutzermodus 800x600 in 1920x1080: 1440x1080 mittig, Faktor 1,8.
    d.set_logical_size(800, 600);
    d.set_window_size(1920, 1080);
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
        {1024, 768, 32, 60}, {640, 480, 16, 60}, {800, 600, 32, 60}, {640, 480, 32, 60},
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
