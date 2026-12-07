// Sichtpyramide (docs/engine/welt-terrain.md 3.4, 3.6, 5.1): bekannte Kamera, Maskenlogik, Kastentest.
#include "test.h"

#include "core/random.h"
#include "world/frustum.h"

#include <cmath>
#include <cstdint>

using namespace restta;
using namespace restta::world;

namespace {

float frand(MsvcRand& r) {
    return static_cast<float>(r.next()) / static_cast<float>(MsvcRand::kMax);
}

FrustumCamera known_camera() {
    // Lage (100, 100, 50), Blick nach +x, oben +z, 40 Grad waagerecht, Anzeige 4:3, nah 1, fern 500.
    FrustumCamera c;
    c.eye = {100.0f, 100.0f, 50.0f};
    c.forward = {1.0f, 0.0f, 0.0f};
    c.up = {0.0f, 0.0f, 1.0f};
    c.hfov = kMissionHfov;
    c.vfov = vertical_fov(c.hfov, 0.75f);
    c.near_m = 1.0f;
    c.far_m = 500.0f;
    return c;
}

}  // namespace

TEST("world: senkrechtes Sichtfeld") {
    CHECK_NEAR(kMissionHfov, 40.0 * 3.14159265358979 / 180.0, 1e-6);
    // 2 · atan(0.75 · tan(20 Grad)) = 30.54 Grad.
    CHECK_NEAR(vertical_fov(kMissionHfov, 0.75f), 0.53297, 1e-4);
    CHECK_NEAR(vertical_fov(kMissionHfov, 1.0f), kMissionHfov, 1e-6);
    CHECK_NEAR(FrustumCamera{}.vfov, vertical_fov(kMissionHfov, 0.75f), 1e-6);
    // ORIGINAL: 0x535640 nimmt den Tangens zweimal: 2 · atan(0.75 · tan(tan(20 Grad))) = 31.89 Grad.
    CHECK_NEAR(vertical_fov_like_original(kMissionHfov, 0.75f), 0.55659, 1e-4);
    const double h = std::tan(std::tan(0.6981317 * 0.5));
    CHECK_NEAR(vertical_fov_like_original(kMissionHfov, 0.75f), 2.0 * std::atan(0.75 * h), 1e-6);
}

TEST("world: Pyramide einer bekannten Kamera ordnet Punkte zu") {
    const FrustumCamera c = known_camera();
    const Frustum f = Frustum::from_camera(c);
    REQUIRE(f.plane_count() == 6);
    CHECK_EQ(f.full_mask(), 0x3fu);
    const float th = std::tan(c.hfov * 0.5f), tv = std::tan(c.vfov * 0.5f);
    CHECK(f.contains({200.0f, 100.0f, 50.0f}));   // geradeaus
    CHECK(!f.contains({100.5f, 100.0f, 50.0f}));  // vor der nahen Ebene
    CHECK(f.contains({101.5f, 100.0f, 50.0f}));
    CHECK(!f.contains({0.0f, 100.0f, 50.0f}));    // hinten
    CHECK(!f.contains({601.0f, 100.0f, 50.0f}));  // hinter der fernen Ebene
    CHECK(f.contains({599.0f, 100.0f, 50.0f}));
    // Seiten in 100 m Abstand: +y ist links (rechts = -y bei Blick +x, oben +z).
    CHECK(f.contains({200.0f, 100.0f + 100.0f * th * 0.99f, 50.0f}));
    CHECK(!f.contains({200.0f, 100.0f + 100.0f * th * 1.01f, 50.0f}));
    CHECK(f.contains({200.0f, 100.0f - 100.0f * th * 0.99f, 50.0f}));
    CHECK(!f.contains({200.0f, 100.0f - 100.0f * th * 1.01f, 50.0f}));
    CHECK(f.contains({200.0f, 100.0f, 50.0f + 100.0f * tv * 0.99f}));
    CHECK(!f.contains({200.0f, 100.0f, 50.0f + 100.0f * tv * 1.01f}));
    CHECK(!f.contains({200.0f, 100.0f, 50.0f - 100.0f * tv * 1.01f}));
    // Die Ebenen in fester Reihenfolge: links hält +y draußen, rechts -y.
    CHECK(f.plane(Frustum::Left).distance({200.0f, 200.0f, 50.0f}) < 0.0f);
    CHECK(f.plane(Frustum::Right).distance({200.0f, 0.0f, 50.0f}) < 0.0f);
    CHECK(f.plane(Frustum::Top).distance({200.0f, 100.0f, 200.0f}) < 0.0f);
    CHECK(f.plane(Frustum::Bottom).distance({200.0f, 100.0f, -100.0f}) < 0.0f);
    for (int k = 0; k < 6; ++k) CHECK_NEAR(length(f.plane(k).normal), 1.0f, 1e-6);
}

