// Unscharfe Ränder ohne OpenGL (render/border_blur.h, Handbuch 6 und 22 Pflichtfall 6) mit synthetischen Bildern.
// Dass der GL-Teil dieselben Pixel liefert (und bei Borders = black nichts zeichnet), prüft restta_platformtest am
// unsichtbaren Fenster.
#include "test.h"

#include "render/border_blur.h"

#include <cstdint>
#include <vector>

using namespace restta::render;

namespace {

struct Box {
    int x0, y0, x1, y1;
};
struct Rgb {
    uint8_t r, g, b;
};

struct Picture {
    int w, h;
    std::vector<uint8_t> rgba;
    Picture(int width, int height) : w(width), h(height), rgba(static_cast<size_t>(width) * height * 4, 255) {}
    void fill(Box box, Rgb c) {
        for (int y = box.y0; y < box.y1; ++y)
            for (int x = box.x0; x < box.x1; ++x) {
                uint8_t* p = rgba.data() + (static_cast<size_t>(y) * w + x) * 4;
                p[0] = c.r;
                p[1] = c.g;
                p[2] = c.b;
            }
    }
    BlurGrid blur() const {
        BlurGrid g;
        blur_downsample(rgba.data(), PixelSize{w, h}, static_cast<std::ptrdiff_t>(w) * 4, g);
        return g;
    }
};

}  // namespace

TEST("render: Randraster mittelt flächengenau und halbiert die Helligkeit") {
    Picture red(640, 480);
    red.fill({0, 0, 640, 480}, {192, 0, 0});
    BlurGrid g = red.blur();
    for (int y = 0; y < kBlurHeight; ++y)
        for (int x = 0; x < kBlurWidth; ++x) {
            CHECK_EQ(int(g.at(x, y)[0]), 96);
            CHECK_EQ(int(g.at(x, y)[1]), 0);
            CHECK_EQ(int(g.at(x, y)[3]), 255);
        }
    // Linke Hälfte schwarz, rechte weiß: die Grenze liegt zwischen den Zellen 15 und 16.
    Picture split(64, 48);
    split.fill({0, 0, 32, 48}, {0, 0, 0});
    g = split.blur();
    CHECK_EQ(int(g.at(15, 10)[0]), 0);
    CHECK_EQ(int(g.at(16, 10)[0]), 128);
    // Kein ganzzahliges Verhältnis (40x30, ein weißer Streifen von 1 Pixel): Er verteilt sich nach Fläche auf die
    // Zellen, die Summe bleibt erhalten (Zelle 1,25 Pixel breit, Pixel 5 liegt ganz in Zelle 4).
    Picture line(40, 30);
    line.fill({0, 0, 40, 30}, {0, 0, 0});
    line.fill({5, 0, 6, 30}, {255, 255, 255});
    g = line.blur();
    CHECK_EQ(int(g.at(4, 0)[0]), 102);  // 255 * (1 / 1,25) / 2
    CHECK_EQ(int(g.at(3, 0)[0]), 0);
    CHECK_EQ(int(g.at(5, 0)[0]), 0);
    // Kleiner als das Raster: jede Zelle nimmt ihr Pixel.
    Picture tiny(2, 2);
    tiny.fill({0, 0, 2, 2}, {0, 0, 0});
    tiny.fill({1, 1, 2, 2}, {200, 0, 0});
    g = tiny.blur();
    CHECK_EQ(int(g.at(0, 0)[0]), 0);
    CHECK_EQ(int(g.at(31, 23)[0]), 100);
    // Ohne Bild schwarz und deckend.
    blur_downsample(nullptr, PixelSize{0, 0}, 0, g);
    CHECK_EQ(int(g.at(31, 23)[0]), 0);
    CHECK_EQ(int(g.at(31, 23)[3]), 255);
}

TEST("render: Randraster aus einem Bild, das unten beginnt (OpenGL)") {
    // Im Speicher zuerst die unterste Zeile: obere Bildhälfte rot, untere grün.
    Picture p(64, 48);
    p.fill({0, 0, 64, 24}, {0, 200, 0});   // Speicheranfang = unten
    p.fill({0, 24, 64, 48}, {200, 0, 0});  // Speicherende = oben
    BlurGrid g;
    const std::ptrdiff_t row = 64 * 4;
    blur_downsample(p.rgba.data() + 47 * row, PixelSize{64, 48}, -row, g);
    CHECK_EQ(int(g.at(0, 0)[0]), 100);
    CHECK_EQ(int(g.at(0, 0)[1]), 0);
    CHECK_EQ(int(g.at(0, 23)[0]), 0);
    CHECK_EQ(int(g.at(0, 23)[1]), 100);
}

