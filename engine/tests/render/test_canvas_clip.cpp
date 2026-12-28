// Tests für render/canvas_clip.h: Ecken wie quad_submit_53a900, Beschneiden wie sprite_quad_clipped_in_rect_53b120
// (UV anteilig), Drehen wie quad_rotated_draw_53aa40, Tiefe der Ebenen aus der Tabelle 0x560990.
#include "../test.h"

#include <cmath>
#include <vector>

#include "render/canvas_clip.h"
#include "render/projection.h"
#include "render/scene_state.h"

using namespace restta;
using namespace restta::render;

namespace {

bool is_near(float a, float b, float eps = 1e-4f) {
    return std::fabs(a - b) <= eps;
}

bool same_rect(const ClipRect& a, const ClipRect& b, float eps = 1e-5f) {
    return is_near(a.x0, b.x0, eps) && is_near(a.y0, b.y0, eps) && is_near(a.x1, b.x1, eps) && is_near(a.y1, b.y1, eps);
}

}  // namespace

TEST("render: Canvas-Ecken in der Reihenfolge von quad_submit_53a900") {
    const auto c = quad_corners({10, 20, 16, 28}, {0.25f, 0.5f, 0.5f, 0.75f});
    CHECK(c[0] == (CanvasVertex{10, 20, 0.25f, 0.5f}));   // links oben
    CHECK(c[1] == (CanvasVertex{10, 28, 0.25f, 0.75f}));  // links unten
    CHECK(c[2] == (CanvasVertex{16, 28, 0.5f, 0.75f}));   // rechts unten
    CHECK(c[3] == (CanvasVertex{16, 20, 0.5f, 0.5f}));    // rechts oben
}

TEST("render: Canvas-Beschneiden innen unverändert") {
    ClipRect d, t;
    REQUIRE(clip_quad({{2, 3, 8, 9}, {0, 0, 1, 1}}, {0, 0, 640, 480}, &d, &t));
    CHECK(same_rect(d, {2, 3, 8, 9}));
    CHECK(same_rect(t, {0, 0, 1, 1}));
}

TEST("render: Canvas-Beschneiden rechnet UV anteilig wie 0x53b120") {
    ClipRect d, t;
    // Eine Kante: halbe Breite links weg, halbes u weg.
    REQUIRE(clip_quad({{0, 0, 10, 10}, {0, 0, 1, 1}}, {5, 0, 20, 20}, &d, &t));
    CHECK(same_rect(d, {5, 0, 10, 10}));
    CHECK(same_rect(t, {0.5f, 0, 1, 1}));
    // Alle vier Kanten, UV-Ausschnitt nicht ab 0.
    REQUIRE(clip_quad({{0, 0, 10, 10}, {0.2f, 0.4f, 0.6f, 0.8f}}, {2, 1, 8, 9}, &d, &t));
    CHECK(same_rect(d, {2, 1, 8, 9}));
    CHECK(is_near(t.x0, 0.2f + 2 * 0.4f / 10));  // links u0 + (x0 - x) * du / w
    CHECK(is_near(t.y0, 0.4f + 1 * 0.4f / 10));  // oben
    CHECK(is_near(t.y1, 0.8f - 1 * 0.4f / 10));  // unten v1 - (y + h - y1) * dv / h
    CHECK(is_near(t.x1, 0.6f - 2 * 0.4f / 10));  // rechts
}

