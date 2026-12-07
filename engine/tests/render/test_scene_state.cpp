// Tests für render/scene_state.h: Tiefenebenen (Tabelle 0x560990), SetRenderState-Logik, abgeleitete Terme.
#include "test.h"

#include "render/scene_state.h"

#include <bit>
#include <cstdint>

using namespace restta;
using namespace restta::render;

namespace {

uint32_t bits(float f) {
    return std::bit_cast<uint32_t>(f);
}

}  // namespace

TEST("render: Tiefenebenen bitgleich mit Tabelle 0x560990") {
    // Bitmuster aus StarshipTroopers.exe (Nvidia-Stand), je Eintrag near, far, zmin, zmax, Priorität.
    const uint32_t expected[kDepthLayerCount][5] = {
        {0x3f800000, 0x40000000, 0x3a83126f, 0x3c1374bc, 1100}, {0x3f800000, 0x40000000, 0x3c1374bc, 0x3cf5c28f, 1000},
        {0x3f800000, 0x40000000, 0x3d23d70a, 0x3d8f5c29, 900},  {0x3f800000, 0x40000000, 0x3da3d70a, 0x3e0f5c29, 300},
        {0x3f800000, 0x40000000, 0x3da3d70a, 0x3e23d70a, 300},  {0x3f800000, 0x40000000, 0x3e2e147b, 0x3e428f5c, 200},
        {0x3f800000, 0x43fa0000, 0x3e4ccccd, 0x3f7ff972, 100},  {0x3f800000, 0x40000000, 0x3da3d70a, 0x3e428f5c, 300},
        {0x3f800000, 0x44034000, 0x3e4ccccd, 0x3f333333, 200},  {0x3f800000, 0x40000000, 0x3f400000, 0x3f7ff972, 100},
    };
    const auto layers = depth_layers();
    REQUIRE(layers.size() == 10);
    for (int i = 0; i < kDepthLayerCount; ++i) {
        CHECK_EQ(bits(layers[i].near_z), expected[i][0]);
        CHECK_EQ(bits(layers[i].far_z), expected[i][1]);
        CHECK_EQ(bits(layers[i].depth_min), expected[i][2]);
        CHECK_EQ(bits(layers[i].depth_max), expected[i][3]);
        CHECK_EQ(static_cast<uint32_t>(layers[i].priority), expected[i][4]);
    }
    CHECK_EQ(depth_layer(-3).priority, 1100);  // geklemmt (ABWEICHUNG)
    CHECK_EQ(depth_layer(42).depth_min, 0.75f);
}

TEST("render: SetRenderState mit Tiefenebene (Maske 0x35fff)") {
    ViewParams v;
    v.fog_colour = 0x123456;
    v.clip_plane_count = 3;
    v.model = mat4::translate({1, 2, 3});
    apply_update(v, depth_layer_update(6, 320.0f, 240.0f));
    CHECK_EQ(v.near_z, 1.0f);
    CHECK_EQ(v.far_z, 500.0f);
    CHECK_EQ(v.depth_min, 0.2f);
    CHECK_EQ(v.depth_max, 0.9999f);
    CHECK_EQ(v.scale_x, 1.0f);
    CHECK_EQ(v.scale_y, 1.0f);
    CHECK_EQ(v.center_x, 320.0f);
    CHECK_EQ(v.center_y, 240.0f);
    CHECK_EQ(v.clip_plane_count, 0u);
    CHECK(near_equal(v.model, mat4::identity()));
    CHECK(near_equal(v.view, mat4::identity()));
    CHECK_EQ(v.fog_colour, 0x123456u);  // 0x4000 in der Maske: Nebelfarbe bleibt
    CHECK_EQ(v.colour, 0u);             // 0x800 und 0x1000 mit Feld 20 = 0
    CHECK_EQ(v.terrain_detail, kDefaultTerrainDetail);
    // ORIGINAL: 0x4000 und 0x10000 beide in der Maske; 0x10000 löscht 0x4000, Maske & 0x7fff setzt es wieder.
    CHECK((v.flags & kViewRgbFromColour) != 0);
    CHECK((v.flags & kViewRgbWhite) != 0);
    CHECK_EQ(v.derived_rgb, 0x00ffffffu);
    // ORIGINAL: 0x20000 schreibt kein abgeleitetes Alpha.
    CHECK_EQ(v.derived_alpha, 0u);
    CHECK((v.flags & (kViewDetailDefault | kViewTerrainDetail)) == (kViewDetailDefault | kViewTerrainDetail));
    CHECK(!v.wireframe());
}

