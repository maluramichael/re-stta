// Tests für render/mesh_draw: erfundene PDO-Modelle (aus Bytes gebaut und mit assets::parse_pdo gelesen) und
// render::RecordingSceneSink. Paket w5-modellbib.
#include "test.h"

#include "pdo_writer.h"

#include "assets/pdo.h"
#include "render/lighting.h"
#include "render/mesh_draw.h"
#include "render/projection.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"

#include <cmath>
#include <vector>

using namespace restta;
using namespace restta::render;

namespace {

// PDO aus Bytes

struct VertexSpec {
    vec3 pos;
    float u = 0, v = 0;
};
struct TriSpec {
    uint32_t material = 0;
    vec3 normal;
    uint32_t flags = 0;
    uint32_t a = 0, b = 0, c = 0;
};
struct NodeSpec {
    const char* name = "node";
    int parent = 0;  // Index; die Wurzel zeigt auf sich selbst
    uint32_t flags = 0;
    vec3 t;
    vec4 q{0.0f, 0.0f, 0.0f, 1.0f};
    float fade_radius = 1.0f;  // +0x78
    std::vector<VertexSpec> verts;
    std::vector<TriSpec> tris;
};

using test_pdo::PdoWriter;

// Kopf: Name "probe", eine Animation "idle" ohne Schlüssel, Zahl der Abschnitte und Knoten.
void write_header(PdoWriter& w, size_t level_count, uint32_t n) {
    w.u32(0);
    w.name("probe", assets::kPdoNameBytes);
    w.u32(1);
    w.u32(static_cast<uint32_t>(level_count));
    w.u32(n);
    w.f32(1.0f);
    w.u32(1);
    w.u32(0);
    w.u32(0);
    w.f32(2.0f);
    w.v3({0, 0, 0});
    w.name("idle", assets::kPdoAnimationNameBytes);
    w.u32(30);
    w.u32(4800);
    const size_t track_at = w.here();
    w.u32(0);
    w.set(track_at, static_cast<uint32_t>(w.here()));
    for (uint32_t j = 0; j < n; ++j) {
        w.u32(0);
        w.u32(0);
    }
}

// Zahl der Knoten in level, deren Elternteil Knoten j ist (ohne j selbst).
uint32_t child_count(const std::vector<NodeSpec>& level, size_t j) {
    uint32_t children = 0;
    for (size_t i = 0; i < level.size(); ++i)
        if (i != j && level[i].parent == static_cast<int>(j)) ++children;
    return children;
}

// Satz von Knoten j (0x7c Bytes); Rückgabe: seine Lage in der Datei.
size_t write_node_record(PdoWriter& w, const std::vector<NodeSpec>& level, size_t j) {
    const NodeSpec& s = level[j];
    const size_t at = w.here();
    w.u32(child_count(level, j));
    w.u32(static_cast<uint32_t>(j));
    w.u32(0);
    w.name(s.name, assets::kPdoNodeNameBytes);
    w.u32(0);
    w.u32(static_cast<uint32_t>(s.parent));
    w.u32(0);
    w.u32(s.flags);
    w.u32(0);
    w.u32(static_cast<uint32_t>(s.verts.size()));
    w.u32(static_cast<uint32_t>(s.tris.size()));
    w.u32(0);      // +0x3c
    w.u32(0);      // +0x40
    w.v3(s.t);     // +0x44
    w.f32(s.q.x);  // +0x50
    w.f32(s.q.y);
    w.f32(s.q.z);
    w.f32(s.q.w);
    w.f32(1.0f);           // +0x60
    w.u32(0);              // +0x64
    w.u32(0);              // +0x68
    w.v3({0, 0, 0});       // +0x6c
    w.f32(s.fade_radius);  // +0x78
    return at;
}

// Eckpunkte und Dreiecke eines Knotens; rec: Lage seines Satzes.
void write_node_geometry(PdoWriter& w, const NodeSpec& s, size_t rec) {
    if (!s.verts.empty()) w.set(rec + 0x64, static_cast<uint32_t>(w.here()));
    for (const VertexSpec& v : s.verts) {
        w.v3(v.pos);
        w.v3({0, 0, 1});
        w.u32(0x00ffffff);
        w.f32(v.u);
        w.f32(v.v);
    }
    if (!s.tris.empty()) w.set(rec + 0x68, static_cast<uint32_t>(w.here()));
    for (const TriSpec& t : s.tris) {
        w.u32(t.material);
        w.v3(t.normal);
        w.u32(t.flags);
        w.u32(t.a);
        w.u32(t.b);
        w.u32(t.c);
        w.u32(0);
    }
}

// Ein Abschnitt: alle Knotensätze, danach die Eckpunkte und Dreiecke der Knoten.
void write_level(PdoWriter& w, const std::vector<NodeSpec>& level) {
    std::vector<size_t> rec(level.size());
    for (size_t j = 0; j < level.size(); ++j) rec[j] = write_node_record(w, level, j);
    for (size_t j = 0; j < level.size(); ++j) write_node_geometry(w, level[j], rec[j]);
}

// Ein Modell mit einer Animation ohne Schlüssel und den Abschnitten levels (alle mit derselben Knotenzahl).
std::vector<uint8_t> build_pdo(const std::vector<std::vector<NodeSpec>>& levels) {
    const uint32_t n = static_cast<uint32_t>(levels.at(0).size());
    PdoWriter w;
    write_header(w, levels.size(), n);
    std::vector<size_t> level_at;
    for (const auto& level : levels) {
        w.u32(static_cast<uint32_t>(level.size()));
        w.u32(1);
        w.u32(0);
        level_at.push_back(w.here());
        w.u32(0);
    }
    for (size_t k = 0; k < levels.size(); ++k) {
        w.set(level_at[k], static_cast<uint32_t>(w.here()));
        write_level(w, levels[k]);
    }
    w.set(0, static_cast<uint32_t>(w.here()));
    return w.b;
}

assets::PdoModel parse(const std::vector<uint8_t>& bytes) {
    auto m = assets::parse_pdo(bytes);
    if (!m) test::fail(__FILE__, __LINE__, "parse_pdo: " + m.error());
    REQUIRE(m.ok());
    return m.take();
}

// Würfel mit Kantenlänge 2 um den Ursprung des Knotens: 8 Ecken, 12 Dreiecke, Material = Seite (0 bis 5).
NodeSpec cube_node(uint32_t tri_flags = 0) {
    NodeSpec s;
    s.name = "Cube";
    s.parent = 0;
    for (int i = 0; i < 8; ++i) {
        const vec3 p{(i & 1) ? 1.0f : -1.0f, (i & 2) ? 1.0f : -1.0f, (i & 4) ? 1.0f : -1.0f};
        s.verts.push_back({p, (i & 1) ? 1.0f : 0.0f, (i & 2) ? 1.0f : 0.0f});
    }
    // Seiten: -x, +x, -y, +y, -z, +z mit je vier Ecken.
    const struct {
        vec3 n;
        uint32_t v[4]{};
    } faces[6] = {{{-1, 0, 0}, {0, 2, 6, 4}}, {{1, 0, 0}, {1, 5, 7, 3}},  {{0, -1, 0}, {0, 4, 5, 1}},
                  {{0, 1, 0}, {2, 3, 7, 6}},  {{0, 0, -1}, {0, 1, 3, 2}}, {{0, 0, 1}, {4, 6, 7, 5}}};
    for (uint32_t f = 0; f < 6; ++f) {
        s.tris.push_back({f, faces[f].n, tri_flags, faces[f].v[0], faces[f].v[1], faces[f].v[2]});
        s.tris.push_back({f, faces[f].n, tri_flags, faces[f].v[0], faces[f].v[2], faces[f].v[3]});
    }
    return s;
}

NodeSpec root_node() {
    NodeSpec s;
    s.name = "Scene Root";
    s.parent = 0;
    return s;
}

assets::PdoModel cube_model(uint32_t tri_flags = 0, uint32_t node_flags = 0) {
    NodeSpec c = cube_node(tri_flags);
    c.flags = node_flags;
    return parse(build_pdo({{root_node(), c}}));
}

// Ansicht wie im Einsatz: Eintrag 6 der Tiefentabelle, Bildmitte (320, 240).
ProjectionTerms mission_terms() {
    ViewParams v;
    const DepthLayer& l = depth_layer(6);
    v.near_z = l.near_z;
    v.far_z = l.far_z;
    v.depth_min = l.depth_min;
    v.depth_max = l.depth_max;
    v.scale_x = 400.0f;
    v.scale_y = -400.0f;
    v.center_x = 320.0f;
    v.center_y = 240.0f;
    return derive_terms(v);
}

// Bit 0 der Fläche (face_visible) und kNodeFlagNoFade (node_draw_state).
constexpr bool kOneSided = false;
constexpr bool kNoFade = true;
constexpr bool kFades = false;

const Light scene_lights[1] = {Light{{1.0f, -0.25f, -0.5f}, 0.8f, {200.0f, 180.0f, 160.0f}}};

MeshDrawParams params_looking_from(vec3 eye, vec3 target = {0, 0, 0}) {
    MeshDrawParams p;
    p.world_to_view = mat4::look_at(eye, target, {0, 0, 1});
    p.terms = mission_terms();
    p.lighting.ambient = {40.0f, 50.0f, 60.0f, 255.0f};
    p.lighting.back_direction = {0.0f, 0.0f, 1.0f};
    p.lighting.back_colour = {10.0f, 20.0f, 30.0f};
    p.lighting.lights = scene_lights;
    return p;
}

const TextureId face_textures[6] = {10, 11, 12, 13, 14, 15};

bool near_vec(vec3 a, vec3 b, float eps = 1e-4f) {
    return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
}

}  // namespace

