// Tests zu render/blend_state.h: Zustand je Mischart (docs/engine/renderer.md 3.5, Tabelle 4.2), Durchgangsflags,
// Nebelfarbe, Briefkasten, Abbildung Bildschirm zu Clip-Raum, Windung.
#include "test.h"

#include "render/blend_state.h"

#include <bit>
#include <cmath>
#include <cstdint>

using namespace restta;
using namespace restta::render;

namespace {

// Schalter von Durchgang 5 (Feld +0xc) für blend_state und blend_state_from_flags.
constexpr bool kPass5On = true;
constexpr bool kPass5Off = false;

ScreenVertex sv(float x, float y, float depth = 0.5f, float rhw = 1.0f) {
    ScreenVertex v;
    v.x = x;
    v.y = y;
    v.depth = depth;
    v.rhw = rhw;
    return v;
}

// Alle 13 Durchgänge mit einem Stand des Schalters von Durchgang 5.
void check_pass_flags(const uint32_t (&flags)[kPassCount], const BlendMode (&modes)[kPassCount], bool pass5) {
    for (int i = 0; i < kPassCount; ++i) {
        const auto s = blend_state_from_flags(flags[i], pass5);
        REQUIRE(s.has_value());
        CHECK(*s == blend_state(modes[i], pass5));
    }
}

}  // namespace

TEST("render: Mischart 0 und 1, ONE/ZERO mit Tiefe") {
    const BlendState s1 = blend_state(BlendMode::Opaque1, kPass5Off);
    CHECK(s1.src == BlendFactor::One);
    CHECK(s1.dst == BlendFactor::Zero);
    CHECK(s1.depth_write);
    CHECK_EQ(s1.depth_offset, 0.0f);
    CHECK_EQ(int(s1.zbias), 0);
    CHECK(s1.wrap == TextureWrap::Clamp);
    CHECK(s1.filter == TextureFilter::Linear);
    CHECK(s1.mipmaps);
    CHECK(!s1.square_fog_colour);
    // Mischart 1 hängt nicht am Schalter von Durchgang 5.
    CHECK(blend_state(BlendMode::Opaque1, kPass5On) == s1);
    // Mischart 0 ohne Durchgang 5 ist gleich Mischart 1.
    CHECK(blend_state(BlendMode::Opaque0, kPass5Off) == s1);
}

TEST("render: Mischart 0 multipliziert mit Durchgang 5 (ORIGINAL)") {
    // feature_set_render_state_100093a0: SRCBLEND 9 (DESTCOLOR), solange Feld +0xc von Durchgang 5 gesetzt ist.
    const BlendState s = blend_state(BlendMode::Opaque0, kPass5On);
    CHECK(s.src == BlendFactor::DstColor);
    CHECK(s.dst == BlendFactor::Zero);
    CHECK(s.depth_write);
    CHECK_EQ(int(s.zbias), 0);
    CHECK(s.wrap == TextureWrap::Clamp);
}

TEST("render: Mischart 2 und 3, additiv ohne Tiefe schreiben") {
    const BlendState s2 = blend_state(BlendMode::Additive2, kPass5On);
    CHECK(s2.src == BlendFactor::One);
    CHECK(s2.dst == BlendFactor::One);
    CHECK(!s2.depth_write);
    CHECK_EQ(int(s2.zbias), 1);
    CHECK_EQ(std::bit_cast<uint32_t>(s2.depth_offset), 0x399d4952u);  // 0.0003, render_polygon_biased_1000aa00
    CHECK_NEAR(s2.depth_offset, 0.0003, 1e-9);
    CHECK(s2.wrap == TextureWrap::Clamp);
    CHECK(s2.filter == TextureFilter::Linear);
    CHECK(s2.mipmaps);
    CHECK(!s2.square_fog_colour);

    const BlendState s3 = blend_state(BlendMode::Additive3, kPass5Off);
    CHECK(s3.src == BlendFactor::One);
    CHECK(s3.dst == BlendFactor::One);
    CHECK(!s3.depth_write);
    CHECK_EQ(int(s3.zbias), 16);
    CHECK_EQ(s3.depth_offset, 0.0f);
    CHECK(s3.wrap == TextureWrap::Clamp);
    CHECK(blend_state(BlendMode::Additive3, kPass5On) == s3);
}

