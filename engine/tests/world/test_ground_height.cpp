// Tests der Bodenhöhe wie ground_height_objects_488fd0 (world/ground_height.h, Paket w10-wegnetz): erfundene Karte mit
// Brücke und Tunneldecke, dazu der Beweger darauf (MovementSystem::set_object_ground) und die Karten der Installation
// (RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "mission/commands.h"
#include "mission/move.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/ground_height.h"
#include "world/world.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr float kGrid = 1.0f;  // Höhe des erfundenen Gitters

// Modell aus einer waagrechten Platte x, y in [-half, half] in Höhe 0, Normale nach oben.
Model slab(const char* name, float half) {
    ModelPart p;
    p.loaded = true;
    for (const vec3 v : {vec3{-half, -half, 0}, vec3{half, -half, 0}, vec3{half, half, 0}, vec3{-half, half, 0}}) {
        ModelVertex mv;
        mv.pos = v;
        p.vertices.push_back(mv);
        p.normals.push_back({0, 0, 1});
    }
    const Sphere all{{0, 0, 0}, half * 1.5f};
    int32_t self = 0;
    for (const auto& idx : {std::array<uint32_t, 3>{0, 1, 2}, std::array<uint32_t, 3>{0, 2, 3}}) {
        ModelFace f;
        f.index = idx;
        f.flags = 1;
        f.material = 0;
        f.normal = {0, 0, 1};
        p.faces.push_back(f);
        ModelNode n;
        n.self = self;
        n.face = self;
        n.sphere = all;
        p.nodes.push_back(n);
        ++self;
    }
    ModelNode root;
    root.self = 2;
    root.child[0] = 0;
    root.child[1] = 1;
    root.sphere = all;
    p.nodes.push_back(root);
    p.bounds = all;
    Model m;
    m.name = name;
    m.class_name = "Bridge";
    m.parts.push_back(p);
    m.bounds = all;
    return m;
}

Instance place(const std::string& name, uint32_t model, vec3 at) {
    Instance i;
    i.name = name;
    i.class_name = "Bridge";
    i.model = model;
    i.to_world = mat4::translate(at);
    i.to_local = inverse(i.to_world);
    i.scale = 1.0f;
    return i;
}

// Gitter 4 x 2 Zellen (80 x 40 m) in Höhe kGrid. Instanzen:
//   0 "Deck"      Platte 10 x 10 m bei (30, 20) in Höhe 4 (Brücke)
//   1 "Upper"     dieselbe Stelle in Höhe 6
//   2 "Roof"      Platte 10 x 10 m bei (50, 20) in Höhe 9 (Tunneldecke)
//   3 "Sunk"      Platte unter dem Gitter bei (70, 20)
//   4 "NameWithMoreThanTwentyCharacters_A" bei (10, 20)
MapFile test_map() {
    MapFile m;
    m.map = "ground";
    m.terrain.level = 2;
    m.terrain.cells_x = 4;
    m.terrain.cells_y = 2;
    m.terrain.heights.assign(static_cast<size_t>(m.terrain.points_x()) * m.terrain.points_y(), kGrid);
    m.terrain.surface.assign(8, 0u);
    m.materials.resize(1);
    m.models = {slab("Slab", 5.0f)};
    m.instances = {place("Deck", 0, {30, 20, 4}), place("Upper", 0, {30, 20, 6}), place("Roof", 0, {50, 20, 9}),
                   place("Sunk", 0, {70, 20, -3}), place("NameWithMoreThanTwentyCharacters_A", 0, {10, 20, 3})};
    return m;
}

float height(const World& w, std::vector<uint32_t> objects, float x, float y) {
    return ground_height_objects(w, objects, x, y).value_or(-1000.0f);
}

}  // namespace

TEST("world: ground_height_objects nimmt nur die genannten Objekte, die oberste Fläche über dem Gitter") {
    World w;
    CHECK(!ground_height_objects(w, {}, 10, 10).has_value());
    REQUIRE(w.load(test_map(), TextureLookup{}).ok());
    // Ohne Objekte das Gitter, auch unter Brücke und Decke.
    CHECK_EQ(height(w, {}, 30, 20), kGrid);
    CHECK_EQ(height(w, {}, 50, 20), kGrid);
    // Brücke genannt: ihre Fläche; die Decke nebenan zählt nicht.
    CHECK_NEAR(height(w, {0}, 30, 20), 4.0, 1e-4);
    CHECK_NEAR(height(w, {0, 1}, 30, 20), 6.0, 1e-4);
    CHECK_NEAR(height(w, {1, 0}, 30, 20), 6.0, 1e-4);
    CHECK_EQ(height(w, {0}, 50, 20), kGrid);
    // Daneben und unter dem Gitter: Gitter.
    CHECK_EQ(height(w, {0}, 37, 20), kGrid);
    CHECK_EQ(height(w, {3}, 70, 20), kGrid);
    // Verborgene Instanz (Flag 0x4) und unbekannter Index zählen nicht.
    w.set_instance_flags(1, kInstanceNoRayTest, 0);
    CHECK_NEAR(height(w, {0, 1, 99}, 30, 20), 4.0, 1e-4);
    // Außerhalb des Gitters leer.
    CHECK(!ground_height_objects(w, {}, -1, 10).has_value());
    CHECK(!ground_height_objects(w, {}, 10, 41).has_value());
}