TEST("render: Mip-Stufe für das Randraster") {
    CHECK_EQ(blur_source_level(1280, 960), 5);   // 40x30
    CHECK_EQ(blur_source_level(640, 480), 4);    // 40x30
    CHECK_EQ(blur_source_level(1920, 1080), 5);  // 60x33
    CHECK_EQ(blur_source_level(64, 48), 1);      // genau 32x24
    CHECK_EQ(blur_source_level(63, 47), 0);
    CHECK_EQ(blur_source_level(8, 8), 0);
}

TEST("render: Randflächen neben dem Bild, Bildkante genau") {
    // 1280x720, Bild 960x720 ab x = 160 (Faktor 1,5).
    auto r = border_rects(1280, 720, DisplayRect{160, 0, 960, 720});
    CHECK(r[0] == (DisplayRect{0, 0, 1280, 0}));
    CHECK(r[1] == (DisplayRect{0, 720, 1280, 0}));
    CHECK(r[2] == (DisplayRect{0, 0, 160, 720}));
    CHECK(r[3] == (DisplayRect{1120, 0, 160, 720}));
    CHECK(has_borders(1280, 720, DisplayRect{160, 0, 960, 720}));
    // Rundum (1920x1080, Faktor 2).
    r = border_rects(1920, 1080, DisplayRect{320, 60, 1280, 960});
    CHECK(r[0] == (DisplayRect{0, 0, 1920, 60}));
    CHECK(r[1] == (DisplayRect{0, 1020, 1920, 60}));
    CHECK(r[2] == (DisplayRect{0, 60, 320, 960}));
    CHECK(r[3] == (DisplayRect{1600, 60, 320, 960}));
    // Aufgerundet: oben und unten ragt das Bild über das Fenster, nur links und rechts bleibt Rand.
    r = border_rects(1600, 900, DisplayRect{160, -30, 1280, 960});
    CHECK_EQ(r[0].height, 0);
    CHECK_EQ(r[1].height, 0);
    CHECK(r[2] == (DisplayRect{0, 0, 160, 900}));
    CHECK(r[3] == (DisplayRect{1440, 0, 160, 900}));
    CHECK(!has_borders(640, 480, DisplayRect{0, 0, 640, 480}));
    CHECK(!has_borders(640, 480, DisplayRect{-32, -24, 704, 528}));
    CHECK(!has_borders(0, 0, DisplayRect{}));
}

TEST("render: Randpixel unscharf: getönt, dunkler als der Inhalt, an der richtigen Seite") {
    // Linke Bildhälfte grün, rechte rot, im Fenster 1280x720 über das ganze Fenster gestreckt.
    Picture p(640, 480);
    p.fill({0, 0, 320, 480}, {0, 192, 0});
    p.fill({320, 0, 640, 480}, {192, 0, 0});
    const BlurGrid g = p.blur();
    const PixelSize window{1280, 720};
    const auto left = blur_sample(g, window, 20, 360);
    const auto right = blur_sample(g, window, 1260, 360);
    CHECK_EQ(int(left[0]), 0);
    CHECK_EQ(int(left[1]), 96);
    CHECK_EQ(int(right[0]), 96);
    CHECK_EQ(int(right[1]), 0);
    // Weich statt scharf: in der Fenstermitte mischen sich die Nachbarzellen.
    const auto middle = blur_sample(g, window, 640, 360);
    CHECK(middle[0] > 0 && middle[0] < 96);
    CHECK(middle[1] > 0 && middle[1] < 96);
    // Ecken sind festgehalten (kein Überlaufen auf die andere Seite).
    CHECK_EQ(int(blur_sample(g, window, 0, 0)[1]), 96);
    CHECK_EQ(int(blur_sample(g, window, 1279, 719)[0]), 96);
    CHECK_EQ(int(blur_sample(g, PixelSize{0, 0}, 0, 0)[0]), 0);
}
