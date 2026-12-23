// Höhenfeld mit erfundenen Gittern (docs/engine/welt-terrain.md 5.1). Prüfungen an echten Karten folgen mit dem
// Kartenleser (w3-terrain).
#include "test.h"

#include "core/random.h"
#include "world/heightfield.h"
#include "world/units.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

float frand(MsvcRand& r) {
    return static_cast<float>(r.next()) / static_cast<float>(MsvcRand::kMax);
}

HeightfieldDesc make_desc(uint32_t cx, uint32_t cy, uint32_t seed, float step = kGridStep) {
    HeightfieldDesc d;
    d.cells_x = cx;
    d.cells_y = cy;
    d.step = step;
    const uint32_t px = cx * 4 + 1, py = cy * 4 + 1;
    MsvcRand r(seed);
    d.heights.resize(static_cast<size_t>(px) * py);
    d.colours.resize(d.heights.size());
    for (uint32_t y = 0; y < py; ++y) {
        for (uint32_t x = 0; x < px; ++x) {
            const float h = 10.0f + 3.0f * std::sin(static_cast<float>(x) * 0.3f) +
                            2.0f * std::cos(static_cast<float>(y) * 0.2f) + 4.0f * frand(r);
            d.heights[y * px + x] = h;
            d.colours[y * px + x] = 0xff000000u | (static_cast<uint32_t>(r.next() & 0xff) << 16) |
                                    (static_cast<uint32_t>(r.next() & 0xff) << 8) |
                                    static_cast<uint32_t>(r.next() & 0xff);
        }
    }
    return d;
}

Heightfield make_field(const HeightfieldDesc& d) {
    Heightfield h;
    const Status s = h.build(d);
    if (!s.ok()) test::fail(__FILE__, __LINE__, "build: " + s.error());
    return h;
}

// Unabhängige Dreieckswahl nach der Regel der Spezifikation: gerades Quadrat Diagonale a-c, ungerades b-d; Ebene
// durch die drei Eckpunkte.
float expected_height(const HeightfieldDesc& d, float x, float y) {
    const uint32_t px = d.cells_x * 4 + 1;
    const uint32_t sx = static_cast<uint32_t>(x / d.step), sy = static_cast<uint32_t>(y / d.step);
    const float fx = x / d.step - static_cast<float>(sx), fy = y / d.step - static_cast<float>(sy);
    auto point = [&](uint32_t gx, uint32_t gy) {
        return vec3{static_cast<float>(gx) * d.step, static_cast<float>(gy) * d.step, d.heights[gy * px + gx]};
    };
    const vec3 a = point(sx, sy), b = point(sx + 1, sy), c = point(sx + 1, sy + 1), dd = point(sx, sy + 1);
    vec3 t0, t1, t2;
    if (((sx + sy) % 2) == 0) {
        if (fy >= fx) {
            t0 = a;
            t1 = dd;
            t2 = c;
        } else {
            t0 = a;
            t1 = c;
            t2 = b;
        }
    } else {
        if (fy >= 1.0f - fx) {
            t0 = b;
            t1 = dd;
            t2 = c;
        } else {
            t0 = a;
            t1 = dd;
            t2 = b;
        }
    }
    const vec3 n = cross(t1 - t0, t2 - t0);
    return t0.z - (n.x * (x - t0.x) + n.y * (y - t0.y)) / n.z;
}

// Höhe am Gitterpunkt (gx, gy) gleich der Eingabe.
void check_grid_point(const Heightfield& h, const HeightfieldDesc& d, uint32_t gx, uint32_t gy) {
    const auto z = h.height_at(static_cast<float>(gx) * 5.0f, static_cast<float>(gy) * 5.0f);
    REQUIRE(z.has_value());
    CHECK_NEAR(*z, d.heights[gy * h.points_x() + gx], 1e-4);
}

// Mitte des Quadrats (sx, sy) im Schachbrett mit Schritt 4 liegt auf 0.
void check_square_centre_flat(const Heightfield& h, uint32_t sx, uint32_t sy) {
    const auto z = h.height_at(static_cast<float>(sx) * 4.0f + 2.0f, static_cast<float>(sy) * 4.0f + 2.0f);
    REQUIRE(z.has_value());
    CHECK_NEAR(*z, 0.0f, 1e-5);
}

