// Tests für render/projection.h mit den Zahlen aus docs/engine/renderer.md 3.3 und 3.4.
#include "test.h"

#include "render/projection.h"

#include <cmath>
#include <cstdint>
#include <limits>

using namespace restta;
using namespace restta::render;

namespace {

// Nebel für polygon_vertex.
constexpr bool kFogOn = true;
constexpr bool kFogOff = false;

ProjectionTerms layer_terms(int index, float cx = 0.0f, float cy = 0.0f) {
    ViewParams v;
    apply_update(v, depth_layer_update(index, cx, cy));
    return derive_terms(v);
}

constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();

}  // namespace

TEST("render: Konstanten bitgenau aus der D3D.dll") {
    CHECK_NEAR(kFogThreshold, 0.997, 1e-7);
    CHECK_NEAR(kFogScale, 84999.4, 0.01);
    CHECK_NEAR(kAdditiveFadeScale, 333.331, 1e-4);
    CHECK_NEAR(kDepthBiasAdditive2, 0.0003, 1e-9);
    CHECK_NEAR(kDepthBiasAlpha7, 0.0001, 1e-9);
}

TEST("render: Tiefe an near und far für alle Tiefenebenen") {
    for (int i = 0; i < kDepthLayerCount; ++i) {
        const DepthLayer& l = depth_layer(i);
        const ProjectionTerms t = layer_terms(i);
        CHECK_NEAR(depth_at_distance(t, l.near_z), l.depth_min, 2e-7);
        CHECK_NEAR(depth_at_distance(t, l.far_z), l.depth_max, 2e-7);
        // Gleich über project() mit z = -Entfernung.
        CHECK_NEAR(project(t, {0, 0, -l.near_z}).depth, l.depth_min, 2e-7);
        CHECK_NEAR(project(t, {0, 0, -l.far_z}).depth, l.depth_max, 2e-7);
    }
}

TEST("render: Nebelbeginn bei Eintrag 6") {
    const ProjectionTerms t = layer_terms(6);
    // depth = a - b/d = 0.997  =>  d = b / (a - 0.997). Gerechnet: 177.99 (renderer.md 5.1 nennt 178.3, 3.4 "etwa
    // 178").
    const float start = t.depth_scale / (t.depth_offset - kFogThreshold);
    CHECK_NEAR(start, 177.99, 0.02);
    CHECK_EQ(int(fog_factor(depth_at_distance(t, 177.9f))), 255);
    CHECK_EQ(int(fog_factor(depth_at_distance(t, 178.1f))), 254);
    // Bei 500 (ferne Ebene, Tiefe 0.9999): Faktor 8.
    CHECK_EQ(int(fog_factor(depth_at_distance(t, 500.0f))), 8);
}

TEST("render: fog_factor Grenzen") {
    CHECK_EQ(int(fog_factor(0.997f)), 255);  // nur echt größer
    CHECK_EQ(int(fog_factor(std::nextafter(0.997f, 1.0f))), 254);
    CHECK_EQ(int(fog_factor(0.998f)), 169);  // (1 - 0.998) · 84999.4 = 169.997, abgeschnitten
    CHECK_EQ(int(fog_factor(0.9999f)), 8);
    CHECK_EQ(int(fog_factor(1.0f)), 0);
    CHECK_EQ(int(fog_factor(0.5f)), 255);
    CHECK_EQ(int(fog_factor(-1.0f)), 255);
    CHECK_EQ(int(fog_factor(kNaN)), 255);
    // ABWEICHUNG: hinter depth 1 voller Nebel statt umlaufendem Byte (Original: 1.0015 ergäbe -127, Byte 129).
    CHECK_EQ(int(fog_factor(1.0015f)), 0);
    CHECK_EQ(int(fog_factor(1.0001f)), 0);
}

TEST("render: Nebel je Modellknoten") {
    const ProjectionTerms t = layer_terms(6);
    CHECK_EQ(int(node_fog(t, 0.5f)), 255);  // vor near
    CHECK_EQ(int(node_fog(t, 1.0f)), 255);  // genau near
    CHECK_EQ(int(node_fog(t, kNaN)), 255);
    CHECK_EQ(int(node_fog(t, 100.0f)), 255);  // vor Nebelbeginn
    CHECK_EQ(int(node_fog(t, 500.5f)), 0);    // hinter far
    CHECK_EQ(int(node_fog(t, 500.0f)), 8);
    CHECK_EQ(int(node_fog(t, 300.0f)), int(fog_factor(depth_at_distance(t, 300.0f))));
    CHECK(node_fog(t, 300.0f) < 255);
}

TEST("render: additive Ausblendung") {
    CHECK_EQ(additive_fade(0.5f), 1.0f);
    CHECK_EQ(additive_fade(0.997f), 1.0f);
    // stetig bei 0.997: 0.003 · 333.331 = 0.99999
    CHECK_NEAR(additive_fade(std::nextafter(0.997f, 1.0f)), 1.0, 1e-4);
    CHECK_NEAR(additive_fade(0.9999f), 0.0333, 1e-4);
    CHECK_EQ(additive_fade(1.0f), 0.0f);
    CHECK_EQ(additive_fade(1.001f), 0.0f);  // ABWEICHUNG: nicht negativ
    CHECK_EQ(additive_fade(kNaN), 1.0f);

    const Argb c = argb(200, 200, 100, 50);
    CHECK_EQ(additive_colour(c, 0.5f), c);  // unverändert vor 0.997
    // 0.9985: Faktor 0.5, alle vier Kanäle (auch Alpha) halbiert.
    CHECK_EQ(additive_colour(c, 0.9985f), argb(100, 100, 50, 25));
    CHECK_EQ(additive_colour(c, 1.0f), 0u);
    CHECK_EQ(additive_colour(c, 1.2f), 0u);
}

