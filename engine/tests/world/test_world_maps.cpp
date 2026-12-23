// Prüfungen an allen 25 Karten der Installation (docs/engine/welt-terrain.md 5.1, Arbeitspakete W2 bis W5):
// Kartendatei, Höhenfeld, Kugelbaum der Instanzen, Modell-Strahltest, Bodenhöhe auf der Brücke von c1m1a.
// Die POW-Prüfungen des Containers stehen in tests/data/test_pow.cpp. Ohne RESTTA_DATA übersprungen.
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "world/heightfield.h"
#include "world/model_tree.h"
#include "world/object_class_table.h"
#include "world/sphere_tree.h"
#include "world/terrain_file.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr const char* kMaps[] = {"c1m1a", "c1m1b", "c1m1c", "c1m1d", "c1m2", "c1m3", "c1m4",   "c1m5", "c1m6",
                                 "c1m7",  "c2m1",  "c2m2",  "c2m3",  "c2m4", "c2m5", "c2m6",   "c2m7", "c3m1",
                                 "c3m2",  "c3m3",  "c3m4",  "c3m5",  "c3m6", "c3m7", "endgame"};
constexpr size_t kMapCount = sizeof(kMaps) / sizeof(kMaps[0]);
// Klassen, deren Instanzen nicht im Kartenbereich stehen müssen.
constexpr const char* kNotPlaced[] = {"Sky", "Fog", "Water", "Lava", "Lava Skirt", "Skirt"};
constexpr bool kBruteForce = true;  // raycast_instance ohne Baum

float frand(MsvcRand& r) {
    return static_cast<float>(r.next()) / static_cast<float>(MsvcRand::kMax);
}

struct LoadedMap {
    std::string name;
    std::optional<MapFile> map;
    std::string error;
    Diagnostics diag;
    double seconds = 0.0;
};

// Alle Karten einmal je Testlauf laden (Ladezeit je Karte gemessen).
const std::vector<LoadedMap>& all_maps() {
    static std::vector<LoadedMap> maps;
    static bool done = false;
    if (done) return maps;
    done = true;
    const files::FileSystem fs(test::data_dir());
    for (const char* name : kMaps) {
        LoadedMap m;
        m.name = name;
        const auto t0 = std::chrono::steady_clock::now();
        auto r = load_map_file(fs, name, &m.diag);
        m.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (r)
            m.map = r.take();
        else
            m.error = r.error();
        maps.push_back(std::move(m));
    }
    return maps;
}

// Karte samt Höhenfeld, Instanzbaum und Blättern, wie World::load sie später aufbaut.
struct Scene {
    const MapFile* map = nullptr;
    Heightfield field;
    InstanceLeaves leaves;
    SphereTree tree;
};

Scene make_scene(const MapFile& m) {
    Scene s;
    s.map = &m;
    const Status st = s.field.build(heightfield_desc(m.terrain));
    if (!st) test::fail(__FILE__, __LINE__, m.map + ": " + st.error());
    s.leaves = instance_leaves(m);
    s.tree.build(s.leaves.spheres, s.leaves.masks);
    return s;
}

const MapFile& require_map(const char* name) {
    for (const LoadedMap& m : all_maps())
        if (m.name == name && m.map) return *m.map;
    test::fail(__FILE__, __LINE__, std::string("Karte fehlt: ") + name);
    throw test::Abort{};
}

struct ObjectHit {
    InstanceHit hit;
    uint32_t instance = 0;
};

// Strahl (dir normiert, Länge max_t) gegen alle Kartenobjekte mit Klassenmaske, über den Instanzbaum wie
// ray_sphere_tree_trace_549420 STTA 0x549420 und fn_5492c0 STTA 0x5492c0; best ist das Längenquadrat.
std::optional<ObjectHit> ray_objects(const Scene& s, const Ray& ray, float max_t, uint32_t mask) {
    float best = max_t * max_t;
    std::optional<ObjectHit> out;
    s.tree.visit_ray(ray, max_t, mask, [&](uint32_t leaf, float cur) {
        const uint32_t i = s.leaves.instances[leaf];
        const Instance& inst = s.map->instances[i];
        const auto h = raycast_instance(s.map->models[inst.model], inst, ray, best);
        if (!h) return cur;
        out = ObjectHit{*h, i};
        return std::sqrt(best);
    });
    return out;
}