// Ruhelage

TEST("render: quat_to_mat4 wie quat_to_matrix4_53cb90") {
    // Erwartung aus der nachgerechneten x87-Folge von 0x53cb90 (Speicher, spaltenweise gelesen).
    const vec4 q{0.200000003f, -0.400000006f, 0.100000001f, 0.888819456f};
    const float want[12] = {0.65999999f,   0.0177638891f, 0.751055577f, 0, -0.337763899f, 0.899999997f, 0.275527785f, 0,
                            -0.671055574f, -0.43552779f,  0.599999988f, 0};
    const mat4 m = quat_to_mat4(q);
    for (int i = 0; i < 12; ++i) {
        if (i % 4 == 3) continue;
        CHECK_NEAR(m.m[i], want[i], 1e-6);
    }
    CHECK_EQ(m.m[15], 1.0f);
    // 90 Grad um z: x wird y.
    const float s = std::sqrt(0.5f);
    CHECK(near_vec(transform_point(quat_to_mat4({0, 0, s, s}), {1, 0, 0}), {0, 1, 0}));
    CHECK(near_equal(quat_to_mat4({0, 0, 0, 1}), mat4::identity()));
}

TEST("render: Ruhelage Vorordnung und letzter Abschnitt") {
    const float s = std::sqrt(0.5f);
    NodeSpec a = root_node();
    a.t = {100, 100, 100};  // Wurzel: Lage kommt vom Objekt, nicht aus dem Knoten
    NodeSpec b;
    b.name = "b";
    b.parent = 0;
    b.t = {1, 0, 0};
    b.q = {0, 0, s, s};  // 90 Grad um z
    NodeSpec c;
    c.name = "c";
    c.parent = 1;
    c.t = {2, 0, 0};
    std::vector<NodeSpec> last = {a, b, c};
    last[2].t = {3, 0, 0};
    const assets::PdoModel m = parse(build_pdo({{a, b, c}, last}));

    const std::vector<mat4> p0 = rest_pose(m.levels[0]);
    REQUIRE(p0.size() == 3);
    CHECK(near_equal(p0[0], mat4::identity()));
    CHECK(near_vec(transform_point(p0[1], {0, 0, 0}), {1, 0, 0}));
    // c liegt im gedrehten Raum von b: (2, 0, 0) wird (0, 2, 0), dazu die Lage von b.
    CHECK(near_vec(transform_point(p0[2], {0, 0, 0}), {1, 2, 0}));
    CHECK(near_vec(transform_point(p0[2], {1, 0, 0}), {1, 3, 0}));

    // ORIGINAL: das Modell bekommt die Ruhelage des letzten Abschnitts (0x53faa0).
    const std::vector<mat4> pm = rest_pose(m);
    REQUIRE(pm.size() == 3);
    CHECK(near_vec(transform_point(pm[2], {0, 0, 0}), {1, 3, 0}));

    // ORIGINAL: apply_scale ändert die Verschiebungen der Ruhelage nicht.
    assets::PdoModel scaled = m;
    assets::apply_scale(scaled, 2.0f);
    CHECK(near_vec(transform_point(rest_pose(scaled)[2], {0, 0, 0}), {1, 3, 0}));
}

