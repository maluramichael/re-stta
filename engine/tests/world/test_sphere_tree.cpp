// Hüllkugelbaum mit erfundenen Kugeln (docs/engine/welt-terrain.md 5.1, W4). Abfragen gegen Brute Force.
#include "test.h"

#include "core/random.h"
#include "world/frustum.h"
#include "world/sphere_tree.h"

#include <cmath>
#include <cstdint>
#include <set>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

float frand(MsvcRand& r) {
    return static_cast<float>(r.next()) / static_cast<float>(MsvcRand::kMax);
}

struct Scene {
    std::vector<Sphere> spheres;
    std::vector<uint32_t> masks;
    SphereTree tree;
};

// Zufällige Instanzen auf einer Karte von 1280 x 1280 m (größte Karte 64 x 64 Zellen), Radien 0.5 bis 30 m,
// Masken aus wenigen Bits wie die Klassenflags (z.B. 0x40 für Strahltests, 0 für Wasser).
Scene make_scene(uint32_t seed, int n) {
    Scene s;
    MsvcRand r(seed);
    const uint32_t kinds[6] = {0xf7u, 0x6au, 0xfbu, 0x40u, 0x00u, 0xc0u};
    for (int i = 0; i < n; ++i) {
        Sphere sp;
        sp.center = {frand(r) * 1280.0f, frand(r) * 1280.0f, frand(r) * 60.0f};
        sp.radius = 0.5f + frand(r) * frand(r) * 30.0f;
        s.spheres.push_back(sp);
        s.masks.push_back(kinds[r.next() % 6]);
    }
    s.tree.build(s.spheres, s.masks);
    return s;
}

double dist(vec3 a, vec3 b) {
    const double dx = static_cast<double>(a.x) - b.x, dy = static_cast<double>(a.y) - b.y,
                 dz = static_cast<double>(a.z) - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Brute Force je Blatt: außen vor einer Ebene -> unsichtbar (-1), sonst Maske = Ebenen, die die Kugel schneidet.
std::vector<int64_t> frustum_masks_brute_force(const Scene& sc, const Frustum& f) {
    std::vector<int64_t> want(sc.spheres.size(), -1);
    for (uint32_t i = 0; i < sc.spheres.size(); ++i) {
        uint32_t m = 0;
        bool out = false;
        for (int k = 0; k < f.plane_count(); ++k) {
            const Side s = classify(f.plane(k), sc.spheres[i]);
            if (s == Side::Outside) out = true;
            if (s == Side::Intersect) m |= 1u << k;
        }
        if (!out) want[i] = m;
    }
    return want;
}

}  // namespace

TEST("world: Kugeln zusammenfassen wie 0x54a520") {
    const Sphere a{{0.0f, 0.0f, 0.0f}, 1.0f}, b{{4.0f, 0.0f, 0.0f}, 1.0f};
    const Sphere m = merge_spheres(a, b);
    CHECK_NEAR(m.center.x, 2.0f, 1e-6);
    CHECK_NEAR(m.radius, 3.0f, 1e-5);
    CHECK(m.radius >= 3.0f);
    CHECK_NEAR(merged_radius(a, b), 3.0f, 1e-6);
    // Ungleiche Radien: Hülle berührt beide außen.
    const Sphere c{{10.0f, 0.0f, 0.0f}, 3.0f};
    const Sphere mc = merge_spheres(a, c);
    CHECK_NEAR(mc.radius, 7.0f, 1e-5);
    CHECK_NEAR(mc.center.x, 6.0f, 1e-5);
    // Eine liegt in der anderen: die größere, in beiden Reihenfolgen.
    const Sphere big{{0.0f, 0.0f, 0.0f}, 5.0f}, small{{1.0f, 1.0f, 0.0f}, 1.0f};
    CHECK_NEAR(merge_spheres(big, small).radius, 5.0f, 1e-5);
    CHECK_NEAR(merge_spheres(small, big).radius, 5.0f, 1e-5);
    CHECK_NEAR(merged_radius(small, big), 5.0f, 0.0);
    CHECK_NEAR(merged_radius(big, small), 5.0f, 0.0);
    // Gleiche Mitte, gleicher Radius (D = 0): die erste.
    CHECK_NEAR(merge_spheres(a, a).radius, 1.0f, 1e-6);
}