// Gleiche Abfrage ohne Bäume: jede Instanz mit passender Maske, jede Fläche von Teil 0.
std::optional<ObjectHit> ray_objects_brute_force(const Scene& s, const Ray& ray, float max_t, uint32_t mask) {
    float best = max_t * max_t;
    std::optional<ObjectHit> out;
    for (size_t leaf = 0; leaf < s.leaves.instances.size(); ++leaf) {
        if (!(s.leaves.masks[leaf] & mask)) continue;
        const uint32_t i = s.leaves.instances[leaf];
        const Instance& inst = s.map->instances[i];
        const auto h = raycast_instance(s.map->models[inst.model], inst, ray, best, kBruteForce);
        if (h) out = ObjectHit{*h, i};
    }
    return out;
}

bool sphere_inside(const Sphere& inner, const Sphere& outer, float rel, float abs_m) {
    return distance(inner.center, outer.center) + inner.radius <= outer.radius * (1.0f + rel) + abs_m;
}

std::string two_digits(uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%02u", v);
    return b;
}

// Summen der Kartendatei-Invarianten über alle Karten (welt-terrain.md 2.5 und 5.1).
struct MapTotals {
    size_t parts = 0, instances = 0, first_paths = 0, without_sky = 0, placed = 0, in_area = 0, leaves = 0;
    size_t faces_checked = 0, faces_same_side = 0;
};

// Gitter, dobjsample.dat, Zellen, Materialindizes.
void check_terrain_grid(const MapFile& m, const std::string& n) {
    const TerrainFile& t = m.terrain;
    CHECK_EQ(t.level, 2u);
    CHECK_EQ(t.heights.size(), size_t{t.points_x()} * t.points_y());
    CHECK_EQ(t.sample_width, t.points_x());
    CHECK_EQ(t.sample_height, t.points_y());
    CHECK_EQ(t.colours.size(), t.heights.size());
    CHECK_EQ(t.surface.size(), size_t{t.cells_x} * t.cells_y);
    CHECK(t.terrain_materials <= m.materials.size());
    for (const uint32_t v : t.surface) {
        if (surface_material(v) >= t.terrain_materials) {
            test::fail(__FILE__, __LINE__, n + ": Zellmaterial außerhalb");
            break;
        }
    }
    CHECK_NEAR(t.step, 5.0f, 0.0);
    CHECK(t.offset == vec3{});
}

// Großtexturen tsource/mar%02d%02d128.ppm (x >> 3, y >> 3), fn_543820 STTA 0x543820.
void check_large_textures(const files::FileSystem& fs, const TerrainFile& t, const std::string& n) {
    const uint32_t gx = (t.cells_x + 7) / 8, gy = (t.cells_y + 7) / 8;
    size_t mar = 0;
    for (const std::string& f : fs.list(map_path(n, "tsource"))) {
        if (f.size() == 14 && files::iequals(f.substr(0, 3), "mar") && files::iequals(f.substr(7), "128.ppm")) ++mar;
    }
    CHECK_EQ(mar, size_t{gx} * gy);
    for (uint32_t x = 0; x < gx; ++x)
        for (uint32_t y = 0; y < gy; ++y)
            if (!fs.exists(map_path(n, "tsource/mar" + two_digits(x) + two_digits(y) + "128.ppm")))
                test::fail(__FILE__, __LINE__, n + ": mar" + two_digits(x) + two_digits(y) + "128.ppm fehlt");
}