TEST("render: Mischart 6, 7 und 8, Alpha") {
    const BlendState s6 = blend_state(BlendMode::Alpha6, kPass5On);
    CHECK(s6.src == BlendFactor::SrcAlpha);
    CHECK(s6.dst == BlendFactor::OneMinusSrcAlpha);
    CHECK(s6.depth_write);
    CHECK_EQ(int(s6.zbias), 0);
    CHECK_EQ(s6.depth_offset, 0.0f);
    CHECK(s6.wrap == TextureWrap::Repeat);
    CHECK(s6.filter == TextureFilter::Linear);
    CHECK(s6.mipmaps);
    CHECK(s6.square_fog_colour);

    const BlendState s7 = blend_state(BlendMode::Alpha7, kPass5On);
    CHECK(s7.src == BlendFactor::SrcAlpha);
    CHECK(s7.dst == BlendFactor::OneMinusSrcAlpha);
    CHECK(!s7.depth_write);
    CHECK_EQ(int(s7.zbias), 15);
    CHECK_EQ(std::bit_cast<uint32_t>(s7.depth_offset), 0x38d1b717u);  // 0.0001
    CHECK(s7.wrap == TextureWrap::Repeat);
    CHECK(s7.filter == TextureFilter::Linear);
    CHECK(!s7.square_fog_colour);

    const BlendState s8 = blend_state(BlendMode::Screen8, kPass5On);
    CHECK(s8.src == BlendFactor::SrcAlpha);
    CHECK(s8.dst == BlendFactor::OneMinusSrcAlpha);
    CHECK(s8.depth_write);
    CHECK_EQ(int(s8.zbias), 0);
    CHECK(s8.wrap == TextureWrap::Clamp);
    CHECK(s8.filter == TextureFilter::Nearest);
    CHECK(!s8.mipmaps);
    CHECK(!s8.square_fog_colour);
}

TEST("render: Mischart aus Durchgangsflags") {
    // Flags der 13 Durchgänge (display_create_10003110, renderer.md 3.5) gegen die Mischart in Byte 0.
    const uint32_t flags[kPassCount] = {0x3000001, 0x2000002, 0x2000000, 0x2000007, 0x2000003, 0x1000001, 2,
                                        0,         3,         0x60506,   8,         7,         0x4060506};
    const BlendMode modes[kPassCount] = {
        BlendMode::Opaque1, BlendMode::Additive2, BlendMode::Opaque0, BlendMode::Alpha7,    BlendMode::Additive3,
        BlendMode::Opaque1, BlendMode::Additive2, BlendMode::Opaque0, BlendMode::Additive3, BlendMode::Alpha6,
        BlendMode::Screen8, BlendMode::Alpha7,    BlendMode::Alpha6};
    for (int pass5 = 0; pass5 < 2; ++pass5) check_pass_flags(flags, modes, pass5 != 0);
    // Mischart 6 nimmt die Faktoren aus Byte 1 und 2 (hier ONE/ONE statt SRCALPHA/INVSRCALPHA).
    const auto custom = blend_state_from_flags(0x020206, kPass5Off);
    REQUIRE(custom.has_value());
    CHECK(custom->src == BlendFactor::One);
    CHECK(custom->dst == BlendFactor::One);
    CHECK(custom->wrap == TextureWrap::Repeat);
    CHECK(custom->square_fog_colour);
    // Mischarten, die das Original nicht setzt, und Faktoren ohne Gegenstück.
    CHECK(!blend_state_from_flags(4, kPass5Off).has_value());
    CHECK(!blend_state_from_flags(5, kPass5Off).has_value());
    CHECK(!blend_state_from_flags(9, kPass5Off).has_value());
    CHECK(!blend_state_from_flags(0x0b0506, kPass5Off).has_value());
    CHECK(!blend_state_from_flags(0x000006, kPass5Off).has_value());
}

TEST("render: D3DBLEND-Werte") {
    CHECK(blend_factor_from_d3d(1) == BlendFactor::Zero);
    CHECK(blend_factor_from_d3d(2) == BlendFactor::One);
    CHECK(blend_factor_from_d3d(5) == BlendFactor::SrcAlpha);
    CHECK(blend_factor_from_d3d(6) == BlendFactor::OneMinusSrcAlpha);
    CHECK(blend_factor_from_d3d(9) == BlendFactor::DstColor);
    CHECK(blend_factor_from_d3d(10) == BlendFactor::OneMinusDstColor);
    CHECK(!blend_factor_from_d3d(0).has_value());
    CHECK(!blend_factor_from_d3d(11).has_value());
    CHECK(!blend_factor_from_d3d(13).has_value());
}

TEST("render: Nebelfarbe quadriert bei Mischart 6 (ORIGINAL)") {
    // Rechnung wie feature_set_render_state_100093a0: c · (1/255) quadriert, mal 255, gerundet über + 2^23.
    for (int c = 0; c < 256; ++c) {
        const float k = std::bit_cast<float>(0x3b808081u);  // 1/255 als float, [0x100231bc]
        const float t = static_cast<float>(c) * k;
        const float r = t * t * 255.0f;
        const float rounded = (r + 8388608.0f) - 8388608.0f;  // [0x10028808] = 2^23
        const Argb in = argb(0, uint8_t(c), uint8_t(c), uint8_t(c));
        const Argb out = square_fog_colour(in);
        CHECK_EQ(int(argb_r(out)), int(rounded));
        CHECK_EQ(int(argb_g(out)), int(rounded));
        CHECK_EQ(int(argb_b(out)), int(rounded));
    }
    // Grundfarbe 0xca6138: 202 -> 160, 97 -> 37, 56 -> 12.
    CHECK_EQ(square_fog_colour(kDefaultFogColour), argb(0, 160, 37, 12));
    CHECK_EQ(square_fog_colour(0xffffffffu), 0xffffffffu);
    CHECK_EQ(effective_fog_colour(blend_state(BlendMode::Alpha6, kPass5On), kDefaultFogColour), argb(0, 160, 37, 12));
    CHECK_EQ(effective_fog_colour(blend_state(BlendMode::Alpha7, kPass5On), kDefaultFogColour), kDefaultFogColour);
    CHECK_EQ(effective_fog_colour(blend_state(BlendMode::Opaque1, kPass5On), kDefaultFogColour), kDefaultFogColour);
}

