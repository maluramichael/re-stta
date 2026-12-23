// Strahltest ins Modellteil (world/model_tree.h) mit erfundenen Teilen: Dreiecksregel wie ray_triangle_hit_549880,
// Baumlauf wie bsp_ray_walk_548dc0 gegen Brute Force, Instanz wie fn_548fb0. Echte Karten in test_world_maps.cpp.
#include "test.h"

#include "core/random.h"
#include "world/model_tree.h"
#include "world/sphere_tree.h"
#include "world/terrain_file.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <limits>
#include <optional>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr bool kBruteForce = true;  // raycast_instance ohne Baum

float frand(MsvcRand& r) {
    return static_cast<float>(r.next()) / static_cast<float>(MsvcRand::kMax);
}

// Teil aus Eckpunkten und Flächen; Knotenbaum wie im Exporter vermutet: je Fläche ein Blatt, dann paarweise von
// vorn zusammengefasst, Wurzel zuletzt (nn = 2·nf - 1, Kinder vor dem Elter).
ModelPart make_part(const std::vector<vec3>& pos, const std::vector<std::array<uint32_t, 3>>& faces) {
    ModelPart p;
    p.loaded = true;
    for (const vec3& v : pos) p.vertices.push_back({v, {0.0f, 0.0f}});
    p.normals.assign(pos.size(), vec3{0.0f, 0.0f, 1.0f});
    std::deque<int32_t> queue;
    for (uint32_t f = 0; f < faces.size(); ++f) {
        ModelFace face;
        face.index = faces[f];
        face.material = 0;
        p.faces.push_back(face);
        const vec3 a = pos[faces[f][0]], b = pos[faces[f][1]], c = pos[faces[f][2]];
        const vec3 m = (a + b + c) / 3.0f;
        const float r = std::max(distance(m, a), std::max(distance(m, b), distance(m, c)));
        ModelNode n;
        n.self = static_cast<int32_t>(f);
        n.face = static_cast<int32_t>(f);
        n.sphere = {m, r * 1.0001f + 1e-4f};
        p.nodes.push_back(n);
        queue.push_back(static_cast<int32_t>(f));
    }
    while (queue.size() > 1) {
        const int32_t a = queue.front();
        queue.pop_front();
        const int32_t b = queue.front();
        queue.pop_front();
        ModelNode n;
        n.self = static_cast<int32_t>(p.nodes.size());
        Sphere s = merge_spheres(p.nodes[static_cast<size_t>(a)].sphere, p.nodes[static_cast<size_t>(b)].sphere);
        s.radius = s.radius * 1.0001f + 1e-4f;
        n.sphere = s;
        n.child[0] = a;
        n.child[1] = b;
        p.nodes[static_cast<size_t>(a)].parent = n.self;
        p.nodes[static_cast<size_t>(b)].parent = n.self;
        p.nodes.push_back(n);
        queue.push_back(n.self);
    }
    return p;
}

// Zufällige kleine Dreiecke in einem Würfel von 20 m, beliebig ausgerichtet.
ModelPart random_part(uint32_t seed, int count) {
    MsvcRand r(seed);
    std::vector<vec3> pos;
    std::vector<std::array<uint32_t, 3>> faces;
    for (int i = 0; i < count; ++i) {
        const vec3 c{frand(r) * 20.0f - 10.0f, frand(r) * 20.0f - 10.0f, frand(r) * 20.0f - 10.0f};
        const uint32_t base = static_cast<uint32_t>(pos.size());
        for (int k = 0; k < 3; ++k)
            pos.push_back(c + vec3{frand(r) * 4.0f - 2.0f, frand(r) * 4.0f - 2.0f, frand(r) * 4.0f - 2.0f});
        faces.push_back({base, base + 1, base + 2});
    }
    return make_part(pos, faces);
}

Ray random_ray(MsvcRand& r) {
    Ray ray;
    ray.origin = {frand(r) * 40.0f - 20.0f, frand(r) * 40.0f - 20.0f, frand(r) * 40.0f - 20.0f};
    // Richtung grob zur Mitte, damit viele Strahlen etwas treffen.
    const vec3 target{frand(r) * 16.0f - 8.0f, frand(r) * 16.0f - 8.0f, frand(r) * 16.0f - 8.0f};
    ray.dir = normalize(target - ray.origin);
    return ray;
}

}  // namespace

