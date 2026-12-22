// Tests der Welt-Fassade world::World (world/world.h, Paket w5-welt): erfundene Karte (zwei Modelle, drei Instanzen,
// ein Himmel) über render::RecordingSceneSink, dazu alle 25 Karten der Installation (RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "world/map_objects.h"
#include "world/model_tree.h"
#include "world/sphere_tree.h"
#include "world/world.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <deque>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr int kW = 640;
constexpr int kH = 480;
constexpr float kGrid = 1.0f;  // Höhe des erfundenen Gitters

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
ModelPart make_part(const std::vector<vec3>& pos, const std::vector<Tri>& tris) {
    ModelPart p;
    p.loaded = true;
    for (size_t i = 0; i < pos.size(); ++i) {
        ModelVertex v;
        v.pos = pos[i];
        v.uv = {0.125f * static_cast<float>(i), 0.25f};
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
        p.nodes.push_back(n);
        open.push_back(n.self);
    }
    p.bounds = sphere_around(pos);
    return p;
}

Instance make_instance(const std::string& name, uint32_t model, const Model& m, vec3 at, float yaw, uint32_t colour) {
    Instance inst;
    inst.name = name;
    inst.class_name = m.class_name;
    inst.model = model;
    inst.to_world = mat4::translate(at) * mat4::rotate_z(yaw);
    inst.to_local = inverse(inst.to_world);
    inst.scale = max_axis_length(inst.to_world);
    for (const ModelPart& p : m.parts) {
        std::vector<uint32_t> c;
        c.reserve(p.vertices.size());
        for (size_t i = 0; i < p.vertices.size(); ++i) c.push_back(colour + static_cast<uint32_t>(i));
        inst.colours.push_back(c);
    }
    return inst;
}

// Gitter 2 x 2 Zellen (40 x 40 m), überall kGrid hoch.
TerrainFile flat_terrain() {
    TerrainFile t;
    t.level = 2;
    t.cells_x = 2;
    t.cells_y = 2;
    t.heights.assign(static_cast<size_t>(t.points_x()) * t.points_y(), kGrid);
    t.surface.assign(4, 0u);
    return t;
}

// Erfundene Karte: Brücke "Bridge" (Klassenwert 0xfb, mit Strahlbit 0x40) zweimal, Himmel "Sky" einmal.
// Brücke: Fahrbahn 4 x 4 m in z = 5 nach oben, darunter (z = 4) eine einseitige Fläche nach unten und eine
// beidseitige (Bit 31) nach unten ohne Textur. Instanz 0 bei (10, 10, 0), Instanz 1 bei (30, 30, -10) (Fahrbahn unter
// dem Gitter), Instanz 2 der Himmel bei (20, 20, 0).
MapFile test_map() {
    MapFile m;
    m.map = "testmap";
    m.terrain = flat_terrain();
    m.materials.resize(3);
    m.materials[0].texture_count = 1;
    m.materials[0].texture = "tsource/deck.ppm";
    m.materials[1].texture_count = 1;
    m.materials[1].texture = "tsource/sky.ppm";
    m.materials[2].texture_count = 0;

    Model bridge;
    bridge.name = "Bridge01";
    bridge.class_name = "Bridge";
    bridge.parts.push_back(
        make_part({{-2, -2, 5}, {2, -2, 5}, {2, 2, 5}, {-2, 2, 5}, {-2, -2, 4}, {2, -2, 4}, {2, 2, 4}, {-2, 2, 4}},
                  {{{0, 1, 2}, 1, 0}, {{0, 2, 3}, 1, 0}, {{4, 6, 5}, 1, 0}, {{4, 7, 6}, 0x80000001u, 2}}));
    bridge.bounds = bridge.parts[0].bounds;
    Model sky;
    sky.name = "Sky01";
    sky.class_name = "Sky";
    sky.parts.push_back(make_part({{0, 0, 30}, {50, 0, 10}, {0, 50, 10}, {-50, 0, 10}, {0, -50, 10}},
                                  {{{0, 1, 2}, 1, 1}, {{0, 2, 3}, 1, 1}, {{0, 3, 4}, 1, 1}, {{0, 4, 1}, 1, 1}}));
    sky.bounds = sky.parts[0].bounds;
    m.models = {bridge, sky};
    m.instances.push_back(make_instance("BridgeA", 0, bridge, {10, 10, 0}, 0.0f, 0xff100000u));
    m.instances.push_back(make_instance("BridgeB", 0, bridge, {30, 30, -10}, 0.0f, 0xff200000u));
    m.instances.push_back(make_instance("SkyA", 1, sky, {20, 20, 0}, 0.0f, 0xff300000u));
    return m;
}