// Zeichnen

TEST("render: mesh Würfel mit Rückseiten verworfen") {
    const assets::PdoModel m = cube_model();
    const std::vector<mat4> pose = rest_pose(m);
    RecordingSceneSink sink;
    const MeshDrawParams p = params_looking_from({30, -40, 25});
    const MeshDrawStats st = draw_mesh(sink, m.levels[0], {pose, face_textures}, p);
    CHECK_EQ(st.nodes, 1u);
    CHECK_EQ(st.triangles, 12u);
    CHECK_EQ(st.back_faces, 6u);  // drei Seiten zeigen zur Kamera (+x, -y, +z)
    CHECK_EQ(st.submitted, 6u);
    REQUIRE(sink.polygons.size() == 6);
    const TextureId want[6] = {11, 11, 12, 12, 15, 15};
    for (size_t i = 0; i < 6; ++i) {
        CHECK_EQ(sink.polygons[i].texture, want[i]);
        CHECK_EQ(sink.polygons[i].vertices.size(), 3u);
        CHECK_EQ(sink.polygons[i].clip_mask, kAllClipPlanes);
    }

    // Beidseitige Dreiecke (Bit 0 in +0x10) bleiben alle.
    const assets::PdoModel two = cube_model(assets::kTriDoubleSided);
    RecordingSceneSink sink2;
    const MeshDrawStats st2 = draw_mesh(sink2, two.levels[0], {rest_pose(two), face_textures}, p);
    CHECK_EQ(st2.back_faces, 0u);
    CHECK_EQ(sink2.polygons.size(), 12u);
}