// Texturpfade der MATS (erster Verweis) vorhanden.
void check_material_paths(const files::FileSystem& fs, const MapFile& m, const std::string& n, MapTotals& totals) {
    for (const Material& mat : m.materials) {
        if (!mat.has_texture()) continue;
        ++totals.first_paths;
        if (!fs.exists(map_path(n, mat.texture))) test::fail(__FILE__, __LINE__, n + ": fehlt " + mat.texture);
    }
}

// Umlaufsinn: Die Flächennormale der Datei zeigt zur Seite, von der der einseitige Strahltest (v[0], v[2], v[1])
// trifft, also wie (v1 - v0) × (v2 - v0).
void count_face_winding(const ModelPart& p, MapTotals& totals) {
    for (const ModelFace& f : p.faces) {
        const vec3 a = p.vertices[f.index[0]].pos, b = p.vertices[f.index[1]].pos;
        const vec3 c = p.vertices[f.index[2]].pos;
        const vec3 x = cross(b - a, c - a);
        if (length(x) < 1e-6f) continue;  // entartet
        ++totals.faces_checked;
        if (dot(normalize(x), f.normal) > 0.9f) ++totals.faces_same_side;
    }
}

// Knoten i und seine Kinder: Index, Elternverweis und Kinder-Kugeln in der Elternkugel (Toleranz 0.1 % plus 1 cm).
bool node_consistent(const ModelPart& p, size_t i) {
    const ModelNode& node = p.nodes[i];
    bool contained = node.self == static_cast<int32_t>(i);
    for (const int32_t c : node.child) {
        if (c < 0) continue;
        const ModelNode& kid = p.nodes[static_cast<size_t>(c)];
        if (kid.parent != static_cast<int32_t>(i)) contained = false;
        if (!sphere_inside(kid.sphere, node.sphere, 1e-3f, 0.01f)) contained = false;
    }
    return contained;
}

// Knotenbaum eines Teils: 2·nf - 1 Knoten, Wurzel zuletzt, jede Fläche genau ein Blatt.
void check_node_tree(const ModelPart& p, const std::string& model_name, const std::string& n, MapTotals& totals) {
    const size_t nf = p.faces.size();
    CHECK_EQ(p.nodes.size(), 2 * nf - 1);
    const ModelNode& root = p.nodes.back();
    CHECK_EQ(root.self, static_cast<int32_t>(p.nodes.size() - 1));
    CHECK_EQ(root.parent, -1);
    std::vector<int> leaf_of(nf, 0);
    bool contained = true;
    for (size_t i = 0; i < p.nodes.size(); ++i) {
        const ModelNode& node = p.nodes[i];
        if (!node_consistent(p, i)) contained = false;
        if (node.face >= 0) {
            ++leaf_of[static_cast<size_t>(node.face)];
            ++totals.leaves;
        }
    }
    if (!contained) test::fail(__FILE__, __LINE__, n + ": Knotenbaum von " + model_name);
    if (std::any_of(leaf_of.begin(), leaf_of.end(), [](int c) { return c != 1; }))
        test::fail(__FILE__, __LINE__, n + ": Fläche ohne genau ein Blatt in " + model_name);
}

// Ein Teil eines Modells: geladen, mit Flächen, Umlaufsinn, Knotenbaum.
void check_model_part(const ModelPart& p, const Model& model, const std::string& n, MapTotals& totals) {
    if (!p.loaded) {
        test::fail(__FILE__, __LINE__, n + ": Teil fehlt in " + model.name);
        return;
    }
    ++totals.parts;
    const size_t nf = p.faces.size();
    REQUIRE(nf > 0);
    count_face_winding(p, totals);
    check_node_tree(p, model.name, n, totals);
}

// Modelle: höchstens 500, bekannte Klasse, Baum je Teil.
void check_models(const MapFile& m, const std::string& n, MapTotals& totals) {
    CHECK(m.models.size() <= kMaxModels);
    for (const Model& model : m.models) {
        if (!find_object_class(model.class_name))
            test::fail(__FILE__, __LINE__, n + ": Klasse unbekannt " + model.class_name);
        for (const ModelPart& p : model.parts) check_model_part(p, model, n, totals);
    }
}

