// Tests der Zeichenregeln für Kartenobjekte und Himmel (world/map_objects.h, Paket w5-welt) mit erfundenen Modellen
// über render::RecordingSceneSink. Belege im Kopf von world/map_objects.h.
#include "test.h"

#include "render/projection.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "world/map_objects.h"
#include "world/model_tree.h"
#include "world/sphere_tree.h"

#include <array>
#include <cmath>
#include <deque>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr int kW = 640;
constexpr int kH = 480;

// Kugel um Punkte: Mitte der Hülle, Radius bis zum weitesten Punkt.
Sphere sphere_around(const std::vector<vec3>& pts) {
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

// Teil mit Normalen (gegen den Uhrzeigersinn) und gültigem Knotenbaum (Blätter zuerst, Wurzel zuletzt).
ModelPart make_part(const std::vector<vec3>& pos, const std::vector<Tri>& tris, uint32_t index = 0) {
    ModelPart p;
    p.index = index;
    p.loaded = true;
    for (size_t i = 0; i < pos.size(); ++i) {
        ModelVertex v;
        v.pos = pos[i];
        v.uv = {0.1f * static_cast<float>(i), 0.05f * static_cast<float>(i)};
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
        p.nodes[static_cast<size_t>(a)].parent = n.self;
        p.nodes[static_cast<size_t>(b)].parent = n.self;
        p.nodes.push_back(n);
        open.push_back(n.self);
    }
    p.bounds = sphere_around(pos);
    return p;
}

Instance make_instance(uint32_t model, vec3 at, float yaw = 0.0f, float scale = 1.0f) {
    Instance inst;
    inst.model = model;
    inst.to_world = mat4::translate(at) * mat4::rotate_z(yaw) * mat4::scale({scale, scale, scale});
    inst.to_local = inverse(inst.to_world);
    inst.scale = max_axis_length(inst.to_world);
    return inst;
}

void add_colours(Instance& inst, const Model& m, uint32_t base) {
    for (const ModelPart& p : m.parts) {
        std::vector<uint32_t> c;
        c.reserve(p.vertices.size());
        for (size_t i = 0; i < p.vertices.size(); ++i) c.push_back(base + static_cast<uint32_t>(i));
        inst.colours.push_back(c);
    }
}

// Platte 4 x 4 m in z = h (zwei Flächen nach oben).
std::vector<vec3> plate(float h) {
    return {{-2, -2, h}, {2, -2, h}, {2, 2, h}, {-2, 2, h}};
}
std::vector<Tri> plate_tris(int32_t material) {
    return {{{0, 1, 2}, 1, material}, {{0, 2, 3}, 1, material}};
}

}  // namespace

TEST("world: map_objects Detailstufe nach Tiefe wie level_by_threshold_535860") {
    const float t = std::tan(kMissionHfov * 0.5f);
    CHECK_NEAR(t * kLodFovScale, 1.0, 1e-5);  // 40 Grad: Faktor 1
    CHECK_EQ(lod_level(799.0f, t, 6), 0u);
    CHECK_EQ(lod_level(801.0f, t, 6), 1u);
    CHECK_EQ(lod_level(3600.5f, t, 6), 2u);
    CHECK_EQ(lod_level(14200.5f, t, 6), 3u);
    CHECK_EQ(lod_level(87600.5f, t, 6), 4u);
    CHECK_EQ(lod_level(150000.5f, t, 6), 5u);
    CHECK_EQ(lod_level(220000.5f, t, 6), 6u);
    CHECK_EQ(lod_level(1e9f, t, 7), 6u);  // höchstens Stufe 6
    CHECK_EQ(lod_level(1e9f, t, 2), 2u);  // höchstens Teile - 1
    CHECK_EQ(lod_level(1e9f, t, 0), 0u);  // ein Teil: immer 0
    CHECK_EQ(lod_level(5000.0f, t, 1), 1u);
    CHECK_EQ(lod_level(std::nanf(""), t, 6), 1u);  // NaN wie im Original: Stufe 1
    // Halbes Sichtfeld: Faktor 0,25 auf das Quadrat, 3200 wirkt wie 800.
    CHECK_EQ(lod_level(3199.0f, t * 0.5f, 6), 0u);
    CHECK_EQ(lod_level(3201.0f, t * 0.5f, 6), 1u);
}