TEST("world: Kugelbaum fasst vom Listenkopf aus zusammen") {
    // Vier Kugeln auf einer Linie: (0, 1) und (2, 3) werden Paare, dann beide zusammen.
    {
        const std::vector<Sphere> s = {{{0, 0, 0}, 0.5f}, {{1, 0, 0}, 0.5f}, {{10, 0, 0}, 0.5f}, {{11, 0, 0}, 0.5f}};
        SphereTree t;
        t.build(s);
        REQUIRE(t.nodes().size() == 7u);
        const auto& n = t.nodes();
        CHECK_EQ(t.root(), 6);
        CHECK_EQ(n[4].child[0], 0);
        CHECK_EQ(n[4].child[1], 1);
        CHECK_EQ(n[5].child[0], 2);
        CHECK_EQ(n[5].child[1], 3);
        CHECK_EQ(n[6].child[0], 4);
        CHECK_EQ(n[6].child[1], 5);
        CHECK_EQ(n[0].parent, 4);
        CHECK_EQ(n[6].parent, SphereTree::kNone);
    }
    // Kein globales nächstes Paar: Der Kopf (Kugel 0) nimmt seinen nächsten Partner (Kugel 1), obwohl 1 und 2 näher
    // beieinander liegen (bounding_sphere_tree_build_54a750).
    {
        const std::vector<Sphere> s = {{{0, 0, 0}, 0.5f}, {{10, 0, 0}, 0.5f}, {{11, 0, 0}, 0.5f}};
        SphereTree t;
        t.build(s);
        const auto& n = t.nodes();
        CHECK_EQ(n[3].child[0], 0);
        CHECK_EQ(n[3].child[1], 1);
        CHECK_EQ(n[4].child[0], 2);
        CHECK_EQ(n[4].child[1], 3);
    }
    // Ein Blatt ist selbst die Wurzel; ohne Blätter leer.
    SphereTree one;
    one.build(std::vector<Sphere>{{{1, 2, 3}, 4.0f}});
    CHECK_EQ(one.root(), 0);
    SphereTree none;
    none.build({});
    CHECK(none.empty());
    CHECK(!none.visit_sphere({{0, 0, 0}, 1e6f}, 0xffffffffu, [](uint32_t) { return true; }));
}

TEST("world: jede Blattkugel liegt in allen Vorfahren") {
    const Scene sc = make_scene(17, 600);
    const auto& n = sc.tree.nodes();
    CHECK_EQ(n.size(), 2 * sc.spheres.size() - 1);
    int bad = 0;
    for (uint32_t leaf = 0; leaf < sc.spheres.size(); ++leaf) {
        const int32_t self = sc.tree.leaf_node(leaf);
        CHECK_EQ(n[static_cast<size_t>(self)].leaf, static_cast<int32_t>(leaf));
        for (int32_t p = n[static_cast<size_t>(self)].parent; p != SphereTree::kNone;
             p = n[static_cast<size_t>(p)].parent) {
            const Sphere& ps = n[static_cast<size_t>(p)].sphere;
            if (dist(ps.center, sc.spheres[leaf].center) + sc.spheres[leaf].radius > ps.radius) ++bad;
            if ((n[static_cast<size_t>(p)].mask & sc.masks[leaf]) != sc.masks[leaf]) ++bad;
        }
    }
    CHECK_EQ(bad, 0);
}

TEST("world: Blattmaske wird nach oben verodert") {
    Scene sc = make_scene(5, 50);
    const auto root_mask = [&] { return sc.tree.nodes()[static_cast<size_t>(sc.tree.root())].mask; };
    uint32_t all = 0;
    for (const uint32_t m : sc.masks) all |= m;
    CHECK_EQ(root_mask(), all);
    for (uint32_t i = 0; i < 50; ++i) sc.tree.set_leaf_mask(i, 0);
    CHECK_EQ(root_mask(), 0u);
    sc.tree.set_leaf_mask(7, 0x40u);
    CHECK_EQ(root_mask(), 0x40u);
    int found = 0;
    sc.tree.visit_sphere({{640, 640, 0}, 1e5f}, 0x40u, [&](uint32_t leaf) {
        CHECK_EQ(leaf, 7u);
        ++found;
        return true;
    });
    CHECK_EQ(found, 1);
    sc.tree.set_leaf_mask(7, 0x01u);
    CHECK_EQ(root_mask(), 0x01u);
}

TEST("world: Kugelabfrage gleich Brute Force") {
    const Scene sc = make_scene(23, 700);
    MsvcRand r(41);
    int total = 0;
    for (int q = 0; q < 400; ++q) {
        const Sphere s{{frand(r) * 1280.0f, frand(r) * 1280.0f, frand(r) * 60.0f}, frand(r) * 120.0f};
        const uint32_t mask = (q % 4 == 0) ? 0xffffffffu : (q % 4 == 1 ? 0x40u : (q % 4 == 2 ? 0x80u : 0x01u));
        std::set<uint32_t> want;
        for (uint32_t i = 0; i < sc.spheres.size(); ++i) {
            if (!(sc.masks[i] & mask)) continue;
            const vec3 v = sc.spheres[i].center - s.center;
            const float rr = sc.spheres[i].radius + s.radius;
            if (rr * rr > dot(v, v)) want.insert(i);
        }
        std::set<uint32_t> got;
        const bool any = sc.tree.visit_sphere(s, mask, [&](uint32_t leaf) {
            got.insert(leaf);
            return true;
        });
        CHECK(got == want);
        CHECK_EQ(any, !want.empty());
        total += static_cast<int>(want.size());
        // Abbruch: Rückruf liefert false, danach kommt nichts mehr.
        int calls = 0;
        sc.tree.visit_sphere(s, mask, [&](uint32_t) {
            ++calls;
            return false;
        });
        CHECK_EQ(calls, want.empty() ? 0 : 1);
    }
    CHECK(total > 1000);
}

