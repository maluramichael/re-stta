// Körper der Einheiten aus den Modellen (Kopf in game/units/hit_volume.h).
#include "game/units/hit_volume.h"

#include "game/anim/animation.h"
#include "game/units/unit_anim_table.h"
#include "gfx/model_library.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace restta::game::units {

namespace {

constexpr float kTiny = 1e-6f;

bool same_name(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        if (lower(a[i]) != lower(b[i])) return false;
    }
    return true;
}

// ABWEICHUNG (nur ohne Modelle, sonst gelten die Dreiecke wie in fn_4a6340): Halbbreite des Rumpfzylinders, der die
// Sicht versperrt, aus den Modellen gemessen (Test "game: Sicht Rumpf der Modelle"): Soldaten fest, Bugs nach ihrer
// Größe, weil ihre Modelle mit SIZE geladen werden.
constexpr float kSoldierBodyHalfWidth = 0.3f;
constexpr float kOtherBodyHalfWidthPerRadius = 0.75f;

// 0x563124 "head", searched in the lower-cased name of the part.
bool is_head(std::string_view name) {
    constexpr std::string_view kHead = "head";
    for (size_t i = 0; i + kHead.size() <= name.size(); ++i)
        if (same_name(name.substr(i, kHead.size()), kHead)) return true;
    return false;
}

int animation_index(const assets::PdoModel& model, std::string_view name) {
    for (size_t i = 0; i < model.animations.size(); ++i)
        if (same_name(model.animations[i].name, name)) return static_cast<int>(i);
    return -1;
}

// Strecke gegen den Hüllquader (Verfahren der Scheiben).
bool segment_box(vec3 from, vec3 d, vec3 lo, vec3 hi) {
    float t0 = 0.0f, t1 = 1.0f;
    const float o[3] = {from.x, from.y, from.z};
    const float v[3] = {d.x, d.y, d.z};
    const float a[3] = {lo.x, lo.y, lo.z};
    const float b[3] = {hi.x, hi.y, hi.z};
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(v[k]) < kTiny) {
            if (o[k] < a[k] || o[k] > b[k]) return false;
            continue;
        }
        float near_t = (a[k] - o[k]) / v[k];
        float far_t = (b[k] - o[k]) / v[k];
        if (near_t > far_t) std::swap(near_t, far_t);
        t0 = std::max(t0, near_t);
        t1 = std::min(t1, far_t);
        if (t0 > t1) return false;
    }
    return true;
}

// BugAnimTable::hit_scale of the unit.
float hit_scale(const Unit& u) {
    if (u.kind != UnitKind::Bug) return 1.0f;
    const auto types = type_table();
    if (u.type < 0 || static_cast<size_t>(u.type) >= types.size()) return 1.0f;
    const BugAnimTable* b = bug_anim_table(types[static_cast<size_t>(u.type)].class_id);
    return b ? b->hit_scale : 1.0f;
}

void scale_mesh(HitMesh& mesh, float factor) {
    for (HitTriangle& t : mesh.triangles)
        for (vec3* p : {&t.a, &t.b, &t.c}) *p = *p * factor;
    mesh.lo = mesh.lo * factor;
    mesh.hi = mesh.hi * factor;
}

}  // namespace