// Oberflächen-UV aller 8 Ausrichtungen an einem Gitterpunkt (Spalte col, Zeile row).
void check_surface_uv(int row, int col) {
    const float n = static_cast<float>(col) * 0.25f, m = static_cast<float>(row) * 0.25f;
    const vec2 want[8] = {{n, 1 - m},     {1 - m, 1 - n}, {n, m},     {1 - m, n},
                          {1 - n, 1 - m}, {m, 1 - n},     {1 - n, m}, {m, n}};
    for (uint32_t o = 0; o < 8; ++o) {
        const vec2 got = surface_uv(o, row, col);
        CHECK_NEAR(got.x, want[o].x, 1e-6);
        CHECK_NEAR(got.y, want[o].y, 1e-6);
    }
}

}  // namespace

TEST("world: Einheiten und Dateimatrix") {
    CHECK_NEAR(cm_to_m(500.0f), 5.0f, 1e-6);
    CHECK_NEAR(kCellEdge, 20.0f, 0.0);
    CHECK_NEAR(kHalfCellEdge, 10.0f, 0.0);
    // Datei: Zeilenvektor, zeilenweise, Drehung 90 Grad um z und Verschiebung (100, 200, 300) cm in der 4. Zeile.
    const float f[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 100, 200, 300, 1};
    const mat4 m = matrix_from_file(f);
    const vec3 p_m{2.0f, 3.0f, 4.0f};
    // Von Hand: (p_cm, 1) · F, dann mal 0.01.
    const float pc[4] = {p_m.x * 100.0f, p_m.y * 100.0f, p_m.z * 100.0f, 1.0f};
    float row[3] = {0, 0, 0};
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 4; ++i) row[j] += pc[i] * f[i * 4 + j];
    const vec3 q = transform_point(m, p_m);
    CHECK_NEAR(q.x, row[0] * 0.01f, 1e-5);
    CHECK_NEAR(q.y, row[1] * 0.01f, 1e-5);
    CHECK_NEAR(q.z, row[2] * 0.01f, 1e-5);
    CHECK_NEAR(q.x, -3.0f + 1.0f, 1e-5);  // x' = -y + 1
    CHECK_NEAR(q.y, 2.0f + 2.0f, 1e-5);   // y' = x + 2
}

TEST("world: Höhenfeld prüft Größen") {
    Heightfield h;
    HeightfieldDesc d = make_desc(3, 2, 1);
    CHECK(h.build(d).ok());
    CHECK_EQ(h.points_x(), 13u);
    CHECK_EQ(h.points_y(), 9u);
    HeightfieldDesc bad = d;
    bad.heights.pop_back();
    CHECK(!h.build(bad).ok());
    bad = d;
    bad.colours.resize(3);
    CHECK(!h.build(bad).ok());
    bad = d;
    bad.surface.resize(5);  // 6 Zellen
    CHECK(!h.build(bad).ok());
    bad = d;
    bad.cells_x = 0;
    CHECK(!h.build(bad).ok());
    bad = make_desc(65, 1, 1);  // 261 Punkte in x
    CHECK(!h.build(bad).ok());
    // Ohne Farben gilt die Vorgabe aus fn_544720.
    d.colours.clear();
    REQUIRE(h.build(d).ok());
    CHECK_EQ(h.point_colour(5, 5), kDefaultPointColour);
    CHECK_EQ(h.cell_surface(2, 1), 0u);
}

TEST("world: Höhe an Gitterpunkten gleich Eingabe") {
    const HeightfieldDesc d = make_desc(7, 5, 11);
    const Heightfield h = make_field(d);
    for (uint32_t gy = 0; gy < h.points_y(); ++gy)
        for (uint32_t gx = 0; gx < h.points_x(); ++gx) check_grid_point(h, d, gx, gy);
}