TEST("render: SetRenderState Detailstufe (Feld 21)") {
    ViewParams v;
    v.terrain_detail = 0.5f;
    ViewUpdate u;
    u.mask = kViewNear;
    u.near_z = 3.0f;
    apply_update(v, u);
    CHECK_EQ(v.near_z, 3.0f);
    CHECK_EQ(v.terrain_detail, kDefaultTerrainDetail);  // ORIGINAL: erster Aufruf setzt 0.72

    u = ViewUpdate{};
    u.mask = kViewTerrainDetail | kViewDetailDefault;  // terrain_lod_set_403070: Maske 0x402000
    u.terrain_detail = 0.3f;
    apply_update(v, u);
    CHECK_EQ(v.terrain_detail, 0.3f);

    apply_update(v, depth_layer_update(1, 0, 0));  // ohne 0x2000: bleibt
    CHECK_EQ(v.terrain_detail, 0.3f);

    u = ViewUpdate{};
    u.mask = kViewDetailZero;
    apply_update(v, u);
    CHECK_EQ(v.terrain_detail, 0.0f);
    CHECK((v.flags & kViewDetailDefault) == 0);

    u.mask = kViewDetailOne;
    apply_update(v, u);
    CHECK_EQ(v.terrain_detail, 1.0f);
    CHECK((v.flags & kViewDetailZero) == 0);

    u.mask = kViewDetailDefault;  // 0x2000 schon im Zustand: keine 0.72
    apply_update(v, u);
    CHECK_EQ(v.terrain_detail, 1.0f);
    CHECK((v.flags & kViewDetailOne) == 0);

    u.mask = kViewDetailOne | kViewTerrainDetail;  // Feld 21 gewinnt gegen 1.0
    u.terrain_detail = 0.25f;
    apply_update(v, u);
    CHECK_EQ(v.terrain_detail, 0.25f);
}

TEST("render: GetRenderState, ändern, SetRenderState (terrain_lod_set)") {
    ViewParams v;
    apply_update(v, depth_layer_update(6, 320.0f, 240.0f));
    v.fog_colour = 0x00405060;
    v.unknown_15 = 15;
    v.unknown_18 = 18;
    ViewUpdate u = view_block(v);
    CHECK_EQ(u.mask, v.flags);
    CHECK_EQ(u.far_z, 500.0f);
    u.mask = kViewTerrainDetail | kViewDetailDefault;
    u.terrain_detail = 0.4f;
    apply_update(v, u);
    CHECK_EQ(v.terrain_detail, 0.4f);
    CHECK_EQ(v.fog_colour, 0x00405060u);  // über den Block erhalten
    CHECK_EQ(v.unknown_15, 15u);
    CHECK_EQ(v.unknown_18, 18u);
    CHECK_EQ(v.far_z, 500.0f);
    // Ganzen Block zurückschreiben ändert nichts.
    const ViewParams before = v;
    apply_update(v, view_block(before));
    CHECK_EQ(v.flags, before.flags);
    CHECK_EQ(v.terrain_detail, before.terrain_detail);
    CHECK_EQ(v.center_x, 320.0f);
    CHECK(near_equal(v.model, before.model));
}

TEST("render: SetRenderState Farbe, Nebelfarbe, Drahtgitter") {
    ViewParams v;
    ViewUpdate u;
    u.mask = kViewColourRgb;
    u.colour = 0x11223344;
    u.fog_colour = 0x00abcdef;
    apply_update(v, u);
    CHECK_EQ(v.colour, 0xff223344u);
    CHECK_EQ(v.fog_colour, 0x00abcdefu);  // ohne 0x4000 übernommen

    u.mask = kViewColourAlpha | kViewRgbFromColour | kViewAlphaFixed;
    u.colour = 0x55000000;
    u.fog_colour = 0x00010203;
    apply_update(v, u);
    CHECK_EQ(v.colour, 0x55223344u);
    CHECK_EQ(v.fog_colour, 0x00abcdefu);  // mit 0x4000 nicht
    CHECK_EQ(v.derived_rgb, 0x00223344u);
    CHECK_EQ(v.derived_alpha, 0xff000000u);  // ORIGINAL: nicht das Alpha aus Feld 20

    u = ViewUpdate{};
    u.mask = kViewWireframe;
    apply_update(v, u);
    CHECK(v.wireframe());
    u.mask = kViewUnknown80000;
    apply_update(v, u);
    CHECK(!v.wireframe());
    CHECK((v.flags & kViewUnknown80000) != 0);

    u = ViewUpdate{};
    u.mask = kViewUnknown19;
    u.unknown_14 = 7;
    u.unknown_15 = 15;
    u.unknown_18 = 18;
    u.unknown_19 = 19;
    apply_update(v, u);
    CHECK_EQ(v.unknown_19, 19u);
    CHECK_EQ(v.unknown_15, 15u);  // immer übernommen
    CHECK_EQ(v.unknown_18, 18u);
    CHECK_EQ(v.unknown_14, 0u);  // nur bei Maske & 0x303
    u.mask = kViewFar;
    u.far_z = 9.0f;
    apply_update(v, u);
    CHECK_EQ(v.unknown_14, 7u);
}

