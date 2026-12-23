// Tests für render/clip.h (docs/engine/renderer.md 5.1: eine Ebene, Sichtvolumen, ganz außen, Interpolation von
// Farbe und UV, 32 Ebenen, Linien).
#include "test.h"

#include "render/clip.h"

#include <cmath>
#include <limits>
#include <memory>
#include <vector>

using namespace restta;
using namespace restta::render;

namespace {

PolyVertex pv(vec3 pos, Argb c, float u, float v) {
    return {pos, c, u, v};
}

PolyVertex pv(float x, float y, float z) {
    return pv({x, y, z}, 0xffffffff, 0, 0);
}

bool vnear(vec3 a, vec3 b, float eps = 1e-5f) {
    return near_equal(a.x, b.x, eps) && near_equal(a.y, b.y, eps) && near_equal(a.z, b.z, eps);
}

// Quadrat (-1,-1) .. (1,1) bei z = -5, gegen den Uhrzeigersinn.
std::vector<PolyVertex> unit_square() {
    return {pv(-1, -1, -5), pv(1, -1, -5), pv(1, 1, -5), pv(-1, 1, -5)};
}

}  // namespace

TEST("render: Ebenenabstand und Seite") {
    const Plane p = plane_through({1, 0, 0}, {2, 5, 7});
    CHECK_EQ(p.dist, 2.0f);
    CHECK_EQ(plane_distance(p, {3, 0, 0}), 1.0f);
    CHECK_EQ(plane_distance(p, {2, 9, 9}), 0.0f);
    CHECK(plane_inside(0.0f));  // innen heißt >= 0
    CHECK(!plane_inside(-1e-7f));
    CHECK(!plane_inside(std::numeric_limits<float>::quiet_NaN()));  // NaN gilt als außen
}

TEST("render: Farbkanäle runden wie 0x10015a60") {
    float c[4];
    channels_from_argb(argb(4, 1, 2, 3), c);
    CHECK_EQ(c[0], 1.0f);
    CHECK_EQ(c[1], 2.0f);
    CHECK_EQ(c[2], 3.0f);
    CHECK_EQ(c[3], 4.0f);
    const float half[4] = {127.5f, 128.5f, 0.49f, 254.6f};  // .5 zur geraden
    CHECK_EQ(argb_from_channels(half), argb(255, 128, 128, 0));
    const float out_of_range[4] = {-3.0f, 300.0f, std::numeric_limits<float>::quiet_NaN(), 256.0f};
    CHECK_EQ(argb_from_channels(out_of_range), argb(255, 0, 255, 0));  // ABWEICHUNG: geklemmt
}

TEST("render: Polygon gegen eine Ebene") {
    auto clipper = std::make_unique<PolygonClipper>();
    const auto sq = unit_square();
    const Plane right = plane_through({1, 0, 0}, {0, 0, 0});  // innen: x >= 0
    const auto r = clipper->clip(sq, {&right, 1}, kAllClipPlanes);
    REQUIRE(r.size() == 4);
    // Reihenfolge wie clip_polygon_10001320: Kante (letzte, erste) zuerst.
    CHECK(vnear(r[0].pos, {0, -1, -5}));
    CHECK(vnear(r[1].pos, {1, -1, -5}));
    CHECK(vnear(r[2].pos, {1, 1, -5}));
    CHECK(vnear(r[3].pos, {0, 1, -5}));
    CHECK(!clipper->overflowed());

    // Diagonale Ebene schneidet eine Ecke ab: 5 Ecken.
    const Plane diag = plane_through(normalize(vec3{-1, -1, 0}), {0.5f, 0.5f, 0});
    CHECK_EQ(clipper->clip(sq, {&diag, 1}, 1).size(), 5u);

    // Ganz innen: unverändert, Farben exakt.
    std::vector<PolyVertex> col = unit_square();
    col[2].colour = argb(17, 34, 51, 68);
    const Plane far_left = plane_through({1, 0, 0}, {-10, 0, 0});
    const auto same = clipper->clip(col, {&far_left, 1}, 1);
    REQUIRE(same.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(same[i].pos == col[i].pos);
        CHECK_EQ(same[i].colour, col[i].colour);
    }
}