TEST("world: Höhe zwischen Punkten liegt auf der Dreiecksebene") {
    const HeightfieldDesc d = make_desc(7, 5, 12);
    const Heightfield h = make_field(d);
    MsvcRand r(99);
    for (int i = 0; i < 5000; ++i) {
        const float x = frand(r) * 139.99f, y = frand(r) * 99.99f;
        const auto z = h.height_at(x, y);
        REQUIRE(z.has_value());
        CHECK_NEAR(*z, expected_height(d, x, y), 2e-3);
        const auto n = h.normal_at(x, y);
        REQUIRE(n.has_value());
        CHECK_NEAR(length(*n), 1.0f, 1e-5);
        CHECK(n->z > 0.0f);
    }
}

TEST("world: Diagonale wechselt im Schachbrett") {
    // Punkte mit ungerader Summe x + y liegen 10 m hoch, die übrigen auf 0. Gerade Quadrate haben die Diagonale a-c,
    // ungerade b-d; beide Diagonalen verbinden dann Punkte auf 0, die Mitte jedes Quadrats liegt also auf 0. Mit der
    // falschen Diagonale käme 10 heraus.
    HeightfieldDesc d;
    d.cells_x = 2;
    d.cells_y = 2;
    d.step = 4.0f;  // Kehrwert 0.25 genau, Anteile ohne Rundung
    d.heights.resize(9 * 9);
    for (uint32_t y = 0; y < 9; ++y)
        for (uint32_t x = 0; x < 9; ++x) d.heights[y * 9 + x] = ((x + y) & 1u) ? 10.0f : 0.0f;
    const Heightfield h = make_field(d);
    for (uint32_t sy = 0; sy < 8; ++sy)
        for (uint32_t sx = 0; sx < 8; ++sx) check_square_centre_flat(h, sx, sy);
    // Auf der Diagonale (fx = fy bzw. fy = 1 - fx) gewinnt wie im Original das Dreieck mit >= (Dreieck 1).
    const HeightfieldDesc e = make_desc(1, 1, 5, 4.0f);
    const Heightfield g = make_field(e);
    auto tri_normal = [&](uint32_t sx, uint32_t sy, int k) {
        const auto t = g.square_triangles(sx, sy)[static_cast<size_t>(k)];
        const vec3 n = normalize(cross(t[1] - t[0], t[2] - t[0]));
        return n.z < 0.0f ? -n : n;
    };
    const auto n_even = g.normal_at(1.0f, 1.0f);  // Quadrat (0, 0), fx = fy = 0.25
    REQUIRE(n_even.has_value());
    CHECK(near_equal(n_even->x, tri_normal(0, 0, 1).x) && near_equal(n_even->y, tri_normal(0, 0, 1).y));
    const auto n_even_low = g.normal_at(1.0f, 0.5f);  // fy < fx: Dreieck 0
    CHECK(near_equal(n_even_low->x, tri_normal(0, 0, 0).x) && near_equal(n_even_low->y, tri_normal(0, 0, 0).y));
    const auto n_odd = g.normal_at(4.0f + 3.0f, 1.0f);  // Quadrat (1, 0), fx = 0.75, fy = 0.25 = 1 - fx
    REQUIRE(n_odd.has_value());
    CHECK(near_equal(n_odd->x, tri_normal(1, 0, 1).x) && near_equal(n_odd->y, tri_normal(1, 0, 1).y));
    const auto n_odd_low = g.normal_at(4.0f + 2.0f, 1.0f);  // fy < 1 - fx: Dreieck 0
    CHECK(near_equal(n_odd_low->x, tri_normal(1, 0, 0).x) && near_equal(n_odd_low->y, tri_normal(1, 0, 0).y));
}