struct Lookup {
    std::vector<std::string> asked;
    TextureLookup fn() {
        return [this](std::string_view p) {
            asked.emplace_back(p);
            return static_cast<render::TextureId>(asked.size());
        };
    }
};

bool all_polygons(const render::RecordingSceneSink& s) {
    for (const auto c : s.calls)
        if (c != render::RecordingSceneSink::Call::Polygon) return false;
    return true;
}

// Polygone mit mindestens einer Ecke innerhalb aller Clip-Ebenen der Ansicht (im Sichtraum).
int visible_polygons(const render::RecordingSceneSink& s, const CameraView& view) {
    const render::ViewDerived d = render::derive_view(view.view);
    int n = 0;
    for (const auto& p : s.polygons) {
        bool any = false;
        for (const auto& v : p.vertices) {
            bool in = true;
            for (const auto& pl : d.clip_planes()) in = in && render::plane_distance(pl, v.pos) >= 0.0f;
            any = any || in;
        }
        if (any) ++n;
    }
    return n;
}

const char* const kMaps[] = {"c1m1a", "c1m1b", "c1m1c", "c1m1d", "c1m2", "c1m3", "c1m4",   "c1m5", "c1m6",
                             "c1m7",  "c2m1",  "c2m2",  "c2m3",  "c2m4", "c2m5", "c2m6",   "c2m7", "c3m1",
                             "c3m2",  "c3m3",  "c3m4",  "c3m5",  "c3m6", "c3m7", "endgame"};

}  // namespace

TEST("world: World lädt erfundene Karte, Himmel eingepasst, Texturen je Material einmal") {
    World w;
    CHECK(!w.loaded());
    CHECK(!w.ground_height(10, 10).has_value());
    Lookup tex;
    Diagnostics diag;
    REQUIRE(w.load(test_map(), tex.fn(), &diag));
    CHECK(w.loaded());
    CHECK_EQ(w.map().instances.size(), size_t{3});
    CHECK_EQ(w.instance_tree().leaf_count(), size_t{2});  // ohne Himmel
    CHECK_EQ(w.heightfield().points_x(), 9u);
    CHECK(diag.empty());
    REQUIRE(tex.asked.size() == 2);
    CHECK_EQ(tex.asked[0], std::string("Export/Terrain/testmap/tsource/deck.ppm"));
    CHECK_EQ(tex.asked[1], std::string("Export/Terrain/testmap/tsource/sky.ppm"));
    // Himmel eingepasst: weitester Punkt 499 m von (0, 0, kleinstes z), Pol mit UV 1/128.
    const ModelPart& sky = w.map().models[1].parts[0];
    float far = 0.0f;
    for (const ModelVertex& v : sky.vertices) far = std::fmax(far, distance(v.pos, {0, 0, 10}));
    CHECK_NEAR(far, 499.0, 1e-2);
    CHECK_EQ(sky.vertices[0].uv.x, kSkyPoleUv);
    // Ohne Karte und mit leerer Karte: Fehler.
    MapFile empty = test_map();
    empty.instances.resize(0);
    World w2;
    CHECK(!w2.load(std::move(empty), tex.fn()).ok());
    CHECK(!w2.loaded());
    w.unload();
    CHECK(!w.loaded());
    CHECK_EQ(w.map().instances.size(), size_t{0});
}