HitMesh build_hit_mesh(const assets::PdoModel& model, const assets::KeyPools& pools) {
    HitMesh out;
    if (model.levels.empty()) return out;
    int anim = animation_index(model, "H1_idle_lkaround");
    if (anim < 0) anim = animation_index(model, "stationary");
    const anim::Pose pose = anim::sample_pose(model, {0, anim, 0.0}, pools);
    const assets::PdoLevel& level = model.levels.front();
    vec3 lo{1e30f, 1e30f, 1e30f};
    vec3 hi{-1e30f, -1e30f, -1e30f};
    for (size_t n = 0; n < level.nodes.size() && n < pose.nodes.size(); ++n) {
        const assets::PdoNode& node = level.nodes[n];
        const mat4& m = pose.nodes[n];
        const bool head = is_head(node.name);
        for (const assets::PdoTriangle& t : node.triangles) {
            if (t.v[0] >= node.vertices.size() || t.v[1] >= node.vertices.size() || t.v[2] >= node.vertices.size())
                continue;
            const HitTriangle tri{transform_point(m, node.vertices[t.v[0]].pos),
                                  transform_point(m, node.vertices[t.v[1]].pos),
                                  transform_point(m, node.vertices[t.v[2]].pos), head};
            for (const vec3& p : {tri.a, tri.b, tri.c}) {
                lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
                hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
            }
            out.triangles.push_back(tri);
        }
    }
    if (!out.triangles.empty()) {
        out.lo = lo;
        out.hi = hi;
    }
    return out;
}

std::optional<float> segment_mesh(const HitMesh& mesh, vec3 from, vec3 to) {
    const std::optional<MeshHit> hit = segment_mesh_part(mesh, from, to);
    return hit ? std::optional<float>(hit->t) : std::nullopt;
}

std::optional<MeshHit> segment_mesh_part(const HitMesh& mesh, vec3 from, vec3 to) {
    const vec3 d = to - from;
    if (mesh.triangles.empty() || !segment_box(from, d, mesh.lo, mesh.hi)) return std::nullopt;
    std::optional<MeshHit> best;
    for (const HitTriangle& tri : mesh.triangles) {
        // Möller und Trumbore, beide Seiten.
        const vec3 e1 = tri.b - tri.a;
        const vec3 e2 = tri.c - tri.a;
        const vec3 p = cross(d, e2);
        const float det = dot(e1, p);
        if (std::fabs(det) < 1e-12f) continue;
        const float inv = 1.0f / det;
        const vec3 s = from - tri.a;
        const float u = dot(s, p) * inv;
        if (u < 0.0f || u > 1.0f) continue;
        const vec3 q = cross(s, e1);
        const float v = dot(d, q) * inv;
        if (v < 0.0f || u + v > 1.0f) continue;
        const float t = dot(e2, q) * inv;
        if (t < 0.0f || t > 1.0f) continue;
        if (!best || t < best->t) best = MeshHit{t, tri.head};
    }
    return best;
}

vec3 world_to_unit_model(vec3 p, vec3 position, float yaw) {
    // Drehung um -(yaw + pi/2): cos(yaw + pi/2) = -sin yaw, sin(yaw + pi/2) = cos yaw.
    const float c = -std::sin(yaw);
    const float s = std::cos(yaw);
    const vec3 d = p - position;
    return {c * d.x + s * d.y, -s * d.x + c * d.y, d.z};
}

Cylinder body_cylinder(const Unit& u) {
    const float half = u.kind == UnitKind::Soldier ? kSoldierBodyHalfWidth : u.radius * kOtherBodyHalfWidthPerRadius;
    return {u.position, half, u.position.z, u.position.z + u.height};
}

std::optional<float> segment_cylinder(vec3 a, vec3 b, const Cylinder& cylinder) {
    const vec3 c = cylinder.centre;
    const float r = cylinder.radius, z0 = cylinder.z0, z1 = cylinder.z1;
    const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    const float fx = a.x - c.x, fy = a.y - c.y;
    float t0 = 0.0f, t1 = 1.0f;
    const float qa = dx * dx + dy * dy;
    const float qc = fx * fx + fy * fy - r * r;
    if (qa < kTiny) {
        if (qc > 0.0f) return std::nullopt;  // senkrechte Strecke außerhalb des Kreises
    } else {
        const float qb = 2.0f * (fx * dx + fy * dy);
        const float disc = qb * qb - 4.0f * qa * qc;
        if (disc < 0.0f) return std::nullopt;
        const float s = std::sqrt(disc);
        t0 = std::max(t0, (-qb - s) / (2.0f * qa));
        t1 = std::min(t1, (-qb + s) / (2.0f * qa));
        if (t0 > t1) return std::nullopt;
    }
    // Höhe: z(t) = a.z + dz * t muss in [z0, z1] liegen.
    if (std::fabs(dz) < kTiny) {
        if (a.z < z0 || a.z > z1) return std::nullopt;
    } else {
        float tz0 = (z0 - a.z) / dz, tz1 = (z1 - a.z) / dz;
        if (tz0 > tz1) std::swap(tz0, tz1);
        t0 = std::max(t0, tz0);
        t1 = std::min(t1, tz1);
        if (t0 > t1) return std::nullopt;
    }
    return t0;
}