TEST("world: InstanceNames vergleicht 20 Zeichen in genauer Schreibung") {
    const MapFile map = test_map();
    const InstanceNames names(map);
    CHECK_EQ(names.find("Deck").value_or(99), 0u);
    CHECK_EQ(names.find("Roof").value_or(99), 2u);
    CHECK(!names.find("deck").has_value());
    CHECK(!names.find("Dec").has_value());
    CHECK(!names.find("Deck2").has_value());
    CHECK_EQ(names.find("NameWithMoreThanTwenXYZ").value_or(99), 4u);
    CHECK(!names.find("NameWithMoreThanTwe").has_value());
    const std::vector<std::string> asked = {"Upper", "Nowhere", "Deck", "Upper"};
    CHECK_EQ(names.resolve(asked), (std::vector<uint32_t>{1, 0}));
}

namespace {

constexpr uint32_t kCornerFlags = 0x10000u;

// Drei Regionen in einer Reihe (x 0..20, 20..40, 40..60; y 10..30). Der Knoten der mittleren nennt die Brücke, die
// Decke über der dritten steht an keinem Knoten.
nav::NavMesh strip() {
    nav::NavFile f;
    int line = 1;
    const auto node = [&](int32_t id, uint32_t flags, float x, float y, float z) {
        nav::FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = {x, y, z};
        n.radius = 20.0f;
        n.line = line++;
        f.nodes.push_back(n);
    };
    const auto link = [&](int32_t a, int32_t b) {
        for (nav::FileNode& n : f.nodes) {
            if (n.id == a) n.links.push_back(nav::FileLink{a, b, 256, 10.0f, 1});
            if (n.id == b) n.links.push_back(nav::FileLink{b, a, 256, 10.0f, 1});
        }
    };
    node(100, 0, 10, 20, kGrid);
    node(101, 0, 30, 20, 4);
    node(102, 0, 50, 20, kGrid);
    for (int i = 0; i < 4; ++i) {
        node(1 + i, kCornerFlags, 20.0f * static_cast<float>(i), 10, kGrid);
        node(11 + i, kCornerFlags, 20.0f * static_cast<float>(i), 30, kGrid);
    }
    for (int i = 0; i < 3; ++i) {
        link(1 + i, 2 + i);
        link(11 + i, 12 + i);
    }
    for (int i = 0; i < 4; ++i) link(1 + i, 11 + i);
    link(100, 101);
    link(101, 102);
    for (nav::FileNode& n : f.nodes)
        if (n.id == 101) n.objects = {"Deck"};
    auto m = nav::NavMesh::build(f);
    REQUIRE(m.ok());
    return m.take();
}

struct Sim {
    game::units::UnitList units;
    game::EventQueue events;
    uint64_t tick = 0;
    void step(mission::MovementSystem& ms) {
        FrameTime t;
        t.seconds = t.seconds_avg = 1.0 / 30.0;
        ++tick;
        events.begin_tick(tick);
        ms.tick(units, events, t, tick);
    }
    game::units::UnitId add_soldier(vec3 at) {
        game::units::Unit u;
        u.kind = game::units::UnitKind::Soldier;
        u.side = game::units::Side::Human;
        u.radius = 0.5f;
        u.place(at, 0.0f);
        return units.add(u);
    }
    void move(game::units::UnitId id, vec3 to) {
        mission::DirectCommandSink sink(units, &events);
        mission::Command c;
        c.kind = mission::CommandKind::Move;
        c.units = {id};
        c.point = to;
        sink.issue(c);
    }
};

// Die F-Zeilen der Regionsknoten von Wegnetz m: zählt die Objekte (named) und die, die die Karte nicht kennt.
void count_node_objects(const files::FileSystem& fs, const char* m, size_t& named, size_t& missing) {
    auto nav_file = nav::load_nav_file(fs, m);
    REQUIRE(nav_file.ok());
    auto map = load_map_file(fs, m);
    REQUIRE(map.ok());
    const InstanceNames names(*map);
    for (const nav::FileNode& n : nav_file->nodes) {
        if (nav::node_type(n.flags) != nav::kTypeRegion) continue;
        for (const std::string& o : n.objects) {
            ++named;
            if (!names.find(o)) {
                ++missing;
                std::printf("             %s: Knoten %d nennt unbekanntes Objekt %s\n", m, n.id, o.c_str());
            }
        }
    }
}

// Am Saatpunkt jeder Region: node = Regel des Originals, top = höchste Fläche aller Objekte.
struct RegionTally {
    int regions = 0, with_objects = 0, roofed = 0, raised = 0;
    float worst = 0.0f;
    vec3 worst_at{};
};

RegionTally tally_regions(const nav::NavMesh& mesh, const World& w, const InstanceNames& names) {
    RegionTally t;
    for (const nav::NavRegion& r : mesh.regions()) {
        const nav::NavNode& node = mesh.node(r.node);
        const std::vector<uint32_t> objects = names.resolve(node.objects);
        const auto z = ground_height_objects(w, objects, node.pos.x, node.pos.y);
        const auto top = w.ground_height(node.pos.x, node.pos.y);
        const auto grid = w.heightfield().height_at(node.pos.x, node.pos.y);
        if (!z || !top || !grid) continue;
        ++t.regions;
        if (!objects.empty()) ++t.with_objects;
        if (*z > *grid + 0.01f) ++t.raised;
        if (*top - *z > 2.0f) {
            ++t.roofed;
            if (*top - *z > t.worst) {
                t.worst = *top - *z;
                t.worst_at = {node.pos.x, node.pos.y, *z};
            }
        }
    }
    return t;
}

}  // namespace

