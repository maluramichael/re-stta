// Tests der Hinderniskugeln des Wegnetzes (nav/obstacles.h, Paket w10-wegnetz): Rechnungen von Hand zu
// steer_repel_accumulate_49ca20 an erfundenen Netzen, dazu die Kugeln der Installation (RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "nav/obstacles.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::nav;

namespace {

constexpr uint32_t kSphereFlags = 0x20000u;  // Knotentyp 2

// Netz nur aus Kugelknoten.
struct Spheres {
    NavFile file;
    int32_t next = 1;
    void add(vec3 pos, float radius, const char* note = "") {
        FileNode n;
        n.id = next++;
        n.flags = kSphereFlags;
        n.pos = pos;
        n.radius = radius;
        n.note = note;
        n.line = n.id;
        file.nodes.push_back(n);
    }
    NavMesh build() const {
        auto m = NavMesh::build(file);
        REQUIRE(m.ok());
        return m.take();
    }
};

}  // namespace

TEST("nav: Hinderniskugel schiebt um die halbe Überlappung von der Mitte weg") {
    Spheres s;
    s.add({3, 0, 0}, 4.0f);
    const NavMesh mesh = s.build();
    CHECK_EQ(mesh.sphere_nodes().size(), size_t{1});
    // R = 1, r = 4, d = 3: Überlappung 2, Schub 1 von der Mitte weg.
    const ObstacleRepel r = obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Other);
    CHECK_EQ(r.count, 1);
    CHECK_NEAR(r.push.x, -1.0, 1e-5);
    CHECK_NEAR(r.push.y, 0.0, 1e-6);
    CHECK_EQ(r.push.z, 0.0f);
    CHECK_EQ(r.last, 0u);
    // Berührung (d = R + r) und weiter weg: nichts.
    CHECK_EQ(obstacle_repel(mesh, {-2, 0, 0}, 1.0f, Walker::Other).count, 0);
    CHECK_EQ(obstacle_repel(mesh, {-3, 0, 0}, 1.0f, Walker::Other).count, 0);
    // Genau auf der Mitte schiebt die Kugel nicht (d == 0).
    CHECK_EQ(obstacle_repel(mesh, {3, 0, 0}, 1.0f, Walker::Other).count, 0);
    CHECK_EQ(obstacles_in_range(mesh, {3, 0, 0}, 1.0f).size(), size_t{1});
}

TEST("nav: Hinderniskugel rechnet in 3D und schiebt nur in der Ebene") {
    Spheres s;
    s.add({3, 0, 4}, 5.0f);
    const NavMesh mesh = s.build();
    // d = 5 (3-4-5), R = 1: Faktor (5 - 1 - 5) * 0,5 / 5 = -0,1 auf (3, 0).
    const ObstacleRepel r = obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Other);
    CHECK_EQ(r.count, 1);
    CHECK_NEAR(r.push.x, -0.3, 1e-5);
    CHECK_EQ(r.push.z, 0.0f);
    // Weit darüber: die Kugel reicht nicht herauf.
    CHECK_EQ(obstacle_repel(mesh, {3, 0, 11}, 1.0f, Walker::Other).count, 0);
}

TEST("nav: Bugs übergehen Kugeln mit Notiz BUG, Soldaten nicht; dynamische Objekte zählen") {
    Spheres s;
    s.add({0, 3, 0}, 4.0f, "BUG");
    s.add({0, -3, 0}, 4.0f);
    NavMesh mesh = s.build();
    CHECK(bugs_ignore_obstacle(mesh.node(0)));
    CHECK(!bugs_ignore_obstacle(mesh.node(1)));
    CHECK_EQ(obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Other).count, 2);
    const ObstacleRepel bug = obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Bug);
    CHECK_EQ(bug.count, 1);
    CHECK(bug.push.y > 0.0f);
    // Wie net_object_add_489930: ein Wanzenloch zur Laufzeit, danach wieder weg.
    const NodeIndex hole = mesh.add_dynamic_object({3, 0, 0}, 4.0f, "BUG");
    CHECK_EQ(obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Other).count, 3);
    CHECK_EQ(obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Bug).count, 1);
    const NodeIndex bomb = mesh.add_dynamic_object({-3, 0, 0}, 4.0f, "BOMB");
    CHECK_EQ(obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Bug).count, 2);
    CHECK(mesh.remove_dynamic_object(hole));
    CHECK(mesh.remove_dynamic_object(bomb));
    CHECK_EQ(obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Other).count, 2);
}

TEST("nav: höchstens 20 Hinderniskugeln je Abfrage") {
    Spheres s;
    for (int i = 0; i < 30; ++i) s.add({0.1f * static_cast<float>(i + 1), 0, 0}, 5.0f);
    const NavMesh mesh = s.build();
    CHECK_EQ(obstacles_in_range(mesh, {0, 0, 0}, 1.0f).size(), kMaxObstacleHits);
    CHECK_EQ(obstacle_repel(mesh, {0, 0, 0}, 1.0f, Walker::Other).count, static_cast<int>(kMaxObstacleHits));
}

TEST("nav: Hinderniskugeln der Installation sind die Typ-2-Knoten (C1M2, C1M3, C1M7)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    struct Want {
        const char* mission;
        size_t spheres;
        size_t bug;  // davon mit Notiz BUG
    };
    for (const Want w : {Want{"c1m2", 1, 0}, Want{"c1m3", 12, 6}, Want{"c1m7", 31, 0}}) {
        auto file = load_nav_file(fs, w.mission);
        REQUIRE(file.ok());
        auto built = NavMesh::build(*file);
        REQUIRE(built.ok());
        const NavMesh mesh = built.take();
        CHECK_EQ(mesh.sphere_nodes().size(), w.spheres);
        size_t bug = 0, in_region = 0;
        for (const NodeIndex n : mesh.sphere_nodes()) {
            if (bugs_ignore_obstacle(mesh.node(n))) ++bug;
            // Die Kugel wird an ihrem Rand gefunden und schiebt nach außen.
            const vec3 c = mesh.node(n).pos;
            const float edge = mesh.node(n).radius + 0.5f;
            const ObstacleRepel r = obstacle_repel(mesh, {c.x + edge, c.y, c.z}, 1.1f, Walker::Other);
            CHECK(r.count >= 1);
            if (mesh.region_at(c)) ++in_region;
        }
        CHECK_EQ(bug, w.bug);
        std::printf("             %s: %zu Kugeln, %zu mit BUG, Mitte %zu mal im Wegnetz\n", w.mission, w.spheres, bug,
                    in_region);
    }
}