TEST("world: map_objects Himmel einpassen wie vertex_array_recenter_scale_4efa50") {
    // Kuppel: Ring z = 2 (Radius 10) um (5, 6), Pol bei z = 8, dazu eine Fläche ohne den Pol, deren Ecken alle die
    // UV des Pols haben.
    const std::vector<vec3> pos = {{5, 6, 8},  {15, 6, 2}, {5, 16, 2}, {-5, 6, 2},
                                   {5, -4, 2}, {6, 7, 3},  {7, 7, 3},  {6, 8, 3}};
    ModelPart p = make_part(pos, {{{0, 1, 2}}, {{0, 2, 3}}, {{0, 3, 4}}, {{0, 4, 1}}, {{5, 6, 7}}});
    const vec2 pole_uv{0.7f, 0.3f};
    p.vertices[0].uv = pole_uv;
    for (const uint32_t i : {5u, 6u, 7u}) p.vertices[i].uv = pole_uv;
    p.vertices[1].uv = pole_uv;  // Ecke einer Polfläche mit Pol-UV, aber die Fläche trifft nicht (Pol schon gesetzt)
    p.bounds.center = {5, 6, 4};
    fit_sky(p, 499.0f);
    CHECK_EQ(p.vertices[0].uv.x, kSkyPoleUv);
    CHECK_EQ(p.vertices[0].uv.y, kSkyPoleUv);
    for (const uint32_t i : {5u, 6u, 7u})
        CHECK_EQ(p.vertices[i].uv.x, kSkyPoleUv);  // ORIGINAL: ganze Fläche mit Pol-UV
    CHECK_EQ(p.vertices[1].uv.x, pole_uv.x);       // ORIGINAL: Polfläche trifft nach dem Setzen nicht mehr
    // Mitte (5, 6, 2), weitester Punkt 10 m (Ring), Faktor 49,9; z' = (z - 2) · f + 2.
    const float f = 499.0f / 10.0f;
    CHECK_NEAR(p.vertices[1].pos.x, 10.0f * f, 1e-3);
    CHECK_NEAR(p.vertices[1].pos.y, 0.0, 1e-3);
    CHECK_NEAR(p.vertices[1].pos.z, 2.0, 1e-4);
    CHECK_NEAR(p.vertices[0].pos.z, 6.0f * f + 2.0f, 1e-3);
    CHECK_EQ(p.bounds.center.x, 0.0f);
    CHECK_EQ(p.bounds.center.y, 0.0f);
    CHECK_EQ(p.bounds.center.z, 4.0f);
    float far = 0;
    for (const ModelVertex& v : p.vertices) far = std::fmax(far, distance(v.pos, {0, 0, 2}));
    CHECK_NEAR(far, 499.0, 1e-2);

    // Ohne Punkt über z = 0 bleibt die UV unverändert; ohne Ausdehnung bleibt alles.
    ModelPart flat = make_part({{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, {{{0, 1, 2}}});
    const vec2 uv0 = flat.vertices[0].uv;
    fit_sky(flat, 10.0f);
    CHECK_EQ(flat.vertices[0].uv.x, uv0.x);
    ModelPart point = make_part({{1, 1, 1}, {1, 1, 1}, {1, 1, 1}}, {{{0, 1, 2}}});
    point.bounds.center = {1, 1, 1};
    fit_sky(point, 10.0f);
    CHECK_EQ(point.vertices[0].pos.x, 1.0f);
}

TEST("world: map_objects Augpunkt im Modell wie bsp_leaf_process_54bc90 (ORIGINAL bei Skalierung)") {
    const CameraView view = look_at_view({3, -20, 12}, {3, 0, 0}, kW, kH);
    // Ohne Skalierung: der wahre Augpunkt im Modell.
    const Instance a = make_instance(0, {3, 0, 0}, 0.5f);
    const vec3 ea = eye_in_instance(view.world_to_view * a.to_world);
    const vec3 ta = affine_point(a.to_local, view.eye);
    CHECK_NEAR(ea.x, ta.x, 1e-3);
    CHECK_NEAR(ea.y, ta.y, 1e-3);
    CHECK_NEAR(ea.z, ta.z, 1e-3);
    // ORIGINAL: Skalierung 2 liefert das Vierfache (s² mal der wahre Augpunkt).
    const Instance b = make_instance(0, {3, 0, 0}, 0.5f, 2.0f);
    const vec3 eb = eye_in_instance(view.world_to_view * b.to_world);
    const vec3 tb = affine_point(b.to_local, view.eye);
    CHECK_NEAR(eb.x, 4.0f * tb.x, 1e-2);
    CHECK_NEAR(eb.y, 4.0f * tb.y, 1e-2);
    CHECK_NEAR(eb.z, 4.0f * tb.z, 1e-2);
}

TEST("world: map_objects Ansicht nach der Konvention aus world/camera.h") {
    const vec3 eye{10, -20, 15}, target{10, 10, 0};
    const CameraView v = look_at_view(eye, target, kW, kH);
    const render::ProjectionTerms t = render::derive_terms(v.view);
    const auto screen = [&](vec3 w) { return render::project(t, affine_point(v.world_to_view, w)); };
    const render::ScreenVertex c = screen(target);
    CHECK_NEAR(c.x, kW / 2.0, 1e-3);
    CHECK_NEAR(c.y, kH / 2.0, 1e-3);
    // Rechts vom Ziel (Blick nach +y, rechts ist +x) größeres x, darüber kleineres y.
    CHECK(screen(target + vec3{2, 0, 0}).x > c.x + 1.0f);
    CHECK(screen(target + vec3{0, 0, 2}).y < c.y - 1.0f);
    CHECK_EQ(v.view.near_z, 1.0f);
    CHECK_EQ(v.view.far_z, 500.0f);
    CHECK_EQ(v.view.clip_plane_count, 6u);
    // Clip-Ebenen im Sichtraum und Pyramide in der Welt sagen für jeden Punkt dasselbe.
    const render::ViewDerived d = render::derive_view(v.view);
    const vec3 probes[] = {target, {40, 10, 0}, {10, -19.5f, 15}, {10, 600, 0}, {-30, 10, 0}, {10, 10, 60}};
    for (const vec3& p : probes) {
        const vec3 vp = affine_point(v.world_to_view, p);
        for (int k = 0; k < 6; ++k) {
            const bool in_view = render::plane_distance(d.planes[static_cast<size_t>(k)], vp) >= 0.0f;
            const bool in_world = v.frustum.plane(k).distance(p) >= 0.0f;
            CHECK_EQ(in_view, in_world);
        }
    }
}

TEST("world: map_objects Texturen je Material wie fn_546480") {
    MapFile m;
    m.map = "testmap";
    m.materials.resize(4);
    m.materials[0].texture_count = 1;
    m.materials[0].texture = "tsource/a.ppm";
    m.materials[1].texture_count = 0;  // ohne Verweis
    m.materials[2].texture_count = 2;
    m.materials[2].texture = "tsource/b.ppm";
    m.materials[3].texture_count = 1;  // von keiner Fläche benutzt
    m.materials[3].texture = "tsource/unused.ppm";
    Model model;
    model.parts.push_back(make_part(plate(0), {{{0, 1, 2}, 1, 2}, {{0, 2, 3}, 1, 0}}));
    model.parts.push_back(make_part(plate(0), {{{0, 1, 2}, 1, 0}, {{0, 2, 3}, 1, 1}, {{0, 1, 3}, 1, -1}}));
    m.models.push_back(model);
    std::vector<std::string> asked;
    const TextureLookup lookup = [&](std::string_view p) {
        asked.emplace_back(p);
        return static_cast<render::TextureId>(asked.size() + 10);
    };
    uint32_t n = 0;
    const auto ids = object_material_textures(m, lookup, &n);
    REQUIRE(ids.size() == 4);
    CHECK_EQ(n, 2u);
    REQUIRE(asked.size() == 2);
    CHECK_EQ(asked[0], std::string("Export/Terrain/testmap/tsource/b.ppm"));
    CHECK_EQ(asked[1], std::string("Export/Terrain/testmap/tsource/a.ppm"));
    CHECK_EQ(ids[0], 12u);
    CHECK_EQ(ids[1], render::kNoTexture);
    CHECK_EQ(ids[2], 11u);
    CHECK_EQ(ids[3], render::kNoTexture);
    ModelFace none;
    none.material = -1;
    CHECK_EQ(face_texture(none, ids), render::kNoTexture);
    ModelFace out;
    out.material = 9;
    CHECK_EQ(face_texture(out, ids), render::kNoTexture);
}

TEST("world: map_objects Instanz zeichnen: Sichtraum, Farben, Rückseiten, beidseitig, Textur") {
    // Platte oben (2 Flächen), darunter eine Fläche nach unten (einseitig) und eine nach unten mit Bit 31.
    std::vector<vec3> pos = plate(5);
    for (const vec3& p : plate(4)) pos.push_back(p);
    std::vector<Tri> tris = plate_tris(0);
    tris.push_back({{4, 6, 5}, 1, 1});            // nach unten, einseitig
    tris.push_back({{4, 7, 6}, 0x80000001u, 1});  // nach unten, beidseitig
    Model model;
    model.class_name = "Building";
    model.parts.push_back(make_part(pos, tris));
    model.bounds = model.parts[0].bounds;
    Instance inst = make_instance(0, {10, 10, 0}, 0.3f);
    add_colours(inst, model, 0xff102030u);
    const std::vector<render::TextureId> tex = {7, 8};

    const CameraView view = look_at_view({10, -8, 30}, {10, 10, 4}, kW, kH);
    render::RecordingSceneSink sink;
    const InstanceDraw d = draw_instance(sink, view, model, inst, 0xf7, view.frustum.full_mask(), tex);
    CHECK_EQ(d.level, 0u);
    CHECK_EQ(d.polygons, 3u);
    CHECK_EQ(d.back_faces, 1u);
    CHECK_EQ(d.near_blend, 0u);
    REQUIRE(sink.polygons.size() == 3);
    for (const auto c : sink.calls) CHECK(c == render::RecordingSceneSink::Call::Polygon);
    const mat4 mv = view.world_to_view * inst.to_world;
    std::vector<std::array<uint32_t, 3>> seen;
    for (const auto& p : sink.polygons) {
        CHECK(p.kind == render::PolyKind::World);
        REQUIRE(p.vertices.size() == 3);
        // Welche Fläche: über die Farbe (Basis + Eckpunkt).
        std::array<uint32_t, 3> idx{};
        for (size_t i = 0; i < 3; ++i) {
            idx[i] = p.vertices[i].colour - 0xff102030u;
            REQUIRE(idx[i] < pos.size());
            const vec3 want = transform_point(mv, pos[idx[i]]);
            CHECK_NEAR(p.vertices[i].pos.x, want.x, 1e-3);
            CHECK_NEAR(p.vertices[i].pos.y, want.y, 1e-3);
            CHECK_NEAR(p.vertices[i].pos.z, want.z, 1e-3);
            CHECK_EQ(p.vertices[i].u, model.parts[0].vertices[idx[i]].uv.x);
            CHECK_EQ(p.vertices[i].v, model.parts[0].vertices[idx[i]].uv.y);
        }
        seen.push_back(idx);
        const bool lower = idx[0] >= 4;
        CHECK_EQ(p.texture, lower ? 8u : 7u);
        CHECK_EQ(p.clip_mask, 0u);  // ganz innen: keine offene Ebene
    }
    // Reihenfolge wie der Knotenlauf (Kind +0x1c zuerst) und Ecken in Dateireihenfolge 0, 1, 2.
    CHECK(seen[0] == (std::array<uint32_t, 3>{0, 1, 2}));
    CHECK(seen[1] == (std::array<uint32_t, 3>{0, 2, 3}));
    CHECK(seen[2] == (std::array<uint32_t, 3>{4, 7, 6}));

    // Von unten: die Platte oben ist Rückseite, die untere einseitige Fläche sichtbar.
    const CameraView below = look_at_view({10, -8, -20}, {10, 10, 4}, kW, kH);
    render::RecordingSceneSink s2;
    const InstanceDraw d2 = draw_instance(s2, below, model, inst, 0xf7, below.frustum.full_mask(), tex);
    CHECK_EQ(d2.polygons, 2u);
    CHECK_EQ(d2.back_faces, 2u);
}

TEST("world: map_objects Instanz zeichnen: Detailstufe wählt Teil und Farben") {
    Model model;
    model.class_name = "Tree";
    model.parts.push_back(make_part(plate(0), plate_tris(0), 0));
    model.parts.push_back(make_part(plate(0), {{{0, 1, 2}, 1, 1}}, 1));
    model.bounds = model.parts[0].bounds;
    Instance inst = make_instance(0, {0, 0, 0});
    add_colours(inst, model, 0xff000100u);
    inst.colours[1] = {0xffaa0000u, 0xffaa0001u, 0xffaa0002u, 0xffaa0003u};
    const std::vector<render::TextureId> tex = {1, 2};
    // Tiefe 20 m (400 < 800): Teil 0; Tiefe 40 m (1600): Teil 1.
    for (const float dist : {20.0f, 40.0f}) {
        const CameraView view = look_at_view({0, -dist, 0.0f}, {0, 0, 0}, kW, kH);
        render::RecordingSceneSink sink;
        // Von der Seite gesehen ist die Platte (Normale +z) Rückseite; Bit 31 für den Test setzen.
        Model m2 = model;
        for (ModelPart& p : m2.parts)
            for (ModelFace& f : p.faces) f.flags |= kFaceTwoSided;
        const InstanceDraw d = draw_instance(sink, view, m2, inst, 0x6a, view.frustum.full_mask(), tex);
        if (dist < 30.0f) {
            CHECK_EQ(d.level, 0u);
            CHECK_EQ(sink.polygons.size(), size_t{2});
            if (!sink.polygons.empty()) CHECK_EQ(sink.polygons[0].texture, 1u);
        } else {
            CHECK_EQ(d.level, 1u);
            REQUIRE(sink.polygons.size() == 1);
            CHECK_EQ(sink.polygons[0].texture, 2u);
            CHECK_EQ(sink.polygons[0].vertices[0].colour, 0xffaa0000u);
        }
    }
    // Nah (unter 10 m) und Klasse mit Bit 0x20: im Original NearBlend, hier gezählt und als World gezeichnet.
    const CameraView near_view = look_at_view({0, -6, 3}, {0, 0, 0}, kW, kH);
    render::RecordingSceneSink sn;
    const InstanceDraw dn = draw_instance(sn, near_view, model, inst, 0x6a, near_view.frustum.full_mask(), tex);
    CHECK_EQ(dn.polygons, 2u);
    CHECK_EQ(dn.near_blend, 2u);
    for (const auto& p : sn.polygons) CHECK(p.kind == render::PolyKind::World);
    render::RecordingSceneSink sb;
    const InstanceDraw db = draw_instance(sb, near_view, model, inst, 0x40, near_view.frustum.full_mask(), tex);
    CHECK_EQ(db.near_blend, 0u);  // Klasse ohne Bit 0x20
}

TEST("world: map_objects Clip-Maske nur mit den offenen Ebenen") {
    // Lange Reihe von Platten quer durchs Bild: links und rechts außerhalb, die Knoten schneiden die Seitenebenen.
    std::vector<vec3> pos;
    std::vector<Tri> tris;
    for (int i = 0; i < 16; ++i) {
        const float x = -60.0f + 8.0f * static_cast<float>(i);
        const uint32_t b = static_cast<uint32_t>(pos.size());
        for (const vec3& p : plate(0)) pos.push_back(p + vec3{x, 0, 0});
        tris.push_back({{b, b + 1, b + 2}, 1, 0});
        tris.push_back({{b, b + 2, b + 3}, 1, 0});
    }
    Model model;
    model.parts.push_back(make_part(pos, tris));
    model.bounds = model.parts[0].bounds;
    const Instance inst = make_instance(0, {0, 0, 0});
    const CameraView view = look_at_view({0, -25, 15}, {0, 0, 0}, kW, kH);
    render::RecordingSceneSink sink;
    const InstanceDraw d = draw_instance(sink, view, model, inst, 0, view.frustum.full_mask(), {});
    CHECK(d.polygons > 4u);
    CHECK(d.polygons < 32u);  // Platten ganz außerhalb fallen schon im Knotenbaum weg
    int cut = 0, inside = 0;
    for (const auto& p : sink.polygons) {
        CHECK_EQ(p.clip_mask & ~view.frustum.full_mask(), 0u);
        CHECK_EQ(p.clip_mask & 0x3u, 0u);  // nah und fern sind überall erledigt
        if (p.clip_mask != 0)
            ++cut;
        else
            ++inside;
        // Jede Ecke einer Fläche ohne offene Ebene liegt in der Pyramide.
        if (p.clip_mask == 0) {
            const mat4 to_world = inverse(view.world_to_view);
            for (const auto& v : p.vertices) {
                const vec3 w = affine_point(to_world, v.pos);
                for (int k = 0; k < view.frustum.plane_count(); ++k) CHECK(view.frustum.plane(k).distance(w) > -1e-3f);
            }
        }
    }
    CHECK(cut > 0);
    CHECK(inside > 0);
    // Mit Maske 0 (Instanz ganz innen) bleibt jede Fläche ohne Ebene.
    render::RecordingSceneSink s0;
    draw_instance(s0, view, model, inst, 0, 0, {});
    CHECK_EQ(s0.polygons.size(), size_t{32});
    for (const auto& p : s0.polygons) CHECK_EQ(p.clip_mask, 0u);
}

TEST("world: map_objects Himmel zeichnen wie object_draw_batches_54b020") {
    Model sky;
    sky.class_name = "Sky";
    sky.parts.push_back(make_part({{0, 0, 10}, {10, 0, 0}, {0, 10, 0}, {-10, 0, 0}},
                                  {{{0, 1, 2}, 1, 0}, {{0, 2, 3}, 1, 0}, {{0, 3, 1}, 1, 0}}));
    sky.bounds = sky.parts[0].bounds;
    const Instance inst = make_instance(0, {100, 50, -3});
    const CameraView view = look_at_view({20, 30, 40}, {60, 90, 0}, kW, kH);
    render::RecordingSceneSink sink;
    const uint32_t n = draw_sky(sink, view, sky, inst, std::vector<render::TextureId>{5});
    CHECK_EQ(n, 3u);
    REQUIRE(sink.polygons.size() == 3);
    const auto& faces = sky.parts[0].faces;
    for (size_t f = 0; f < 3; ++f) {
        const auto& p = sink.polygons[f];
        CHECK(p.kind == render::PolyKind::WorldNoFog);
        CHECK_EQ(p.texture, 5u);
        CHECK_EQ(p.clip_mask, view.frustum.full_mask());
        for (size_t i = 0; i < 3; ++i) {
            const ModelVertex& mv = sky.parts[0].vertices[faces[f].index[i]];
            // Welt plus Augpunkt in x und y, dann Sichtraum; Farbe weiß, UV aus dem Eckpunkt.
            const vec3 w = affine_point(inst.to_world, mv.pos) + vec3{20, 30, 0};
            const vec3 want = affine_point(view.world_to_view, w);
            CHECK_NEAR(p.vertices[i].pos.x, want.x, 1e-3);
            CHECK_NEAR(p.vertices[i].pos.y, want.y, 1e-3);
            CHECK_NEAR(p.vertices[i].pos.z, want.z, 1e-3);
            CHECK_EQ(p.vertices[i].colour, 0xffffffffu);
            CHECK_EQ(p.vertices[i].u, mv.uv.x);
        }
    }
}
