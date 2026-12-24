// Kartenobjekte und Himmel zeichnen (Belege im Kopf von world/map_objects.h).
#include "world/map_objects.h"

#include "render/lighting.h"
#include "render/scene_state.h"
#include "world/frustum.h"
#include "world/model_tree.h"

#include <array>
#include <cmath>
#include <vector>

namespace restta::world {
namespace {

constexpr render::Argb kWhite = 0xffffffffu;

// Farbe eines Eckpunkts aus den Instanzfarben des Teils.
// ABWEICHUNG: fehlt der Eintrag (Datei mit zu wenigen Farben), weiß statt Lesen außerhalb des Felds.
render::Argb vertex_colour(const std::vector<uint32_t>* colours, uint32_t index) {
    if (!colours || index >= colours->size()) return kWhite;
    return (*colours)[index];
}

// fit_sky Schritt 1: höchsten Punkt top auf die Pol-UV setzen, dazu jede Fläche, deren Ecken alle noch die alte UV
// top_uv des höchsten Punkts tragen.
void mark_sky_pole(ModelPart& part, size_t top, vec2 top_uv) {
    auto& v = part.vertices;
    const size_t nv = v.size();
    v[top].uv = {kSkyPoleUv, kSkyPoleUv};
    // ORIGINAL: Vergleich mit der UV vor dem Setzen; Flächen am höchsten Punkt treffen darum nur, wenn dessen UV
    // schon 1/128 war. Was eine frühere Fläche umsetzt, zählt für die späteren schon mit.
    for (const ModelFace& f : part.faces) {
        bool all = true;
        for (const uint32_t idx : f.index) {
            if (idx >= nv || v[idx].uv.x != top_uv.x || v[idx].uv.y != top_uv.y) {
                all = false;
                break;
            }
        }
        if (!all) continue;
        for (const uint32_t idx : f.index) v[idx].uv = {kSkyPoleUv, kSkyPoleUv};
    }
}

// Flächen einer Instanz an den Sink geben (draw_instance ohne Detailstufe).
struct InstanceEmitter {
    render::SceneSink& sink;
    const ModelPart& part;
    const Instance& inst;
    const mat4& model_view;
    const InstanceDrawParams& params;
    const std::vector<uint32_t>* colours = nullptr;
    vec3 eye;
    bool near_candidate = false;
    InstanceDraw& out;

