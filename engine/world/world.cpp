// Welt-Fassade eines Einsatzes (world/world.h; Paket w5-welt). Zeichenregeln der Kartenobjekte und des Himmels mit
// Belegen in world/map_objects.h.
//
// Ladeablauf wie terrain_load_4efc80 STTA 0x4efc80 ohne Terrainnetz und ohne Texturvorrat der D3D.dll:
//   Logzeile "Loading terrain: [Export/Terrain/<karte>/terrain.ter]..." (0x585440), POW lesen (Fehler 0x5853fc bzw.
//   0x5853d4), dobjsample.dat, Modelle und Instanzen (fn_546480, Texturen der Objektflächen über textures),
//   Instanzbaum (sphere_tree_build_and_store_54a970, Fehler 0x585394 "Fail to initialise the terrain feature tree"),
//   Himmel einpassen (vertex_array_recenter_scale_4efa50 mit Kontext +0xf0 - 1), danach Klassenwerte
//   (feature_class_lookup_4f2070) und Strahlmaske 0x40 (0x5ad720). Das Original bricht bei den Fehlern mit bt_fatal ab;
//   hier liefert load einen Fehler.
// Ferne Ebene für den Himmel: Das Original nimmt Kontext +0xf0 (0x5b7f80); wer ihn setzt, ist nicht gefunden (Ghidra
// kennt nur den Leser in fn_4edb00, der ihn auch als ferne Ebene an view_create_535680 gibt). Hier die ferne Ebene der
// Tiefenebene 6 (render::depth_layer(kMissionDepthLayer), 500 m) wie world/camera.h, also 499 m (vermutet).
// Der eingepasste Himmel ändert das Modell in der eigenen Kopie der Kartendatei (wie im Original): map() liefert den
// Himmel eingepasst.
//
// Abfragen:
// - ground_height wie ground_height_max_5061e0 STTA 0x5061e0: Gitterhöhe (grid_tri_height_544540), dann Strahl von
//   (x, y, 600) nach (0, 0, -1), Länge 1000 (0x447a0000), bestes Längenquadrat anfangs 1e6 (0x49742400), über
//   ray_sphere_tree_trace_549420 STTA 0x549420 (Instanzbaum mit Maske 0x5ad720 = 0x40, fn_5492c0) und fn_548fb0
//   (Instanzen mit Flag 0x4 ausgeschlossen, nur Teil 0). Der Treffer gilt, wenn Gitterhöhe < Trefferhöhe.
//   ABWEICHUNG: Außerhalb des Gitters liefert das Original die übergebene Höhe (grid_tri_height_544540 schreibt dann
//   nichts); world.h verlangt hier leer.
//   ground_height_objects_488fd0 STTA 0x488fd0 ist eine andere Regel (Liste des Aufrufers statt Instanzbaum, ohne
//   Klassenmaske, Strahl ab z = 1000, Normale und Farbe); sie kommt mit den Einheiten.
// - raycast: Terrain (Heightfield::raycast) und Kartenobjekte wie ray_sphere_tree_trace_549420, der nähere Treffer
//   gilt. Normale eines Objekttreffers wie triangle_hit_normal_5491a0 STTA 0x5491a0: (V[c] - V[a]) × (V[b] - V[a]) der
//   getroffenen Ecken (Testreihenfolge a, b, c) im Modell, mit matrix_transform_vec3_53c7d0 (Zeilenvektor mal Matrix)
//   und der Kehrmatrix (Instanz +0x6c) in die Welt, normiert.
//   ORIGINAL: Mit der Kehrmatrix dreht die Normale bei gedrehten Instanzen in die Gegenrichtung der Drehung (für
//   Flächen mit Normale entlang z ohne Wirkung); nachgebildet, Test in tests/world/test_world.cpp.
#include "world/world.h"

