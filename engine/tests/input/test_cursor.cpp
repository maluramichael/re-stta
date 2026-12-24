// Tests der Cursor-Abbildung und der Tooltip-Verzögerung (docs/engine/eingabe.md 5).
#include "test.h"

#include "input/cursor.h"

using namespace restta::input;

TEST("input: window_to_game Mitte, Ecken, Skalierung") {
    const Rect area{};  // 0, 0, 640, 480
    Point p = window_to_game(320, 240, Rect{0, 0, 640, 480}, area);
    CHECK_EQ(p.x, 320);
    CHECK_EQ(p.y, 240);
    p = window_to_game(0, 0, Rect{0, 0, 640, 480}, area);
    CHECK_EQ(p.x, 0);
    CHECK_EQ(p.y, 0);
    p = window_to_game(639, 479, Rect{0, 0, 640, 480}, area);
    CHECK_EQ(p.x, 639);
    CHECK_EQ(p.y, 479);
    // Fenster doppelt so groß, Bereich verschoben: halbiert und verschoben.
    p = window_to_game(640, 480, Rect{0, 0, 1280, 960}, Rect{10, 20, 640, 480});
    CHECK_EQ(p.x, 330);
    CHECK_EQ(p.y, 260);
    // Abgeschnitten, nicht gerundet.
    p = window_to_game(1, 1, Rect{0, 0, 1280, 960}, area);
    CHECK_EQ(p.x, 0);
    CHECK_EQ(p.y, 0);
}

TEST("input: window_to_game Rand und außerhalb") {
    const Rect area{};
    Point p = window_to_game(-5, 9999, Rect{0, 0, 640, 480}, area);
    CHECK_EQ(p.x, 0);
    CHECK_EQ(p.y, 479);
    p = window_to_game(640, 480, Rect{0, 0, 640, 480}, area);  // genau auf der Kante hinter dem letzten Pixel
    CHECK_EQ(p.x, 639);
    CHECK_EQ(p.y, 479);
    p = window_to_game(2000000000, -2000000000, Rect{0, 0, 640, 480}, area);  // ohne Überlauf
    CHECK_EQ(p.x, 639);
    CHECK_EQ(p.y, 0);
}

TEST("input: window_to_game Größen 0 und 1") {
    Point p = window_to_game(5, 5, Rect{0, 0, 0, 0}, Rect{0, 0, 0, 0});  // keine Division durch 0
    CHECK_EQ(p.x, 0);
    CHECK_EQ(p.y, 0);
    p = window_to_game(5, 5, Rect{0, 0, 1, 1}, Rect{7, 8, 1, 1});
    CHECK_EQ(p.x, 7);
    CHECK_EQ(p.y, 8);
    p = window_to_game(300, 300, Rect{0, 0, 640, 480}, Rect{7, 8, -3, 0});
    CHECK_EQ(p.x, 7);
    CHECK_EQ(p.y, 8);
}

TEST("input: window_to_game mit Briefkasten") {
    const Rect area{};
    const Rect wide{240, 0, 1440, 1080};  // 4:3 auf 16:9, Ränder links und rechts
    Point p = window_to_game(240, 0, wide, area);
    CHECK_EQ(p.x, 0);
    CHECK_EQ(p.y, 0);
    p = window_to_game(1679, 1079, wide, area);
    CHECK_EQ(p.x, 639);
    CHECK_EQ(p.y, 479);
    p = window_to_game(960, 540, wide, area);
    CHECK_EQ(p.x, 320);
    CHECK_EQ(p.y, 240);
    p = window_to_game(10, 540, wide, area);  // linker Rand
    CHECK_EQ(p.x, 0);
    p = window_to_game(1910, 540, wide, area);  // rechter Rand
    CHECK_EQ(p.x, 639);
    const Rect tall{0, 32, 1280, 960};  // 5:4, Ränder oben und unten
    p = window_to_game(0, 10, tall, area);
    CHECK_EQ(p.y, 0);
    p = window_to_game(1279, 1000, tall, area);
    CHECK_EQ(p.x, 639);
    CHECK_EQ(p.y, 479);
    p = window_to_game(640, 512, tall, area);
    CHECK_EQ(p.x, 320);
    CHECK_EQ(p.y, 240);
}