TEST("world: World objects_centre ohne Himmel") {
    World w;
    Lookup tex;
    REQUIRE(w.load(test_map(), tex.fn()));
    const MapFile& m = w.map();
    const Sphere a = instance_sphere(m.models[0], m.instances[0]);
    const Sphere b = instance_sphere(m.models[0], m.instances[1]);
    const vec3 c = w.objects_centre();
    CHECK_NEAR(c.x, (a.center.x + b.center.x) * 0.5f, 1e-4);
    CHECK_NEAR(c.y, (a.center.y + b.center.y) * 0.5f, 1e-4);
    CHECK_NEAR(c.z, (a.center.z + b.center.z) * 0.5f, 1e-4);
    CHECK_NEAR(c.z, (4.5 - 5.5) * 0.5, 1e-4);  // Kugelmitten z = 4,5 und -5,5; der Himmel (z = 20) zählt nicht
    // Nur Brücke A und der Himmel: die Mitte ist die von Brücke A.
    MapFile one = test_map();
    one.instances.erase(one.instances.begin() + 1);
    World w1;
    REQUIRE(w1.load(std::move(one), tex.fn()));
    CHECK_NEAR(w1.objects_centre().x, a.center.x, 1e-4);
    CHECK_NEAR(w1.objects_centre().y, a.center.y, 1e-4);
}

TEST("world: World nearest_object nimmt die nächste kleine Instanz, nie den Himmel") {
    World w;
    Lookup tex;
    REQUIRE(w.load(test_map(), tex.fn()));
    const MapFile& m = w.map();
    const Sphere a = instance_sphere(m.models[0], m.instances[0]);
    const Sphere b = instance_sphere(m.models[0], m.instances[1]);
    const auto near_b = w.nearest_object({28.0f, 28.0f}, 10.0f);
    REQUIRE(near_b.has_value());
    CHECK_NEAR(near_b->x, b.center.x, 1e-4);
    CHECK_NEAR(near_b->y, b.center.y, 1e-4);
    CHECK_NEAR(near_b->z, b.center.z, 1e-4);
    const auto near_a = w.nearest_object({0.0f, 0.0f}, 10.0f);
    REQUIRE(near_a.has_value());
    CHECK_NEAR(near_a->x, a.center.x, 1e-4);
    // Gleicher Abstand zu beiden Brücken: die erste in Dateireihenfolge. Der Himmel (Mitte bei 20, 20) zählt nie.
    const auto tie = w.nearest_object({20.0f, 20.0f}, 1000.0f);
    REQUIRE(tie.has_value());
    CHECK_NEAR(tie->x, a.center.x, 1e-4);
    CHECK(!w.nearest_object({20.0f, 20.0f}, a.radius * 0.5f).has_value());
    const World empty;
    CHECK(!empty.nearest_object({0.0f, 0.0f}, 1000.0f).has_value());
}

TEST("world: World ground_height über der Brücke höher als das Gitter, daneben gleich") {
    World w;
    Lookup tex;
    REQUIRE(w.load(test_map(), tex.fn()));
    const auto on = w.ground_height(10.5f, 9.0f);
    REQUIRE(on.has_value());
    CHECK_NEAR(*on, 5.0, 1e-4);
    CHECK(*on > kGrid + 1.0f);
    const auto beside = w.ground_height(3.0f, 37.0f);
    REQUIRE(beside.has_value());
    CHECK_EQ(*beside, kGrid);
    // Brücke B liegt unter dem Gitter: das Gitter gewinnt.
    CHECK_EQ(w.ground_height(30.0f, 30.0f).value_or(-1.0f), kGrid);
    // Außerhalb der Karte leer.
    CHECK(!w.ground_height(-1.0f, 10.0f).has_value());
    CHECK(!w.ground_height(10.0f, 41.0f).has_value());
    // Ohne Strahltests (Flag 0x4) zählt die Brücke nicht.
    w.set_instance_flags(0, kInstanceNoRayTest, 0);
    CHECK_EQ(w.instance_flags(0), kInstanceNoRayTest);
    CHECK_EQ(w.ground_height(10.5f, 9.0f).value_or(-1.0f), kGrid);
    w.set_instance_flags(0, 0, kInstanceNoRayTest);
    CHECK_EQ(w.instance_flags(0), 0u);
    CHECK_NEAR(w.ground_height(10.5f, 9.0f).value_or(-1.0f), 5.0, 1e-4);
    CHECK_EQ(w.instance_flags(99), 0u);
    w.set_instance_flags(99, 1, 0);  // außerhalb: ohne Wirkung
}

