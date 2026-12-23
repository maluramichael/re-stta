// Erfundene Modellteile für die Welt-Tests (test_map_objects.cpp, test_world.cpp): Kugel um Punkte und ein Teil mit
// Normalen und gültigem Knotenbaum.
#pragma once

#include "core/math.h"
#include "world/sphere_tree.h"
#include "world/terrain_file.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

namespace restta::world::test_parts {

// Kugel um Punkte: Mitte der Hülle, Radius bis zum weitesten Punkt.
inline Sphere sphere_around(const std::vector<vec3>& pts) {
    vec3 lo = pts[0], hi = pts[0];
    for (const vec3& p : pts) {
        lo = {std::fmin(lo.x, p.x), std::fmin(lo.y, p.y), std::fmin(lo.z, p.z)};
        hi = {std::fmax(hi.x, p.x), std::fmax(hi.y, p.y), std::fmax(hi.z, p.z)};
    }
    Sphere s;
    s.center = (lo + hi) * 0.5f;
    for (const vec3& p : pts) s.radius = std::fmax(s.radius, distance(p, s.center));
    return s;
}

struct Tri {
    std::array<uint32_t, 3> idx;
    uint32_t flags = 1;
    int32_t material = 0;
};

// Ob die inneren Knoten bei ihren Kindern als Elternknoten eingetragen werden.
enum class ParentLinks { Set, Unset };

struct PartLayout {
    uint32_t index = 0;                   // ModelPart::index
    vec2 (*uv)(size_t vertex) = nullptr;  // UV je Eckpunkt
    ParentLinks parents = ParentLinks::Set;
};

// Innere Knoten paarweise aus der Warteschlange bis zur Wurzel (Blätter zuerst, Wurzel zuletzt).
inline void add_inner_nodes(ModelPart& p, std::deque<int32_t>& open, ParentLinks parents) {
    while (open.size() > 1) {
        const int32_t a = open.front();
        open.pop_front();
        const int32_t b = open.front();
        open.pop_front();
        ModelNode n;
        n.self = static_cast<int32_t>(p.nodes.size());
        n.child[0] = a;
        n.child[1] = b;
        n.sphere = merge_spheres(p.nodes[static_cast<size_t>(a)].sphere, p.nodes[static_cast<size_t>(b)].sphere);
        if (parents == ParentLinks::Set) {
            p.nodes[static_cast<size_t>(a)].parent = n.self;
            p.nodes[static_cast<size_t>(b)].parent = n.self;
        }
        p.nodes.push_back(n);
        open.push_back(n.self);
    }
}

// Teil mit Normalen (gegen den Uhrzeigersinn) und gültigem Knotenbaum (Blätter zuerst, Wurzel zuletzt).
inline ModelPart make_part(const std::vector<vec3>& pos, const std::vector<Tri>& tris, const PartLayout& layout) {
    ModelPart p;
    p.index = layout.index;
    p.loaded = true;
    for (size_t i = 0; i < pos.size(); ++i) {
        ModelVertex v;
        v.pos = pos[i];
        v.uv = layout.uv(i);
        p.vertices.push_back(v);
        p.normals.push_back({0, 0, 1});
    }
    std::deque<int32_t> open;
    for (size_t f = 0; f < tris.size(); ++f) {
        ModelFace face;
        face.index = tris[f].idx;
        face.flags = tris[f].flags;
        face.material = tris[f].material;
        const vec3 a = pos[face.index[0]], b = pos[face.index[1]], c = pos[face.index[2]];
        face.normal = normalize(cross(b - a, c - a));
        p.faces.push_back(face);
        ModelNode n;
        n.self = static_cast<int32_t>(f);
        n.face = static_cast<int32_t>(f);
        n.sphere = sphere_around({a, b, c});
        p.nodes.push_back(n);
        open.push_back(n.self);
    }
    add_inner_nodes(p, open, layout.parents);
    p.bounds = sphere_around(pos);
    return p;
}

}  // namespace restta::world::test_parts