// Instanz: Matrix mal Kehrmatrix, Farben je Teil, Lage im Kartenbereich.
void check_instance(const MapFile& m, const Instance& inst, const std::string& n, MapTotals& totals) {
    const TerrainFile& t = m.terrain;
    const Model& model = m.models[inst.model];
    const mat4 p = inst.to_world * inst.to_local;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            if (std::fabs(p.at(r, c) - (r == c ? 1.0f : 0.0f)) > 1e-3f)
                test::fail(__FILE__, __LINE__, n + ": Matrix mal Kehrmatrix bei " + inst.name);
    REQUIRE(inst.colours.size() == model.parts.size());
    for (size_t k = 0; k < model.parts.size(); ++k) CHECK_EQ(inst.colours[k].size(), model.parts[k].vertices.size());
    if (std::any_of(std::begin(kNotPlaced), std::end(kNotPlaced), [&](const char* c) { return model.class_name == c; }))
        return;
    ++totals.placed;
    const vec3 c = instance_sphere(model, inst).center;
    const float w = static_cast<float>(t.cells_x) * kCellEdge, d = static_cast<float>(t.cells_y) * kCellEdge;
    if (c.x >= 0.0f && c.x <= w && c.y >= 0.0f && c.y <= d) ++totals.in_area;
}

// Instanzen einer Karte; liefert die Zahl der Himmel.
size_t check_instances(const MapFile& m, const std::string& n, MapTotals& totals) {
    size_t sky = 0;
    for (const Instance& inst : m.instances) {
        ++totals.instances;
        if (files::iequals(m.models[inst.model].class_name, "Sky")) ++sky;
        check_instance(m, inst, n, totals);
    }
    return sky;
}

// Brute Force über alle Gitterquadrate unter dem Strahlstück (ein Quadrat Rand): jeder mögliche Treffer liegt in
// diesem Rechteck.
std::optional<float> raycast_squares(const Heightfield& h, const Ray& ray, float max_t) {
    const vec3 e = ray.at(max_t);
    const float inv = 1.0f / h.step();
    auto clampi = [](float v, int hi) { return std::clamp(static_cast<int>(std::floor(v)), 0, hi); };
    const int sx_max = static_cast<int>(h.points_x()) - 2, sy_max = static_cast<int>(h.points_y()) - 2;
    const int x0 = clampi(std::min(ray.origin.x, e.x) * inv - 1.0f, sx_max);
    const int x1 = clampi(std::max(ray.origin.x, e.x) * inv + 1.0f, sx_max);
    const int y0 = clampi(std::min(ray.origin.y, e.y) * inv - 1.0f, sy_max);
    const int y1 = clampi(std::max(ray.origin.y, e.y) * inv + 1.0f, sy_max);
    std::optional<float> b;
    float best = max_t;
    for (int sy = y0; sy <= y1; ++sy) {
        for (int sx = x0; sx <= x1; ++sx) {
            for (const auto& tri : h.square_triangles(static_cast<uint32_t>(sx), static_cast<uint32_t>(sy))) {
                const auto tt = Heightfield::intersect_triangle(ray, tri, best);
                if (!tt || (b && !(*tt < best))) continue;
                best = *tt;
                b = *tt;
            }
        }
    }
    return b;
}

struct RayCompare {
    int mismatch = 0;
    int hits = 0;
};