    void emit(const ModelFace& face, uint32_t mask) const;
    void walk(const Frustum& fr) const;
};

void InstanceEmitter::emit(const ModelFace& face, uint32_t mask) const {
    const auto& v = part.vertices;
    if (face.index[0] >= v.size() || face.index[1] >= v.size() || face.index[2] >= v.size()) return;
    const bool two_sided = (face.flags & kFaceTwoSided) != 0;
    if (!render::face_visible(face.normal, v[face.index[0]].pos, eye, two_sided)) {
        ++out.back_faces;
        return;
    }
    const std::span<const render::Lamp> lamps = params.lamps;
    std::array<render::PolyVertex, 3> pv;
    float max_z = kNearBlendZ;
    for (size_t i = 0; i < 3; ++i) {
        const ModelVertex& mv = v[face.index[i]];
        pv[i].pos = affine_point(model_view, mv.pos);
        pv[i].colour = vertex_colour(colours, face.index[i]);
        if (!lamps.empty())
            pv[i].colour = render::lamp_vertex_colour(pv[i].colour, lamps, transform_point(inst.to_world, mv.pos));
        pv[i].u = mv.uv.x;
        pv[i].v = mv.uv.y;
        if (max_z < pv[i].pos.z) max_z = pv[i].pos.z;
    }
    // ABWEICHUNG: Im Original geht eine Fläche mit einer Ecke näher als 10 m über SPPD_RenderFVFPolygonNearBlend
    // (nah -10, Faktor 0x5ad71c). render::SceneSink kennt NearBlend nicht (Änderungswunsch im Bericht); bis dahin
    // zeichnet sie wie die übrigen als World.
    if (near_candidate && max_z != kNearBlendZ) ++out.near_blend;
    sink.submit_polygon(render::PolyKind::World, pv, face_texture(face, params.material_textures), mask);
    ++out.polygons;
}

// Lauf wie bsp_leaf_process_54bc90 ohne Lichter: Stapel (Knoten, Maske), Kind +0x1c zuerst. Den Ebenentest
// rechnet das Original im Modellraum (Ebenen mit Instanz +0x6c und Skalierung +0xac umgerechnet); hier dieselbe
// Seite in der Welt (Mitte mit to_world, Radius mal Skalierung), gleichwertig bei gleichmäßiger Skalierung.
void InstanceEmitter::walk(const Frustum& fr) const {
    struct Item {
        int32_t node;
        uint32_t mask;
    };
    std::vector<Item> stack;
    stack.push_back({static_cast<int32_t>(part.nodes.size()) - 1, params.plane_mask});
    const size_t node_count = part.nodes.size();
    size_t guard = 0;
    while (!stack.empty()) {
        Item it = stack.back();
        stack.pop_back();
        while (it.node >= 0 && static_cast<size_t>(it.node) < node_count) {
            // ABWEICHUNG: Schutz gegen Kreise im Baum (der Leser prüft die Kinder schon, das Original nicht).
            if (++guard > node_count * 2 + 2) return;
            const ModelNode& n = part.nodes[static_cast<size_t>(it.node)];
            if (it.mask != 0) {
                const Sphere s{affine_point(inst.to_world, n.sphere.center), n.sphere.radius * inst.scale};
                if (!fr.test_sphere(s, it.mask)) break;  // ganz außerhalb einer offenen Ebene
            }
            if (n.face != -1) {
                if (static_cast<size_t>(n.face) < part.faces.size())
                    emit(part.faces[static_cast<size_t>(n.face)], it.mask);
                break;
            }
            if (n.child[1] != -1) stack.push_back({n.child[1], it.mask});
            it.node = n.child[0];
        }
    }
}

}  // namespace

uint32_t lod_level(float depth_sq, float tan_half_fov, uint32_t max_level) {
    if (max_level == 0) return 0;
    const float f = tan_half_fov * kLodFovScale;
    const float v = f * f * depth_sq;
    // Vergleiche wie level_by_threshold_535860: unter der ersten Schwelle 0, dann je erreichter Schwelle eine Stufe
    // weiter; eine Stufe über max_level liefert max_level. NaN besteht weder "kleiner als 800" noch "mindestens 3600"
    // und landet wie im Original bei Stufe 1.
    if (v < kLodThresholds[0]) return 0;
    uint32_t level = 1;
    for (int k = 1; k < 6; ++k) {
        if (!(kLodThresholds[k] <= v)) break;
        ++level;
    }
    return level < max_level ? level : max_level;
}

vec3 eye_in_instance(const mat4& model_view) {
    return render::eye_in_model(model_view);
}

void fit_sky(ModelPart& part, float max_dist) {
    auto& v = part.vertices;
    const size_t nv = v.size();
    if (nv == 0) return;
    // 1. Höchster Punkt (strikt über dem bisherigen, Start 0) und kleinstes z (Start 1000).
    size_t top = nv;
    float top_z = 0.0f;
    vec2 top_uv{};
    float min_z = kSkyMinZStart;
    for (size_t i = 0; i < nv; ++i) {
        const float z = v[i].pos.z;
        if (top_z < z) {
            top_z = z;
            top_uv = v[i].uv;
            top = i;
        }
        if (z < min_z) min_z = z;
    }
    if (top != nv) mark_sky_pole(part, top, top_uv);
    // 2. Mitte (Teilkugel x, y, kleinstes z), weitester Abstand, skalieren.
    const vec3 centre{part.bounds.center.x, part.bounds.center.y, min_z};
    float far = 0.0f;
    for (size_t i = 0; i < nv; ++i) {
        const float d = distance(v[i].pos, centre);
        if (far < d) far = d;
    }
    if (!(far > 0.0f)) return;  // ABWEICHUNG: das Original teilt hier durch 0
    const float s = max_dist / far;
    for (size_t i = 0; i < nv; ++i) {
        const vec3 p = v[i].pos;
        v[i].pos = {(p.x - centre.x) * s, (p.y - centre.y) * s, (p.z - min_z) * s + min_z};
    }
    part.bounds.center.x = 0.0f;
    part.bounds.center.y = 0.0f;
}

std::vector<render::TextureId> object_material_textures(const MapFile& map, const TextureLookup& textures,
                                                        uint32_t* lookups) {
    std::vector<render::TextureId> ids(map.materials.size(), render::kNoTexture);
    std::vector<bool> done(map.materials.size(), false);
    uint32_t n = 0;
    for (const Model& model : map.models) {
        for (const ModelPart& part : model.parts) {
            for (const ModelFace& f : part.faces) {
                if (f.material < 0 || static_cast<size_t>(f.material) >= map.materials.size()) continue;
                const size_t k = static_cast<size_t>(f.material);
                if (done[k]) continue;
                done[k] = true;
                const Material& m = map.materials[k];
                // fn_546480: ohne Verweis (Zeiger +0x124 leer) bleibt die Fläche bei 0.
                if (!m.has_texture() || m.texture.empty() || !textures) continue;
                ids[k] = textures(map_path(map.map, m.texture));
                ++n;
            }
        }
    }
    if (lookups) *lookups = n;
    return ids;
}

render::TextureId face_texture(const ModelFace& face, std::span<const render::TextureId> material_textures) {
    if (face.material < 0 || static_cast<size_t>(face.material) >= material_textures.size()) return render::kNoTexture;
    return material_textures[static_cast<size_t>(face.material)];
}

InstanceDraw draw_instance(render::SceneSink& sink, const CameraView& view, ModelInstance object,
                           const InstanceDrawParams& params) {
    const Model& model = object.model;
    const Instance& inst = object.inst;
    InstanceDraw out;
    if (model.parts.empty()) return out;
    const mat4 model_view = view.world_to_view * inst.to_world;
    // Detailstufe aus der Tiefe der Modellkugelmitte; im Einsatz ist das Sichtfeld fest 40 Grad (fn_4edb00).
    const float depth = -affine_point(model_view, model.bounds.center).z;
    out.level = lod_level(depth * depth, std::tan(kMissionHfov * 0.5f), static_cast<uint32_t>(model.parts.size() - 1));
    const ModelPart& part = model.parts[out.level];
    // ABWEICHUNG: ein Teil, zu dem die Datei kein FOBJ hatte, wird übergangen (das Original läse einen leeren Teil
    // ab Knoten -1).
    if (!part.loaded || part.faces.empty()) return out;
    const std::vector<uint32_t>* colours = out.level < inst.colours.size() ? &inst.colours[out.level] : nullptr;
    const vec3 eye = eye_in_instance(model_view);
    // Nahausblendung möglich: Klasse mit Bit 0x20 und Teilkugel näher als 10 m (Vergleich wie 0x54be5f, NaN zählt).
    const bool near_candidate =
        (params.class_flags & kClassNearBlend) != 0 && !(part.bounds.radius * inst.scale <= kNearBlendZ + depth);
    const InstanceEmitter emitter{sink, part, inst, model_view, params, colours, eye, near_candidate, out};

    // ABWEICHUNG: ohne Knotenbaum (beim Lesen als unbrauchbar gemeldet) alle Flächen mit der Maske der Instanz.
    if (part.nodes.empty()) {
        for (const ModelFace& f : part.faces) emitter.emit(f, params.plane_mask);
        return out;
    }
    emitter.walk(view.frustum);
    return out;
}

uint32_t draw_sky(render::SceneSink& sink, const CameraView& view, ModelInstance sky,
                  std::span<const render::TextureId> material_textures) {
    const Model& model = sky.model;
    const Instance& inst = sky.inst;
    if (model.parts.empty()) return 0;
    const ModelPart& part = model.parts[0];
    const auto& v = part.vertices;
    // Verschiebung (0x862850, 0x862854): x und y des Augpunkts (vermutet, Kopf von map_objects.h).
    const vec3 follow{view.eye.x, view.eye.y, 0.0f};
    const uint32_t mask = view.frustum.full_mask();
    uint32_t n = 0;
    for (const ModelFace& f : part.faces) {
        if (f.index[0] >= v.size() || f.index[1] >= v.size() || f.index[2] >= v.size()) continue;
        std::array<render::PolyVertex, 3> pv;
        for (size_t i = 0; i < 3; ++i) {
            const ModelVertex& mv = v[f.index[i]];
            pv[i].pos = affine_point(view.world_to_view, affine_point(inst.to_world, mv.pos) + follow);
            pv[i].colour = kWhite;
            pv[i].u = mv.uv.x;
            pv[i].v = mv.uv.y;
        }
        sink.submit_polygon(render::PolyKind::WorldNoFog, pv, face_texture(f, material_textures), mask);
        ++n;
    }
    return n;
}

CameraView look_at_view(vec3 eye, vec3 target, int width, int height) {
    CameraView cv;
    cv.width = width;
    cv.height = height;
    cv.eye = eye;
    cv.forward = normalize(target - eye);
    cv.world_to_view = mat4::look_at(eye, eye + cv.forward, kUp);
    const render::DepthLayer& layer = render::depth_layer(kMissionDepthLayer);
    const float hfov = kMissionHfov;
    const float vfov = vertical_fov(hfov, static_cast<float>(height) / static_cast<float>(width));
    FrustumCamera fc;
    fc.eye = eye;
    fc.forward = cv.forward;
    fc.up = kUp;
    fc.hfov = hfov;
    fc.vfov = vfov;
    fc.near_m = layer.near_z;
    fc.far_m = layer.far_z;
    cv.frustum = Frustum::from_camera(fc);

    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = layer.far_z;
    p.depth_min = layer.depth_min;
    p.depth_max = layer.depth_max;
    const float focal = (static_cast<float>(width) * 0.5f) / std::tan(hfov * 0.5f);
    p.scale_x = focal;  // rechts im Sichtraum ist rechts auf dem Bildschirm
    p.scale_y = -(static_cast<float>(height) * 0.5f) / std::tan(vfov * 0.5f);  // oben im Sichtraum ist kleineres y
    p.center_x = static_cast<float>(width) * 0.5f;
    p.center_y = static_cast<float>(height) * 0.5f;
    p.model = mat4::identity();
    p.view = cv.world_to_view;
    // Clip-Ebenen im Sichtraum aus denselben Ebenen wie die Pyramide, Bit k gleich Ebene k.
    p.clip_plane_count = static_cast<uint32_t>(cv.frustum.plane_count());
    for (int k = 0; k < cv.frustum.plane_count(); ++k) {
        const Plane& w = cv.frustum.plane(k);
        render::ClipPlaneDef& c = p.clip_planes[static_cast<size_t>(k)];
        c.normal = transform_dir(cv.world_to_view, w.normal);
        c.point = affine_point(cv.world_to_view, w.normal * w.d);
    }
    return cv;
}

}  // namespace restta::world