TEST("world: Dreieckstest einseitig wie 0x549880") {
    const vec3 a{0, 0, 0}, b{1, 0, 0}, c{0, 1, 0};  // (b - a) × (c - a) = +z
    // Strahl in Richtung +z trifft (v0, v1, v2) = (a, b, c), Strahl nach unten nicht.
    {
        const auto h = ray_triangle(Ray{{0.2f, 0.3f, -2.0f}, {0, 0, 1}}, a, b, c);
        REQUIRE(h.has_value());
        CHECK_NEAR(h->point.x, 0.2f, 1e-6);
        CHECK_NEAR(h->point.y, 0.3f, 1e-6);
        CHECK_NEAR(h->point.z, 0.0f, 1e-6);
        CHECK_NEAR(h->dist_sq, 4.0f, 1e-5);
    }
    CHECK(!ray_triangle(Ray{{0.2f, 0.3f, 2.0f}, {0, 0, -1}}, a, b, c).has_value());
    // Umgekehrte Reihenfolge (wie bsp_ray_walk_548dc0 mit v[0], v[2], v[1]): nach unten trifft.
    CHECK(ray_triangle(Ray{{0.2f, 0.3f, 2.0f}, {0, 0, -1}}, a, c, b).has_value());
    // Hinter dem Anfang: kein Treffer.
    CHECK(!ray_triangle(Ray{{0.2f, 0.3f, 1.0f}, {0, 0, 1}}, a, b, c).has_value());
    // Kanten und Ecken gehören dazu (u = 0, v = 0, u + v = det).
    CHECK(ray_triangle(Ray{{0.0f, 0.0f, -1.0f}, {0, 0, 1}}, a, b, c).has_value());
    CHECK(ray_triangle(Ray{{0.5f, 0.0f, -1.0f}, {0, 0, 1}}, a, b, c).has_value());
    CHECK(ray_triangle(Ray{{0.5f, 0.5f, -1.0f}, {0, 0, 1}}, a, b, c).has_value());
    CHECK(!ray_triangle(Ray{{0.6f, 0.5f, -1.0f}, {0, 0, 1}}, a, b, c).has_value());
    CHECK(!ray_triangle(Ray{{-0.01f, 0.5f, -1.0f}, {0, 0, 1}}, a, b, c).has_value());
    // Streifender Strahl (det = 0) und winziges Dreieck (det < 1e-5, 0x55c5f8): kein Treffer.
    CHECK(!ray_triangle(Ray{{-1.0f, 0.2f, 0.0f}, {1, 0, 0}}, a, b, c).has_value());
    const float s = 0.003f;  // Fläche·2 = 9e-6 < 1e-5
    CHECK(!ray_triangle(Ray{{s * 0.2f, s * 0.2f, -1.0f}, {0, 0, 1}}, a, b * s, c * s).has_value());
    CHECK(ray_triangle(Ray{{0.001f, 0.001f, -1.0f}, {0, 0, 1}}, a, b * 0.004f, c * 0.004f).has_value());
    // NaN in der Richtung: kein Treffer.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(!ray_triangle(Ray{{0.2f, 0.3f, -2.0f}, {nan, 0, 1}}, a, b, c).has_value());
    // Schräger Strahl: Abstandsquadrat vom Anfang zum Punkt.
    const auto h = ray_triangle(Ray{{0.0f, 0.0f, -1.0f}, normalize(vec3{0.2f, 0.2f, 1.0f})}, a, b, c);
    REQUIRE(h.has_value());
    CHECK_NEAR(h->point.x, 0.2f, 1e-5);
    CHECK_NEAR(h->dist_sq, 0.04f + 0.04f + 1.0f, 1e-5);
}

TEST("world: Modellbaum gleich Brute Force") {
    const ModelPart part = random_part(5, 300);
    CHECK_EQ(part.nodes.size(), 2 * part.faces.size() - 1);
    MsvcRand r(99);
    int hits = 0, mismatch = 0;
    for (int i = 0; i < 20000; ++i) {
        const Ray ray = random_ray(r);
        const float limit = i % 4 == 0 ? 25.0f * 25.0f : std::numeric_limits<float>::max();
        float best_a = limit, best_b = limit;
        const auto a = raycast_part(part, ray, 1.0f, best_a);
        const auto b = raycast_part_brute_force(part, ray, 1.0f, best_b);
        if (a.has_value() != b.has_value()) {
            ++mismatch;
            continue;
        }
        CHECK_EQ(best_a, best_b);
        if (!a) continue;
        ++hits;
        CHECK_EQ(a->dist_sq, b->dist_sq);
        CHECK(a->dist_sq < limit);
        // Der Punkt liegt auf dem Strahl (Abstand zur Geraden klein).
        const vec3 w = a->point - ray.origin;
        const float t = dot(w, ray.dir);
        CHECK_NEAR(length(w - ray.dir * t), 0.0f, 1e-3);
    }
    CHECK_EQ(mismatch, 0);
    CHECK(hits > 2000);
}