// 10000 Zufallsstrahlen gegen das Höhenfeld einer Karte: raycast gegen raycast_squares.
RayCompare compare_field_rays(const Heightfield& h) {
    const float w = static_cast<float>(h.cells_x()) * h.cell_edge();
    const float d = static_cast<float>(h.cells_y()) * h.cell_edge();
    MsvcRand r(4711);
    RayCompare out;
    for (int i = 0; i < 10000; ++i) {
        Ray ray;
        ray.origin = {frand(r) * (w + 40.0f) - 20.0f, frand(r) * (d + 40.0f) - 20.0f, frand(r) * 180.0f};
        vec3 dir{frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f};
        if (i % 2 == 0) dir.z = -std::fabs(dir.z) - 0.3f;
        if (i % 97 == 0) dir = {0.0f, 0.0f, -1.0f};
        ray.dir = normalize(dir);
        const float max_t = 1.0f + frand(r) * 300.0f;
        const auto a = h.raycast(ray, max_t);
        const std::optional<float> b = raycast_squares(h, ray, max_t);
        if (a.has_value() != b.has_value()) {
            ++out.mismatch;
            continue;
        }
        if (!a) continue;
        ++out.hits;
        CHECK_EQ(a->t, *b);
    }
    return out;
}

struct ModelRayCounts {
    size_t rays = 0, hits = 0;
    int mismatch = 0;
};

// 20 Strahlen auf Punkte der Kugel einer Instanz, Baum (bsp_ray_walk_548dc0) gegen alle Flächen.
void compare_instance_rays(const Model& model, const Instance& inst, MsvcRand& r, ModelRayCounts& counts) {
    const Sphere s = instance_sphere(model, inst);
    for (int k = 0; k < 20; ++k) {
        const vec3 target =
            s.center + vec3{frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f} * s.radius;
        const vec3 from =
            s.center + normalize(vec3{frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 0.5f}) *
                           (s.radius * 1.5f + 1.0f);
        const Ray ray{from, normalize(target - from)};
        float best_a = 1e12f, best_b = 1e12f;
        const auto a = raycast_instance(model, inst, ray, best_a);
        const auto b = raycast_instance(model, inst, ray, best_b, kBruteForce);
        ++counts.rays;
        if (a.has_value() != b.has_value() || best_a != best_b) {
            ++counts.mismatch;
            continue;
        }
        if (a) ++counts.hits;
    }
}

}  // namespace

TEST("world: alle 25 Karten laden unter 2 s ohne Diagnose") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(test::data_dir());
    // Genau diese 25 Ordner mit terrain.ter.
    size_t on_disk = 0;
    for (const std::string& d : fs.list("Export/Terrain"))
        if (fs.exists(map_path(d, "terrain.ter"))) ++on_disk;
    CHECK_EQ(on_disk, kMapCount);
    double slowest = 0.0;
    for (const LoadedMap& m : all_maps()) {
        if (!m.map) {
            test::fail(__FILE__, __LINE__, m.name + ": " + m.error);
            continue;
        }
        for (const Diagnostic& d : m.diag) test::fail(__FILE__, __LINE__, m.name + ": " + d.code + " " + d.text);
        if (m.seconds >= 2.0) test::fail(__FILE__, __LINE__, m.name + ": Ladezeit " + std::to_string(m.seconds));
        slowest = std::max(slowest, m.seconds);
    }
    std::printf("             langsamste Karte %.3f s\n", slowest);
}

TEST("world: Kartendatei-Invarianten über 25 Karten") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(test::data_dir());
    MapTotals totals;
    for (const LoadedMap& lm : all_maps()) {
        if (!lm.map) continue;
        const MapFile& m = *lm.map;
        const TerrainFile& t = m.terrain;
        const std::string& n = lm.name;
        check_terrain_grid(m, n);
        check_large_textures(fs, t, n);
        check_material_paths(fs, m, n, totals);
        check_models(m, n, totals);
        const size_t sky = check_instances(m, n, totals);
        CHECK(sky <= 1);
        if (sky == 0) ++totals.without_sky;
        // Höhenfeld baut.
        Heightfield h;
        CHECK(h.build(heightfield_desc(t)).ok());
    }
    // Zahlen der Messung in welt-terrain.md 2.5 und 5.1.
    CHECK_EQ(totals.parts, 2307u);
    CHECK_EQ(totals.instances, 2771u);
    CHECK_EQ(totals.first_paths, 1670u);
    CHECK_EQ(totals.without_sky, 6u);
    CHECK_EQ(totals.placed, 2567u);
    CHECK(totals.in_area * 100 >= totals.placed * 99);
    CHECK_EQ(totals.leaves, 114975u);
    std::printf("             %zu von %zu Instanzen im Kartenbereich\n", totals.in_area, totals.placed);
    std::printf("             %zu von %zu Flächen mit Normale wie (v1 - v0) x (v2 - v0)\n", totals.faces_same_side,
                totals.faces_checked);
    CHECK(totals.faces_same_side * 100 >= totals.faces_checked * 99);
}