TEST("render: mesh Eckfarben gleich vertex_colour") {
    const assets::PdoModel m = cube_model();
    const std::vector<mat4> pose = rest_pose(m);
    MeshDrawParams p = params_looking_from({30, -40, 25});
    p.model_to_world = mat4::translate({5, 6, 0}) * mat4::rotate_z(0.7f);
    RecordingSceneSink sink;
    draw_mesh(sink, m.levels[0], {pose, face_textures}, p);

    const mat4 mv = p.world_to_view * p.model_to_world * pose[1];
    const ModelLight l = light_to_model(mv, scene_lights[0]);
    NodeLighting nl;
    nl.ambient = p.lighting.ambient;
    nl.back_direction = view_to_model_negated(mv, p.lighting.back_direction);
    nl.back_colour = p.lighting.back_colour;
    nl.lights = std::span<const ModelLight>(&l, 1);
    const vec3 eye = eye_in_model(mv);
    size_t k = 0;
    const assets::PdoNode& node = m.levels[0].nodes[1];
    for (const assets::PdoTriangle& t : node.triangles) {
        if (!face_visible(t.normal, node.vertices[t.v[0]].pos, eye, kOneSided)) continue;
        REQUIRE(k < sink.polygons.size());
        const Argb want = vertex_colour(nl, t.normal);
        for (const PolyVertex& v : sink.polygons[k].vertices) CHECK_EQ(v.colour, want);
        ++k;
    }
    CHECK_EQ(k, sink.polygons.size());
    // Verschieden ausgerichtete Seiten bekommen verschiedene Farben (das Licht wirkt wirklich).
    CHECK(sink.polygons.front().vertices[0].colour != sink.polygons.back().vertices[0].colour);
}