TEST("render: Polygon gegen ein Sichtvolumen") {
    auto clipper = std::make_unique<PolygonClipper>();
    // 90 Grad Sichtfeld: |x| <= -z und |y| <= -z.
    const Plane planes[4] = {
        plane_through({-1, 0, -1}, {0, 0, 0}),
        plane_through({1, 0, -1}, {0, 0, 0}),
        plane_through({0, -1, -1}, {0, 0, 0}),
        plane_through({0, 1, -1}, {0, 0, 0}),
    };
    const std::vector<PolyVertex> big = {pv(-10, -10, -2), pv(10, -10, -2), pv(10, 10, -2), pv(-10, 10, -2)};
    const auto r = clipper->clip(big, planes, kAllClipPlanes);
    REQUIRE(r.size() == 4);
    for (const PolyVertex& v : r) {
        CHECK_NEAR(std::fabs(v.pos.x), 2.0, 1e-5);
        CHECK_NEAR(std::fabs(v.pos.y), 2.0, 1e-5);
        CHECK_EQ(v.pos.z, -2.0f);
    }
    // Maske: nur Ebene 0 und 1 (x), y bleibt bei 10.
    const auto rx = clipper->clip(big, planes, 0x3);
    REQUIRE(rx.size() == 4);
    for (const PolyVertex& v : rx) CHECK_NEAR(std::fabs(v.pos.y), 10.0, 1e-5);
}

TEST("render: Polygon ganz außen und zu klein") {
    auto clipper = std::make_unique<PolygonClipper>();
    const Plane behind = plane_through({0, 0, 1}, {0, 0, 0});  // innen: z >= 0, das Quadrat liegt bei -5
    CHECK(clipper->clip(unit_square(), {&behind, 1}, kAllClipPlanes).empty());
    CHECK(!clipper->overflowed());
    // Weniger als 3 Ecken: leer (die Aufrufer im Original zeichnen dann nichts).
    const std::vector<PolyVertex> two = {pv(0, 0, -1), pv(1, 0, -1)};
    CHECK(clipper->clip(two, {}, 0).empty());
    // Ecke mit NaN gilt als außen.
    std::vector<PolyVertex> nan = unit_square();
    nan[0].pos.x = std::numeric_limits<float>::quiet_NaN();
    const Plane any = plane_through({1, 0, 0}, {-100, 0, 0});
    // Kanten (D, A) und (A, B) schneiden mit t = NaN, A selbst fällt weg: 5 Ecken, davon 3 endlich (B, C, D).
    const auto r = clipper->clip(nan, {&any, 1}, 1);
    REQUIRE(r.size() == 5u);
    int finite = 0;
    for (const PolyVertex& v : r) finite += std::isfinite(v.pos.x) ? 1 : 0;
    CHECK_EQ(finite, 3);
}

TEST("render: Polygon schneidet Farbe und UV mit") {
    auto clipper = std::make_unique<PolygonClipper>();
    const std::vector<PolyVertex> q = {
        pv({-1, 0, -1}, argb(0, 0, 0, 0), 0.0f, 0.0f),
        pv({1, 0, -1}, argb(255, 255, 255, 255), 1.0f, 0.0f),
        pv({1, 1, -1}, argb(255, 255, 255, 255), 1.0f, 1.0f),
        pv({-1, 1, -1}, argb(0, 0, 0, 0), 0.0f, 1.0f),
    };
    const Plane right = plane_through({1, 0, 0}, {0, 0, 0});
    const auto r = clipper->clip(q, {&right, 1}, 1);
    REQUIRE(r.size() == 4);
    // ORIGINAL: 127.5 rundet zur geraden 128.
    CHECK_EQ(r[0].colour, argb(128, 128, 128, 128));
    CHECK_NEAR(r[0].u, 0.5, 1e-6);
    CHECK_NEAR(r[0].v, 0.0, 1e-6);
    CHECK_EQ(r[1].colour, 0xffffffffu);
    CHECK_EQ(r[3].colour, argb(128, 128, 128, 128));
    CHECK_NEAR(r[3].u, 0.5, 1e-6);
    CHECK_NEAR(r[3].v, 1.0, 1e-6);

    // Zwei Schnitte nacheinander: Farbe bleibt float bis zum Ende (ein Rundungsschritt wie im Original).
    // Erster Schnitt bei x = -0.5: 63.75. Zweiter bei x = -0.2121, t = 0.2879 / 1.5 = 0.19193 vom ersten
    // Schnittpunkt zu B: 63.75 + 191.25 · t = 100.457, also 100. Mit Runden nach jedem Schnitt wären es
    // 64 + 191 · t = 100.66, also 101.
    const Plane cut1 = plane_through({1, 0, 0}, {-0.5f, 0, 0});
    const Plane cut2 = plane_through({1, 0, 0}, {-0.2121f, 0, 0});
    const Plane both[2] = {cut1, cut2};
    const auto r2 = clipper->clip(q, both, 3);
    REQUIRE(r2.size() == 4);
    CHECK_EQ(int(argb_r(r2[0].colour)), 100);
    CHECK_NEAR(r2[0].u, 0.25 + 0.75 * (0.2879 / 1.5), 1e-5);
}