TEST("world: Instanzkugeln liegen in allen Vorfahren (25 Karten)") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    size_t checked = 0;
    for (const LoadedMap& lm : all_maps()) {
        if (!lm.map) continue;
        Diagnostics diag;
        const InstanceLeaves leaves = instance_leaves(*lm.map, &diag);
        CHECK(diag.empty());
        SphereTree tree;
        tree.build(leaves.spheres, leaves.masks);
        REQUIRE(!tree.empty());
        const auto& nodes = tree.nodes();
        int bad = 0;
        for (uint32_t leaf = 0; leaf < leaves.spheres.size(); ++leaf) {
            const Sphere& s = leaves.spheres[leaf];
            for (int32_t a = nodes[static_cast<size_t>(tree.leaf_node(leaf))].parent; a != SphereTree::kNone;
                 a = nodes[static_cast<size_t>(a)].parent) {
                if (!sphere_inside(s, nodes[static_cast<size_t>(a)].sphere, 1e-5f, 1e-4f)) ++bad;
                ++checked;
            }
            // Maske des Blatts ist im ODER der Wurzel enthalten.
            if ((nodes[static_cast<size_t>(tree.root())].mask & leaves.masks[leaf]) != leaves.masks[leaf]) ++bad;
        }
        if (bad) test::fail(__FILE__, __LINE__, lm.name + ": " + std::to_string(bad) + " Kugeln ragen heraus");
    }
    CHECK(checked > 10000);
}

TEST("world: Höhenfeld-Strahltest gleich Brute Force auf 3 Karten") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    int total_hits = 0;
    for (const char* name : {"c1m1a", "c2m3", "c3m5"}) {
        const MapFile& m = require_map(name);
        Heightfield h;
        REQUIRE(h.build(heightfield_desc(m.terrain)).ok());
        const RayCompare rc = compare_field_rays(h);
        if (rc.mismatch)
            test::fail(__FILE__, __LINE__, std::string(name) + ": " + std::to_string(rc.mismatch) + " Abweichungen");
        CHECK(rc.hits > 2000);
        total_hits += rc.hits;
    }
    std::printf("             %d Treffer\n", total_hits);
}

TEST("world: Modell-Strahltest gleich Brute Force über alle Instanzen") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    // Je Instanz aller 25 Karten Strahlen auf Punkte ihrer Kugel, Baum (bsp_ray_walk_548dc0) gegen alle Flächen.
    ModelRayCounts counts;
    size_t instances = 0;
    for (const LoadedMap& lm : all_maps()) {
        if (!lm.map) continue;
        const MapFile& m = *lm.map;
        MsvcRand r(17);
        for (const Instance& inst : m.instances) {
            ++instances;
            compare_instance_rays(m.models[inst.model], inst, r, counts);
        }
    }
    CHECK_EQ(counts.mismatch, 0);
    CHECK_EQ(instances, 2771u);
    CHECK(counts.hits * 20 > counts.rays);  // einseitige Flächen: viele Strahlen auf die Kugel gehen durch
    std::printf("             %zu Strahlen, %zu Treffer, %d Abweichungen\n", counts.rays, counts.hits, counts.mismatch);
}