TEST("render: mesh Punkte im Sichtraum gleich den Matrizen") {
    const assets::PdoModel m = cube_model(assets::kTriDoubleSided);
    const std::vector<mat4> pose = rest_pose(m);
    MeshDrawParams p = params_looking_from({20, 10, 8}, {3, 0, 1});
    p.model_to_world = mat4::translate({3, 0, 1}) * mat4::rotate_x(0.3f);
    RecordingSceneSink sink;
    draw_mesh(sink, m.levels[0], {pose, face_textures}, p);
    const assets::PdoNode& node = m.levels[0].nodes[1];
    REQUIRE(sink.polygons.size() == node.triangles.size());
    const mat4 mv = p.world_to_view * p.model_to_world * pose[1];
    for (size_t i = 0; i < node.triangles.size(); ++i) {
        for (size_t k = 0; k < 3; ++k) {
            const assets::PdoVertex& v = node.vertices[node.triangles[i].v[k]];
            CHECK(near_vec(sink.polygons[i].vertices[k].pos, transform_point(mv, v.pos)));
            CHECK_EQ(sink.polygons[i].vertices[k].u, v.u);
            CHECK_EQ(sink.polygons[i].vertices[k].v, v.v);
        }
    }
}

TEST("render: mesh Pose verschiebt einen Knoten") {
    const assets::PdoModel m = cube_model(assets::kTriDoubleSided);
    std::vector<mat4> pose = rest_pose(m);
    const MeshDrawParams p = params_looking_from({30, -40, 25});
    RecordingSceneSink rest;
    draw_mesh(rest, m.levels[0], {pose, face_textures}, p);
    pose[1] = mat4::translate({0, 0, 2}) * pose[1];
    RecordingSceneSink moved;
    draw_mesh(moved, m.levels[0], {pose, face_textures}, p);
    REQUIRE(rest.polygons.size() == moved.polygons.size());
    const vec3 shift = transform_dir(p.world_to_view, {0, 0, 2});
    for (size_t i = 0; i < rest.polygons.size(); ++i) {
        for (size_t k = 0; k < 3; ++k) {
            CHECK(near_vec(moved.polygons[i].vertices[k].pos, rest.polygons[i].vertices[k].pos + shift));
        }
    }
    // Ohne Eintrag für den Knoten gilt die Einheitsmatrix.
    RecordingSceneSink none;
    draw_mesh(none, m.levels[0], {std::span<const mat4>(pose.data(), 1), face_textures}, p);
    REQUIRE(none.polygons.size() == rest.polygons.size());
    CHECK(near_vec(none.polygons[0].vertices[0].pos, rest.polygons[0].vertices[0].pos));
}

