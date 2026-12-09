// Hinderniskugeln des Wegnetzes (nav/obstacles.h; Paket w10-wegnetz).
//
// Das Original hält feste und dynamische Kugeln in einem Baum (Netz +0x24), nav::NavMesh in zwei; gesucht wird hier
// erst in den festen, dann in den dynamischen. Die Reihenfolge wirkt nur auf die Rundung der Summe.
#include "nav/obstacles.h"

#include <cmath>

namespace restta::nav {

bool bugs_ignore_obstacle(const NavNode& node) {
    return std::string_view(node.note).substr(0, kBugPassNote.size()) == kBugPassNote;
}

std::vector<NodeIndex> obstacles_in_range(const NavMesh& mesh, vec3 pos, float radius) {
    std::vector<NodeIndex> out;
    world::Sphere s;
    s.center = pos;
    s.radius = radius;
    const auto collect = [&](const world::SphereTree& tree, const std::vector<NodeIndex>& nodes) {
        if (tree.empty() || out.size() >= kMaxObstacleHits) return;
        tree.visit_sphere(s, 0xffffffffu, [&](uint32_t leaf) {
            out.push_back(nodes[leaf]);
            return out.size() < kMaxObstacleHits;
        });
    };
    collect(mesh.sphere_tree(), mesh.sphere_nodes());
    // dynamic_tree baut bei Bedarf neu; dynamic_nodes gehört zum selben Stand.
    const world::SphereTree& dynamic = mesh.dynamic_tree();
    collect(dynamic, mesh.dynamic_nodes());
    return out;
}

ObstacleRepel obstacle_repel(const NavMesh& mesh, vec3 pos, float radius, Walker walker) {
    ObstacleRepel r;
    for (const NodeIndex n : obstacles_in_range(mesh, pos, radius)) {
        const NavNode& node = mesh.node(n);
        if (walker == Walker::Bug && bugs_ignore_obstacle(node)) continue;
        const vec3 d{node.pos.x - pos.x, node.pos.y - pos.y, node.pos.z - pos.z};
        const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        if (len == 0.0f) continue;
        const float f = (len - radius - node.radius) * kObstaclePushFactor / len;
        r.push.x += f * d.x;
        r.push.y += f * d.y;
        r.last = n;
        ++r.count;
    }
    return r;
}

}  // namespace restta::nav
