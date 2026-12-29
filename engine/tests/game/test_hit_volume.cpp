// Körper der Einheiten für die Sichtlinie (game/units/hit_volume, Paket w10-gefecht-original): Strecke gegen Dreiecke
// wie fn_4a6340 über fn_548fb0, Lage des Modells wie yaw_sincos_set_420980, Rumpfzylinder als Ersatz ohne Modell.
#include "test.h"

#include "assets/anim_keys.h"
#include "assets/pdo.h"
#include "core/files.h"
#include "game/units/hit_volume.h"
#include "game/units/unit_anim_table.h"
#include "gfx/model_library.h"

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

using namespace restta;
using namespace restta::game::units;

namespace {

// Wand in der Ebene x = 0 von y = -1 bis 1 und z = 0 bis 2 (zwei Dreiecke).
assets::PdoModel wall_model() {
    assets::PdoModel m;
    m.node_count = 1;
    assets::PdoLevel level;
    level.node_count = 1;
    assets::PdoNode node;
    node.vertices.resize(4);
    node.vertices[0].pos = {0, -1, 0};
    node.vertices[1].pos = {0, 1, 0};
    node.vertices[2].pos = {0, 1, 2};
    node.vertices[3].pos = {0, -1, 2};
    assets::PdoTriangle a;
    a.v = {0, 1, 2};
    assets::PdoTriangle b;
    b.v = {0, 2, 3};
    node.triangles = {a, b};
    level.nodes.push_back(std::move(node));
    m.levels.push_back(std::move(level));
    return m;
}

// Anteil der Breite, an dem waagerechte Strahlen in Höhe z das Modell treffen, gemittelt über acht Richtungen: halbe
// wirksame Breite in m.
float half_width(const HitMesh& mesh, float z) {
    constexpr float kStep = 0.02f;
    constexpr int kSteps = 150;  // 3 m nach jeder Seite
    int hits = 0;
    for (int dir = 0; dir < 8; ++dir) {
        const float a = static_cast<float>(dir) * std::numbers::pi_v<float> / 8.0f;
        const vec3 along{std::cos(a), std::sin(a), 0.0f};
        const vec3 side{-along.y, along.x, 0.0f};
        for (int i = -kSteps; i <= kSteps; ++i) {
            const vec3 mid = side * (static_cast<float>(i) * kStep) + vec3{0.0f, 0.0f, z};
            hits += segment_mesh(mesh, mid - along * 10.0f, mid + along * 10.0f).has_value();
        }
    }
    return static_cast<float>(hits) * kStep / 8.0f * 0.5f;
}

}  // namespace

TEST("game: Sicht Strecke gegen die Dreiecke eines Modells") {
    const HitMesh mesh = build_hit_mesh(wall_model(), assets::KeyPools{});
    REQUIRE(mesh.triangles.size() == 2u);
    CHECK_NEAR(mesh.lo.y, -1.0f, 0.0f);
    CHECK_NEAR(mesh.hi.z, 2.0f, 0.0f);
    const auto hit = segment_mesh(mesh, {-3, 0.2f, 1}, {1, 0.2f, 1});
    REQUIRE(hit.has_value());
    CHECK_NEAR(*hit, 0.75f, 1e-5f);
    // Von der Rückseite ebenso (die Sichtprobe kennt keine Seite).
    CHECK(segment_mesh(mesh, {1, 0, 1}, {-3, 0, 1}).has_value());
    // Daneben, darüber, davor endend und parallel zur Fläche: kein Treffer.
    CHECK(!segment_mesh(mesh, {-3, 1.1f, 1}, {1, 1.1f, 1}).has_value());
    CHECK(!segment_mesh(mesh, {-3, 0, 2.1f}, {1, 0, 2.1f}).has_value());
    CHECK(!segment_mesh(mesh, {-3, 0, 1}, {-1, 0, 1}).has_value());
    CHECK(!segment_mesh(mesh, {-1, -3, 1}, {-1, 3, 1}).has_value());
    CHECK(!segment_mesh(HitMesh{}, {-3, 0, 1}, {1, 0, 1}).has_value());
}

TEST("game: Sicht Lage des Modells wie yaw_sincos_set_420980") {
    // Drehung des Modells um z mit yaw + pi/2: bei yaw = 0 zeigt die Modellachse x nach Welt +y.
    const vec3 a = world_to_unit_model({10, 21, 3}, {10, 20, 1}, 0.0f);
    CHECK_NEAR(a.x, 1.0f, 1e-5f);
    CHECK_NEAR(a.y, 0.0f, 1e-5f);
    CHECK_NEAR(a.z, 2.0f, 1e-5f);
    const vec3 b = world_to_unit_model({-1, 0, 0}, {0, 0, 0}, std::numbers::pi_v<float> * 0.5f);
    CHECK_NEAR(b.x, 1.0f, 1e-5f);
    CHECK_NEAR(b.y, 0.0f, 1e-5f);
}

TEST("game: Sicht Rumpfzylinder als Ersatz ohne Modell") {
    const auto t = segment_cylinder({-4, 0, 1}, {4, 0, 1}, {{0, 0, 0}, 1.0f, 0.0f, 2.0f});
    REQUIRE(t.has_value());
    CHECK_NEAR(*t, 0.375f, 1e-5f);
    CHECK(!segment_cylinder({-4, 1.1f, 1}, {4, 1.1f, 1}, {{0, 0, 0}, 1.0f, 0.0f, 2.0f}).has_value());
    CHECK(!segment_cylinder({-4, 0, 2.5f}, {4, 0, 2.5f}, {{0, 0, 0}, 1.0f, 0.0f, 2.0f}).has_value());
    // Senkrechte Strecke durch den Deckel.
    CHECK(segment_cylinder({0, 0, 5}, {0, 0, 1}, {{0, 0, 0}, 1.0f, 0.0f, 2.0f}).has_value());
}