TEST("render: mesh Knotennebel gleich node_fog") {
    const ProjectionTerms t = mission_terms();
    for (const float d :
         {-5.0f, 0.5f, 1.0f, 2.0f, 50.0f, 177.0f, 179.0f, 250.0f, 400.0f, 499.0f, 500.0f, 501.0f, 900.0f}) {
        CHECK_EQ(node_draw_state(t, {d, 1.0f, kNoFade}, 255.0f).fog, node_fog(t, d));
        const NodeDrawState s = node_draw_state(t, {d, 1.0f, kFades}, 255.0f);
        if (s.visible) CHECK_EQ(s.fog, node_fog(t, d));
    }
    CHECK(node_fog(t, 300.0f) < kNoFog);
    CHECK_EQ(node_fog(t, 20.0f), kNoFog);

    // Nah ohne Nebel: Varianten ohne Nebel; fern mit Nebel: World.
    const assets::PdoModel m = cube_model(0, assets::kNodeFlagNoFade);
    const std::vector<mat4> pose = rest_pose(m);
    RecordingSceneSink near_sink;
    draw_mesh(near_sink, m.levels[0], {pose, face_textures}, params_looking_from({12, -16, 10}));
    REQUIRE(!near_sink.polygons.empty());
    for (const auto& poly : near_sink.polygons) CHECK(poly.kind == PolyKind::WorldNoFog);
    RecordingSceneSink far_sink;
    draw_mesh(far_sink, m.levels[0], {pose, face_textures}, params_looking_from({180, -240, 150}));
    REQUIRE(!far_sink.polygons.empty());
    for (const auto& poly : far_sink.polygons) CHECK(poly.kind == PolyKind::World);
}

TEST("render: mesh Ausblendung über +0x78") {
    const ProjectionTerms t = mission_terms();  // nah 1 m
    const float r = 1.0f;
    // d - r <= nah: nicht gezeichnet.
    CHECK(!node_draw_state(t, {2.0f, r, kFades}, 255.0f).visible);
    CHECK(!node_draw_state(t, {std::nanf(""), r, kFades}, 255.0f).visible);
    CHECK(node_draw_state(t, {2.0f, r, kNoFade}, 255.0f).visible);  // mit kNodeFlagNoFade immer
    // r - d >= -6: Ausblendung, Alpha = ((r - d) + nah) · -0.2 · 255, abgeschnitten.
    const NodeDrawState half = node_draw_state(t, {4.5f, r, kFades}, 255.0f);
    CHECK(half.visible);
    CHECK(half.always_alpha);
    CHECK_EQ(half.fade_alpha, 127);
    const NodeDrawState edge = node_draw_state(t, {7.0f, r, kFades}, 255.0f);
    CHECK(edge.always_alpha);
    CHECK_EQ(edge.fade_alpha, 255);
    CHECK_EQ(node_draw_state(t, {4.5f, r, kFades}, 128.0f).fade_alpha, 64);
    CHECK(!node_draw_state(t, {7.1f, r, kFades}, 255.0f).always_alpha);

    // Zeichnen: ganz nah nichts, im Bereich alles sortiert mit dem Alpha der Ausblendung.
    const assets::PdoModel m = cube_model();
    const std::vector<mat4> pose = rest_pose(m);
    RecordingSceneSink hidden;
    const MeshDrawStats sh = draw_mesh(hidden, m.levels[0], {pose, face_textures}, params_looking_from({1.5f, 0, 0}));
    CHECK_EQ(sh.nodes_hidden, 1u);
    CHECK(hidden.polygons.empty());
    RecordingSceneSink faded;
    const MeshDrawStats sf = draw_mesh(faded, m.levels[0], {pose, face_textures}, params_looking_from({4.5f, 0, 0}));
    CHECK_EQ(sf.nodes_faded, 1u);
    REQUIRE(!faded.polygons.empty());
    for (const auto& poly : faded.polygons) {
        CHECK(poly.kind == PolyKind::AlphaNoFog);
        for (const PolyVertex& v : poly.vertices) CHECK_EQ(argb_a(v.colour), 127);
    }
}