TEST("world: Beweger mit set_object_ground fährt auf die Brücke seines Knotens und unter der Decke hindurch") {
    World w;
    REQUIRE(w.load(test_map(), TextureLookup{}).ok());
    const nav::NavMesh mesh = strip();
    REQUIRE(mesh.regions().size() == 3);
    // World::ground_height (alle Objekte) läge auf der Decke: der Fall, den die Regel des Originals vermeidet.
    CHECK_NEAR(w.ground_height(50, 20).value_or(0.0f), 9.0, 1e-4);
    mission::MovementSystem ms(&mesh, [&w](float x, float y) { return w.ground_height(x, y); });
    ms.set_object_ground(&w);
    Sim sim;
    const game::units::UnitId id = sim.add_soldier({4, 20, 20});  // falsche Höhe: setzt der erste Tick
    sim.step(ms);
    CHECK_EQ(sim.units.find(id)->position.z, kGrid);
    sim.move(id, {57, 20, kGrid});
    float on_deck = 0.0f, under_roof = 0.0f;
    for (int i = 0; i < 600; ++i) {
        sim.step(ms);
        const vec3 p = sim.units.find(id)->position;
        if (p.x > 26.0f && p.x < 34.0f) on_deck = std::max(on_deck, p.z);
        if (p.x > 46.0f && p.x < 54.0f) under_roof = std::max(under_roof, p.z);
    }
    const vec3 end = sim.units.find(id)->position;
    CHECK(end.x > 55.0f);
    CHECK_NEAR(on_deck, 4.0, 1e-4);
    CHECK_EQ(under_roof, kGrid);
    CHECK_EQ(end.z, kGrid);
    // Ohne die Welt wieder die alte Quelle: unter der Decke läge die Einheit obenauf.
    ms.set_object_ground(nullptr);
    sim.units.find(id)->place({50, 20, kGrid}, 0.0f);
    sim.step(ms);
    CHECK_NEAR(sim.units.find(id)->position.z, 9.0, 1e-4);
}

TEST("world: F-Zeilen aller Wegnetze der Installation nennen Instanzen ihrer Karte") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const char* const missions[] = {"c1m1a", "c1m1b", "c1m1c", "c1m1d", "c1m2", "c1m3", "c1m4", "c1m5",
                                    "c1m6",  "c1m7",  "c2m1",  "c2m2",  "c2m3", "c2m4", "c2m5", "c2m6",
                                    "c2m7",  "c3m1",  "c3m2",  "c3m3",  "c3m4", "c3m5", "c3m6", "c3m7"};
    size_t named = 0, missing = 0;
    for (const char* m : missions) count_node_objects(fs, m, named, missing);
    std::printf("             %zu Objekte an Regionsknoten, %zu unbekannt\n", named, missing);
    CHECK(named > 1000);
    CHECK_EQ(missing, size_t{0});
}

TEST("world: C1M2 und C1M7, Boden nach den Knoten gegen die höchste Fläche aller Objekte") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const char* m : {"c1m2", "c1m7"}) {
        auto nav_file = nav::load_nav_file(fs, m);
        REQUIRE(nav_file.ok());
        auto built = nav::NavMesh::build(*nav_file);
        REQUIRE(built.ok());
        const nav::NavMesh mesh = built.take();
        World w;
        REQUIRE(w.load(fs, m, TextureLookup{}).ok());
        const InstanceNames names(w.map());
        const RegionTally t = tally_regions(mesh, w, names);
        const auto [regions, with_objects, roofed, raised, worst, worst_at] = t;
        std::printf(
            "             %s: %d Regionen, %d mit Objekten, %d über dem Gitter; %d, an denen die höchste "
            "Fläche über 2 m darüber läge (bis %.1f m bei %.0f,%.0f,%.1f)\n",
            m, regions, with_objects, raised, roofed, static_cast<double>(worst), static_cast<double>(worst_at.x),
            static_cast<double>(worst_at.y), static_cast<double>(worst_at.z));
        CHECK(regions > 100);
        CHECK(roofed > 0);
    }
}