// RST-5601: through the pixel centre. A button from logical pixel 101 on starts at 151.5 in a window of factor 1.5, so
// window pixel 151 (centre 151.5) already shows it; without the centre the click went to 100, next to the button.
TEST("input: window_to_game hits the button edge at factor 1.5") {
    const Rect area{};
    const Rect view{160, 0, 960, 720};  // 1280x720, bars left and right
    CHECK_EQ(window_to_game(160 + 150, 151, view, area).x, 100);
    CHECK_EQ(window_to_game(160 + 151, 151, view, area).x, 101);
    CHECK_EQ(window_to_game(160 + 151, 150, view, area).y, 100);
    CHECK_EQ(window_to_game(160 + 151, 151, view, area).y, 101);
    // Right edge: a button up to and including 200 ends at 301.5, pixel 301 (centre 301.5) is behind it.
    CHECK_EQ(window_to_game(160 + 300, 0, view, area).x, 200);
    CHECK_EQ(window_to_game(160 + 301, 0, view, area).x, 201);
    // One pixel outside the picture stays on its edge.
    CHECK_EQ(window_to_game(159, 0, view, area).x, 0);
    CHECK_EQ(window_to_game(160 + 960, 720, view, area).x, 639);
}

namespace {
MouseFrame at(int x, int y, uint8_t buttons = 0) {
    MouseFrame m;
    m.x = x;
    m.y = y;
    m.buttons = buttons;
    return m;
}
}  // namespace

TEST("input: HoverTimer 0.15 s, dann Deckkraft 10 je Sekunde") {
    constexpr double kDt = 1.0 / 30.0;
    HoverTimer h;
    h.on_mouse(at(100, 100));
    h.tick(kDt);  // erste Meldung ist eine Änderung (vorher 0, 0)
    CHECK(!h.visible());
    CHECK_EQ(h.hover_seconds(), 0.0);
    // 0.15 s = 4.5 Takte: sichtbar erst beim 5. unveränderten Takt (echt größer).
    for (int i = 1; i <= 4; ++i) {
        h.on_mouse(at(100, 100));
        h.tick(kDt);
        CHECK(!h.visible());
    }
    h.on_mouse(at(100, 100));
    h.tick(kDt);
    CHECK(h.visible());
    CHECK_EQ(h.alpha(), 0.0f);  // im Takt des Erscheinens kein Anstieg
    h.on_mouse(at(100, 100));
    h.tick(kDt);
    CHECK_NEAR(h.alpha(), 1.0 / 3.0, 1e-5);
    h.on_mouse(at(100, 100));
    h.tick(kDt);
    CHECK_NEAR(h.alpha(), 2.0 / 3.0, 1e-5);
    for (int i = 0; i < 3; ++i) {
        h.on_mouse(at(100, 100));
        h.tick(kDt);
    }
    CHECK_EQ(h.alpha(), 1.0f);  // gekappt
}

TEST("input: HoverTimer setzt bei Bewegung oder Taste zurück") {
    HoverTimer h;
    auto settle = [&](MouseFrame m) {
        for (int i = 0; i < 10; ++i) {
            h.on_mouse(m);
            h.tick(0.05);
        }
    };
    settle(at(50, 60));
    CHECK(h.visible());
    h.on_mouse(at(51, 60));  // Bewegung
    h.tick(0.05);
    CHECK(!h.visible());
    CHECK_EQ(h.alpha(), 0.0f);
    CHECK_EQ(h.hover_seconds(), 0.0);
    settle(at(51, 60));
    CHECK(h.visible());
    h.on_mouse(at(51, 60, restta::platform::MouseLeft));  // Taste
    h.tick(0.05);
    CHECK(!h.visible());
    settle(at(51, 60, restta::platform::MouseLeft));
    CHECK(h.visible());
    h.on_mouse(at(51, 61, restta::platform::MouseLeft));
    h.tick(0.05);
    CHECK(!h.visible());
    // Grenze genau 0.15: noch nicht sichtbar (Vergleich echt größer).
    HoverTimer g;
    g.on_mouse(at(1, 1));
    g.tick(0.0);
    g.on_mouse(at(1, 1));
    g.tick(0.15);
    CHECK(!g.visible());
    g.on_mouse(at(1, 1));
    g.tick(0.001);
    CHECK(g.visible());
}