TEST("game: Sicht Rumpf der Modelle") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    gfx::ModelLibrary models(fs, [](std::string_view) { return gfx::kNoTexture; });
    // Maßstab wie UnitDrawer::model_scale: SIZE des Typs (Infanterie "tcap" und Anzug "tcom1" 1,1, Krieger 1,4).
    struct Case {
        const char* path;
        float scale;
    };
    const Case cases[] = {{"export/pows/tcapmamanims.pdo", 1.1f},
                          {"export/pows/tcapfemanims.pdo", 1.1f},
                          {"export/pows/tcom1manims.pdo", 1.1f},
                          {"export/pows/cwarm.pdo", 1.4f}};
    float width[4] = {};
    for (int i = 0; i < 4; ++i) {
        const Result<gfx::ModelId> id = models.load(cases[i].path, cases[i].scale);
        REQUIRE(id.ok());
        const HitMesh mesh = build_hit_mesh(models.get(id.value())->model, models.key_pools());
        REQUIRE(!mesh.triangles.empty());
        // Höhe der Sichtlinie: Mündung 1,2 m, Zielpunkt 1 m.
        width[i] = (half_width(mesh, 1.0f) + half_width(mesh, 1.2f)) * 0.5f;
        std::printf("    %s: %zu Dreiecke, halbe Breite in 1 bis 1,2 m %.2f, Quader z %.2f bis %.2f\n", cases[i].path,
                    mesh.triangles.size(), static_cast<double>(width[i]), static_cast<double>(mesh.lo.z),
                    static_cast<double>(mesh.hi.z));
    }
    // Ein Infanterist versperrt weit weniger als sein Hüllkreis (SIZE 1,1); darauf beruht der Ersatz ohne Modell.
    for (const int i : {0, 1}) {
        CHECK(width[i] > 0.15f);
        CHECK(width[i] < 0.45f);
    }
    CHECK(width[2] < 0.7f);                    // Befehlsanzug, breiter
    CHECK_NEAR(width[3] / 1.4f, 0.75f, 0.1f);  // Krieger: halbe Breite je SIZE, Ersatz in game/weapons.cpp

    // ModelBodies findet nur, was schon geladen ist, und liefert die Länge der Animationen (1/4800 s).
    ModelBodies bodies(models, [](const Unit& u) { return u.model; }, [](const Unit&) { return uint64_t{0}; });
    Unit u;
    u.model = "export/pows/tcapmamanims.pdo";
    CHECK(bodies.mesh(u) != nullptr);
    CHECK_EQ(bodies.cached(), 1u);
    const HitMesh* mesh = bodies.mesh(u);
    CHECK(bodies.reach(u) >= std::max(mesh->hi.x, -mesh->lo.x));
    CHECK(bodies.reach(u) >= std::max(mesh->hi.y, -mesh->lo.y));
    const auto hit = bodies.clip_seconds(u, "H1_bodyhitF");
    REQUIRE(hit.has_value());
    CHECK_NEAR(*hit, 5280.0f / 4800.0f, 1e-4f);  // wie kBodyHitSeconds in game/weapon_table.h
    const auto fall = bodies.clip_seconds(u, "h1_knockedoverf");
    REQUIRE(fall.has_value());
    CHECK_NEAR(*fall, 10880.0f / 4800.0f, 1e-4f);
    CHECK(!bodies.clip_seconds(u, "gibt es nicht").has_value());
    u.model = "export/pows/cworkm.pdo";  // nicht geladen
    CHECK(bodies.mesh(u) == nullptr);
    CHECK_EQ(bodies.reach(u), body_cylinder(u).radius);
    u.model.clear();
    CHECK(bodies.mesh(u) == nullptr);
}

TEST("game: the hit volume of the tanker keeps the full SIZE while the picture has a fifth of it") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    constexpr const char* kPath = "export/pows/tanker.pdo";
    gfx::ModelLibrary drawn(fs, [](std::string_view) { return gfx::kNoTexture; });
    gfx::ModelLibrary full(fs, [](std::string_view) { return gfx::kNoTexture; });
    REQUIRE(drawn.load(kPath, 10.0f * bug_anim_table(151)->model_scale).ok());
    const Result<gfx::ModelId> id = full.load(kPath, 10.0f);
    REQUIRE(id.ok());
    const HitMesh want = build_hit_mesh(full.get(id.value())->model, full.key_pools());
    ModelBodies bodies(drawn, [](const Unit& u) { return u.model; }, [](const Unit&) { return uint64_t{0}; });
    Unit u;
    u.kind = UnitKind::Bug;
    u.type = 25;
    u.model = kPath;
    const HitMesh* mesh = bodies.mesh(u);
    REQUIRE(mesh != nullptr);
    CHECK_NEAR(mesh->hi.z, want.hi.z, 1e-3f);
    CHECK_NEAR(mesh->lo.x, want.lo.x, 1e-3f);
}

TEST("game: hit mesh knows the parts of the head by the name of the node") {
    assets::PdoModel model = wall_model();
    for (const auto& [name, head] :
         {std::pair{"Head_04", true}, std::pair{"L_forehead", true}, std::pair{"Torso", false}}) {
        model.levels.front().nodes.front().name = name;
        const auto hit = segment_mesh_part(build_hit_mesh(model, assets::KeyPools{}), {-3, 0.2f, 1}, {1, 0.2f, 1});
        REQUIRE(hit.has_value());
        CHECK_EQ(hit->head, head);
    }
}