TEST("world: World raycast liefert den näheren Treffer von Terrain und Objekt") {
    World w;
    Lookup tex;
    REQUIRE(w.load(test_map(), tex.fn()));
    // Über Brücke A: Fahrbahn (z = 5, t = 15) vor dem Gitter (z = 1, t = 19).
    const auto a = w.raycast(Ray{{10, 10, 20}, {0, 0, -1}}, 100.0f);
    REQUIRE(a.has_value());
    CHECK_EQ(a->instance, 0);
    CHECK_NEAR(a->t, 15.0, 1e-3);
    CHECK_NEAR(a->point.z, 5.0, 1e-3);
    CHECK_NEAR(a->normal.z, 1.0, 1e-4);
    // Richtung nicht normiert: t in Einheiten der Richtung.
    const auto a2 = w.raycast(Ray{{10, 10, 20}, {0, 0, -2}}, 100.0f);
    REQUIRE(a2.has_value());
    CHECK_EQ(a2->instance, 0);
    CHECK_NEAR(a2->t, 7.5, 1e-3);
    // Über Brücke B: Gitter (t = 19) vor der Fahrbahn unter dem Gitter (z = -5, t = 25).
    const auto b = w.raycast(Ray{{30, 30, 20}, {0, 0, -1}}, 100.0f);
    REQUIRE(b.has_value());
    CHECK_EQ(b->instance, -1);
    CHECK_NEAR(b->t, 19.0, 1e-3);
    CHECK_NEAR(b->normal.z, 1.0, 1e-4);
    // Zu kurz für beides.
    CHECK(!w.raycast(Ray{{10, 10, 20}, {0, 0, -1}}, 10.0f).has_value());
    // Klassenmaske ohne die Brücke und Flag 0x4: nur Terrain.
    const auto m0 = w.raycast(Ray{{10, 10, 20}, {0, 0, -1}}, 100.0f, 0x1000u);
    REQUIRE(m0.has_value());
    CHECK_EQ(m0->instance, -1);
    w.set_instance_flags(0, kInstanceNoRayTest, 0);
    const auto f = w.raycast(Ray{{10, 10, 20}, {0, 0, -1}}, 100.0f);
    REQUIRE(f.has_value());
    CHECK_EQ(f->instance, -1);
    CHECK_NEAR(f->t, 19.0, 1e-3);
}

TEST("world: World raycast Normale über die Kehrmatrix (ORIGINAL triangle_hit_normal_5491a0)") {
    // Senkrechte Wand mit Normale +x im Modell, Instanz um 90 Grad um z gedreht: die wahre Normale ist +y. Das Original
    // rechnet die Normale mit der Kehrmatrix (Instanz +0x6c) und erhält -y.
    MapFile m;
    m.map = "wall";
    m.terrain = flat_terrain();
    Model wall;
    wall.name = "Wall01";
    wall.class_name = "Building";  // Klassenwert 0xf7 mit Strahlbit 0x40
    wall.parts.push_back(make_part({{0, -2, 0}, {0, 2, 0}, {0, 0, 4}}, {{{0, 1, 2}, 1, -1}}));
    wall.bounds = wall.parts[0].bounds;
    m.models = {wall};
    m.instances.push_back(make_instance("WallA", 0, wall, {20, 20, 0}, kPi * 0.5f, 0xff000000u));
    World w;
    REQUIRE(w.load(std::move(m), TextureLookup{}));
    const auto h = w.raycast(Ray{{20, 30, 2}, {0, -1, 0}}, 50.0f);
    REQUIRE(h.has_value());
    CHECK_EQ(h->instance, 0);
    CHECK_NEAR(h->point.y, 20.0, 1e-3);
    CHECK_NEAR(h->normal.x, 0.0, 1e-4);
    CHECK_NEAR(h->normal.y, -1.0, 1e-4);
    CHECK_NEAR(h->normal.z, 0.0, 1e-4);
}

