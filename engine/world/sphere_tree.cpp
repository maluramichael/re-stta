#include "world/sphere_tree.h"

#include <algorithm>
#include <cmath>
#include <deque>

namespace restta::world {

namespace {

double dist(vec3 a, vec3 b) {
    const double dx = static_cast<double>(b.x) - a.x, dy = static_cast<double>(b.y) - a.y,
                 dz = static_cast<double>(b.z) - a.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace

float merged_radius(const Sphere& a, const Sphere& b) {
    // sphere_pair_extent_54a6c0: liegt eine Kugel in der anderen (Radiusdifferenz > Abstand), der größere Radius,
    // sonst (r1 + Abstand + r2) · 0.5.
    const double d = dist(a.center, b.center);
    const double ra = a.radius, rb = b.radius;
    if (ra >= rb) {
        if (ra - rb > d) return a.radius;
    } else if (rb - ra > d) {
        return b.radius;
    }
    return static_cast<float>((ra + d + rb) * 0.5);
}

Sphere merge_spheres(const Sphere& a, const Sphere& b) {
    // bounding_sphere_merge_54a520: Mitte 0.5 · ((a + b) + (rb - ra) / D · (b - a)), Radius 0.5 · (D + ra + rb);
    // liegt eine Kugel in der anderen oder ist D = 0 (bei ra >= rb), wird die größere übernommen.
    const double d = dist(a.center, b.center);
    const double ra = a.radius, rb = b.radius;
    Sphere out;
    if (ra >= rb ? (ra - rb > d || d == 0.0) : (rb - ra > d)) {
        out = ra >= rb ? a : b;
    } else {
        const double t = (rb - ra) / d;
        const double dx = static_cast<double>(b.center.x) - a.center.x;
        const double dy = static_cast<double>(b.center.y) - a.center.y;
        const double dz = static_cast<double>(b.center.z) - a.center.z;
        out.center = {static_cast<float>(((static_cast<double>(a.center.x) + b.center.x) + t * dx) * 0.5),
                      static_cast<float>(((static_cast<double>(a.center.y) + b.center.y) + t * dy) * 0.5),
                      static_cast<float>(((static_cast<double>(a.center.z) + b.center.z) + t * dz) * 0.5)};
        out.radius = static_cast<float>((d + rb + ra) * 0.5);
    }
    // ABWEICHUNG: Nach dem Runden auf float können Mitte und Radius ein Kind um Bruchteile eines Millimeters
    // anschneiden. Der Radius wird darum so weit vergrößert, dass beide Kinder in double gerechnet sicher darin
    // liegen (plus eine float-Stelle). Sonst verwirft ein Lauf an der Grenze ein Blatt, das selbst noch sichtbar
    // wäre. Das Original rundet zum Nächsten.
    const double need = std::max(dist(out.center, a.center) + ra, dist(out.center, b.center) + rb);
    float r = out.radius;
    if (static_cast<double>(r) < need) r = static_cast<float>(need);
    if (static_cast<double>(r) < need) r = std::nextafter(r, 1e30f);
    out.radius = std::nextafter(r, 1e30f);
    return out;
}

void SphereTree::build(std::span<const Sphere> leaves, std::span<const uint32_t> masks) {
    nodes_.clear();
    leaf_node_.clear();
    root_ = kNone;
    if (leaves.empty()) return;
    nodes_.reserve(leaves.size() * 2 - 1);
    leaf_node_.resize(leaves.size());
    std::deque<int32_t> list;
    for (size_t i = 0; i < leaves.size(); ++i) {
        Node n;
        n.sphere = leaves[i];
        n.mask = masks.empty() ? 0xffffffffu : masks[i];
        n.leaf = static_cast<int32_t>(i);
        leaf_node_[i] = static_cast<int32_t>(nodes_.size());
        list.push_back(static_cast<int32_t>(nodes_.size()));
        nodes_.push_back(n);
    }
    int32_t first = list.front();
    list.pop_front();
    while (!list.empty()) {
        // Partner mit der kleinsten Hülle; bei Gleichstand der erste in der Liste.
        // ABWEICHUNG: Das Original übernimmt einen Kandidaten auch, solange der bisher beste Wert genau 0 ist
        // (Startwert 0 in bounding_sphere_tree_build_54a750); das wirkt nur bei Kugeln mit Radius 0 an derselben
        // Stelle und wählt dann den letzten statt den ersten gleichwertigen Partner.
        size_t best = 0;
        float best_r = 0.0f;
        for (size_t k = 0; k < list.size(); ++k) {
            const float r = merged_radius(nodes_[static_cast<size_t>(list[k])].sphere,
                                          nodes_[static_cast<size_t>(first)].sphere);
            if (k == 0 || r < best_r) {
                best = k;
                best_r = r;
            }
        }
        const int32_t partner = list[best];
        list.erase(list.begin() + static_cast<std::ptrdiff_t>(best));
        Node m;
        const Node& a = nodes_[static_cast<size_t>(first)];
        const Node& b = nodes_[static_cast<size_t>(partner)];
        m.sphere = merge_spheres(a.sphere, b.sphere);
        m.mask = a.mask | b.mask;
        m.child[0] = first;
        m.child[1] = partner;
        const int32_t id = static_cast<int32_t>(nodes_.size());
        nodes_[static_cast<size_t>(first)].parent = id;
        nodes_[static_cast<size_t>(partner)].parent = id;
        nodes_.push_back(m);
        list.push_back(id);
        first = list.front();
        list.pop_front();
    }
    root_ = first;
}

void SphereTree::set_leaf_mask(uint32_t leaf, uint32_t mask) {
    int32_t n = leaf_node_[leaf];
    nodes_[static_cast<size_t>(n)].mask = mask;
    for (n = nodes_[static_cast<size_t>(n)].parent; n != kNone; n = nodes_[static_cast<size_t>(n)].parent) {
        Node& p = nodes_[static_cast<size_t>(n)];
        p.mask = nodes_[static_cast<size_t>(p.child[0])].mask | nodes_[static_cast<size_t>(p.child[1])].mask;
    }
}

bool SphereTree::sphere_walk(int32_t id, const Sphere& s, uint32_t mask, const std::function<bool(uint32_t)>& cb,
                             bool& go_on) const {
    const Node& n = nodes_[static_cast<size_t>(id)];
    if (!(n.mask & mask)) return false;
    const vec3 v = n.sphere.center - s.center;
    const float d2 = dot(v, v);
    const float lim = (n.sphere.radius + s.radius) * (n.sphere.radius + s.radius);
    if (!(lim > d2)) return false;
    if (n.leaf != kNone) {
        go_on = cb(static_cast<uint32_t>(n.leaf));
        return true;
    }
    bool hit = sphere_walk(n.child[0], s, mask, cb, go_on);
    if (go_on && sphere_walk(n.child[1], s, mask, cb, go_on)) hit = true;
    return hit;
}

bool SphereTree::visit_sphere(const Sphere& s, uint32_t mask, const std::function<bool(uint32_t leaf)>& cb) const {
    if (root_ == kNone) return false;
    bool go_on = true;
    return sphere_walk(root_, s, mask, cb, go_on);
}

bool SphereTree::ray_hits_sphere(const Ray& r, const Sphere& s, float max_t) {
    const vec3 v = s.center - r.origin;
    const float d2 = dot(v, v);
    const float r2 = s.radius * s.radius;
    if (d2 < r2) return true;  // Anfang in der Kugel
    const float t = dot(v, r.dir);
    if (!(t >= 0.0f)) return false;
    const float perp2 = d2 - t * t;
    if (!(perp2 < r2)) return false;
    return t - std::sqrt(r2 - perp2) <= max_t;
}

void SphereTree::ray_walk(int32_t id, const Ray& r, float& max_t, uint32_t mask,
                          const std::function<float(uint32_t, float)>& cb) const {
    const Node& n = nodes_[static_cast<size_t>(id)];
    if (!(n.mask & mask)) return;
    if (!ray_hits_sphere(r, n.sphere, max_t)) return;
    if (n.leaf != kNone) {
        const float t = cb(static_cast<uint32_t>(n.leaf), max_t);
        if (t < max_t) max_t = t;
        return;
    }
    ray_walk(n.child[0], r, max_t, mask, cb);
    ray_walk(n.child[1], r, max_t, mask, cb);
}

float SphereTree::visit_ray(const Ray& r, float max_t, uint32_t mask,
                            const std::function<float(uint32_t leaf, float max_t)>& cb) const {
    if (root_ != kNone) ray_walk(root_, r, max_t, mask, cb);
    return max_t;
}

void SphereTree::frustum_walk(int32_t id, const Frustum& f, uint32_t planes,
                              const std::function<void(uint32_t, uint32_t)>& cb) const {
    const Node& n = nodes_[static_cast<size_t>(id)];
    for (int k = 0; k < f.plane_count(); ++k) {
        const uint32_t bit = 1u << k;
        if (!(planes & bit)) continue;
        const Side s = classify(f.plane(k), n.sphere);
        if (s == Side::Outside) return;
        if (s == Side::Inside) planes &= ~bit;
    }
    if (n.leaf != kNone) {
        cb(static_cast<uint32_t>(n.leaf), planes);
        return;
    }
    frustum_walk(n.child[0], f, planes, cb);
    frustum_walk(n.child[1], f, planes, cb);
}

void SphereTree::visit_frustum(const Frustum& f,
                               const std::function<void(uint32_t leaf, uint32_t plane_mask)>& cb) const {
    // bsp_render_walk_54aeb0 STTA 0x54aeb0 startet mit (1 << Ebenenzahl) - 1.
    if (root_ != kNone) frustum_walk(root_, f, f.full_mask(), cb);
}

}  // namespace restta::world