TEST("render: Tiefenvorspannung nicht unter 0") {
    CHECK_EQ(depth_bias(BlendMode::Additive2), kDepthBiasAdditive2);
    CHECK_EQ(depth_bias(BlendMode::Alpha7), kDepthBiasAlpha7);
    CHECK_EQ(depth_bias(BlendMode::Opaque0), 0.0f);
    CHECK_EQ(depth_bias(BlendMode::Additive3), 0.0f);
    CHECK_EQ(depth_bias(BlendMode::Screen8), 0.0f);
    CHECK_NEAR(biased_depth(0.5f, BlendMode::Additive2), 0.4997, 1e-6);
    CHECK_NEAR(biased_depth(0.5f, BlendMode::Alpha7), 0.4999, 1e-6);
    CHECK_EQ(biased_depth(0.0002f, BlendMode::Additive2), 0.0f);
    CHECK_EQ(biased_depth(kDepthBiasAlpha7, BlendMode::Alpha7), 0.0f);  // gleich: 0
    CHECK_EQ(biased_depth(0.00005f, BlendMode::Alpha7), 0.0f);
    CHECK_EQ(biased_depth(0.3f, BlendMode::Opaque1), 0.3f);
    CHECK_EQ(biased_depth(-0.1f, BlendMode::Opaque0), 0.0f);  // auch ohne Vorspannung nicht negativ
    CHECK_EQ(biased_depth(kNaN, BlendMode::Additive2), 0.0f);
}

TEST("render: Projektion eines Punkts") {
    ViewParams v;
    apply_update(v, depth_layer_update(6, 320.0f, 240.0f));
    v.scale_x = 2.0f;
    v.scale_y = -3.0f;
    const ProjectionTerms t = derive_terms(v);
    const ScreenVertex s = project(t, {10.0f, 5.0f, -20.0f});
    CHECK_NEAR(s.rhw, 0.05, 1e-7);
    CHECK_NEAR(s.x, 2.0 * 10.0 * 0.05 + 320.0, 1e-4);  // 321
    CHECK_NEAR(s.y, -3.0 * 5.0 * 0.05 + 240.0, 1e-4);  // 239.25
    CHECK_NEAR(s.depth, depth_at_distance(t, 20.0f), 1e-7);
    CHECK_EQ(s.colour, 0xffffffffu);
    CHECK_EQ(int(s.fog), 255);
}

TEST("render: Bildschirmvertex (x87_physical_vertex)") {
    const ProjectionTerms t = layer_terms(0);
    const ScreenVertex s = screen_vertex(t, {10.7f, 20.2f, 2.0f});
    CHECK_EQ(s.x, 9.5f);  // ORIGINAL: trunc - 0.5
    CHECK_EQ(s.y, 19.5f);
    CHECK_EQ(s.rhw, 0.5f);
    CHECK_NEAR(s.depth, t.depth_offset - t.depth_scale * 0.5f, 1e-7);
    // Tiefe aus z wie bei der Projektion, z = near ergibt depth_min.
    CHECK_NEAR(screen_vertex(t, {0, 0, 1.0f}).depth, depth_layer(0).depth_min, 2e-7);
    // Abschneiden zur Null hin.
    CHECK_EQ(screen_vertex(t, {-3.7f, -0.2f, 1.0f}).x, -3.5f);
    CHECK_EQ(screen_vertex(t, {-3.7f, -0.2f, 1.0f}).y, -0.5f);
}

TEST("render: Vertices der Polygonarten") {
    const ProjectionTerms t = layer_terms(6, 320.0f, 240.0f);
    const PolyVertex far_v{{0, 0, -400.0f}, argb(255, 10, 20, 30), 0.25f, 0.75f};
    const ScreenVertex a = polygon_vertex(t, far_v, kFogOn);
    CHECK_EQ(a.colour, far_v.colour);
    CHECK_EQ(int(a.fog), int(fog_factor(a.depth)));
    CHECK(a.fog < 255);
    CHECK_EQ(a.u, 0.25f);
    CHECK_EQ(a.v, 0.75f);
    CHECK_EQ(int(polygon_vertex(t, far_v, kFogOff).fog), 255);

    const ScreenVertex b = additive_vertex(t, far_v);
    CHECK_EQ(int(b.fog), 255);
    CHECK(b.colour != far_v.colour);
    CHECK_EQ(b.colour, additive_colour(far_v.colour, b.depth));
    const PolyVertex near_v{{0, 0, -10.0f}, argb(255, 10, 20, 30), 0, 0};
    CHECK_EQ(additive_vertex(t, near_v).colour, near_v.colour);

    const ScreenVertex c = layer_vertex(t, near_v, BlendMode::Additive2);
    CHECK_NEAR(c.depth, project(t, near_v.pos).depth - kDepthBiasAdditive2, 1e-7);
    CHECK_EQ(int(c.fog), 255);

    const PolyVertex hud{{100.9f, 50.1f, 1.0f}, argb(128, 1, 2, 3), 0.5f, 0.5f};
    const ScreenVertex h = hud_vertex(t, hud);
    CHECK_EQ(h.x, 99.5f);
    CHECK_EQ(h.y, 49.5f);
    CHECK_EQ(h.colour, hud.colour);
    CHECK_EQ(int(h.fog), 255);

    const ScreenVertex l = line_vertex(t, {0, 0, -400.0f}, 0xff00ff00u);
    CHECK_EQ(l.colour, 0xff00ff00u);
    CHECK_EQ(int(l.fog), 255);
    CHECK_EQ(l.u, 0.0f);
}