TEST("render: a translucent mesh goes sorted with its opacity, also on top of the fade near the camera") {
    const assets::PdoModel m = cube_model();
    const std::vector<mat4> pose = rest_pose(m);
    for (const auto& [distance, alpha] : {std::pair{30.0f, 43}, std::pair{4.5f, 21}}) {  // 255 and 127 times 0.17
        MeshDrawParams p = params_looking_from({distance, 0, 0});
        p.opacity = 0.17f;
        RecordingSceneSink sink;
        draw_mesh(sink, m.levels[0], {pose, face_textures}, p);
        REQUIRE(!sink.polygons.empty());
        for (const auto& poly : sink.polygons) {
            CHECK(poly.kind == PolyKind::AlphaNoFog);
            for (const PolyVertex& v : poly.vertices) CHECK_EQ(argb_a(v.colour), alpha);
        }
    }
}

TEST("render: mesh Alpha-Textur sortiert, Clip-Maske durchgereicht") {
    const assets::PdoModel m = cube_model(assets::kTriDoubleSided);
    MeshDrawParams p = params_looking_from({30, -40, 25});
    p.clip_mask = 0x5;
    p.texture_alpha = [](TextureId id) { return id == 12; };
    RecordingSceneSink sink;
    draw_mesh(sink, m.levels[0], {rest_pose(m), face_textures}, p);
    REQUIRE(sink.polygons.size() == 12);
    for (const auto& poly : sink.polygons) {
        CHECK_EQ(poly.clip_mask, 0x5u);
        CHECK(poly.kind == (poly.texture == 12 ? PolyKind::AlphaNoFog : PolyKind::WorldNoFog));
    }
    // Material ohne Eintrag: keine Textur.
    RecordingSceneSink none;
    draw_mesh(none, m.levels[0], {rest_pose(m), std::span<const TextureId>(face_textures, 2)}, p);
    REQUIRE(none.polygons.size() == 12);
    CHECK_EQ(none.polygons[0].texture, 10u);
    CHECK_EQ(none.polygons[11].texture, kNoTexture);
}

TEST("render: mesh Farbe der ersten Fläche ohne Clip-Ebenen") {
    // Zwei Dreiecke mit gemeinsamer Ecke 0 und verschiedenen Normalen, beide sichtbar, gleiche Textur.
    NodeSpec s;
    s.name = "Pair";
    s.parent = 0;
    s.verts = {{{0, 0, 0}}, {{1, 0, 0}}, {{0, 1, 0}}, {{0, 0, 1}}};
    s.tris = {{0, normalize(vec3{0, 0, 1}), assets::kTriDoubleSided, 0, 1, 2},
              {0, normalize(vec3{1, 1, 0.2f}), assets::kTriDoubleSided, 0, 3, 1}};
    const assets::PdoModel m = parse(build_pdo({{root_node(), s}}));
    MeshDrawParams p = params_looking_from({20, 15, 25});
    p.clip_mask = 0;
    RecordingSceneSink cached;
    draw_mesh(cached, m.levels[0], {rest_pose(m), face_textures}, p);
    REQUIRE(cached.polygons.size() == 2);
    const Argb first = cached.polygons[0].vertices[0].colour;
    const Argb second = cached.polygons[1].vertices[1].colour;  // Ecke 3, nur im zweiten Dreieck
    CHECK(first != second);
    // ORIGINAL: Ecke 0 behält im zweiten Dreieck die Farbe des ersten (render_tri_batch_1000bec0).
    CHECK_EQ(cached.polygons[1].vertices[0].colour, first);
    CHECK_EQ(cached.polygons[1].vertices[2].colour, first);  // Ecke 1 ebenso
    // Mit Clip-Ebenen hat jede Fläche ihre Farbe.
    p.clip_mask = kAllClipPlanes;
    RecordingSceneSink clipped;
    draw_mesh(clipped, m.levels[0], {rest_pose(m), face_textures}, p);
    REQUIRE(clipped.polygons.size() == 2);
    for (const PolyVertex& v : clipped.polygons[1].vertices) CHECK_EQ(v.colour, second);
}