#include "core/log.h"
#include "render/scene_state.h"
#include "world/map_objects.h"
#include "world/model_tree.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace restta::world {
namespace {

constexpr float kGroundRayStartZ = 600.0f;   // ground_height_max_5061e0
constexpr float kGroundRayLength = 1000.0f;  // 0x447a0000

struct ObjectHit {
    InstanceHit hit;
    uint32_t instance = 0;
};

void log_diagnostics(const std::string& what, const Diagnostics& d, size_t from) {
    for (size_t i = from; i < d.size(); ++i)
        log::warn("%s: [%s] %s", what.c_str(), d[i].code.c_str(), d[i].text.c_str());
}

}  // namespace

struct World::Impl {
    bool loaded = false;
    MapFile map;
    Heightfield field;
    InstanceLeaves leaves;
    SphereTree tree;
    std::vector<uint32_t> flags;              // Instanz +0x20 je Instanz
    std::vector<uint32_t> class_flags;        // Modell +0x40 je Modell
    std::vector<render::TextureId> textures;  // je Material

    // Strahl (dir normiert, Länge len) gegen die Kartenobjekte wie ray_sphere_tree_trace_549420.
    std::optional<ObjectHit> ray_objects(const Ray& ray, float len, uint32_t mask, int32_t skip = -1) const {
        float best = len * len;
        std::optional<ObjectHit> out;
        tree.visit_ray(ray, len, mask, [&](uint32_t leaf, float cur) {
            const uint32_t i = leaves.instances[leaf];
            if (flags[i] & kInstanceNoRayTest) return cur;  // fn_548fb0: obj+0x20 & 4
            if (static_cast<int32_t>(i) == skip) return cur;
            const Instance& inst = map.instances[i];
            const auto h = raycast_instance(map.models[inst.model], inst, ray, best);
            if (!h) return cur;
            out = ObjectHit{*h, i};
            return std::sqrt(best);
        });
        return out;
    }
};

World::World() : impl_(std::make_unique<Impl>()) {}
World::~World() = default;

Status World::load(const files::FileSystem& fs, std::string_view map, const TextureLookup& textures,
                   Diagnostics* diag) {
    unload();
    const std::string ter = map_path(map, "terrain.ter");
    log::info("Loading terrain: [%s]...", ter.c_str());
    Diagnostics local;
    Diagnostics* d = diag ? diag : &local;
    const size_t before = d->size();
    auto file = load_map_file(fs, map, d);
    if (!diag) log_diagnostics(ter, local, before);
    if (!file) {
        log::error("Terrain [%s] nicht geladen: %s", ter.c_str(), file.error().c_str());
        return Error{file.error()};
    }
    return load(file.take(), textures, diag);
}

Status World::load(MapFile map, const TextureLookup& textures, Diagnostics* diag) {
    unload();
    Impl& m = *impl_;
    Diagnostics local;
    Diagnostics* d = diag ? diag : &local;
    const size_t before = d->size();
    const std::string ter = map_path(map.map, "terrain.ter");

    if (const Status st = m.field.build(heightfield_desc(map.terrain)); !st) {
        log::error("Terrain [%s]: Höhenfeld nicht gebaut: %s", ter.c_str(), st.error().c_str());
        m = Impl{};
        return Error{"Höhenfeld: " + st.error()};
    }
    m.leaves = instance_leaves(map, d);
    if (m.leaves.spheres.empty()) {
        log::error("Fail to initialise the terrain feature tree for [%s]!", ter.c_str());  // 0x585394
        m = Impl{};
        return Error{"keine Kartenobjekte für den Instanzbaum: " + ter};
    }
    m.tree.build(m.leaves.spheres, m.leaves.masks);
    m.flags.assign(map.instances.size(), 0u);
    m.class_flags.reserve(map.models.size());
    for (const Model& model : map.models) m.class_flags.push_back(object_class_flags(model.class_name));

    if (m.leaves.sky >= 0) {
        Model& sky = map.models[map.instances[static_cast<size_t>(m.leaves.sky)].model];
        if (!sky.parts.empty()) fit_sky(sky.parts[0], render::depth_layer(kMissionDepthLayer).far_z - 1.0f);
    }
    uint32_t lookups = 0;
    m.textures = object_material_textures(map, textures, &lookups);

    m.map = std::move(map);
    m.loaded = true;
    log::info("Terrain [%s]: %zu Modelle, %zu Instanzen (%zu im Baum), Himmel %s, %u Objekttexturen", ter.c_str(),
              m.map.models.size(), m.map.instances.size(), m.leaves.instances.size(), m.leaves.sky >= 0 ? "ja" : "nein",
              lookups);
    if (!diag) log_diagnostics(ter, local, before);
    return Ok{};
}