TEST("world: Höhe außerhalb leer, obere Kante begrenzt") {
    const HeightfieldDesc d = make_desc(3, 2, 7);
    const Heightfield h = make_field(d);
    CHECK(!h.height_at(-0.001f, 10.0f).has_value());
    CHECK(!h.height_at(10.0f, -0.001f).has_value());
    CHECK(!h.height_at(60.01f, 10.0f).has_value());
    CHECK(!h.height_at(10.0f, 40.01f).has_value());
    CHECK(!h.height_at(std::nanf(""), 10.0f).has_value());
    CHECK(!h.colour_at(-1.0f, 1.0f).has_value());
    // Grenzen sind geschlossen wie grid_tri_height_544540; die obere Kante liefert den Eckpunkt (ABWEICHUNG: das
    // Original liest dort über das Gitter hinaus).
    const auto corner = h.height_at(60.0f, 40.0f);
    REQUIRE(corner.has_value());
    CHECK_NEAR(*corner, d.heights.back(), 1e-4);
    const auto edge = h.height_at(60.0f, 12.5f);
    REQUIRE(edge.has_value());
    CHECK_NEAR(*edge, 0.5f * (d.heights[2 * 13 + 12] + d.heights[3 * 13 + 12]), 1e-3);
    const auto c = h.colour_at(60.0f, 40.0f);
    REQUIRE(c.has_value());
    CHECK_EQ(*c, d.colours.back());
    CHECK(h.height_at(0.0f, 0.0f).has_value());
}

TEST("world: Randabblendung 255/25/0") {
    // In float gerechnet (x87 mit 24 Bit unter D3D7, welt-terrain.md 3.7); in double kämen bei d = 2 und 4 je ein
    // Wert weniger heraus (203, 152).
    const uint8_t table[11] = {255, 229, 204, 178, 153, 127, 101, 76, 50, 25, 0};
    for (int k = 0; k <= 10; ++k) CHECK_EQ(static_cast<int>(edge_fade_for_distance(k)), static_cast<int>(table[k]));
    CHECK_EQ(static_cast<int>(edge_fade_for_distance(40)), 0);
    const Heightfield h = make_field(make_desc(7, 6, 3));  // 29 x 25 Punkte
    CHECK_EQ(static_cast<int>(h.edge_fade(0, 12)), 255);
    CHECK_EQ(static_cast<int>(h.edge_fade(28, 12)), 255);
    CHECK_EQ(static_cast<int>(h.edge_fade(14, 24)), 255);
    CHECK_EQ(static_cast<int>(h.edge_fade(9, 12)), 25);
    CHECK_EQ(static_cast<int>(h.edge_fade(14, 15)), 25);  // 24 - 15 = 9 zum oberen Rand
    CHECK_EQ(static_cast<int>(h.edge_fade(10, 12)), 0);
    CHECK_EQ(static_cast<int>(h.edge_fade(14, 12)), 0);
    CHECK_EQ(static_cast<int>(h.edge_fade(1, 1)), 229);
    // Grundpunkte der adaptiven Auflösung.
    CHECK(Heightfield::base_point(0, 0));
    CHECK(Heightfield::base_point(6, 6));
    CHECK(Heightfield::base_point(8, 4));
    CHECK(!Heightfield::base_point(2, 0));
    CHECK(!Heightfield::base_point(1, 1));
}

TEST("world: Farbe bilinear") {
    HeightfieldDesc d = make_desc(1, 1, 4, 4.0f);
    // Punkte (0,0) und (1,0) und (0,1), (1,1) mit festen Farben.
    d.colours[0] = 0xff000000u;
    d.colours[1] = 0xff0000ffu;
    d.colours[5] = 0xffff0000u;
    d.colours[6] = 0xff00ff10u;
    const Heightfield h = make_field(d);
    CHECK_EQ(*h.colour_at(0.0f, 0.0f), 0xff000000u);
    CHECK_EQ(*h.colour_at(4.0f, 0.0f), 0xff0000ffu);
    CHECK_EQ(*h.colour_at(0.0f, 4.0f), 0xffff0000u);
    // Mitte: je Kanal Mittel der vier, abgeschnitten. R = 255/4 = 63.75 -> 63, G = 63, B = (255 + 16)/4 = 67.75 -> 67.
    CHECK_EQ(*h.colour_at(2.0f, 2.0f), 0xff3f3f43u);
    // t = 0.25, u = 0: B = 255 · 0.25 = 63.75 -> 63.
    CHECK_EQ(*h.colour_at(1.0f, 0.0f), 0xff00003fu);
}