TEST("world: World draw zeichnet nur sichtbare, nicht versteckte Instanzen, ohne set_view und flush") {
    World w;
    Lookup tex;
    REQUIRE(w.load(test_map(), tex.fn()));
    const MapFile& m = w.map();

    // Ansicht A über Brücke A; Brücke B liegt außerhalb der Pyramide.
    const CameraView va = look_at_view({10, 2, 20}, {10, 10, 5}, kW, kH);
    uint32_t mask_b = va.frustum.full_mask();
    REQUIRE(!va.frustum.test_sphere(instance_sphere(m.models[0], m.instances[1]), mask_b));
    render::RecordingSceneSink sa;
    WorldDrawStats st;
    w.draw(sa, va, &st);
    CHECK(all_polygons(sa));
    CHECK(sa.views.empty());
    CHECK_EQ(sa.flushes, 0);
    CHECK_EQ(sa.alpha_flushes, 0);
    CHECK_EQ(st.instances_drawn, 1u);
    CHECK_EQ(st.instances_culled, 1u);
    CHECK(st.sky);
    CHECK_EQ(st.polygons, 3u + 4u);  // Fahrbahn 2, beidseitige Fläche 1 (einseitige unten ist Rückseite), Himmel 4
    REQUIRE(sa.polygons.size() == 7);
    const mat4 mv = va.world_to_view * m.instances[0].to_world;
    const ModelPart& part = m.models[0].parts[0];
    for (size_t k = 0; k < 3; ++k) {
        const auto& p = sa.polygons[k];
        CHECK(p.kind == render::PolyKind::World);
        for (size_t i = 0; i < 3; ++i) {
            const uint32_t idx = p.vertices[i].colour - 0xff100000u;  // Farben der Instanz A: Basis + Eckpunkt
            REQUIRE(idx < part.vertices.size());
            const vec3 want = transform_point(mv, part.vertices[idx].pos);
            CHECK_NEAR(p.vertices[i].pos.x, want.x, 1e-3);
            CHECK_NEAR(p.vertices[i].pos.y, want.y, 1e-3);
            CHECK_NEAR(p.vertices[i].pos.z, want.z, 1e-3);
        }
        CHECK_EQ(p.clip_mask & ~va.frustum.full_mask(), 0u);
    }
    CHECK_EQ(sa.polygons[0].texture, 1u);                  // deck.ppm
    CHECK_EQ(sa.polygons[2].texture, render::kNoTexture);  // Material ohne Verweis
    for (size_t k = 3; k < 7; ++k) {
        CHECK(sa.polygons[k].kind == render::PolyKind::WorldNoFog);
        CHECK_EQ(sa.polygons[k].texture, 2u);  // sky.ppm
        CHECK_EQ(sa.polygons[k].vertices[0].colour, 0xffffffffu);
    }

    // Ansicht B sieht beide Brücken.
    const CameraView vb = look_at_view({20, -30, 40}, {20, 20, 0}, kW, kH);
    render::RecordingSceneSink sb;
    w.draw(sb, vb, &st);
    CHECK_EQ(st.instances_drawn, 2u);
    CHECK_EQ(st.instances_culled, 0u);
    // Versteckt (kInstanceHidden) und nicht gezeichnet (0x4 wie die Skripte, 0x8): Brücke B fehlt.
    for (const uint32_t flag : {kInstanceHidden, kInstanceNoRayTest, 0x8u}) {
        w.set_instance_flags(1, flag, 0);
        render::RecordingSceneSink sh;
        w.draw(sh, vb, &st);
        CHECK_EQ(st.instances_drawn, 1u);
        for (const auto& p : sh.polygons)
            if (p.kind == render::PolyKind::World) CHECK((p.vertices[0].colour & 0xfff00000u) == 0xff100000u);
        w.set_instance_flags(1, 0, flag);
    }
    // Ungeladen: nichts.
    const World empty;
    render::RecordingSceneSink se;
    empty.draw(se, vb, &st);
    CHECK(se.calls.empty());
    CHECK_EQ(st.polygons, 0u);
}