void World::unload() {
    *impl_ = Impl{};
}
bool World::loaded() const {
    return impl_->loaded;
}
const MapFile& World::map() const {
    return impl_->map;
}
const Heightfield& World::heightfield() const {
    return impl_->field;
}
const SphereTree& World::instance_tree() const {
    return impl_->tree;
}

std::optional<float> World::ground_height(float x, float y) const {
    const Impl& m = *impl_;
    if (!m.loaded) return std::nullopt;
    const auto grid = m.field.height_at(x, y);
    if (!grid) return std::nullopt;
    const Ray down{{x, y, kGroundRayStartZ}, {0.0f, 0.0f, -1.0f}};
    const auto hit = m.ray_objects(down, kGroundRayLength, kClassRayTest);
    if (hit && *grid < hit->hit.point.z) return hit->hit.point.z;
    return grid;
}

std::optional<float> World::ground_below(float x, float y, float z_from) const {
    const Impl& m = *impl_;
    if (!m.loaded) return std::nullopt;
    const auto grid = m.field.height_at(x, y);
    if (!grid) return std::nullopt;
    if (!(z_from > *grid)) return grid;
    const Ray down{{x, y, z_from}, {0.0f, 0.0f, -1.0f}};
    const auto hit = m.ray_objects(down, z_from - *grid, kClassRayTest);
    if (hit && *grid < hit->hit.point.z) return hit->hit.point.z;
    return grid;
}

std::optional<WorldHit> World::raycast(const Ray& ray, float max_t, uint32_t class_mask, int32_t skip_instance) const {
    const Impl& m = *impl_;
    if (!m.loaded) return std::nullopt;
    const float len = length(ray.dir);
    if (!(len > 0.0f) || !(max_t >= 0.0f)) return std::nullopt;
    std::optional<WorldHit> out;
    if (const auto th = m.field.raycast(ray, max_t)) {
        WorldHit h;
        h.t = th->t;
        h.point = th->point;
        h.normal = th->normal;
        h.instance = -1;
        out = h;
    }
    const Ray unit{ray.origin, ray.dir / len};
    if (const auto oh = m.ray_objects(unit, max_t * len, class_mask, skip_instance)) {
        const float t = std::sqrt(oh->hit.dist_sq) / len;
        if (!out || t < out->t) {
            const Instance& inst = m.map.instances[oh->instance];
            const Model& model = m.map.models[inst.model];
            const auto& v = model.parts[0].vertices;  // raycast_instance trifft nur Teil 0
            const vec3 a = v[oh->hit.vertex[0]].pos, b = v[oh->hit.vertex[1]].pos, c = v[oh->hit.vertex[2]].pos;
            const vec3 n_model = cross(c - a, b - a);
            WorldHit h;
            h.t = t;
            h.point = oh->hit.point;
            h.normal = normalize(affine_dir(inst.to_local, n_model));  // ORIGINAL: Kehrmatrix, Kopf der Datei
            h.instance = static_cast<int32_t>(oh->instance);
            out = h;
        }
    }
    return out;
}

uint32_t World::instance_flags(uint32_t instance) const {
    return instance < impl_->flags.size() ? impl_->flags[instance] : 0u;
}