TEST("world: Strahl gegen Kartenobjekte über den Instanzbaum gleich Brute Force") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    int mismatch = 0, hits = 0;
    for (const char* name : {"c1m1a", "c1m4", "c2m3"}) {
        const Scene s = make_scene(require_map(name));
        const float w = static_cast<float>(s.field.cells_x()) * s.field.cell_edge();
        const float d = static_cast<float>(s.field.cells_y()) * s.field.cell_edge();
        MsvcRand r(321);
        for (int i = 0; i < 3000; ++i) {
            Ray ray;
            ray.origin = {frand(r) * w, frand(r) * d, 2.0f + frand(r) * 60.0f};
            vec3 dir{frand(r) * 2.0f - 1.0f, frand(r) * 2.0f - 1.0f, -frand(r) * 0.6f};
            if (i % 3 == 0) dir = {0.0f, 0.0f, -1.0f};
            ray.dir = normalize(dir);
            const float max_t = 5.0f + frand(r) * 400.0f;
            const auto a = ray_objects(s, ray, max_t, kClassRayTest);
            const auto b = ray_objects_brute_force(s, ray, max_t, kClassRayTest);
            if (a.has_value() != b.has_value()) {
                ++mismatch;
                continue;
            }
            if (!a) continue;
            ++hits;
            CHECK_EQ(a->hit.dist_sq, b->hit.dist_sq);
            CHECK(a->hit.dist_sq < max_t * max_t);
        }
    }
    CHECK_EQ(mismatch, 0);
    CHECK(hits > 300);
    std::printf("             %d Treffer\n", hits);
}

TEST("world: Bodenhöhe auf der Brücke von c1m1a liegt auf der Brücke") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    const Scene s = make_scene(require_map("c1m1a"));
    const MapFile& m = *s.map;
    int bridges = 0;
    for (uint32_t i = 0; i < m.instances.size(); ++i) {
        const Instance& inst = m.instances[i];
        const Model& model = m.models[inst.model];
        if (model.class_name != "Bridge") continue;
        ++bridges;
        // Höchste nach oben zeigende Fläche von Teil 0 in der Welt; ihr Schwerpunkt ist ein Punkt der Fahrbahn.
        const ModelPart& p = model.parts[0];
        vec3 deck{};
        float top = -1e9f;
        for (const ModelFace& f : p.faces) {
            const vec3 a = affine_point(inst.to_world, p.vertices[f.index[0]].pos);
            const vec3 b = affine_point(inst.to_world, p.vertices[f.index[1]].pos);
            const vec3 c = affine_point(inst.to_world, p.vertices[f.index[2]].pos);
            const vec3 nrm = normalize(cross(b - a, c - a));
            const vec3 mid = (a + b + c) / 3.0f;
            if (nrm.z > 0.9f && mid.z > top) {
                top = mid.z;
                deck = mid;
            }
        }
        REQUIRE(top > -1e9f);
        // Bodenhöhe wie ground_height_max_5061e0: max(Gitterhöhe, Strahl von z = 600 senkrecht nach unten, Länge
        // 1000, gegen Kartenobjekte mit Maske 0x40).
        const float grid = s.field.height_at(deck.x, deck.y).value_or(0.0f);
        const Ray down{{deck.x, deck.y, 600.0f}, {0.0f, 0.0f, -1.0f}};
        const auto hit = ray_objects(s, down, 1000.0f, kClassRayTest);
        REQUIRE(hit.has_value());
        CHECK_EQ(hit->instance, i);
        const float ground = std::max(grid, hit->hit.point.z);
        CHECK_NEAR(ground, deck.z, 0.05);
        CHECK(ground > grid + 1.0f);
        std::printf("             Brücke %s: Fahrbahn %.2f m, Gitter darunter %.2f m\n", inst.name.c_str(), ground,
                    grid);
    }
    CHECK_EQ(bridges, 1);
}