TEST("world: Strahlabfrage gleich Brute Force") {
    const Scene sc = make_scene(29, 700);
    MsvcRand r(43);
    int hits = 0;
    for (int q = 0; q < 1000; ++q) {
        Ray ray;
        ray.origin = {frand(r) * 1400.0f - 60.0f, frand(r) * 1400.0f - 60.0f, frand(r) * 80.0f};
        ray.dir = normalize(vec3{frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f, frand(r) * 0.6f - 0.3f});
        const float max_t = frand(r) * 1500.0f;
        const uint32_t mask = (q % 2) ? 0x40u : 0xffffffffu;
        // Besuchte Blätter, solange nichts trifft.
        std::set<uint32_t> want;
        for (uint32_t i = 0; i < sc.spheres.size(); ++i)
            if ((sc.masks[i] & mask) && SphereTree::ray_hits_sphere(ray, sc.spheres[i], max_t)) want.insert(i);
        std::set<uint32_t> got;
        const float out = sc.tree.visit_ray(ray, max_t, mask, [&](uint32_t leaf, float t) {
            got.insert(leaf);
            return t;
        });
        CHECK(got == want);
        CHECK_EQ(out, max_t);
        // Nächster Treffer: Rückruf liefert den Eintritt in die Blattkugel (Anfang innen: 0).
        auto entry = [&](uint32_t i) {
            const Sphere& s = sc.spheres[i];
            const vec3 v = s.center - ray.origin;
            const float t = dot(v, ray.dir);
            const float d2 = dot(v, v) - t * t;
            if (dot(v, v) < s.radius * s.radius) return 0.0f;
            return t - std::sqrt(s.radius * s.radius - d2);
        };
        float best = max_t;
        for (const uint32_t i : want) best = std::fmin(best, entry(i));
        const float near_t = sc.tree.visit_ray(ray, max_t, mask, [&](uint32_t leaf, float t) {
            const float e = entry(leaf);
            return e < t ? e : t;
        });
        CHECK_EQ(near_t, best);
        if (!want.empty()) ++hits;
    }
    CHECK(hits > 200);
}

TEST("world: Pyramidenabfrage gleich Brute Force mit Ebenenmaske") {
    const Scene sc = make_scene(31, 700);
    MsvcRand r(47);
    int visible = 0, partial = 0;
    for (int q = 0; q < 200; ++q) {
        FrustumCamera cam;
        cam.eye = {frand(r) * 1280.0f, frand(r) * 1280.0f, 20.0f + frand(r) * 60.0f};
        const float yaw = frand(r) * 6.2831853f;
        cam.forward = normalize(vec3{std::cos(yaw), std::sin(yaw), -0.2f - frand(r) * 0.6f});
        cam.vfov = vertical_fov(cam.hfov, 0.75f);
        cam.near_m = 1.0f;
        cam.far_m = 200.0f + frand(r) * 600.0f;
        const Frustum f = Frustum::from_camera(cam);
        const std::vector<int64_t> want = frustum_masks_brute_force(sc, f);
        std::vector<int64_t> got(sc.spheres.size(), -1);
        int dup = 0;
        sc.tree.visit_frustum(f, [&](uint32_t leaf, uint32_t mask) {
            if (got[leaf] != -1) ++dup;
            got[leaf] = mask;
        });
        CHECK_EQ(dup, 0);
        int diff = 0;
        for (size_t i = 0; i < want.size(); ++i) {
            if (want[i] != got[i]) ++diff;
            if (want[i] >= 0) ++visible;
            if (want[i] > 0) ++partial;
        }
        CHECK_EQ(diff, 0);
        // Gleiche Antwort wie die Einzelprüfung der Pyramide.
        for (uint32_t i = 0; i < sc.spheres.size(); i += 37) {
            uint32_t m = f.full_mask();
            const bool vis = f.test_sphere(sc.spheres[i], m);
            CHECK_EQ(vis, want[i] >= 0);
            if (vis) CHECK_EQ(static_cast<int64_t>(m), want[i]);
        }
    }
    CHECK(visible > 500);
    CHECK(partial > 50);
}