TEST("world: Modellbaum übernimmt nur bessere Treffer") {
    // Zwei Flächen übereinander (z = 0 und z = 2), nach unten gerichtet getroffen (Reihenfolge v0, v2, v1).
    const std::vector<vec3> pos = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 2}, {1, 0, 2}, {0, 1, 2}};
    const ModelPart part = make_part(pos, {{0, 1, 2}, {3, 4, 5}});
    const Ray down{{0.2f, 0.2f, 5.0f}, {0, 0, -1}};
    float best = 1e6f;
    auto h = raycast_part(part, down, 1.0f, best);
    REQUIRE(h.has_value());
    CHECK_EQ(h->face, 1u);
    CHECK_NEAR(h->dist_sq, 9.0f, 1e-5);
    CHECK_EQ(best, h->dist_sq);
    // Mit Faktor: Abstandsquadrat mal Faktor.
    best = 1e6f;
    h = raycast_part(part, down, 4.0f, best);
    REQUIRE(h.has_value());
    CHECK_NEAR(h->dist_sq, 36.0f, 1e-4);
    // Bisheriges best kleiner: kein Treffer, best bleibt.
    best = 8.0f;
    CHECK(!raycast_part(part, down, 1.0f, best).has_value());
    CHECK_EQ(best, 8.0f);
    // Gleich gilt nicht als besser (strikt kleiner).
    best = 9.0f;
    CHECK(!raycast_part(part, down, 1.0f, best).has_value());
    // Testreihenfolge der Eckpunkte: v[0], v[2], v[1].
    best = 1e6f;
    h = raycast_part(part, down, 1.0f, best);
    REQUIRE(h.has_value());
    CHECK_EQ(h->vertex[0], 3u);
    CHECK_EQ(h->vertex[1], 5u);
    CHECK_EQ(h->vertex[2], 4u);
    // Von unten: einseitig, kein Treffer.
    best = 1e6f;
    CHECK(!raycast_part(part, Ray{{0.2f, 0.2f, -5.0f}, {0, 0, 1}}, 1.0f, best).has_value());
    // Teil ohne Knoten: kein Treffer.
    ModelPart empty = part;
    empty.nodes.clear();
    best = 1e6f;
    CHECK(!raycast_part(empty, down, 1.0f, best).has_value());
}

TEST("world: Instanz-Strahltest über Kehrmatrix, nur Teil 0") {
    // Teil 0: Fläche 10 x 10 m bei z = 1 im Modell (von oben sichtbar), Teil 1 daneben bei x = 30.
    Model model;
    model.name = "Box01";
    model.class_name = "Building";
    model.parts.push_back(make_part({{0, 0, 1}, {10, 0, 1}, {10, 10, 1}, {0, 10, 1}}, {{0, 1, 2}, {0, 2, 3}}));
    model.parts.push_back(make_part({{30, 0, 1}, {40, 0, 1}, {40, 10, 1}}, {{0, 1, 2}}));
    model.bounds = {{5, 5, 1}, 30.0f};
    Instance inst;
    inst.to_world =
        mat4::translate({100.0f, 200.0f, 5.0f}) * mat4::rotate_z(deg_to_rad(90.0f)) * mat4::scale({2.0f, 2.0f, 2.0f});
    inst.to_local = inverse(inst.to_world);
    inst.scale = max_axis_length(inst.to_world);
    CHECK_NEAR(inst.scale, 2.0f, 1e-5);
    inst.colours = {{0xff000001u, 0xff000002u, 0xff000003u, 0xff000004u}, {1u, 2u, 3u}};

    // Modellpunkt (2, 3, 1) liegt in der Welt bei (100 - 6, 200 + 4, 5 + 2).
    const Ray down{{94.0f, 204.0f, 50.0f}, {0, 0, -1}};
    float best = 100.0f * 100.0f;
    const auto h = raycast_instance(model, inst, down, best);
    REQUIRE(h.has_value());
    CHECK_NEAR(h->point.x, 94.0f, 1e-3);
    CHECK_NEAR(h->point.y, 204.0f, 1e-3);
    CHECK_NEAR(h->point.z, 7.0f, 1e-3);
    CHECK_NEAR(h->dist_sq, 43.0f * 43.0f, 0.05);  // Weltlänge², Faktor 1/|d_local|² = 4
    CHECK_EQ(best, h->dist_sq);
    CHECK_EQ(h->colour[0], inst.colours[0][h->vertex[0]]);
    // Brute Force gleich.
    float best_b = 100.0f * 100.0f;
    const auto hb = raycast_instance(model, inst, down, best_b, kBruteForce);
    REQUIRE(hb.has_value());
    CHECK_EQ(hb->dist_sq, h->dist_sq);
    // Zu kurz: kein Treffer.
    best = 40.0f * 40.0f;
    CHECK(!raycast_instance(model, inst, down, best).has_value());
    // ORIGINAL: Teil 1 (Modell x = 35, y = 3 -> Welt (94, 270, 7)) ist für Strahltests unsichtbar.
    best = 1e6f;
    CHECK(!raycast_instance(model, inst, Ray{{94.0f, 270.0f, 50.0f}, {0, 0, -1}}, best).has_value());
    // Von unten: einseitig.
    best = 1e6f;
    CHECK(!raycast_instance(model, inst, Ray{{94.0f, 204.0f, -50.0f}, {0, 0, 1}}, best).has_value());
}