TEST("world: Grenzen wie camera_points_4f02a0") {
    HeightfieldDesc d = make_desc(6, 4, 2);  // 25 x 17 Punkte, Terrain 120 x 80 m
    Heightfield h = make_field(d);
    Box b = h.bounds();
    CHECK_NEAR(b.min.x, 0.0f, 0.0);
    CHECK_NEAR(b.min.z, 0.0f, 0.0);
    // ORIGINAL: ein Gitterschritt über den letzten Punkt hinaus (25 · 5 = 125 statt 120), z bis 1000.
    CHECK_NEAR(b.max.x, 125.0f, 1e-4);
    CHECK_NEAR(b.max.y, 85.0f, 1e-4);
    CHECK_NEAR(b.max.z, 1000.0f, 1e-4);
    d.offset = {100.0f, 200.0f, 3.0f};
    h = make_field(d);
    b = h.bounds();
    CHECK_NEAR(b.min.x, 100.0f, 0.0);
    CHECK_NEAR(b.min.y, 200.0f, 0.0);
    CHECK_NEAR(b.max.x, 225.0f, 1e-4);
    CHECK_NEAR(b.max.z, 1003.0f, 1e-4);
}

TEST("world: Versatz verschiebt alle Abfragen") {
    HeightfieldDesc d = make_desc(3, 3, 8);
    const Heightfield h0 = make_field(d);
    d.offset = {100.0f, 200.0f, 3.0f};
    const Heightfield h1 = make_field(d);
    CHECK(!h1.height_at(10.0f, 10.0f).has_value());
    MsvcRand r(5);
    for (int i = 0; i < 200; ++i) {
        const float x = frand(r) * 59.0f, y = frand(r) * 59.0f;
        CHECK_NEAR(*h1.height_at(x + 100.0f, y + 200.0f), *h0.height_at(x, y) + 3.0f, 1e-3);
        CHECK_EQ(*h1.colour_at(x + 100.0f, y + 200.0f), *h0.colour_at(x, y));
    }
    const Ray down{{130.0f, 230.0f, 500.0f}, {0.0f, 0.0f, -1.0f}};
    const auto hit = h1.raycast(down, 1000.0f);
    REQUIRE(hit.has_value());
    CHECK_NEAR(hit->point.z, *h1.height_at(130.0f, 230.0f), 1e-3);
}

TEST("world: Zellwerte und Höhenbereich") {
    HeightfieldDesc d = make_desc(3, 2, 9);
    d.surface = {0x00000003u, 0x20000005u, 0x40000001u, 0x60000002u, 0x80000000u, 0xe0000011u};
    const Heightfield h = make_field(d);
    CHECK_EQ(h.cell_surface(1, 0), 0x20000005u);
    CHECK_EQ(surface_material(h.cell_surface(2, 1)), 0x11u);
    CHECK_EQ(surface_orientation(h.cell_surface(2, 1)), 7u);
    CHECK_EQ(surface_orientation(h.cell_surface(1, 0)), 1u);
    for (uint32_t cy = 0; cy < 2; ++cy) {
        for (uint32_t cx = 0; cx < 3; ++cx) {
            float lo = 1e30f, hi = -1e30f;
            for (uint32_t j = 0; j <= 4; ++j)
                for (uint32_t i = 0; i <= 4; ++i) {
                    const float v = d.heights[(cy * 4 + j) * 13 + cx * 4 + i];
                    lo = std::fmin(lo, v);
                    hi = std::fmax(hi, v);
                }
            CHECK_EQ(h.cell_min_height(cx, cy), lo);
            CHECK_EQ(h.cell_max_height(cx, cy), hi);
        }
    }
}

TEST("world: Oberflächen-UV für alle 8 Ausrichtungen") {
    // Erwartung je Ausrichtung als Abbildung von (N, M) = (Spalte, Zeile) · 0.25 auf (u, v), aus der Regel in
    // welt-terrain.md 3.2 von Hand ausgeschrieben.
    for (int row = 0; row <= 4; ++row)
        for (int col = 0; col <= 4; ++col) check_surface_uv(row, col);
}