TEST("world: World lädt alle 25 Karten, c1m1a zeichnet über objects_centre") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(test::data_dir());
    int with_sky = 0, without_sky = 0;
    for (const char* name : kMaps) {
        World w;
        Lookup tex;
        Diagnostics diag;
        const Status st = w.load(fs, name, tex.fn(), &diag);
        CHECK(st.ok());
        if (!st) {
            std::printf("             %s: %s\n", name, st.error().c_str());
            continue;
        }
        CHECK(diag.empty());
        const bool sky = w.instance_tree().leaf_count() < w.map().instances.size();
        if (sky)
            ++with_sky;
        else
            ++without_sky;
        std::printf("             %-8s %3zu Modelle, %4zu Instanzen, Himmel %s, %3zu Objekttexturen\n", name,
                    w.map().models.size(), w.map().instances.size(), sky ? "ja  " : "nein", tex.asked.size());
        CHECK(!tex.asked.empty());
        if (std::string(name) != "c1m1a") continue;
        // Ansicht wie die Startpose (Entscheidung 13.9): Ziel über objects_centre auf Bodenhöhe, 32,5 m schräg von
        // oben. In c1m1a (Halle mit Wänden ringsum) liegt die Mitte auf freiem Boden: draw liefert Polygone der großen
        // Hallenteile, die im Bild aber ganz außerhalb liegen (Befund zu 13.9 im Bericht).
        const vec3 c = w.objects_centre();
        const auto ground = w.ground_height(c.x, c.y);
        REQUIRE(ground.has_value());
        const vec3 target{c.x, c.y, *ground};
        const CameraView view = look_at_view(target + vec3{0, -28.5f, 15.6f}, target, kW, kH);
        render::RecordingSceneSink sink;
        WorldDrawStats ds;
        w.draw(sink, view, &ds);
        std::printf(
            "             c1m1a Startpose: Mitte (%.1f, %.1f, %.1f), %u Instanzen gezeichnet, %u verworfen, "
            "%u Polygone, %d mit Ecke im Bild\n",
            c.x, c.y, *ground, ds.instances_drawn, ds.instances_culled, ds.polygons, visible_polygons(sink, view));
        CHECK(ds.polygons > 0u);
        CHECK(ds.instances_drawn > 0u);
        CHECK(!ds.sky);  // c1m1a hat keinen Himmel
        CHECK(all_polygons(sink));
        // Ansicht wie die Vorgabe von restta_mapshot: 160 m, Nicken 0,45, Richtung -2,2 rad gegen +x.
        const float hd = 160.0f * std::cos(0.45f);
        const CameraView wide = look_at_view(
            target + vec3{hd * std::cos(-2.2f), hd * std::sin(-2.2f), 160.0f * std::sin(0.45f)}, target, kW, kH);
        render::RecordingSceneSink sw;
        w.draw(sw, wide, &ds);
        const int seen = visible_polygons(sw, wide);
        std::printf(
            "             c1m1a weit: %u Instanzen gezeichnet, %u verworfen, %u Polygone, %d mit Ecke im Bild\n",
            ds.instances_drawn, ds.instances_culled, ds.polygons, seen);
        CHECK(ds.instances_drawn > 10u);
        CHECK(seen > 50);
        // Bodenhöhe auf der Brücke von c1m1a liegt über dem Gitter.
        for (uint32_t i = 0; i < w.map().instances.size(); ++i) {
            const Instance& inst = w.map().instances[i];
            if (w.map().models[inst.model].class_name != "Bridge") continue;
            // Höchste nach oben zeigende Fläche von Teil 0: ihr Schwerpunkt liegt auf der Fahrbahn.
            const ModelPart& p = w.map().models[inst.model].parts[0];
            vec3 deck{};
            float top = -1e9f;
            for (const ModelFace& f : p.faces) {
                const vec3 a = affine_point(inst.to_world, p.vertices[f.index[0]].pos);
                const vec3 b = affine_point(inst.to_world, p.vertices[f.index[1]].pos);
                const vec3 c3 = affine_point(inst.to_world, p.vertices[f.index[2]].pos);
                const vec3 mid = (a + b + c3) / 3.0f;
                if (normalize(cross(b - a, c3 - a)).z > 0.9f && mid.z > top) {
                    top = mid.z;
                    deck = mid;
                }
            }
            REQUIRE(top > -1e9f);
            const float grid = w.heightfield().height_at(deck.x, deck.y).value_or(0.0f);
            const float g = w.ground_height(deck.x, deck.y).value_or(0.0f);
            std::printf("             c1m1a Brücke %s: Boden %.2f m, Gitter %.2f m\n", inst.name.c_str(), g, grid);
            CHECK_NEAR(g, deck.z, 0.05);
            CHECK(g > grid + 1.0f);
        }
    }
    CHECK_EQ(with_sky, 19);
    CHECK_EQ(without_sky, 6);
}