void World::set_instance_flags(uint32_t instance, uint32_t set, uint32_t clear) {
    if (instance >= impl_->flags.size()) return;  // ABWEICHUNG: das Original prüft den Zeiger der Instanz nicht
    uint32_t& f = impl_->flags[instance];
    f = (f & ~clear) | set;
}

vec3 World::objects_centre() const {
    const Impl& m = *impl_;
    // Mittelwert der Kugelmitten aller Instanzen im Baum (ohne Himmel), Entscheidung 13.9. Die Wurzelkugel des Baums
    // läge dichter an der Kartenmitte, weil große Klassen wie Skirt und Water die Karte umfassen.
    if (!m.leaves.spheres.empty()) {
        double sx = 0.0, sy = 0.0, sz = 0.0;
        for (const Sphere& s : m.leaves.spheres) {
            sx += s.center.x;
            sy += s.center.y;
            sz += s.center.z;
        }
        const double n = static_cast<double>(m.leaves.spheres.size());
        return {static_cast<float>(sx / n), static_cast<float>(sy / n), static_cast<float>(sz / n)};
    }
    if (m.field.empty()) return {};
    const vec3 o = m.field.offset();
    const float x = o.x + static_cast<float>(m.field.cells_x()) * m.field.cell_edge() * 0.5f;
    const float y = o.y + static_cast<float>(m.field.cells_y()) * m.field.cell_edge() * 0.5f;
    return {x, y, m.field.height_at(x, y).value_or(o.z)};
}

std::optional<vec3> World::nearest_object(vec2 xy, float max_radius) const {
    const Impl& m = *impl_;
    // Blätter des Instanzbaums sind die Instanzen ohne Himmel in Dateireihenfolge (instance_leaves).
    std::optional<vec3> best;
    float best_d2 = 0.0f;
    for (const Sphere& s : m.leaves.spheres) {
        if (!(s.radius <= max_radius)) continue;
        const float dx = s.center.x - xy.x, dy = s.center.y - xy.y;
        const float d2 = dx * dx + dy * dy;
        if (!best || d2 < best_d2) {
            best = s.center;
            best_d2 = d2;
        }
    }
    return best;
}

void World::draw(render::SceneSink& sink, const CameraView& view, WorldDrawStats* stats,
                 std::span<const render::Lamp> lamps) const {
    const Impl& m = *impl_;
    WorldDrawStats s;
    if (m.loaded) {
        uint32_t visited = 0;
        m.tree.visit_frustum(view.frustum, [&](uint32_t leaf, uint32_t plane_mask) {
            ++visited;
            const uint32_t i = m.leaves.instances[leaf];
            // bsp_node_walk_54adc0: (+0x20 & 0xc) != 0 wird nicht gezeichnet; kInstanceHidden ist Bit 0x4 daraus
            // (die Skripte verbergen mit 0x4, Bericht w5-welt).
            if (m.flags[i] & (kInstanceNotDrawn | kInstanceHidden)) return;
            const Instance& inst = m.map.instances[i];
            const InstanceDraw d = draw_instance(sink, view, {m.map.models[inst.model], inst},
                                                 {m.class_flags[inst.model], plane_mask, m.textures, lamps});
            s.polygons += d.polygons;
            if (d.polygons > 0) ++s.instances_drawn;
        });
        s.instances_culled = static_cast<uint32_t>(m.leaves.instances.size()) - visited;
        // Himmel am Ende des Objektlaufs (bsp_render_walk_54aeb0), ohne Pyramide und ohne Flags.
        if (m.leaves.sky >= 0) {
            const Instance& sky = m.map.instances[static_cast<size_t>(m.leaves.sky)];
            const uint32_t n = draw_sky(sink, view, {m.map.models[sky.model], sky}, m.textures);
            s.polygons += n;
            s.sky = n > 0;
        }
    }
    if (stats) *stats = s;
}

}  // namespace restta::world