TEST("render: Canvas-Beschneiden ganz außerhalb und an der Kante zeichnet nichts") {
    ClipRect d, t;
    const ClipRect clip{100, 100, 200, 200};
    CHECK(!clip_quad({{0, 0, 10, 10}, {0, 0, 1, 1}}, clip, &d, &t));        // ganz links oben
    CHECK(!clip_quad({{300, 150, 310, 160}, {0, 0, 1, 1}}, clip, &d, &t));  // ganz rechts
    CHECK(!clip_quad({{90, 150, 100, 160}, {0, 0, 1, 1}}, clip, &d, &t));   // berührt links
    CHECK(!clip_quad({{200, 150, 210, 160}, {0, 0, 1, 1}}, clip, &d, &t));  // berührt rechts
    CHECK(!clip_quad({{150, 200, 160, 210}, {0, 0, 1, 1}}, clip, &d, &t));  // berührt unten
    CHECK(!clip_quad({{150, 150, 150, 160}, {0, 0, 1, 1}}, clip, &d, &t));  // leer
    // Ein Pixel über der Kante: ein Pixel breit, ein Zehntel des u.
    REQUIRE(clip_quad({{91, 150, 101, 160}, {0, 0, 1, 1}}, clip, &d, &t));
    CHECK(same_rect(d, {100, 150, 101, 160}));
    CHECK(is_near(t.x0, 0.9f));
    CHECK(is_near(t.x1, 1.0f));
}

TEST("render: Canvas-Drehung im Uhrzeigersinn wie 0x53aa40") {
    const float half_pi = 1.57079632679f;
    const auto c = rotate_corners(quad_corners({10, 10, 20, 12}, {0, 0, 1, 1}), half_pi, 10, 10);
    // x' = x cos - y sin, y' = x sin + y cos um den Drehpunkt: rechts wird unten (y nach unten).
    CHECK(is_near(c[0].x, 10) && is_near(c[0].y, 10));  // Drehpunkt bleibt
    CHECK(is_near(c[3].x, 10) && is_near(c[3].y, 20));  // (20, 10) -> (10, 20)
    CHECK(is_near(c[1].x, 8) && is_near(c[1].y, 10));   // (10, 12) -> (8, 10)
    CHECK(is_near(c[2].x, 8) && is_near(c[2].y, 20));
    CHECK(c[3].u == 1 && c[3].v == 0);  // UV wandert mit der Ecke
    // Winkel 0 lässt alles, wie es ist.
    const auto same = rotate_corners(quad_corners({1, 2, 3, 4}, {0, 0, 1, 1}), 0.0f, 50, 50);
    CHECK(same == quad_corners({1, 2, 3, 4}, {0, 0, 1, 1}));
}

TEST("render: Canvas-Polygonschnitt achsparallel gleich clip_quad") {
    const ClipRect dst{0, 0, 10, 10}, uv{0.2f, 0.4f, 0.6f, 0.8f}, clip{2, 1, 8, 9};
    ClipRect d, t;
    REQUIRE(clip_quad({dst, uv}, clip, &d, &t));
    const auto c = quad_corners(dst, uv);
    const ClipPolygon p = clip_polygon(c, clip);
    REQUIRE(p.count == 4);
    for (const CanvasVertex& q : p.vertices()) {
        // Jede Ecke ist eine Ecke von clip_quad mit passendem UV.
        bool found = false;
        for (const CanvasVertex& e : quad_corners(d, t)) {
            if (is_near(q.x, e.x) && is_near(q.y, e.y) && is_near(q.u, e.u) && is_near(q.v, e.v)) found = true;
        }
        CHECK(found);
    }
    CHECK(clip_polygon(c, {20, 20, 30, 30}).count == 0);  // ganz außerhalb
    CHECK(clip_polygon(c, {10, 0, 30, 10}).count == 0);   // berührt nur die Kante
}