namespace {

std::optional<HeightfieldHit> brute_force(const Heightfield& h, const Ray& r, float max_t) {
    std::optional<HeightfieldHit> hit;
    float best = max_t;
    for (uint32_t sy = 0; sy + 1 < h.points_y(); ++sy) {
        for (uint32_t sx = 0; sx + 1 < h.points_x(); ++sx) {
            for (const auto& tri : h.square_triangles(sx, sy)) {
                const auto t = Heightfield::intersect_triangle(r, tri, best);
                if (!t || (hit && !(*t < best))) continue;
                best = *t;
                HeightfieldHit x;
                x.t = *t;
                x.point = r.at(*t);
                hit = x;
            }
        }
    }
    return hit;
}

void compare_rays(const Heightfield& h, uint32_t seed, int count, int& hits) {
    MsvcRand r(seed);
    const float w = static_cast<float>(h.cells_x()) * h.cell_edge();
    const float d = static_cast<float>(h.cells_y()) * h.cell_edge();
    int mismatch = 0;
    for (int i = 0; i < count; ++i) {
        Ray ray;
        ray.origin = {frand(r) * (w + 60.0f) - 30.0f, frand(r) * (d + 60.0f) - 30.0f, frand(r) * 40.0f};
        vec3 dir{frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f};
        if (i % 3 == 0) dir.z = -std::fabs(dir.z) - 0.5f;  // jeder dritte steil nach unten
        if (i % 50 == 0) dir = {0.0f, 0.0f, -1.0f};        // senkrecht (Kastentest mit Richtung 0)
        if (i % 50 == 1) dir = {1.0f, 0.0f, 0.0f};
        ray.dir = normalize(dir);
        const float max_t = 1.0f + frand(r) * 300.0f;
        const auto a = h.raycast(ray, max_t);
        const auto b = brute_force(h, ray, max_t);
        if (a.has_value() != b.has_value()) {
            ++mismatch;
            continue;
        }
        if (!a) continue;
        ++hits;
        CHECK_EQ(a->t, b->t);
        CHECK(a->t <= max_t);
    }
    CHECK_EQ(mismatch, 0);
}

}  // namespace

TEST("world: Strahltest gleich Brute Force (10000 Zufallsstrahlen)") {
    const Heightfield h = make_field(make_desc(7, 5, 21));
    int hits = 0;
    compare_rays(h, 1234, 10000, hits);
    CHECK(hits > 2000);  // genug Treffer, damit der Vergleich etwas sagt
    // Maße ohne Zweierpotenz und eine einzelne Zelle.
    int hits2 = 0;
    compare_rays(make_field(make_desc(5, 3, 22)), 77, 2000, hits2);
    compare_rays(make_field(make_desc(1, 1, 23)), 78, 1000, hits2);
    compare_rays(make_field(make_desc(9, 1, 24)), 79, 1000, hits2);
    CHECK(hits2 > 200);
}

TEST("world: Strahl senkrecht trifft die Höhe") {
    const Heightfield h = make_field(make_desc(7, 5, 31));
    MsvcRand r(3);
    for (int i = 0; i < 500; ++i) {
        const float x = frand(r) * 139.0f + 0.5f, y = frand(r) * 99.0f + 0.5f;
        const auto hit = h.raycast(Ray{{x, y, 1000.0f}, {0.0f, 0.0f, -1.0f}}, 2000.0f);
        REQUIRE(hit.has_value());
        CHECK_NEAR(hit->point.z, *h.height_at(x, y), 2e-3);
        CHECK(hit->normal.z > 0.0f);
    }
    // Zu kurz: kein Treffer. Außerhalb der Karte: kein Treffer.
    CHECK(!h.raycast(Ray{{50.0f, 50.0f, 1000.0f}, {0.0f, 0.0f, -1.0f}}, 900.0f).has_value());
    CHECK(!h.raycast(Ray{{-50.0f, 50.0f, 1000.0f}, {0.0f, 0.0f, -1.0f}}, 2000.0f).has_value());
}