TEST("world: Ebenenmaske 1 löscht Bit, 0 verwirft, -1 behält") {
    const Plane p{{1.0f, 0.0f, 0.0f}, 10.0f};  // innen: x > 10
    CHECK(classify(p, Sphere{{20.0f, 0.0f, 0.0f}, 5.0f}) == Side::Inside);
    CHECK(classify(p, Sphere{{0.0f, 0.0f, 0.0f}, 5.0f}) == Side::Outside);
    CHECK(classify(p, Sphere{{12.0f, 0.0f, 0.0f}, 5.0f}) == Side::Intersect);
    // Gleichstand wie plane_side_54ad60: s == r schneidet, s == -r schneidet.
    CHECK(classify(p, Sphere{{15.0f, 0.0f, 0.0f}, 5.0f}) == Side::Intersect);
    CHECK(classify(p, Sphere{{5.0f, 0.0f, 0.0f}, 5.0f}) == Side::Intersect);
    CHECK(classify(p, Sphere{{std::nanf(""), 0.0f, 0.0f}, 5.0f}) == Side::Intersect);
    CHECK_EQ(static_cast<int>(Side::Inside), 1);
    CHECK_EQ(static_cast<int>(Side::Outside), 0);
    CHECK_EQ(static_cast<int>(Side::Intersect), -1);

    Frustum f;
    CHECK(f.add_plane({1.0f, 0.0f, 0.0f}, 0.0f));     // x > 0
    CHECK(f.add_plane({-2.0f, 0.0f, 0.0f}, -20.0f));  // x < 10 (wird normiert)
    CHECK(f.add_plane({0.0f, 1.0f, 0.0f}, 0.0f));     // y > 0
    CHECK(!f.add_plane({0.0f, 0.0f, 0.0f}, 1.0f));
    CHECK_NEAR(f.plane(1).d, -10.0f, 1e-6);
    uint32_t m = f.full_mask();
    CHECK(f.test_sphere({{5.0f, 5.0f, 0.0f}, 1.0f}, m));
    CHECK_EQ(m, 0u);  // ganz innen
    m = f.full_mask();
    CHECK(f.test_sphere({{9.5f, 5.0f, 0.0f}, 1.0f}, m));
    CHECK_EQ(m, 2u);  // schneidet nur Ebene 1
    m = f.full_mask();
    CHECK(!f.test_sphere({{5.0f, -3.0f, 0.0f}, 1.0f}, m));
    CHECK_EQ(m, 7u);  // verworfen, Maske unverändert
    // Gelöschte Bits werden nicht mehr geprüft.
    m = 3u;
    CHECK(f.test_sphere({{5.0f, -3.0f, 0.0f}, 1.0f}, m));
    CHECK_EQ(m, 0u);
    Frustum full;
    for (int k = 0; k < Frustum::kMaxPlanes; ++k) CHECK(full.add_plane({1.0f, 0.0f, 0.0f}, static_cast<float>(-k)));
    CHECK(!full.add_plane({1.0f, 0.0f, 0.0f}, 0.0f));
    CHECK_EQ(full.full_mask(), 0xffffffffu);
}