TEST("render: Canvas-Polygonschnitt eines gedrehten Vierecks") {
    // Quadrat 20 x 20 um seine Mitte (50, 50) um 45 Grad gedreht, an der Mitte senkrecht geschnitten.
    const ClipRect dst{40, 40, 60, 60}, uv{0, 0, 1, 1};
    const float a = 0.785398163f;
    const auto c = rotate_corners(quad_corners(dst, uv), a, 50, 50);
    const ClipRect clip{0, 0, 50, 100};
    const ClipPolygon p = clip_polygon(c, clip);
    REQUIRE(p.count >= 3);
    CHECK(p.count <= kMaxCanvasVertices);
    float area2 = 0;
    for (size_t i = 0; i < p.count; ++i) {
        const CanvasVertex& q = p.v[i];
        CHECK(q.x <= 50.0001f);
        // UV ist affin in der Lage: zurückdrehen und gegen das ungedrehte Viereck rechnen.
        const float dx = q.x - 50, dy = q.y - 50;
        const float lx = dx * std::cos(-a) - dy * std::sin(-a) + 50;
        const float ly = dx * std::sin(-a) + dy * std::cos(-a) + 50;
        CHECK(is_near(q.u, (lx - 40) / 20, 1e-3f));
        CHECK(is_near(q.v, (ly - 40) / 20, 1e-3f));
        const CanvasVertex& r = p.v[(i + 1) % p.count];
        area2 += q.x * r.y - r.x * q.y;
    }
    // Halbe Fläche des Quadrats (400 / 2), doppelt gezählt 400.
    CHECK(is_near(std::fabs(area2), 400.0f, 0.05f));
}

TEST("render: Canvas-Ebenen aus der Tabelle 0x560990, größerer Schlüssel weiter vorn") {
    CHECK(is_near(layer_depth(1100), 0.001f, 1e-6f));
    CHECK(is_near(layer_depth(1000), 0.009f, 1e-6f));
    CHECK(is_near(layer_depth(900), 0.04f, 1e-6f));
    CHECK(is_near(layer_depth(300), 0.08f, 1e-6f));  // kleinster Tiefenbeginn der Einträge 3, 4, 7
    CHECK(is_near(layer_depth(200), 0.17f, 1e-6f));  // Einträge 5 (0.17) und 8 (0.2)
    CHECK(is_near(layer_depth(100), 0.2f, 1e-6f));   // Einträge 6 und 9 (0.75)
    CHECK(is_near(layer_depth(0), 0.9999f, 1e-6f));
    CHECK(is_near(layer_depth(-5), 0.9999f, 1e-6f));
    CHECK(is_near(layer_depth(5000), 0.001f, 1e-6f));
    CHECK(is_near(layer_depth(250), 0.125f, 1e-5f));  // linear zwischen 200 und 300
    for (int k = -10; k < 1300; ++k) CHECK(layer_depth(k + 1) <= layer_depth(k));
    // Die Tabelle selbst: Schlüssel 1100 hat den kleinsten Tiefenbereich, 100 den hinteren.
    CHECK(depth_layers()[0].priority == 1100 && depth_layers()[0].depth_min < depth_layers()[6].depth_min);
}

TEST("render: Canvas-Tiefe über pos.z trifft die Tiefe von hud_vertex") {
    const ProjectionTerms t = derive_terms(ViewParams{});
    for (const float depth : {0.0f, 0.001f, 0.08f, 0.125f, 0.5f, 0.9999f}) {
        const float z = depth_to_screen_z(t, depth);
        CHECK(z > 0);
        const ScreenVertex s = hud_vertex(t, PolyVertex{vec3{10, 20, z}, 0xffffffff, 0, 0});
        CHECK(is_near(s.depth, depth, 1e-5f));
    }
    // Eigene Ansicht (Eintrag 7 der Tabelle: near 1, far 2, Tiefe 0.08..0.19).
    ViewParams v;
    apply_update(v, depth_layer_update(7, 320, 240));
    const ProjectionTerms t7 = derive_terms(v);
    CHECK(is_near(depth_to_screen_z(t7, 0.08f), 1.0f, 1e-4f));
    CHECK(is_near(depth_to_screen_z(t7, 0.19f), 2.0f, 1e-3f));
    // Unbrauchbare Terme: 1.0.
    const ProjectionTerms bad;
    CHECK(depth_to_screen_z(bad, 0.5f) == 1.0f);
}