ModelBodies::ModelBodies(const gfx::ModelLibrary& models, ModelPathFn model_path, ModelKeyFn model_key)
    : models_(models), model_path_(std::move(model_path)), model_key_(std::move(model_key)) {}

const HitMesh* ModelBodies::mesh(const Unit& u) {
    const std::string path = model_path_ ? model_path_(u) : u.model;
    if (path.empty()) return nullptr;
    const gfx::ModelId id = models_.find(path);
    if (id == gfx::kNoModel) return nullptr;
    auto it = meshes_.find(id);
    if (it == meshes_.end()) {
        const gfx::LoadedModel* m = models_.get(id);
        if (!m) return nullptr;
        it = meshes_.emplace(id, build_hit_mesh(m->model, models_.key_pools())).first;
        if (const float factor = hit_scale(u); factor != 1.0f) scale_mesh(it->second, factor);
    }
    return it->second.triangles.empty() ? nullptr : &it->second;
}

float ModelBodies::reach(const Unit& u) {
    const auto from = [&](auto& cache, const auto& key) {
        auto it = cache.find(key);
        if (it == cache.end()) {
            float r = -1.0f;
            if (const HitMesh* m = mesh(u)) {
                // Farthest corner of the bounds, so it holds for every yaw.
                r = std::hypot(std::max(-m->lo.x, m->hi.x), std::max(-m->lo.y, m->hi.y));
            } else {
                // A model the drawer has not loaded yet may still come: do not keep that.
                const std::string path = model_path_ ? model_path_(u) : u.model;
                if (!path.empty() && models_.find(path) == gfx::kNoModel) return body_cylinder(u).radius;
            }
            it = cache.emplace(key, r).first;
        }
        return it->second < 0.0f ? body_cylinder(u).radius : it->second;
    };
    return u.model.empty() ? from(reach_by_key_, model_key_(u)) : from(reach_by_model_, u.model);
}

std::optional<float> ModelBodies::clip_seconds(const Unit& u, std::string_view clip) {
    const std::string path = model_path_ ? model_path_(u) : u.model;
    if (path.empty()) return std::nullopt;
    const gfx::LoadedModel* m = models_.get(models_.find(path));
    if (!m) return std::nullopt;
    const int i = animation_index(m->model, clip);
    if (i < 0) return std::nullopt;
    return static_cast<float>(m->model.animations[static_cast<size_t>(i)].length_ticks) / anim::kTicksPerSecond;
}

bool near_body(UnitBodies* bodies, const Unit& u, const vec3& from, const vec3& to) {
    constexpr float kAnyHeight = std::numeric_limits<float>::infinity();
    return !bodies || segment_cylinder(from, to, {u.position, bodies->reach(u), -kAnyHeight, kAnyHeight});
}

std::optional<float> meet_body(const HitMesh* mesh, const Unit& u, const vec3& from, const vec3& to) {
    if (!mesh) return segment_cylinder(from, to, body_cylinder(u));
    return segment_mesh(*mesh, world_to_unit_model(from, u.position, u.yaw),
                        world_to_unit_model(to, u.position, u.yaw));
}

std::optional<float> body_hit(UnitBodies* bodies, const Unit& u, const vec3& from, const vec3& to) {
    if (!near_body(bodies, u, from, to)) return std::nullopt;
    return meet_body(bodies ? bodies->mesh(u) : nullptr, u, from, to);
}

}  // namespace restta::game::units