TEST("world: Kastentest gleich Prüfung der Ecken") {
    MsvcRand r(9);
    int counts[3] = {0, 0, 0};
    for (int i = 0; i < 20000; ++i) {
        const Plane p{normalize(vec3{frand(r) - 0.5f, frand(r) - 0.5f, frand(r) - 0.5f}), frand(r) * 20.0f - 10.0f};
        Box b;
        b.min = {frand(r) * 20.0f - 10.0f, frand(r) * 20.0f - 10.0f, frand(r) * 20.0f - 10.0f};
        b.max = b.min + vec3{frand(r) * 8.0f, frand(r) * 8.0f, frand(r) * 8.0f};
        int in = 0, out = 0;
        for (int c = 0; c < 8; ++c) {
            const vec3 q{(c & 1) ? b.max.x : b.min.x, (c & 2) ? b.max.y : b.min.y, (c & 4) ? b.max.z : b.min.z};
            const float s = p.distance(q);
            if (s > 1e-4f) ++in;
            if (s < -1e-4f) ++out;
        }
        const Side want = in == 8 ? Side::Inside : (out == 8 ? Side::Outside : Side::Intersect);
        const Side got = classify(p, b);
        if (in + out < 8) continue;  // Ecke auf der Ebene: Gleichstand, nicht vergleichen
        CHECK(got == want);
        ++counts[static_cast<int>(got) + 1];
    }
    CHECK(counts[0] > 1000);  // schneidend
    CHECK(counts[1] > 1000);  // außen
    CHECK(counts[2] > 1000);  // innen
    // Kasten gegen die bekannte Pyramide.
    const Frustum f = Frustum::from_camera(known_camera());
    uint32_t m = f.full_mask();
    CHECK(f.test_box({{190.0f, 95.0f, 45.0f}, {210.0f, 105.0f, 55.0f}}, m));
    CHECK_EQ(m, 0u);
    m = f.full_mask();
    CHECK(!f.test_box({{-50.0f, 95.0f, 45.0f}, {50.0f, 105.0f, 55.0f}}, m));
    m = f.full_mask();
    CHECK(f.test_box({{90.0f, 95.0f, 45.0f}, {110.0f, 105.0f, 55.0f}}, m));
    CHECK((m & (1u << Frustum::Near)) != 0u);
}

TEST("world: Pyramide aus Matrix gleich Pyramide aus Kamera") {
    MsvcRand r(13);
    for (int i = 0; i < 50; ++i) {
        FrustumCamera c;
        // Lage nahe am Ursprung: die nahe Ebene aus der Matrix (Zeile 3 + Zeile 2) verliert sonst durch Auslöschung
        // Stellen (Faktor etwa fern / nah), das wäre ein Test der float-Genauigkeit, nicht der Ebenen.
        c.eye = {frand(r) * 100.0f, frand(r) * 100.0f, frand(r) * 30.0f};
        const float yaw = frand(r) * 6.2831853f;
        c.forward = normalize(vec3{std::cos(yaw), std::sin(yaw), frand(r) - 0.8f});
        const float aspect = 4.0f / 3.0f;
        c.hfov = kMissionHfov;
        c.vfov = vertical_fov(c.hfov, 1.0f / aspect);
        c.near_m = 1.0f;
        c.far_m = 300.0f + frand(r) * 700.0f;
        const Frustum a = Frustum::from_camera(c);
        const mat4 vp =
            mat4::perspective(c.vfov, aspect, c.near_m, c.far_m) * mat4::look_at(c.eye, c.eye + c.forward, c.up);
        const Frustum b = Frustum::from_matrix(vp);
        REQUIRE(b.plane_count() == 6);
        for (int k = 0; k < 6; ++k) {
            CHECK_NEAR(dot(a.plane(k).normal, b.plane(k).normal), 1.0f, 1e-4);
            // Ferne Ebene (Zeile 3 - Zeile 2) ist in float ähnlich ungenau, darum relativ.
            CHECK_NEAR(a.plane(k).d, b.plane(k).d, 1e-2 + 1e-4 * std::fabs(a.plane(k).d));
        }
        // Zufällige Punkte gleich zugeordnet (mit Abstand zu den Ebenen).
        for (int j = 0; j < 200; ++j) {
            const vec3 p =
                c.eye + vec3{frand(r) * 800.0f - 400.0f, frand(r) * 800.0f - 400.0f, frand(r) * 200.0f - 100.0f};
            float margin = 1e30f;
            for (int k = 0; k < 6; ++k) margin = std::fmin(margin, std::fabs(a.plane(k).distance(p)));
            if (margin < 0.1f) continue;
            CHECK_EQ(a.contains(p), b.contains(p));
        }
    }
}