TEST("render: Briefkasten") {
    CHECK(letterbox(640, 480, 640, 480) == (ViewportRect{0, 0, 640, 480}));
    CHECK(letterbox(1280, 960, 640, 480) == (ViewportRect{0, 0, 1280, 960}));
    // 16:9-Bildschirm, 4:3-Fläche: Ränder links und rechts.
    CHECK(letterbox(1920, 1080, 640, 480) == (ViewportRect{240, 0, 1440, 1080}));
    // 4:3-Fenster, 16:9-Fläche: Ränder oben und unten.
    CHECK(letterbox(640, 480, 640, 360) == (ViewportRect{0, 60, 640, 360}));
    // Ungerader Rest: oben (von oben gezählt) abgerundet, das übrige Pixel unten.
    CHECK(letterbox(640, 481, 640, 360) == (ViewportRect{0, 61, 640, 360}));
    CHECK(letterbox(0, 480, 640, 480) == (ViewportRect{0, 0, 0, 480}));
    CHECK(letterbox(640, 480, 0, 0) == (ViewportRect{0, 0, 640, 480}));
}

TEST("render: Bildschirm zu Clip-Raum mit halbem Pixel") {
    // Direct3D-7-Koordinate -0.5 ist die linke Kante von Pixel 0, also NDC -1; 639.5 die rechte Kante von Pixel 639.
    vec4 p = screen_to_clip(sv(-0.5f, -0.5f, 0.0f), 640, 480);
    CHECK_NEAR(p.x, -1.0, 1e-6);
    CHECK_NEAR(p.y, 1.0, 1e-6);
    CHECK_NEAR(p.z, -1.0, 1e-6);
    CHECK_NEAR(p.w, 1.0, 1e-6);
    p = screen_to_clip(sv(639.5f, 479.5f, 1.0f), 640, 480);
    CHECK_NEAR(p.x, 1.0, 1e-6);
    CHECK_NEAR(p.y, -1.0, 1e-6);
    CHECK_NEAR(p.z, 1.0, 1e-6);
    // Pixelmitte (Direct3D ganzzahlig) landet auf der GL-Pixelmitte: x = 0 -> Fensterkoordinate 0.5.
    p = screen_to_clip(sv(0.0f, 0.0f), 640, 480);
    CHECK_NEAR((p.x + 1.0) * 320.0, 0.5, 1e-4);
    CHECK_NEAR((1.0 - p.y) * 240.0, 0.5, 1e-4);
    // rhw: Clip-Koordinaten durch rhw geteilt, nach der Division durch w wieder dieselbe NDC-Position.
    const vec4 a = screen_to_clip(sv(100.0f, 200.0f, 0.25f, 1.0f), 640, 480);
    const vec4 b = screen_to_clip(sv(100.0f, 200.0f, 0.25f, 0.125f), 640, 480);
    CHECK_NEAR(b.w, 8.0, 1e-6);
    CHECK_NEAR(b.x / b.w, a.x, 1e-6);
    CHECK_NEAR(b.y / b.w, a.y, 1e-6);
    CHECK_NEAR(b.z / b.w, a.z, 1e-6);
}

TEST("render: Rückseiten-Testdreieck im Uhrzeigersinn") {
    // renderer.md 4.2: A(320,50) B(500,400) C(140,400), Kreuzprodukt in y-unten-Koordinaten +126000.
    const ScreenVertex a = sv(320, 50), b = sv(500, 400), c = sv(140, 400);
    CHECK_NEAR(screen_cross(a, b, c), 126000.0, 1e-3);
    CHECK(culled_cw(a, b, c));
    CHECK(!culled_cw(a, c, b));
    // Nach der Abbildung in den Clip-Raum ist die Windung in GL (y nach oben) negativ, also Rückseite bei
    // glFrontFace(GL_CCW): Direct3D CULL_CW und GL_BACK entfernen dasselbe Dreieck.
    const vec4 pa = screen_to_clip(a, 640, 480), pb = screen_to_clip(b, 640, 480), pc = screen_to_clip(c, 640, 480);
    const float gl_cross = (pb.x - pa.x) * (pc.y - pa.y) - (pb.y - pa.y) * (pc.x - pa.x);
    CHECK(gl_cross < 0.0f);
}