TEST("render: SetRenderState Ebenen und Matrizen") {
    ViewParams v;
    const vec3 normals[2] = {{1, 0, 0}, {0, 0, -1}};
    const vec3 points[2] = {{2, 0, 0}, {0, 0, -1}};
    const mat4 model = mat4::translate({10, 0, 0});
    const mat4 view = mat4::rotate_y(0.5f);
    ViewUpdate u;
    u.mask = kViewClipPlanes | kViewMatrices;
    u.clip_plane_count = 2;
    u.plane_normals = normals;
    u.plane_points = points;
    u.model = &model;
    u.view = &view;
    apply_update(v, u);
    CHECK_EQ(v.clip_plane_count, 2u);
    CHECK(v.clip_planes[1].point == (vec3{0, 0, -1}));
    CHECK(near_equal(v.model, model));
    CHECK(near_equal(v.view, view));

    const ViewDerived d = derive_view(v);
    REQUIRE(d.clip_planes().size() == 2);
    CHECK_EQ(d.planes[0].dist, 2.0f);
    CHECK_EQ(d.planes[1].dist, 1.0f);
    CHECK(d.camera_pos == (vec3{10, 0, 0}));
    CHECK(d.planes_model[0].normal == (vec3{1, 0, 0}));
    CHECK_EQ(d.planes_model[0].dist, 12.0f);  // Punkt (12, 0, 0)

    // Nur Anzahl, ohne Zeiger: Normalen und Punkte bleiben.
    u = ViewUpdate{};
    u.mask = kViewClipPlanes;
    u.clip_plane_count = 1;
    apply_update(v, u);
    CHECK_EQ(v.clip_plane_count, 1u);
    CHECK(v.clip_planes[0].normal == (vec3{1, 0, 0}));

    // Ohne Matrixzeiger: Einheitsmatrizen.
    u.mask = kViewMatrices;
    apply_update(v, u);
    CHECK(near_equal(v.model, mat4::identity()));

    // ABWEICHUNG: mehr als 32 Ebenen werden gekürzt.
    vec3 many[40] = {};
    u.mask = kViewClipPlanes;
    u.clip_plane_count = 40;
    u.plane_normals = many;
    u.plane_points = many;
    apply_update(v, u);
    CHECK_EQ(v.clip_plane_count, 32u);
}

TEST("render: abgeleitete Terme (fog_terms_x87)") {
    ViewParams v;
    apply_update(v, depth_layer_update(6, 0, 0));
    const ProjectionTerms t = derive_terms(v);
    // rs[24] = (0.9999 - 0.2) · 500 / 499
    CHECK_NEAR(t.range, 0.7999 * 500.0 / 499.0, 1e-6);
    CHECK_NEAR(t.depth_offset, 0.2 + 0.7999 * 500.0 / 499.0, 1e-6);
    CHECK_NEAR(t.depth_scale, 0.7999 * 500.0 / 499.0, 1e-6);
    for (int i = 0; i < kDepthLayerCount; ++i) {
        ViewParams w;
        apply_update(w, depth_layer_update(i, 0, 0));
        const DepthLayer& l = depth_layer(i);
        const ProjectionTerms ti = derive_terms(w);
        const double k = (double(l.depth_max) - l.depth_min) * l.far_z / (double(l.far_z) - l.near_z);
        CHECK_NEAR(ti.range, k, 1e-6);
        CHECK_NEAR(ti.depth_offset, l.depth_min + k, 1e-6);
        CHECK_NEAR(ti.depth_scale, l.near_z * k, 1e-6);
    }
}