TEST("render: Polygon an 32 Ebenen") {
    auto clipper = std::make_unique<PolygonClipper>();
    // 32 Ebenen eines regelmäßigen 32-Ecks mit Inkreisradius 5: innen heißt cos·x + sin·y <= 5.
    Plane planes[kMaxClipPlanes];
    for (int i = 0; i < kMaxClipPlanes; ++i) {
        const float a = 2.0f * kPi * float(i) / float(kMaxClipPlanes);
        planes[i] = Plane{{-std::cos(a), -std::sin(a), 0}, -5.0f};
    }
    const std::vector<PolyVertex> big = {pv(-10, -10, -1), pv(10, -10, -1), pv(10, 10, -1), pv(-10, 10, -1)};
    const auto r = clipper->clip(big, planes, kAllClipPlanes);
    CHECK_EQ(r.size(), 32u);
    const float outer = 5.0f / std::cos(kPi / 32.0f);
    for (const PolyVertex& v : r) {
        CHECK_NEAR(length(vec3{v.pos.x, v.pos.y, 0}), outer, 1e-3);
    }
    // Nur Bit 31: nur Ebene 31 wirkt (Winkel 348.75 Grad), ein Schnitt am Quadrat.
    const auto r31 = clipper->clip(big, planes, 0x80000000u);
    CHECK(r31.size() == 4u || r31.size() == 5u);
    for (const PolyVertex& v : r31) CHECK(plane_distance(planes[31], v.pos) >= -1e-4f);
    // Mehr als 32 Ebenen übergeben: nur die ersten 32 zählen.
    Plane many[kMaxClipPlanes + 1];
    for (int i = 0; i < kMaxClipPlanes; ++i) many[i] = planes[i];
    many[kMaxClipPlanes] = plane_through({0, 0, 1}, {0, 0, 0});  // würde alles verwerfen
    CHECK_EQ(clipper->clip(big, many, kAllClipPlanes).size(), 32u);
    CHECK(!clipper->overflowed());
}

TEST("render: Polygon über der Grenze von 256 Ecken") {
    auto clipper = std::make_unique<PolygonClipper>();
    std::vector<PolyVertex> too_many(kMaxClipVertices + 1, pv(0, 0, -1));
    CHECK(clipper->clip(too_many, {}, 0).empty());
    CHECK(clipper->overflowed());
    // Kamm aus 200 Ecken, abwechselnd innen und außen: je Paar 3 Ausgaben, zusammen 300 (ABWEICHUNG: verworfen).
    std::vector<PolyVertex> comb;
    comb.reserve(200);
    for (int i = 0; i < 200; ++i) comb.push_back(pv(i % 2 ? -1.0f : 1.0f, float(i), -1));
    const Plane right = plane_through({1, 0, 0}, {0, 0, 0});
    CHECK(clipper->clip(comb, {&right, 1}, 1).empty());
    CHECK(clipper->overflowed());
    // Danach wieder normal.
    CHECK_EQ(clipper->clip(unit_square(), {&right, 1}, 1).size(), 4u);
    CHECK(!clipper->overflowed());
}

TEST("render: Linien schneiden") {
    const Plane right = plane_through({1, 0, 0}, {0, 0, 0});
    const Plane planes[1] = {right};
    // Halb außen: A wird ersetzt, Farbe mitgeschnitten.
    const LineSegment l{{-1, 0, -1}, {3, 0, -1}, argb(255, 0, 0, 0), argb(255, 255, 255, 255)};
    const auto r = clip_line(l, planes, kAllClipPlanes);
    REQUIRE(r.has_value());
    CHECK(vnear(r->a, {0, 0, -1}));
    CHECK(vnear(r->b, {3, 0, -1}));
    CHECK_EQ(r->colour_a, argb(255, 64, 64, 64));  // 0.25 · 255 = 63.75
    CHECK_EQ(r->colour_b, argb(255, 255, 255, 255));
    // B außen: B wird ersetzt.
    const LineSegment l2{{3, 0, -1}, {-1, 0, -1}, 0xff00ff00u, 0xff00ff00u};
    const auto r2 = clip_line(l2, planes, 1);
    REQUIRE(r2.has_value());
    CHECK(vnear(r2->a, {3, 0, -1}));
    CHECK(vnear(r2->b, {0, 0, -1}));
    CHECK_EQ(r2->colour_b, 0xff00ff00u);
    // Ganz außen.
    CHECK(!clip_line({{-3, 0, 0}, {-1, 0, 0}}, planes, 1).has_value());
    // Ganz innen oder Ebene nicht gewählt: unverändert.
    const auto r3 = clip_line({{-3, 0, 0}, {-1, 0, 0}}, planes, 0);
    REQUIRE(r3.has_value());
    CHECK(r3->a == (vec3{-3, 0, 0}));
    // NaN gilt als außen.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(!clip_line({{nan, 0, 0}, {nan, 0, 0}}, planes, 1).has_value());
}
