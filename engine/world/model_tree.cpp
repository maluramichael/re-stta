// Strahltest gegen Modellteile und Instanzen (Belege im Kopf von world/model_tree.h).
#include "world/model_tree.h"

#include <cmath>
#include <vector>

namespace restta::world {
namespace {

// Regel des Kugeltests aus bsp_ray_walk_548dc0: Anfang in der Kugel, oder Lotfußpunkt vor dem Anfang und
// Abstand zur Geraden kleiner als der Radius. Ohne Länge (das Original prüft die Länge erst am Dreieck).
bool ray_touches(const Ray& r, const Sphere& s) {
    const vec3 v = s.center - r.origin;
    const float r2 = s.radius * s.radius;
    const float d2 = (v.z * v.z + v.y * v.y) + v.x * v.x;
    if (d2 >= r2) {
        const float t = (r.dir.z * v.z + r.dir.y * v.y) + r.dir.x * v.x;
        if (!(t >= 0.0f)) return false;
        if (d2 - t * t >= r2) return false;
    }
    return true;
}

// Strahl im Raum eines Teils; factor rechnet Längen im Quadrat in die Welt um, best: bisher beste Länge im Quadrat.
struct PartRay {
    const ModelPart& part;
    const Ray& r;
    float factor;
    float& best;
};

// Eine Fläche als Fächer (v[0], v[i], v[i-1]); der erste Treffer, der best unterbietet, gilt.
bool face_hit(const PartRay& pr, uint32_t f, PartHit& out) {
    const ModelPart& part = pr.part;
    const Ray& r = pr.r;
    const float factor = pr.factor;
    float& best = pr.best;
    const ModelFace& face = part.faces[f];
    const auto& v = part.vertices;
    for (size_t i = 2; i < face.index.size(); ++i) {
        const auto h = ray_triangle(r, v[face.index[0]].pos, v[face.index[i]].pos, v[face.index[i - 1]].pos);
        if (!h) continue;
        const float d = factor * h->dist_sq;
        if (d >= best) continue;  // wie !(k·d >= best): kleiner oder NaN wird übernommen
        best = d;
        out.point = h->point;
        out.dist_sq = d;
        out.face = f;
        out.vertex = {face.index[0], face.index[i], face.index[i - 1]};
        return true;
    }
    return false;
}

void walk(const PartRay& pr, int32_t id, std::optional<PartHit>& hit) {
    // Kinder haben einen kleineren Index als ihr Elter (beim Lesen geprüft), der Lauf endet also immer.
    const ModelNode& n = pr.part.nodes[static_cast<size_t>(id)];
    if (!ray_touches(pr.r, n.sphere)) return;
    if (n.face == -1) {
        if (n.child[0] != -1) walk(pr, n.child[0], hit);
        if (n.child[1] != -1) walk(pr, n.child[1], hit);
        return;
    }
    PartHit h;
    if (face_hit(pr, static_cast<uint32_t>(n.face), h)) hit = h;
}

// Weltstrahl im Raum der Instanz (dir normiert) und der Faktor für Längen im Quadrat.
struct LocalRay {
    Ray ray;
    float factor = 1.0f;
};

// nullopt if the inverse matrix throws the direction to zero (broken file).
std::optional<LocalRay> local_ray(const Instance& inst, const Ray& world) {
    Ray local;
    local.origin = affine_point(inst.to_local, world.origin);
    local.dir = affine_dir(inst.to_local, world.dir);
    const float len2 = (local.dir.z * local.dir.z + local.dir.y * local.dir.y) + local.dir.x * local.dir.x;
    if (!(len2 > 0.0f)) return std::nullopt;
    const float factor = 1.0f / len2;
    local.dir = normalize(local.dir);
    return LocalRay{local, factor};
}

// Treffer in Teil 0 in die Welt der Instanz.
InstanceHit instance_hit(const Instance& inst, const PartHit& h) {
    InstanceHit out;
    out.point = affine_point(inst.to_world, h.point);
    out.dist_sq = h.dist_sq;
    out.face = h.face;
    out.vertex = h.vertex;
    // Eckpunktfarben der Instanz (Instanz +0xc4, Teil 0); ABWEICHUNG: fehlen sie, 0 statt Lesen außerhalb.
    if (!inst.colours.empty()) {
        const auto& c = inst.colours[0];
        for (size_t i = 0; i < 3; ++i) out.colour[i] = h.vertex[i] < c.size() ? c[h.vertex[i]] : 0u;
    }
    return out;
}

}  // namespace

vec3 affine_point(const mat4& m, vec3 p) {
    return {p.x * m.at(0, 0) + p.y * m.at(0, 1) + p.z * m.at(0, 2) + m.at(0, 3),
            p.x * m.at(1, 0) + p.y * m.at(1, 1) + p.z * m.at(1, 2) + m.at(1, 3),
            p.x * m.at(2, 0) + p.y * m.at(2, 1) + p.z * m.at(2, 2) + m.at(2, 3)};
}

vec3 affine_dir(const mat4& m, vec3 d) {
    return {d.x * m.at(0, 0) + d.y * m.at(0, 1) + d.z * m.at(0, 2),
            d.x * m.at(1, 0) + d.y * m.at(1, 1) + d.z * m.at(1, 2),
            d.x * m.at(2, 0) + d.y * m.at(2, 1) + d.z * m.at(2, 2)};
}

std::optional<TriangleHit> ray_triangle(const Ray& ray, vec3 v0, vec3 v1, vec3 v2) {
    const vec3 e1 = v1 - v0;
    const vec3 e2 = v2 - v0;
    const vec3 d = ray.dir;
    const vec3 p = cross(d, e1);
    const float det = (p.z * e2.z + p.y * e2.y) + p.x * e2.x;
    if (!(det >= kRayTriangleMinDet)) return std::nullopt;  // auch NaN
    const vec3 tv = ray.origin - v0;
    const float u = (p.z * tv.z + p.y * tv.y) + p.x * tv.x;
    if (!(u >= 0.0f) || u > det) return std::nullopt;
    const vec3 q = cross(tv, e2);
    const float v = (q.x * d.x + q.z * d.z) + q.y * d.y;
    if (!(v >= 0.0f) || u + v > det) return std::nullopt;
    const float inv = 1.0f / det;
    const float su = inv * u;
    const float sv = inv * v;
    TriangleHit h;
    h.point = v0 + (e2 * su + e1 * sv);
    const vec3 w = h.point - ray.origin;
    if (!((w.x * d.x + w.z * d.z) + w.y * d.y >= 0.0f)) return std::nullopt;
    h.dist_sq = (w.x * w.x + w.y * w.y) + w.z * w.z;
    return h;
}

std::optional<PartHit> raycast_part(const ModelPart& part, const Ray& local, float factor, float& best) {
    std::optional<PartHit> hit;
    if (part.nodes.empty()) return hit;
    walk({part, local, factor, best}, static_cast<int32_t>(part.nodes.size()) - 1, hit);
    return hit;
}

std::optional<PartHit> raycast_part_brute_force(const ModelPart& part, const Ray& local, float factor, float& best) {
    std::optional<PartHit> hit;
    const PartRay pr{part, local, factor, best};
    for (uint32_t f = 0; f < part.faces.size(); ++f) {
        PartHit h;
        if (face_hit(pr, f, h)) hit = h;
    }
    return hit;
}

std::optional<InstanceHit> raycast_instance(const Model& model, const Instance& inst, const Ray& world, float& best) {
    // ORIGINAL: nur Teil 0 (fn_548fb0).
    if (model.parts.empty()) return std::nullopt;
    const auto l = local_ray(inst, world);
    if (!l) return std::nullopt;
    const auto h = raycast_part(model.parts[0], l->ray, l->factor, best);
    if (!h) return std::nullopt;
    return instance_hit(inst, *h);
}

std::optional<InstanceHit> raycast_instance_brute_force(const Model& model, const Instance& inst, const Ray& world,
                                                        float& best) {
    if (model.parts.empty()) return std::nullopt;
    const auto l = local_ray(inst, world);
    if (!l) return std::nullopt;
    const auto h = raycast_part_brute_force(model.parts[0], l->ray, l->factor, best);
    if (!h) return std::nullopt;
    return instance_hit(inst, *h);
}

}  // namespace restta::world
