// Tests für game/units/unit_anim_table.h und game/units/unit_draw.h (Pakete w6-einheit, w7-strukturen): Namenslisten
// und Strukturtabellen gegen die Exe, Regeln der Animationswahl, Licht der Karte, Modelle der Installation für alle
// Typen der 25 Einsätze, UnitDrawer über render::RecordingSceneSink mit erfundenen Modellen im Temp-Ordner.
#include "game/units/unit_anim_table.h"
#include "game/units/unit_draw.h"

#include "assets/anim_keys.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/binary.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "exe_image.h"
#include "game/anim/animation.h"
#include "game/units/attr_table.h"
#include "game/units/model_names.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "gfx/model_library.h"
#include "mission/bughole_file.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "test.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/terrain_file.h"
#include "world/units.h"

#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;
namespace anim = restta::game::anim;

namespace {

// ---------------------------------------------------------------- erfundene Modelle

struct PdoWriter {
    std::vector<uint8_t> b;
    size_t here() const { return b.size(); }
    void u32(uint32_t v) {
        const size_t o = b.size();
        b.resize(o + 4);
        store_le32(b.data() + o, v);
    }
    void f32(float v) { u32(std::bit_cast<uint32_t>(v)); }
    void name(std::string_view s, size_t n) {
        const size_t o = b.size();
        b.resize(o + n, 0);
        std::memcpy(b.data() + o, s.data(), std::min(s.size(), n - 1));
    }
    void set(size_t at, uint32_t v) { store_le32(b.data() + at, v); }
};

struct NodeSpec {
    const char* name;
    int parent;             // Index, -1 = Wurzel
    uint32_t kind = 0;      // 2 = Anhängepunkt
    vec3 rest;              // Ruhelage (Verschiebung)
    bool triangle = false;  // ein Dreieck (0,0,0), (1,0,0), (0,1,0), beidseitig
    bool keyed = false;     // Spur: Drehung um z von 0 auf 90 Grad über die Länge
};

constexpr uint32_t kAnimLength = 4800;

// Kopf der PDO-Datei: Name, Zahl der Animationen und Knoten, Hüllkugel Mitte (0, 0, 0.5), Radius 1.5.
void write_pdo_header(PdoWriter& w, const char* model_name, size_t animations, size_t nodes) {
    w.u32(0);
    w.name(model_name, assets::kPdoNameBytes);
    w.u32(static_cast<uint32_t>(animations));
    w.u32(1);
    w.u32(static_cast<uint32_t>(nodes));
    w.f32(1.0f);
    w.u32(1);
    w.u32(0);
    w.u32(0);
    w.f32(1.5f);
    w.f32(0.0f);
    w.f32(0.0f);
    w.f32(0.5f);
}

// Je Name in anims eine Animation der Länge kAnimLength mit ihren Spuren (keyed_anims: siehe build_pdo).
void write_pdo_animations(PdoWriter& w, const std::vector<std::string>& anims, const std::vector<NodeSpec>& specs,
                          const std::vector<bool>& keyed_anims) {
    const uint32_t n = static_cast<uint32_t>(specs.size());
    const std::vector<uint32_t> keys = {assets::pack_key(0, 0), assets::pack_key(0, 1)};
    std::vector<size_t> track_at;
    for (const std::string& a : anims) {
        w.name(a, assets::kPdoAnimationNameBytes);
        w.u32(30);
        w.u32(kAnimLength);
        track_at.push_back(w.here());
        w.u32(0);
    }
    for (size_t i = 0; i < anims.size(); ++i) {
        w.set(track_at[i], static_cast<uint32_t>(w.here()));
        const bool anim_keyed = keyed_anims.empty() || keyed_anims[i];
        std::vector<size_t> key_at(n, 0);
        for (uint32_t j = 0; j < n; ++j) {
            w.u32(specs[j].keyed && anim_keyed ? static_cast<uint32_t>(keys.size()) : 0);
            key_at[j] = w.here();
            w.u32(0);
        }
        for (uint32_t j = 0; j < n; ++j) {
            if (!specs[j].keyed || !anim_keyed) continue;
            w.set(key_at[j], static_cast<uint32_t>(w.here()));
            for (const uint32_t k : keys) w.u32(k);
        }
    }
}

// Die Knotensätze des Abschnitts; Rückgabe: Lage jedes Satzes in der Datei.
std::vector<size_t> write_pdo_nodes(PdoWriter& w, const std::vector<NodeSpec>& specs) {
    const uint32_t n = static_cast<uint32_t>(specs.size());
    w.u32(n);
    w.u32(1);
    w.u32(0);
    const size_t level_at = w.here();
    w.u32(0);
    w.set(level_at, static_cast<uint32_t>(w.here()));
    std::vector<size_t> rec(n);
    for (uint32_t j = 0; j < n; ++j) {
        const NodeSpec& s = specs[j];
        uint32_t children = 0;
        for (const NodeSpec& c : specs)
            if (c.parent == static_cast<int>(j)) ++children;
        rec[j] = w.here();
        w.u32(children);
        w.u32(j);
        w.u32(j);
        w.name(s.name, assets::kPdoNodeNameBytes);
        w.u32(0);                                                   // +0x20
        w.u32(s.parent < 0 ? j : static_cast<uint32_t>(s.parent));  // +0x24
        w.u32(s.kind);                                              // +0x28
        w.u32(s.triangle ? assets::kNodeFlagNoFade : 0);            // +0x2c
        w.u32(0);                                                   // +0x30
        w.u32(s.triangle ? 3 : 0);                                  // +0x34
        w.u32(s.triangle ? 1 : 0);                                  // +0x38
        w.u32(0);                                                   // +0x3c
        w.u32(0);                                                   // +0x40
        w.f32(s.rest.x);                                            // +0x44
        w.f32(s.rest.y);
        w.f32(s.rest.z);
        w.f32(0.0f);  // +0x50 Drehung
        w.f32(0.0f);
        w.f32(0.0f);
        w.f32(1.0f);
        w.f32(1.0f);                           // +0x60
        w.u32(0);                              // +0x64 Eckpunkte
        w.u32(0);                              // +0x68 Dreiecke
        for (int k = 0; k < 4; ++k) w.u32(0);  // +0x6c..+0x78
    }
    return rec;
}

// Eckpunkte und Dreieck der Knoten mit triangle; rec: Lage der Knotensätze.
void write_pdo_triangles(PdoWriter& w, const std::vector<NodeSpec>& specs, const std::vector<size_t>& rec) {
    const uint32_t n = static_cast<uint32_t>(specs.size());
    for (uint32_t j = 0; j < n; ++j) {
        if (!specs[j].triangle) continue;
        w.set(rec[j] + 0x64, static_cast<uint32_t>(w.here()));
        const float verts[3][2] = {{0, 0}, {1, 0}, {0, 1}};
        for (auto& v : verts) {
            w.f32(v[0]);
            w.f32(v[1]);
            w.f32(0.0f);
            w.f32(0.0f);
            w.f32(0.0f);
            w.f32(1.0f);
            w.u32(0x00ffffff);
            w.f32(v[0]);
            w.f32(v[1]);
        }
        w.set(rec[j] + 0x68, static_cast<uint32_t>(w.here()));
        w.u32(0);
        w.f32(0.0f);
        w.f32(0.0f);
        w.f32(1.0f);
        w.u32(assets::kTriDoubleSided);
        w.u32(0);
        w.u32(1);
        w.u32(2);
        w.u32(0);
    }
}

// PDO mit einem Abschnitt: Knoten nach specs, je Name in anims eine Animation der Länge kAnimLength. Hüllkugel Mitte
// (0, 0, 0.5), Radius 1.5.
// keyed_anims: je Animation, ob ihre Spuren Schlüssel haben (leer: alle).
std::vector<uint8_t> build_pdo(const char* model_name, const std::vector<std::string>& anims,
                               const std::vector<NodeSpec>& specs, const std::vector<bool>& keyed_anims = {}) {
    PdoWriter w;
    write_pdo_header(w, model_name, anims.size(), specs.size());
    write_pdo_animations(w, anims, specs, keyed_anims);
    const std::vector<size_t> rec = write_pdo_nodes(w, specs);
    write_pdo_triangles(w, specs, rec);
    w.set(0, static_cast<uint32_t>(w.here()));
    return w.b;
}

vec4 rot_z(float a) {
    return {0, 0, std::sin(a / 2), std::cos(a / 2)};
}

// Pools: Lage 0; Drehung 0 bei Zeit 0, 90 Grad bei kAnimLength.
assets::KeyPools test_pools() {
    assets::KeyPools p;
    p.pos.push_back({vec3{}});
    p.rot.push_back({vec4{0, 0, 0, 1}, 0.0f, 1.0f / kAnimLength});
    p.rot.push_back({rot_z(1.5707963f), static_cast<float>(kAnimLength), 0.0f});
    return p;
}

assets::MaterialNames test_materials() {
    assets::MaterialNames m;
    m.paths.push_back("EXPORT/Pows/tsource\\probe.ppm");
    return m;
}

// Soldat mit Anhängepunkt "p" (Knoten 2, eine Einheit vor dem Körper), Namen aus beiden Klassen.
const std::vector<std::string> kProbeAnims = {"H1_idle_lkaround", "H1_run", "H1_fire1", "H1_death1",
                                              "stationary",       "walk",   "attack1",  "death1"};
const std::vector<NodeSpec> kProbeNodes = {
    {"Scene Root", -1, 0, {}, false, false},
    {"Body", 0, 0, {}, true, true},
    {"p", 1, 2, {1.0f, 0.0f, 0.0f}, false, false},
};
// Waffe: Punkt "H1" (Knoten 1) in der Ruhelage bei (0, 0, 0.5), Körper als Kind ohne Verschiebung.
const std::vector<NodeSpec> kWeaponNodes = {
    {"Scene Root", -1, 0, {}, false, false},
    {"H1", 0, 2, {0.0f, 0.0f, 0.5f}, false, false},
    {"W", 1, 0, {}, true, false},
};

struct Scene {
    files::FileSystem fs;
    gfx::ModelLibrary lib;
    explicit Scene(const char* dir)
        : fs(test::temp_dir(dir)), lib(fs, [](std::string_view) -> render::TextureId { return 1; }) {
        REQUIRE(fs.write_all("export/pows/probe.pdo", build_pdo("probe", kProbeAnims, kProbeNodes)));
        REQUIRE(fs.write_all("export/pows/h1_wlr1m.pdo", build_pdo("h1_wlr1m", {"H1_WLR1M"}, kWeaponNodes)));
        lib.set_shared(test_pools(), test_materials());
    }
};

// Ansicht nach der Konvention aus world/camera.h (wie world::look_at_view, ferne Ebene 200 m).
world::CameraView make_view(vec3 eye, vec3 target, int width = 640, int height = 480) {
    world::CameraView cv;
    cv.width = width;
    cv.height = height;
    cv.eye = eye;
    cv.forward = normalize(target - eye);
    cv.world_to_view = mat4::look_at(eye, eye + cv.forward, world::kUp);
    const render::DepthLayer& layer = render::depth_layer(world::kMissionDepthLayer);
    const float hfov = world::kMissionHfov;
    const float vfov = world::vertical_fov(hfov, static_cast<float>(height) / static_cast<float>(width));
    world::FrustumCamera fc;
    fc.eye = eye;
    fc.forward = cv.forward;
    fc.up = world::kUp;
    fc.hfov = hfov;
    fc.vfov = vfov;
    fc.near_m = layer.near_z;
    fc.far_m = 200.0f;
    cv.frustum = world::Frustum::from_camera(fc);
    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = 200.0f;
    p.depth_min = layer.depth_min;
    p.depth_max = layer.depth_max;
    p.scale_x = (static_cast<float>(width) * 0.5f) / std::tan(hfov * 0.5f);
    p.scale_y = -(static_cast<float>(height) * 0.5f) / std::tan(vfov * 0.5f);
    p.center_x = static_cast<float>(width) * 0.5f;
    p.center_y = static_cast<float>(height) * 0.5f;
    p.model = mat4::identity();
    p.view = cv.world_to_view;
    p.clip_plane_count = static_cast<uint32_t>(cv.frustum.plane_count());
    for (int k = 0; k < cv.frustum.plane_count(); ++k) {
        const world::Plane& pl = cv.frustum.plane(k);
        p.clip_planes[static_cast<size_t>(k)].normal = transform_dir(cv.world_to_view, pl.normal);
        p.clip_planes[static_cast<size_t>(k)].point = transform_point(cv.world_to_view, pl.normal * pl.d);
    }
    return cv;
}

Unit make_unit(UnitKind kind, TypeId type, vec3 at, const char* label) {
    Unit u;
    u.kind = kind;
    u.type = type;
    u.label = label;
    u.model = "Export/Pows/probe.pow";
    u.place(at, 0.0f);
    return u;
}

bool near3(vec3 a, vec3 b, float eps = 1e-3f) {
    return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
}

FrameTime tick_time(uint32_t n) {
    FrameTime t;
    t.tick = n;
    return t;
}

// Weltpunkt der ersten Ecke eines aufgezeichneten Polygons.
vec3 world_of(const world::CameraView& view, const render::RecordingSceneSink::Polygon& p) {
    return transform_point(inverse(view.world_to_view), p.vertices[0].pos);
}

int marker_polygons(const render::RecordingSceneSink& s) {
    int n = 0;
    for (const auto& p : s.polygons)
        if (!p.vertices.empty() && p.vertices[0].colour == kSelectionColour) ++n;
    return n;
}

constexpr TypeId kTypeMi0 = 122;         // ST_UNIT_TYPE_TERRAN_MI_0
constexpr TypeId kTypeWarrior = 26;      // ST_UNIT_TYPE_BUG_WARRIOR
constexpr TypeId kTypeWorker = 27;       // ST_UNIT_TYPE_BUG_WORKER
constexpr TypeId kTypeLightRifle = 167;  // ST_UNIT_TYPE_WEAPON_LIGHTRIFLE_0

}  // namespace

// ---------------------------------------------------------------- Exe-Tabellen

TEST("game: unit_anim Namensliste der Soldaten 0x561884 gleich der Exe") {
    const auto names = soldier_anim_names();
    CHECK_EQ(names.size(), size_t(210));
    CHECK_EQ(soldier_anim_name(0, kSlotRun), std::string_view("H1_run"));
    CHECK_EQ(soldier_anim_name(2, kSlotDeath1), std::string_view("H3_death1"));
    CHECK(soldier_anim_name(3, 0).empty());
    CHECK(soldier_anim_name(0, 70).empty());
    for (int g = 0; g < kSoldierAnimGroups; ++g)
        for (int i = 0; i < kSoldierAnimsPerGroup; ++i) {
            const std::string_view n = names[static_cast<size_t>(g * kSoldierAnimsPerGroup + i)];
            CHECK(n.size() > 3 && n[0] == 'H' && n[1] == static_cast<char>('1' + g) && n[2] == '_');
            CHECK_EQ(n.substr(3), names[static_cast<size_t>(i)].substr(3));
        }
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (size_t i = 0; i < names.size(); ++i) {
        const uint32_t ptr = exe.u32(kSoldierAnimNamesAddress + static_cast<uint32_t>(4 * i));
        CHECK_EQ(exe.cstring(ptr), std::string(names[i]));
    }
    // Direkt dahinter beginnt die Liste der Zustände (Ende der Tabelle).
    CHECK_EQ(exe.cstring(exe.u32(kSoldierAnimNamesAddress + 4 * 210)), std::string("ST_TERUNIT_LOWER_NULL"));
}

TEST("game: unit_anim Namenslisten und Modelle der Bug-Klassen gleich der Exe") {
    const auto tables = bug_anim_tables();
    CHECK_EQ(tables.size(), size_t(14));
    for (int c = 140; c <= 153; ++c) CHECK(bug_anim_table(c) != nullptr);
    CHECK(bug_anim_table(146)->names.size() == 14);
    CHECK(bug_anim_table(147)->names.size() == 13);
    CHECK_EQ(bug_model_path(*bug_anim_table(140), 13), std::string_view("Export/Pows/brain.pow"));
    CHECK_EQ(bug_model_path(*bug_anim_table(140), 14), std::string_view("Export/Pows/mutantholland.pow"));
    // Jede Bug-Art des Typkatalogs (13 bis 28) hat eine Tabelle.
    for (TypeId t = 13; t <= 28; ++t) CHECK(bug_anim_table(type_table()[static_cast<size_t>(t)].class_id) != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const BugAnimTable& t : tables) {
        for (size_t i = 0; i < t.names.size(); ++i)
            CHECK_EQ(exe.cstring(exe.u32(t.names_address + static_cast<uint32_t>(4 * i))), std::string(t.names[i]));
        CHECK_EQ(exe.cstring(t.model_address), std::string(t.model));
        if (!t.model_alt.empty()) CHECK_EQ(exe.cstring(t.model_alt_address), std::string(t.model_alt));
        // Der Klassencode lädt die Liste mit mov edi/esi, Liste (Opcode 0xbf bzw. 0xbe, Adresse danach): gesucht wird
        // die Adresse als Wort im Code der Klassenfunktion (die ersten 0x1000 Byte).
        bool found = false;
        const auto code = exe.bytes(t.handler, 0x1000);
        for (size_t o = 1; !found && o + 4 <= code.size(); ++o)
            found = (code[o - 1] == 0xbf || code[o - 1] == 0xbe) && load_le32(code.data() + o) == t.names_address;
        CHECK(found);
    }
    // Faktor 0.4 der Klasse 0x8c (0x55c34c).
    CHECK_EQ(exe.f32(0x55c34c), bug_anim_table(140)->model_scale);
}

TEST("game: unit_anim Konstanten des Tempos gleich der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Lauf: v · 0.167 höchstens 1.75; Schleichen: v · 0.333 höchstens 1.0; Warrior v · 0.1, Arbeiter v · 0.3.
    CHECK_EQ(soldier_anim(UnitAnim::Run, Behaviour::Normal, 0, 1.0f).speed, exe.f32(0x55c414));
    CHECK_EQ(soldier_anim(UnitAnim::Run, Behaviour::Normal, 0, 100.0f).speed, exe.f32(0x55c410));
    CHECK_EQ(soldier_anim(UnitAnim::Walk, Behaviour::Stealth, 0, 1.0f).speed, exe.f32(0x55c40c));
    CHECK_EQ(soldier_anim(UnitAnim::Walk, Behaviour::Stealth, 0, 100.0f).speed, exe.f32(0x55c30c));
    CHECK_EQ(bug_anim(*bug_anim_table(146), UnitAnim::Walk, 1.0f).speed, exe.f32(0x55c33c));
    CHECK_EQ(bug_anim(*bug_anim_table(147), UnitAnim::Walk, 1.0f).speed, exe.f32(0x55c320));
    // Detailstufen der Einheiten: Schwellen 0x55c9dc (800) und 0x55c740 (3600), Faktor 0x55c9e0 mit tan(20°) gleich 1.
    CHECK_EQ(unit_lod_level(exe.f32(0x55c9dc), 8), 1u);
    CHECK_EQ(unit_lod_level(std::nextafter(exe.f32(0x55c9dc), 0.0f), 8), 0u);
    CHECK_EQ(unit_lod_level(exe.f32(0x55c740), 8), 2u);
    CHECK_NEAR(exe.f32(0x55c9e0) * std::tan(world::kMissionHfov * 0.5f), 1.0f, 1e-6);
}

// ---------------------------------------------------------------- Regeln

TEST("game: unit_anim Soldat nach 0x4213a0 mit Ersatz nach 0x423010") {
    AnimChoice c = soldier_anim(UnitAnim::Idle, Behaviour::Normal, 0, 0.0f);
    CHECK_EQ(c.name, std::string("H1_idle_lkaround"));
    CHECK_EQ(c.index, 0);
    CHECK(c.mode == anim::EndMode::Loop);
    c = soldier_anim(UnitAnim::Idle, Behaviour::Normal, 2, 0.0f);
    CHECK_EQ(c.name, std::string("H3_idle_lkaround"));
    CHECK_EQ(c.index, 140);
    CHECK_EQ(soldier_anim(UnitAnim::Idle, Behaviour::Stealth, 0, 0.0f).name, std::string("H1_stealthlkaround"));
    c = soldier_anim(UnitAnim::Walk, Behaviour::Normal, 1, 6.0f);
    CHECK_EQ(c.name, std::string("H2_run"));
    CHECK_NEAR(c.speed, 6.0f * 0.167f, 1e-5);
    CHECK_NEAR(soldier_anim(UnitAnim::Run, Behaviour::Aggressive, 0, 20.0f).speed, 1.75f, 1e-6);
    CHECK_NEAR(soldier_anim(UnitAnim::Walk, Behaviour::Normal, 0, 0.0f).speed, 1.0f, 1e-6);  // ohne Bewegung Tempo 1
    c = soldier_anim(UnitAnim::Walk, Behaviour::Stealth, 0, 6.0f);
    CHECK_EQ(c.name, std::string("H1_stealthwalk"));
    CHECK_NEAR(c.speed, 1.0f, 1e-6);
    c = soldier_anim(UnitAnim::Fire, Behaviour::Normal, 0, 0.0f);
    CHECK_EQ(c.name, std::string("H1_fire1"));
    CHECK_EQ(c.speed, 0.0f);  // ORIGINAL: Oberkörper mit Platz 4 bekommt Tempo 0 (0x421d69)
    c = soldier_anim(UnitAnim::Hit, Behaviour::Normal, 0, 0.0f);
    CHECK_EQ(c.name, std::string("H1_bodyhitF"));
    CHECK(c.mode == anim::EndMode::Hold);
    c = soldier_anim(UnitAnim::Die, Behaviour::Normal, 0, 0.0f);
    CHECK_EQ(c.name, std::string("H1_death1"));
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(!c.start_at_end);
    c = soldier_anim(UnitAnim::Dead, Behaviour::Normal, 0, 0.0f);
    CHECK_EQ(c.name, std::string("H1_death1"));
    CHECK(c.start_at_end);
    CHECK_EQ(soldier_anim(UnitAnim::Special, Behaviour::Normal, 0, 0.0f).name, std::string("H1_communicate"));
    // Ersatz: fehlt die Animation, dann Platz der Gruppe, dann Gruppe + 26.
    const HasAnimationFn only_relaxed = [](std::string_view n) { return n == "H2_relaxedlkarnd"; };
    c = soldier_anim(UnitAnim::Walk, Behaviour::Normal, 1, 0.0f, only_relaxed);
    CHECK_EQ(c.name, std::string("H2_relaxedlkarnd"));
    CHECK_EQ(c.index, 70 + 26);
    const HasAnimationFn idle_and_relaxed = [](std::string_view n) {
        return n == "H1_idle_lkaround" || n == "H1_relaxedlkarnd";
    };
    CHECK_EQ(soldier_anim(UnitAnim::Die, Behaviour::Normal, 0, 0.0f, idle_and_relaxed).name,
             std::string("H1_idle_lkaround"));
    const HasAnimationFn all = [](std::string_view) { return true; };
    CHECK_EQ(soldier_anim(UnitAnim::Die, Behaviour::Normal, 0, 0.0f, all).name, std::string("H1_death1"));
}

TEST("game: unit_anim Gruppe der Namensliste nach 0x422f10") {
    const auto types = type_table();
    auto weapon = [&](TypeId t) { return &types[static_cast<size_t>(t)]; };
    CHECK_EQ(soldier_anim_group(kTypeMi0, nullptr), 0);
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(kTypeLightRifle)), 0);  // 0x9c antwortet 0
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(170)), 1);              // Rakete, 0x9a antwortet 1
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(156)), 2);              // Kettenkanone, 0x9e antwortet 2
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(159)), 2);              // Flammenwerfer Stufe 1
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(158)), 0);              // Flammenwerfer Stufe 0
    for (const int t : {0x5c, 0x5d, 0x62, 0x63, 0x68, 0x69, 0x74, 0x75})
        CHECK_EQ(soldier_anim_group(static_cast<TypeId>(t), weapon(156)), 0);
    // Gelesene Antworten der Waffenklassen auf 0x241 (Kopf von unit_anim_table.h) gegen die Regel über das niedrigste
    // Tragepunktbit, für jede Waffe des Katalogs mit dieser Klasse. "_1"-Typen: Menge id_in_set_42d420.
    auto stage1 = [](TypeId t) {
        for (const int s : {0x9d, 0x9f, 0xa1, 0xa6, 0xa8, 0xab, 0xad, 0xaf, 0xb1, 0xb3, 0xbb, 0xbd, 0xbf})
            if (t == s) return true;
        return false;
    };
    struct Reply {
        int32_t cls;
        int reply;  // -1: Stufe 1 ergibt 2, sonst 0
    };
    constexpr Reply kReplies[] = {{0x9a, 1}, {0x9b, 0},  {0x9c, 0},  {0x9e, 2}, {0xa0, 0},
                                  {0xa1, 0}, {0xa2, -1}, {0xd8, -1}, {0xec, 0}, {0xed, 0}};
    int checked = 0;
    for (TypeId t = 143; t <= 200; ++t) {
        const TypeEntry& e = types[static_cast<size_t>(t)];
        for (const Reply& r : kReplies) {
            if (e.class_id != r.cls) continue;
            const int expect = r.reply >= 0 ? r.reply : (stage1(t) ? 2 : 0);
            CHECK_EQ(soldier_anim_group(kTypeMi0, &e), expect);
            ++checked;
        }
    }
    CHECK(checked >= 16);
}

TEST("game: unit_anim Bugs nach Namensliste, Warrior und Arbeiter belegt") {
    const BugAnimTable& warrior = *bug_anim_table(146);
    const BugAnimTable& worker = *bug_anim_table(147);
    AnimChoice c = bug_anim(warrior, UnitAnim::Idle, 0.0f);
    CHECK_EQ(c.name, std::string("stationary"));
    CHECK_EQ(c.index, 6);
    c = bug_anim(warrior, UnitAnim::Walk, 20.0f);
    CHECK_EQ(c.name, std::string("walk"));
    CHECK_EQ(c.index, 0);
    CHECK_NEAR(c.speed, 2.0f, 1e-5);
    CHECK_EQ(bug_anim(warrior, UnitAnim::Run, 0.0f).name, std::string("aggressivewalk"));
    c = bug_anim(warrior, UnitAnim::Fire, 0.0f);
    CHECK_EQ(c.name, std::string("attack1"));
    CHECK_EQ(c.index, 3);
    CHECK(c.mode == anim::EndMode::Hold);
    c = bug_anim(warrior, UnitAnim::Die, 0.0f);
    CHECK_EQ(c.name, std::string("death1"));
    CHECK_EQ(c.index, 5);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(bug_anim(warrior, UnitAnim::Dead, 0.0f).start_at_end);
    CHECK_EQ(bug_anim(warrior, UnitAnim::Hit, 0.0f).name, std::string("knockedback"));
    CHECK_EQ(bug_anim(worker, UnitAnim::Idle, 0.0f).index, 2);
    CHECK_EQ(bug_anim(worker, UnitAnim::Die, 0.0f).index, 8);
    c = bug_anim(worker, UnitAnim::Fire, 0.0f);  // Ersatz: keine Angriffsanimation in 0x5650e0
    CHECK_EQ(c.name, std::string("stationary"));
    CHECK(c.mode == anim::EndMode::Loop);
    CHECK_EQ(bug_anim(*bug_anim_table(145), UnitAnim::Die, 0.0f).name, std::string("injureddeath"));
    CHECK_EQ(bug_anim(*bug_anim_table(151), UnitAnim::Die, 0.0f).name, std::string("death"));
    CHECK_EQ(bug_anim(*bug_anim_table(152), UnitAnim::Walk, 0.0f).name, std::string("stationary"));
    CHECK_EQ(bug_anim(*bug_anim_table(153), UnitAnim::Fire, 0.0f).name, std::string("attack"));
    // Jede Klasse hat Idle und Die.
    for (const BugAnimTable& t : bug_anim_tables()) {
        CHECK(!bug_anim(t, UnitAnim::Idle, 0.0f).name.empty());
        CHECK(!bug_anim(t, UnitAnim::Walk, 0.0f).name.empty());
    }
}

TEST("game: unit_anim Objekte zeigen Animation 0 (0x5400b0)") {
    AnimChoice c = object_anim(UnitAnim::Idle);
    CHECK_EQ(c.model_index, 0);
    CHECK_EQ(c.speed, 0.0f);
    c = object_anim(UnitAnim::Special);
    CHECK_EQ(c.model_index, 0);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(c.speed > 0.0f);
    c = object_anim(UnitAnim::Die);
    CHECK_EQ(c.model_index, 1);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(object_anim(UnitAnim::Dead).start_at_end);
    CHECK(c.name.empty());
    CHECK(anim_class(UnitKind::Soldier) == AnimClass::Soldier);
    CHECK(anim_class(UnitKind::Bug) == AnimClass::Bug);
    CHECK(anim_class(UnitKind::Vehicle) == AnimClass::Object);
    CHECK(anim_class(UnitKind::Structure) == AnimClass::Object);
    CHECK(anim_class(UnitKind::Object) == AnimClass::Object);
    CHECK_EQ(unit_anim_name(UnitAnim::Dead), std::string_view("Dead"));
}

TEST("game: unit_anim Modelle der Installation haben Idle, Walk, Fire und Die oder den Ersatz") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    gfx::ModelLibrary lib(fs, [](std::string_view) -> render::TextureId { return 1; });
    const auto types = type_table();
    auto has_in = [](const assets::PdoModel& m) {
        return [&m](std::string_view n) {
            for (const assets::PdoAnimation& a : m.animations)
                if (gfx::model_name_equal(a.name, n) && a.name.size() == n.size()) return true;
            return false;
        };
    };
    // Soldaten: jedes Animationsmodell, das ein Typ mit Klassenfunktion lädt, je Gruppe, die das Modell hat.
    int soldier_models = 0;
    for (TypeId t = 92; t <= 213; ++t) {
        const TypeEntry& e = types[static_cast<size_t>(t)];
        const auto rule = anims_rule(t, e.class_id);
        if (!rule) continue;
        for (const bool female : {false, true}) {
            const std::string path = anims_model_path(*rule, types, female);
            if (!fs.exists(model_file_path(path))) continue;
            auto id = lib.load(path);
            REQUIRE(id);
            const assets::PdoModel& m = lib.get(*id)->model;
            const HasAnimationFn has = has_in(m);
            ++soldier_models;
            for (int g = 0; g < kSoldierAnimGroups; ++g) {
                bool group_used = false;
                for (int i = 0; i < kSoldierAnimsPerGroup; ++i) group_used |= has(soldier_anim_name(g, i));
                if (!group_used) continue;
                for (const UnitAnim a : {UnitAnim::Idle, UnitAnim::Walk, UnitAnim::Fire, UnitAnim::Die}) {
                    const AnimChoice c = soldier_anim(a, Behaviour::Normal, g, 0.0f, has);
                    if (!has(c.name))
                        test::fail(__FILE__, __LINE__,
                                   path + " Gruppe " + std::to_string(g) + ": " + std::string(unit_anim_name(a)) +
                                       " ohne Animation");
                }
            }
        }
    }
    CHECK(soldier_models >= 30);
    // Training: Leutnant und Trupp (MI_0) zeigen ohne Ersatz Laufen, Feuern und Tod.
    {
        const auto rule = anims_rule(kTypeMi0, types[static_cast<size_t>(kTypeMi0)].class_id);
        REQUIRE(rule);
        auto id = lib.load(anims_model_path(*rule, types, false));
        REQUIRE(id);
        const HasAnimationFn has = has_in(lib.get(*id)->model);
        for (const UnitAnim a : {UnitAnim::Idle, UnitAnim::Walk, UnitAnim::Fire, UnitAnim::Die})
            CHECK(has(soldier_anim(a, Behaviour::Normal, 0, 0.0f).name));
    }
    // Bugs: jede Klasse, deren Modell es gibt; Warrior und Arbeiter (Training) ohne Ausnahme.
    for (const BugAnimTable& t : bug_anim_tables()) {
        for (const std::string_view path : {t.model, t.model_alt}) {
            if (path.empty() || !fs.exists(model_file_path(path))) continue;
            auto id = lib.load(path);
            REQUIRE(id);
            const HasAnimationFn has = has_in(lib.get(*id)->model);
            for (const UnitAnim a : {UnitAnim::Idle, UnitAnim::Walk, UnitAnim::Fire, UnitAnim::Die}) {
                const AnimChoice c = bug_anim(t, a, 0.0f);
                if (!has(c.name))
                    test::fail(__FILE__, __LINE__,
                               std::string(path) + ": " + std::string(unit_anim_name(a)) + " -> " + c.name +
                                   " fehlt im Modell");
            }
        }
    }
    CHECK(fs.exists(model_file_path(bug_anim_table(146)->model)));
    CHECK(fs.exists(model_file_path(bug_anim_table(147)->model)));
}

// ---------------------------------------------------------------- Zeichnen

TEST("game: unit_draw Lage, Richtung und Detailstufe") {
    // 0x420980: Drehung um yaw + pi/2, das Modell blickt in seinem Raum nach -y.
    CHECK(near3(transform_point(unit_model_to_world({0, 0, 0}, 0.0f), {0, -1, 0}), {1, 0, 0}));
    CHECK(near3(transform_point(unit_model_to_world({5, 6, 7}, 1.5707963f), {0, -1, 0}), {5, 7, 7}));
    CHECK_EQ(unit_lod_level(1e9f, 1), 0u);
    CHECK_EQ(unit_lod_level(799.0f, 8), 0u);
    CHECK_EQ(unit_lod_level(800.0f, 8), 1u);
    CHECK_EQ(unit_lod_level(3600.0f, 8), 2u);
    CHECK_EQ(unit_lod_level(1e9f, 8), 6u);
    CHECK_EQ(unit_lod_level(1e9f, 3), 2u);
}

TEST("game: unit_draw zeichnet sichtbare Einheiten, verbirgt und verwirft, lädt Modelle einmal") {
    Scene sc("unit_draw_basis");
    UnitList units;
    const UnitId soldier = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Soldat"));
    Unit hidden = make_unit(UnitKind::Soldier, kTypeMi0, {2, 0, 0}, "Versteckt");
    hidden.flags |= UnitHidden;
    units.add(hidden);
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, -60, 0}, "Hinten"));  // hinter der Kamera
    const UnitId bug = units.add(make_unit(UnitKind::Bug, kTypeWarrior, {-3, 2, 0}, "Bug"));

    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    CHECK(diag.empty());
    CHECK_EQ(drawer.model_loads(), 1u);
    CHECK_EQ(sc.lib.size(), size_t(1));
    CHECK_EQ(drawer.players(), size_t(4));
    drawer.tick(units, tick_time(1), 1);

    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0}, &st);
    CHECK_EQ(st.units, 4u);
    CHECK_EQ(st.drawn, 2u);
    CHECK_EQ(st.hidden, 1u);
    CHECK_EQ(st.culled, 1u);
    CHECK_EQ(st.no_model, 0u);
    CHECK_EQ(st.polygons, 2u);  // je Einheit ein Dreieck
    CHECK_EQ(sink.polygons.size(), size_t(2));
    CHECK(sink.views.empty());
    CHECK_EQ(sink.flushes, 0);
    CHECK(drawer.info(soldier)->drawn);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_idle_lkaround"));
    CHECK(drawer.info(bug)->anim_class == AnimClass::Bug);
    CHECK_EQ(drawer.info(bug)->animation, std::string("stationary"));

    // Zweites prepare lädt nichts neu.
    drawer.prepare(units);
    CHECK_EQ(drawer.model_loads(), 1u);
    CHECK_EQ(sc.lib.size(), size_t(1));

    // Entfernte Einheit gibt ihren Spieler frei (Abgleich in prepare), forget ebenso.
    units.remove(bug);
    drawer.prepare(units);
    CHECK(!drawer.info(bug));
    CHECK_EQ(drawer.players(), size_t(3));
    drawer.forget(soldier);
    CHECK(!drawer.info(soldier));
    CHECK_EQ(drawer.players(), size_t(2));
}

TEST("game: unit_draw fehlendes Modell wird einmal versucht, nicht gezeichnet") {
    Scene sc("unit_draw_fehlt");
    UnitList units;
    Unit u = make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Fehlt");
    u.model = "Export/Pows/gibtsnicht.pow";
    const UnitId id = units.add(u);
    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    drawer.prepare(units, &diag);
    drawer.prepare(units, &diag);
    CHECK_EQ(drawer.model_loads(), 1u);
    int model_diags = 0;
    for (const Diagnostic& d : diag) model_diags += d.code == "unitdraw.model" ? 1 : 0;
    CHECK_EQ(model_diags, 1);
    CHECK(!drawer.info(id)->loaded);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0}, &st);
    CHECK_EQ(st.no_model, 1u);
    CHECK(sink.polygons.empty());
    // Neuer Pfad: neuer Versuch.
    units.find(id)->model = "Export/Pows/probe.pow";
    drawer.prepare(units, &diag);
    CHECK(drawer.info(id)->loaded);
    CHECK_EQ(drawer.model_loads(), 2u);
}

TEST("game: unit_draw Lage aus dem Zwischenbild") {
    Scene sc("unit_draw_lage");
    UnitList units;
    const UnitId id = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {7, 7, 7}, "Soldat"));
    Unit& u = *units.find(id);
    u.draw_position.store(4, {0, 0, 0});  // Tick 4: Lage (0,0,0)
    u.position = {2, 0, 0};
    u.draw_position.store(5, u.position);  // Tick 5: vorher (0,0,0), nachher (2,0,0)
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(5), 5);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    for (const float alpha : {0.0f, 0.5f, 1.0f}) {
        render::RecordingSceneSink sink;
        drawer.draw(units, sink, view, DrawTime{5, alpha, 1, 0.0});
        REQUIRE(sink.polygons.size() == 1);
        // Ecke 0 des Dreiecks liegt im Ursprung des Knotens, also auf der Lage der Einheit.
        CHECK(near3(world_of(view, sink.polygons[0]), {2.0f * alpha, 0, 0}));
    }
    // Ohne gespeicherten Wert im gezeichneten Tick gilt der aktuelle Wert.
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{6, 0.5f, 2, 0.0});
    REQUIRE(sink.polygons.size() == 1);
    CHECK(near3(world_of(view, sink.polygons[0]), {2, 0, 0}));
}

TEST("game: unit_draw Animation wechselt nach set_anim, Die hält das letzte Bild, Dead beginnt dort") {
    Scene sc("unit_draw_anim");
    UnitList units;
    const UnitId soldier = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Soldat"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    uint64_t tick = 1;
    drawer.tick(units, tick_time(1), tick);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_idle_lkaround"));
    const float t1 = drawer.info(soldier)->time;
    CHECK_NEAR(t1, 160.0f, 1e-3);  // 1/30 s · 4800
    drawer.tick(units, tick_time(2), ++tick);
    CHECK_NEAR(drawer.info(soldier)->time, 320.0f, 1e-3);

    units.find(soldier)->set_anim(UnitAnim::Walk, 3);
    drawer.tick(units, tick_time(3), ++tick);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_run"));
    CHECK_NEAR(drawer.info(soldier)->time, 160.0f, 1e-3);  // neu ab 0

    units.find(soldier)->set_anim(UnitAnim::Fire, 4);
    drawer.tick(units, tick_time(4), ++tick);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_fire1"));
    CHECK_EQ(drawer.info(soldier)->time, 0.0f);  // Tempo 0

    units.find(soldier)->set_anim(UnitAnim::Die, 5);
    for (int i = 0; i < 100; ++i) drawer.tick(units, tick_time(5), ++tick);
    std::optional<UnitDrawInfo> info = drawer.info(soldier);
    CHECK_EQ(info->animation, std::string("H1_death1"));
    CHECK(info->mode == anim::EndMode::Hold);
    CHECK_EQ(info->time, static_cast<float>(kAnimLength));
    // Letztes Bild: Knoten 1 um 90 Grad gedreht, Ecke 1 (1,0,0) liegt bei Modell (0,1,0), in der Welt (-1,0,0).
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{tick, 0.5f, 1, 0.0});
    REQUIRE(sink.polygons.size() == 1);
    const vec3 corner1 = transform_point(inverse(view.world_to_view), sink.polygons[0].vertices[1].pos);
    CHECK(near3(corner1, {-1, 0, 0}));

    // Gleicher Wunsch, neuer Beginn (anim_since_tick): neu ab 0.
    units.find(soldier)->anim_since_tick = 200;
    drawer.tick(units, tick_time(6), ++tick);
    CHECK_NEAR(drawer.info(soldier)->time, 160.0f, 1e-3);

    // Dead: gleich auf der Länge, auch im Zwischenbild des ersten Ticks.
    Unit dead = make_unit(UnitKind::Bug, kTypeWarrior, {3, 0, 0}, "Tot");
    dead.set_anim(UnitAnim::Dead, 7);
    const UnitId dead_id = units.add(dead);
    drawer.prepare(units);
    drawer.tick(units, tick_time(7), ++tick);
    info = drawer.info(dead_id);
    CHECK_EQ(info->animation, std::string("death1"));
    CHECK_EQ(info->time, static_cast<float>(kAnimLength));
    render::RecordingSceneSink sink2;
    drawer.draw(units, sink2, view, DrawTime{tick, 0.0f, 2, 0.0});
    bool found = false;
    for (const auto& p : sink2.polygons) {
        const vec3 c0 = world_of(view, p);
        if (!near3(c0, {3, 0, 0})) continue;
        found = true;
        CHECK(near3(transform_point(inverse(view.world_to_view), p.vertices[1].pos), {2, 0, 0}));
    }
    CHECK(found);
}

TEST("game: unit_draw Auswahlmarkierung nur für gewählte Einheiten") {
    Scene sc("unit_draw_auswahl");
    UnitList units;
    const UnitId a = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "A"));
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {3, 0, 0}, "B"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0}, &st);
    CHECK_EQ(st.markers, 0u);
    CHECK_EQ(marker_polygons(sink), 0);
    CHECK(units.select(a));
    render::RecordingSceneSink sink2;
    drawer.draw(units, sink2, view, DrawTime{1, 1.0f, 2, 0.0}, &st);
    CHECK_EQ(st.markers, 1u);
    CHECK_EQ(marker_polygons(sink2), kSelectionSegments);
    CHECK_EQ(st.polygons, static_cast<uint32_t>(2 + kSelectionSegments));
    // Ring um die gewählte Einheit, flach über dem Boden.
    for (const auto& p : sink2.polygons) {
        if (p.vertices[0].colour != kSelectionColour) continue;
        const vec3 w = world_of(view, p);
        CHECK_NEAR(w.z, kSelectionLift, 1e-3);
        CHECK(std::sqrt(w.x * w.x + w.y * w.y) < 1.0f);
    }
    drawer.set_selection_markers(false);
    render::RecordingSceneSink sink3;
    drawer.draw(units, sink3, view, DrawTime{1, 1.0f, 3, 0.0}, &st);
    CHECK_EQ(marker_polygons(sink3), 0);
}

TEST("game: unit_draw Waffe am Anhängepunkt p") {
    Scene sc("unit_draw_waffe");
    UnitList units;
    Unit s = make_unit(UnitKind::Soldier, kTypeMi0, {4, 1, 0}, "Soldat");
    s.weapons[0].type = kTypeLightRifle;  // Tragepunkt h1: h1_wlr1m
    const UnitId id = units.add(s);
    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    CHECK(diag.empty());
    CHECK_EQ(sc.lib.size(), size_t(2));
    CHECK_EQ(drawer.info(id)->weapons, size_t(1));
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({4, -20, 10}, {4, 1, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{99, 0.0f, 1, 0.0}, &st);
    CHECK_EQ(st.weapons, 1u);
    REQUIRE(sink.polygons.size() == 2);
    // Erwartet: Ecke 0 der Waffe (Körper ohne Verschiebung unter H1) liegt auf dem Punkt p des Trägers.
    const std::optional<UnitDrawInfo> info = drawer.info(id);
    const gfx::LoadedModel* probe = sc.lib.get(sc.lib.find("probe"));
    REQUIRE(probe);
    const anim::Pose pose = anim::sample_pose(probe->model, 0, info->animation_index, info->time, sc.lib.key_pools());
    const vec3 p_world = transform_point(unit_model_to_world({4, 1, 0}, 0.0f) * pose.nodes[2], {0, 0, 0});
    CHECK(near3(world_of(view, sink.polygons[1]), p_world));
    // Gruppe der Namensliste nach der Waffe (Gewehr: 0).
    CHECK_EQ(info->group, 0);
    // Waffenwechsel baut die Waffe neu.
    units.find(id)->weapons[0].type = kNoType;
    drawer.prepare(units);
    CHECK_EQ(drawer.info(id)->weapons, size_t(0));
}

TEST("game: unit_draw Debug-Befehl unitdraw") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Scene sc("unit_draw_debug");
    UnitList units;
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Reid"));
    units.add(make_unit(UnitKind::Bug, kTypeWorker, {2, 0, 0}, ""));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.register_debug(reg);
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0});
    const debug::Handler* h = reg.find("unitdraw");
    REQUIRE(h);
    debug::Output out;
    const debug::Outcome r = (*h)(debug::Args{}, out);
    CHECK(r.kind() == debug::Outcome::Kind::Done);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "gezeichnet: 2"));
    CHECK(debug::contains_nocase(all, "verworfen: 0"));
    CHECK(
        debug::contains_nocase(all, "einheit 1: label=Reid modell=probe.pow anim=Idle animation=H1_idle_lkaround(0)"));
    CHECK(debug::contains_nocase(all, "einheit 2: label=- modell=probe.pow anim=Idle animation=stationary(4)"));
    CHECK(debug::contains_nocase(all, "zeit=160/4800"));
    // Abmelden beim Zerstören: danach antwortet wieder der erste Zeichner (zwei Einheiten).
    {
        UnitDrawer other(sc.lib, type_table());
        other.register_debug(reg);
        debug::Output o2;
        (*reg.find("unitdraw"))(debug::Args{}, o2);
        CHECK(!o2.lines().empty() && o2.lines()[0] == "einheiten: 0");
    }
    const debug::Handler* again = reg.find("unitdraw");
    REQUIRE(again);
    debug::Output o3;
    (*again)(debug::Args{}, o3);
    CHECK(!o3.lines().empty() && o3.lines()[0] == "einheiten: 2");
}

// ---------------------------------------------------------------- Strukturen (w7-strukturen)

namespace {

// Ein Modell mit einem Dreieck an einem Knoten, dessen Spur in den Animationen mit Schlüssel um z dreht (Pools aus
// test_pools: 0 auf 90 Grad über kAnimLength). keyed: je Animation, ob sie dreht.
void write_model(files::FileSystem& fs, const char* file, const char* name, const std::vector<std::string>& anims,
                 const std::vector<bool>& keyed) {
    const std::vector<NodeSpec> nodes = {
        {"Scene Root", -1, 0, {}, false, false},
        {"Body", 0, 0, {}, true, true},
    };
    REQUIRE(fs.write_all(file, build_pdo(name, anims, nodes, keyed)));
}

Unit structure_unit(TypeId type, vec3 at, UnitKind kind = UnitKind::Structure) {
    Unit u;
    u.kind = kind;
    u.type = type;
    u.place(at, 0.0f);
    return u;
}

// Ecke 1 des ersten Polygons in der Welt (die Spur dreht sie um die Lage).
vec3 corner1(const world::CameraView& view, const render::RecordingSceneSink& s) {
    return transform_point(inverse(view.world_to_view), s.polygons.at(0).vertices.at(1).pos);
}

// Zeichnet und liefert die Aufzeichnung.
render::RecordingSceneSink draw_once(UnitDrawer& drawer, const UnitList& units, const world::CameraView& view,
                                     uint64_t tick, UnitDrawStats* st = nullptr) {
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{tick, 1.0f, tick, 0.0}, st);
    return sink;
}

constexpr TypeId kTypePopRed = 44;
constexpr TypeId kTypeGeothermal = 71;

}  // namespace

TEST("game: unit_draw Strukturtabellen gleich der Exe (Modelle, Spuren, Kartenobjekte, Licht der Level)") {
    // Ohne Daten: Aufbau.
    CHECK(structure_model(kTypePopRed) != nullptr);
    CHECK(structure_model(26) == nullptr);
    CHECK(structure_without_model(kTypeGeothermal) != nullptr);
    CHECK_EQ(level_lights().size(), size_t(25));
    for (const StructureModel& s : structure_models()) CHECK(!s.models.empty());
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Jede Zeichenkette an ihrer Adresse, und der Befehl im Klassencode übergibt genau diese Adresse.
    int refs = 0;
    auto check_ref = [&](const ModelRef& r) {
        if (r.path.empty()) return;
        ++refs;
        CHECK_EQ(exe.cstring(r.address), std::string(r.path));
        const auto op = exe.bytes(r.site, 1);
        CHECK(!op.empty() && (op[0] == 0x68 || op[0] == 0xbe));
        CHECK_EQ(exe.u32(r.site + 1), r.address);
    };
    for (const StructureModel& s : structure_models()) {
        CHECK_EQ(type_table()[static_cast<size_t>(s.type)].class_id, s.class_id);
        for (const ModelRef& r : s.models) check_ref(r);
        for (const ModelRef& r : s.parts) check_ref(r);
        check_ref(s.damaged);
    }
    for (const BugholeModel& b : bughole_models()) check_ref(b.model);
    check_ref(kBugCageModel);
    for (const TypeId t : std::initializer_list<TypeId>{129, 130, 131}) {
        check_ref(figure_model(t));
        CHECK_EQ(type_table()[static_cast<size_t>(t)].class_id, t == 129 ? 0xe7 : t == 130 ? 0xe6 : 0xe8);
    }
    for (const TypeId t : std::initializer_list<TypeId>{100, 0x78, 0x79, 0x7a, 0x7b, 0x7c}) check_ref(wounded_model(t));
    CHECK(refs >= 40);
    // Typen ohne eigenes Modell: Klasse wie im Katalog, Kartenobjekte aus 0x58d190/0x58d4e8.
    for (const StructureWithoutModel& w : structures_without_model()) {
        CHECK_EQ(type_table()[static_cast<size_t>(w.type)].class_id, w.class_id);
        if (w.reason != NoModelReason::MapObject) continue;
        CHECK_EQ(exe.cstring(exe.u32(kMapObjectNames + 4 * static_cast<uint32_t>(w.type))), std::string(w.map_object));
        CHECK_EQ(exe.cstring(exe.u32(kMapObjectDamagedNames + 4 * static_cast<uint32_t>(w.type))),
                 std::string(w.map_object_damaged));
    }
    // Spurnamen.
    for (const TraceNames& t :
         {pop_target_traces(), bughole_traces(), open_close_traces(), cage_traces(), wound_traces()})
        for (size_t i = 0; i < t.names.size(); ++i)
            CHECK_EQ(exe.cstring(exe.u32(t.address + static_cast<uint32_t>(4 * i))), std::string(t.names[i]));
    // Konstanten: Maßstab der Königin, Felsen, Lagen der Geschütze, Angleichung.
    CHECK_EQ(exe.f32(0x55c514), bughole_model(BugholeShape::Queen).scale);
    CHECK_EQ(exe.f32(0x55c5f0), structure_model(51)->scale);
    CHECK_EQ(exe.f32(0x55c748), structure_model(198)->lift);
    CHECK_EQ(exe.f32(0x55c398), structure_model(199)->lift);
    CHECK_EQ(exe.f32(0x55c51c), 120.0f);
    CHECK_NEAR(exe.f32(0x55ca18), 0.627451f, 1e-6);
    CHECK_EQ(exe.f32(0x55c314), 255.0f);
    // Licht der Level: Name +0x04 und +0x28..+0x30 je Eintrag der Leveltabelle, gleiche Reihenfolge.
    for (size_t i = 0; i < level_lights().size(); ++i) {
        const uint32_t e = kLevelTableAddress + static_cast<uint32_t>(i) * kLevelEntryBytes;
        const LevelLight& l = level_lights()[i];
        CHECK_EQ(exe.cstring(exe.u32(e + 4)), std::string(l.level));
        CHECK_EQ(exe.f32(e + kLevelLightOffset), l.offset.x);
        CHECK_EQ(exe.f32(e + kLevelLightOffset + 4), l.offset.y);
        CHECK_EQ(exe.f32(e + kLevelLightOffset + 8), l.offset.z);
        CHECK(mission::level_table()[i].name == l.level);
    }
}

TEST("game: unit_anim Spuren der Strukturen (Klappziel, Käfig, Wanzenloch, Lager)") {
    // Klappziel (WeaponSystem: Idle auf, Special ab).
    AnimChoice c = structure_anim(StructureAnims::PopTarget, UnitAnim::Idle, true, false);
    CHECK_EQ(c.name, std::string("up"));
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK_EQ(c.speed, 1.0f);
    // Idle ohne vorigen Wunsch ist ebenfalls "up" (Aufklappen gleich nach Create); "down" beim Anlegen setzt
    // WeaponSystem in seinem ersten Tick.
    CHECK_EQ(structure_anim(StructureAnims::PopTarget, UnitAnim::Idle, false, false).name, std::string("up"));
    CHECK_EQ(structure_anim(StructureAnims::PopTarget, UnitAnim::Special, true, false).name, std::string("down"));
    c = structure_anim(StructureAnims::PopTarget, UnitAnim::Die, true, true);
    CHECK_EQ(c.name, std::string("Down"));
    CHECK_EQ(c.speed, 0.0f);
    CHECK_EQ(structure_anim(StructureAnims::PopTarget, UnitAnim::Dead, false, false).name, std::string("Down"));
    // Käfig: zu (Bild 0), offen, wieder zu.
    c = structure_anim(StructureAnims::Cage, UnitAnim::Idle, false, false);
    CHECK_EQ(c.name, std::string("open"));
    CHECK_EQ(c.speed, 0.0f);
    c = structure_anim(StructureAnims::Cage, UnitAnim::Special, true, false);
    CHECK_EQ(c.name, std::string("open"));
    CHECK_EQ(c.speed, 1.0f);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK_EQ(structure_anim(StructureAnims::Cage, UnitAnim::Idle, true, false).name, std::string("close"));
    // Wanzenloch.
    CHECK_EQ(bughole_anim(BugholePhase::Closed).name, std::string("bugholeopen"));
    CHECK_EQ(bughole_anim(BugholePhase::Closed).speed, 0.0f);
    CHECK_NEAR(bughole_anim(BugholePhase::Erupting).speed, 0.3f, 1e-6);
    CHECK_EQ(bughole_anim(BugholePhase::Open).name, std::string("close"));
    // Lager und Kulisse.
    CHECK_EQ(structure_anim(StructureAnims::OpenClose, UnitAnim::Idle, false, false).name, std::string("open"));
    c = structure_anim(StructureAnims::Still, UnitAnim::Special, true, false);
    CHECK_EQ(c.model_index, 0);
    CHECK_EQ(c.speed, 0.0f);
    // Regel zum Modellpfad.
    CHECK(model_anim_rule("Export/Pows/c1m1_bugcage.pow") == StructureAnims::Cage);
    CHECK(model_anim_rule("EXPORT/POWS/DynamicBughole.pdo") == StructureAnims::Bughole);
    CHECK(model_anim_rule("Export/Pows/mitargreddamaged.pow") == StructureAnims::PopTarget);
    CHECK(model_anim_rule("Export/Pows/ammo_drop.pow") == StructureAnims::OpenClose);
    CHECK(model_anim_rule("Export/Pows/Dropship.pow") == StructureAnims::None);
    // Verwundete und Figuren.
    CHECK_EQ(wounded_model(0x7a).path, std::string_view("Export/Pows/TCapMaMWounded.pow"));
    CHECK_EQ(wounded_model(0x78).path, std::string_view("Export/Pows/TMedicMaMWounded.pow"));
    CHECK_EQ(wounded_model(0x7b).path, std::string_view("Export/Pows/TCapFeMWounded.pow"));
    CHECK(figure_model(122).path.empty());
    CHECK(level_light("c1m2") && level_light("c1m2")->offset.z == -129.0f);
}

TEST("game: unit_anim Licht der Karte wie object_sample_rgb_4970c0 und color_approach_544dd0") {
    // Boden (109, 111, 101) mit Versatz von C1M2: Kanäle unter 0 werden 0.
    vec3 c = map_light_sample(0xff6d6f65u, {-28.0f, -34.0f, -129.0f});
    CHECK_EQ(c.x, 81.0f);
    CHECK_EQ(c.y, 77.0f);
    CHECK_EQ(c.z, 0.0f);
    c = map_light_sample(0xfff0f0f0u, {36.0f, 7.0f, -5.0f});
    CHECK_EQ(c.x, 255.0f);
    CHECK_EQ(c.y, 247.0f);
    // Ziel der Angleichung zur Mitte 120 gestaucht.
    const vec3 t = map_light_target(0xff787878u, {});
    CHECK_NEAR(t.x, 120.0f, 1e-4);
    CHECK_NEAR(map_light_target(0xffff0000u, {}).x, (255.0f - 120.0f) * 0.627451f + 120.0f, 1e-3);
    // Schritt höchstens 10 bezogen auf den größten Unterschied.
    vec3 a = map_light_approach({100.0f, 100.0f, 100.0f}, {140.0f, 120.0f, 100.0f}, 10.0f);
    CHECK_NEAR(a.x, 110.0f, 1e-4);
    CHECK_NEAR(a.y, 105.0f, 1e-4);
    CHECK_NEAR(a.z, 100.0f, 1e-4);
    a = map_light_approach({100.0f, 100.0f, 100.0f}, {105.0f, 95.0f, 100.0f}, 10.0f);
    CHECK_NEAR(a.x, 105.0f, 1e-6);
    CHECK_NEAR(a.y, 95.0f, 1e-6);
}

TEST("game: unit_draw Klappziel auf und ab zeichnet verschieden, zerstört die Fassung damaged") {
    Scene sc("unit_draw_klappziel");
    write_model(sc.fs, "export/pows/mitargred.pdo", "mitargred", {"up", "down"}, {true, false});
    write_model(sc.fs, "export/pows/mitargreddamaged.pdo", "mitargreddamaged", {"up", "Down"}, {false, false});
    UnitList units;
    const UnitId id = units.add(structure_unit(kTypePopRed, {0, 0, 0}));
    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    CHECK(diag.empty());
    REQUIRE(drawer.info(id) && drawer.info(id)->loaded);
    CHECK_EQ(drawer.info(id)->model, std::string("Export/Pows/mitargred.pow"));
    CHECK(drawer.info(id)->rule == StructureAnims::PopTarget);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    uint64_t tick = 1;
    // Abgeklappt (Special wie WeaponSystem::set_raised): "down" ohne Drehung.
    units.find(id)->set_anim(UnitAnim::Special, tick);
    for (int i = 0; i < 40; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("down"));
    const render::RecordingSceneSink down = draw_once(drawer, units, view, tick);
    REQUIRE(down.polygons.size() == 1);
    CHECK(near3(corner1(view, down), transform_point(unit_model_to_world({0, 0, 0}, 0.0f), {1, 0, 0})));
    // Aufgeklappt (Idle nach dem Anlegen): "up" dreht um 90 Grad und hält am Ende.
    units.find(id)->set_anim(UnitAnim::Idle, tick);
    for (int i = 0; i < 40; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("up"));
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    const render::RecordingSceneSink up = draw_once(drawer, units, view, tick);
    REQUIRE(up.polygons.size() == 1);
    CHECK(near3(corner1(view, up), transform_point(unit_model_to_world({0, 0, 0}, 0.0f), {0, 1, 0})));
    CHECK(!near3(corner1(view, up), corner1(view, down)));
    // Zerstört: andere Fassung mit "Down" auf Bild 0.
    Unit& u = *units.find(id);
    u.flags |= UnitDead;
    u.set_anim(UnitAnim::Die, tick);
    drawer.prepare(units, &diag);
    drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick);
    const std::optional<UnitDrawInfo> info = drawer.info(id);
    CHECK(info->damaged);
    CHECK_EQ(info->model, std::string("Export/Pows/mitargreddamaged.pow"));
    CHECK_EQ(info->animation, std::string("Down"));
    CHECK_EQ(info->time, 0.0f);
}

TEST("game: unit_draw Käfig öffnet mit Special und schließt mit Idle") {
    Scene sc("unit_draw_kaefig");
    write_model(sc.fs, "export/pows/c1m1_bugcage.pdo", "c1m1_bugcage", {"open", "close"}, {true, true});
    UnitList units;
    Unit cage;
    cage.kind = UnitKind::Object;
    cage.model = std::string(kBugCageModel.path);
    cage.place({0, 0, 0}, 0.0f);
    const UnitId id = units.add(cage);
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    uint64_t tick = 1;
    drawer.tick(units, tick_time(1), tick++);
    CHECK(drawer.info(id)->rule == StructureAnims::Cage);
    CHECK_EQ(drawer.info(id)->animation, std::string("open"));
    CHECK_EQ(drawer.info(id)->time, 0.0f);  // zu: Bild 0, Tempo 0
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    const render::RecordingSceneSink closed = draw_once(drawer, units, view, tick);
    units.find(id)->set_anim(UnitAnim::Special, tick);  // cage_open
    for (int i = 0; i < 40; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("open"));
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    const render::RecordingSceneSink open = draw_once(drawer, units, view, tick);
    REQUIRE(closed.polygons.size() == 1);
    REQUIRE(open.polygons.size() == 1);
    CHECK(!near3(corner1(view, closed), corner1(view, open)));
    units.find(id)->set_anim(UnitAnim::Idle, tick);  // cage_close
    drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick);
    CHECK_EQ(drawer.info(id)->animation, std::string("close"));
}

TEST("game: unit_draw Wanzenloch nach Zustand, ohne Einhänger ohne eigenes Modell") {
    Scene sc("unit_draw_loch");
    write_model(sc.fs, "export/pows/dynamicbughole.pdo", "dynamicbughole", {"bugholeopen", "close"}, {true, false});
    UnitList units;
    const UnitId id = units.add(structure_unit(kBugholeType, {0, 0, 0}));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    UnitDrawStats st;
    (void)draw_once(drawer, units, view, 1, &st);
    CHECK_EQ(st.no_model, 0u);
    CHECK_EQ(st.no_own_model, 1u);
    REQUIRE(drawer.types_without_own_model().size() == 1);
    CHECK(drawer.types_without_own_model()[0].reason == NoModelReason::BugholeState);
    // Einhänger: zuerst zu (dynamisches Loch vor dem Ausbruch: kein Modell), dann Ausbruch.
    BugholeDraw state{BugholeShape::Dynamic, BugholePhase::None};
    drawer.set_bughole_state([&state](const Unit&) { return std::optional<BugholeDraw>(state); });
    drawer.prepare(units);
    CHECK(!drawer.info(id)->loaded);
    state.phase = BugholePhase::Erupting;
    drawer.prepare(units);
    uint64_t tick = 1;
    drawer.tick(units, tick_time(1), tick++);
    std::optional<UnitDrawInfo> info = drawer.info(id);
    CHECK(info->loaded);
    CHECK_EQ(info->model, std::string("Export/Pows/dynamicbughole.pow"));
    CHECK_EQ(info->animation, std::string("bugholeopen"));
    CHECK_NEAR(info->speed, 0.3f, 1e-6);
    // Nach dem Ausbruch Zustand offen: das Bild bleibt (kein Neustart mit "close").
    for (int i = 0; i < 120; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    state.phase = BugholePhase::Open;
    drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("bugholeopen"));
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    (void)draw_once(drawer, units, view, tick, &st);
    CHECK_EQ(st.drawn, 1u);
    CHECK_EQ(st.no_own_model, 0u);
}

TEST("game: unit_draw Licht der Karte wirkt auf die Farben") {
    Scene sc("unit_draw_licht");
    UnitList units;
    const UnitId id = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Soldat"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    // Vorgabe: Grundfarbe 255, kein Licht (Eckpunktfarbe des Testmodells ist Weiß).
    const render::RecordingSceneSink plain = draw_once(drawer, units, view, 1);
    REQUIRE(plain.polygons.size() == 1);
    const render::Argb white = plain.polygons[0].vertices[0].colour;
    // Karte: Boden (128, 128, 128), Versatz wie C1M2 (-28, -34, -129).
    uint32_t ground = 0xff808080u;
    MapLight light;
    light.ground = [&ground](vec3, float) { return std::optional<uint32_t>(ground); };
    light.offset = level_light("C1M2")->offset;
    drawer.set_map_light(light);
    drawer.prepare(units);
    std::optional<UnitDrawInfo> info = drawer.info(id);
    CHECK(info->lit);
    CHECK_EQ(info->colour.x, 100.0f);
    CHECK_EQ(info->colour.y, 94.0f);
    CHECK_EQ(info->colour.z, 0.0f);
    const render::RecordingSceneSink lit = draw_once(drawer, units, view, 2);
    REQUIRE(lit.polygons.size() == 1);
    const render::Argb c = lit.polygons[0].vertices[0].colour;
    CHECK(c != white);
    CHECK_EQ((c >> 16) & 0xffu, 100u);
    CHECK_EQ((c >> 8) & 0xffu, 94u);
    CHECK_EQ(c & 0xffu, 0u);
    // Soldat auf hellerem Boden: Angleichung je Tick um höchstens 10 zum gestauchten Ziel.
    ground = 0xffffffffu;
    drawer.tick(units, tick_time(3), 3);
    info = drawer.info(id);
    CHECK_NEAR(info->colour.x,
               100.0f + 10.0f * (map_light_target(ground, light.offset).x - 100.0f) /
                            (map_light_target(ground, light.offset).z - 0.0f),
               1e-3);
    CHECK_NEAR(info->colour.z, 10.0f, 1e-3);
    for (int i = 0; i < 60; ++i) drawer.tick(units, tick_time(4), 4 + static_cast<uint64_t>(i));
    info = drawer.info(id);
    CHECK_NEAR(info->colour.z, map_light_target(ground, light.offset).z, 1e-3);
    // Zurück zur festen Farbe.
    drawer.clear_map_light();
    const render::RecordingSceneSink again = draw_once(drawer, units, view, 70);
    CHECK_EQ(again.polygons[0].vertices[0].colour, white);
}

TEST("game: unit_draw Objekte mit der Farbe der Welt statt vom Boden, Sonne auf jedes Modell") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Scene sc("unit_draw_objektlicht");
    UnitList units;
    const UnitId soldier = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {-3, 0, 0}, "Soldat"));
    Unit boat = make_unit(UnitKind::Object, kNoType, {3, 0, 0}, "RetBoat");
    const UnitId object = units.add(boat);
    UnitDrawer drawer(sc.lib, type_table());
    drawer.register_debug(reg);
    // Dunkler Boden unter dem Versatz von C1M6: vorher war das Rückholboot schwarz.
    MapLight light;
    light.ground = [](vec3, float) { return std::optional<uint32_t>(0xff303030u); };
    light.offset = level_light("C1M6")->offset;
    drawer.set_map_light(light);
    drawer.prepare(units);
    CHECK_EQ(drawer.info(soldier)->colour.x, 0.0f);  // Soldat: Bodenfarbe plus Versatz
    drawer.tick(units, tick_time(1), 1);
    // Ohne Tabelle der Welt: die feste Grundfarbe, nie die Bodenfarbe.
    CHECK(!drawer.info(object)->lit);
    CHECK_EQ(drawer.info(object)->colour.x, 255.0f);
    // Mit der Welt von C1M6: Objekt mit (164, 171, 160).
    light.scene = level_scene_light("c1m6");
    REQUIRE(light.scene != nullptr);
    drawer.set_map_light(light);
    drawer.prepare(units);
    for (int i = 0; i < 3; ++i) drawer.tick(units, tick_time(2), 2);
    const std::optional<UnitDrawInfo> o = drawer.info(object);
    CHECK(o->lit && o->world_colour);
    CHECK_EQ(o->colour.x, 164.0f);
    CHECK_EQ(o->colour.y, 171.0f);
    CHECK_EQ(o->colour.z, 160.0f);
    CHECK(!drawer.info(soldier)->world_colour);

    // Sonne: Fläche mit Normale +z, Grundfarbe plus Normale · Richtung mal Sonnenfarbe; von unten nichts.
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    const auto colour_of = [&](const LevelSceneLight& scene) {
        MapLight l = light;
        l.scene = &scene;
        drawer.set_map_light(l);
        drawer.prepare(units);
        UnitList only;
        const UnitId id = only.add(boat);
        UnitDrawer d2(sc.lib, type_table());
        d2.set_map_light(l);
        d2.prepare(only);
        d2.tick(only, tick_time(1), 1);
        const render::RecordingSceneSink s = draw_once(d2, only, view, 1);
        REQUIRE(s.polygons.size() == 1);
        REQUIRE(d2.info(id).has_value());
        return s.polygons[0].vertices[0].colour;
    };
    const LevelSceneLight above{"", {100.0f, 100.0f, 100.0f}, {100.0f, 40.0f, 0.0f}, {0.0f, 0.0f, 5.0f}};
    const LevelSceneLight below{"", {100.0f, 100.0f, 100.0f}, {100.0f, 40.0f, 0.0f}, {0.0f, 0.0f, -5.0f}};
    const LevelSceneLight slant{"", {100.0f, 100.0f, 100.0f}, {100.0f, 40.0f, 0.0f}, {3.0f, 0.0f, 4.0f}};
    CHECK_EQ(colour_of(above) & 0xffffffu, 0xc88c64u);  // (200, 140, 100)
    CHECK_EQ(colour_of(below) & 0xffffffu, 0x646464u);
    CHECK_EQ(colour_of(slant) & 0xffffffu, 0xb48464u);  // 0,8 davon: (180, 132, 100)
    // Debug: Farbe der Welt und Sonne.
    light.scene = level_scene_light("C1M6");
    drawer.set_map_light(light);
    drawer.prepare(units);
    debug::Output out;
    (*reg.find("unitdraw"))(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "objekte=164,171,160 sonne=180,180,100 richtung=0.70,-0.60,0.40"));
    CHECK(debug::contains_nocase(all, "farbe=164,171,160(welt)"));
}

TEST("game: unit_draw Felsen der Trümmer als Objekt mit dem Maßstab der Klasse 0xbc") {
    Scene sc("unit_draw_fels");
    const UnitDrawer drawer(sc.lib, type_table());
    Unit rock;
    rock.kind = UnitKind::Object;
    rock.model = "export/pows/ROCK02.pow";
    CHECK_NEAR(drawer.model_scale(rock), 1.4f, 1e-6);
    rock.model = "Export/Pows/Dropship.pow";
    CHECK_EQ(drawer.model_scale(rock), 1.0f);
}

TEST("game: unit_draw Licht der Welt je Level gleich der Exe (+0x34, +0x40, +0x4c)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    REQUIRE(level_scene_lights().size() == 25u);
    for (size_t i = 0; i < level_scene_lights().size(); ++i) {
        const LevelSceneLight& l = level_scene_lights()[i];
        const uint32_t e = kLevelTableAddress + static_cast<uint32_t>(i) * kLevelEntryBytes;
        CHECK_EQ(exe.cstring(exe.u32(e + 4)), std::string(l.level));
        CHECK_EQ(l.level, level_lights()[i].level);
        const std::pair<vec3, uint32_t> fields[] = {{l.object_colour, kLevelObjectColourOffset},
                                                    {l.sun_colour, kLevelSunColourOffset},
                                                    {l.sun_position, kLevelSunPositionOffset}};
        for (const auto& [v, off] : fields) {
            CHECK_NEAR(v.x, exe.f32(e + off), 1e-2);
            CHECK_NEAR(v.y, exe.f32(e + off + 4), 1e-2);
            CHECK_NEAR(v.z, exe.f32(e + off + 8), 1e-2);
        }
    }
    CHECK(level_scene_light("endgame") != nullptr);
    CHECK(level_scene_light("C9M9") == nullptr);
}

TEST("game: unit_draw Typen ohne eigenes Modell zählen getrennt, Debug nennt Typ, Grund und Licht") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Scene sc("unit_draw_ohne");
    UnitList units;
    units.add(structure_unit(kTypeGeothermal, {0, 0, 0}));
    units.add(structure_unit(kTypePopRed, {2, 0, 0}));  // Modelldatei fehlt im Temp-Ordner: fehlt wirklich
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {-2, 0, 0}, "Reid"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.register_debug(reg);
    Diagnostics diag;
    drawer.prepare(units, &diag);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    UnitDrawStats st;
    (void)draw_once(drawer, units, view, 1, &st);
    CHECK_EQ(st.drawn, 1u);
    CHECK_EQ(st.no_own_model, 1u);
    CHECK_EQ(st.no_model, 1u);
    REQUIRE(drawer.missing_types().size() == 1);
    CHECK_EQ(drawer.missing_types()[0].type, kTypePopRed);
    debug::Output out;
    (*reg.find("unitdraw"))(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "ohne_modell: 1\n"));
    CHECK(debug::contains_nocase(all, "ohne_eigenes_modell: 1\n"));
    CHECK(debug::contains_nocase(all, "ohne_modell_typ 44 ST_UNIT_TYPE_PE_POPTARGET_RED: 1"));
    CHECK(debug::contains_nocase(
        all,
        "ohne_eigenes_modell_typ 71 ST_UNIT_TYPE_PE_GEOTHERMAL_GENERATOR: 1 grund=kartenobjekt GeoThermalGenerator"));
    CHECK(debug::contains_nocase(all, "licht: fest grund=255,255,255 lichter=0"));
    CHECK(debug::contains_nocase(all, "regel=klappziel"));
    MapLight light;
    light.ground = [](vec3, float) { return std::optional<uint32_t>(0xff6d6f65u); };
    light.offset = {-28.0f, -34.0f, -129.0f};
    drawer.set_map_light(light);
    debug::Output out2;
    (*reg.find("unitdraw"))(debug::Args{}, out2);
    all.clear();
    for (const std::string& l : out2.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "licht: karte versatz=-28,-34,-129 lichter=0"));
}

// ---------------------------------------------------------------- Alle Typen der 25 Einsätze (mit Daten)

namespace {

// Art der Einheit wie mission::unit_kind (mission/units.cpp, Paket w7-einsatzstart); nachgebildet, weil der Test diese
// Datei nicht linkt.
UnitKind kind_of(TypeId t) {
    if (t >= 13 && t <= 28) return UnitKind::Bug;
    if ((t >= 92 && t <= 142) || (t >= 211 && t <= 213)) return UnitKind::Soldier;
    if (t == 201 || t == 198 || t == 199) return UnitKind::Vehicle;
    return UnitKind::Structure;
}

// Kartenobjekte mit Einheiten (mission_object_callbacks_register_4f0df0, Klassennamen 0x565b74 ff.; wie
// mission::feature_rules in mission/units.cpp).
struct FeatureType {
    std::string_view class_name;
    TypeId type;
};
constexpr FeatureType kFeatureTypes[] = {
    {"TelePort Gate", 0x3f}, {"Twin50 Base", 0xc6}, {"Twin80 Base", 0xc7}, {"GeoThermalGenerator", 0x47},
    {"Target Red", 44},      {"Target Green", 43},  {"Target Blue", 42}};

// Bugart der bh-Datei zum Typ wie pick_bug_type in mission/bugholes.cpp (weighted_pick_439bd0): Index + 0xd, 0x1b wird
// 0x1c.
TypeId bug_kind_type(int kind) {
    const int v = kind + 0xd;
    return static_cast<TypeId>(v == 0x1b ? 0x1c : v);
}

bool model_has_trace(const assets::PdoModel& m, std::string_view name) {
    for (const assets::PdoAnimation& a : m.animations)
        if (gfx::model_name_equal(a.name, name) && a.name.size() == name.size()) return true;
    return false;
}

}  // namespace

TEST("game: unit_draw Modelle aller Strukturen laden, Spurnamen in den Modellen") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    gfx::ModelLibrary lib(fs, [](std::string_view) -> render::TextureId { return 1; });
    auto load_ok = [&](std::string_view path) -> const assets::PdoModel* {
        auto id = lib.load(path);
        if (!id) {
            test::fail(__FILE__, __LINE__, std::string(path) + ": " + id.error());
            return nullptr;
        }
        return &lib.get(*id)->model;
    };
    for (const StructureModel& s : structure_models()) {
        for (const ModelRef& r : s.models) load_ok(r.path);
        for (const ModelRef& r : s.parts) load_ok(r.path);
        if (!s.damaged.path.empty()) load_ok(s.damaged.path);
    }
    for (const TypeId t : std::initializer_list<TypeId>{129, 130, 131}) load_ok(figure_model(t).path);
    const TraceNames traces = wound_traces();  // a local: GCC 13 reports a dangling reference for the temporary
    for (const TypeId t : std::initializer_list<TypeId>{0x7a, 0x78, 0x7b}) {
        if (const assets::PdoModel* m = load_ok(wounded_model(t).path))
            for (const std::string_view n : traces.names.first(1)) CHECK(model_has_trace(*m, n));
    }
    // Spuren, die die Regeln nach Namen suchen.
    for (const TypeId t : std::initializer_list<TypeId>{42, 43, 44}) {
        const StructureModel& s = *structure_model(t);
        const assets::PdoModel* m = load_ok(s.models[0].path);
        REQUIRE(m);
        CHECK(model_has_trace(*m, "up"));
        CHECK(model_has_trace(*m, "down"));
        const assets::PdoModel* d = load_ok(s.damaged.path);
        REQUIRE(d);
        CHECK(model_has_trace(*d, "Down"));
    }
    const assets::PdoModel* cage = load_ok(kBugCageModel.path);
    REQUIRE(cage);
    CHECK(model_has_trace(*cage, "open"));
    CHECK(model_has_trace(*cage, "close"));
    for (const BugholeModel& b : bughole_models()) {
        const assets::PdoModel* m = load_ok(b.model.path);
        REQUIRE(m);
        CHECK(model_has_trace(*m, "bugholeopen"));
    }
    const assets::PdoModel* dump = load_ok(structure_model(29)->models[0].path);
    REQUIRE(dump);
    CHECK(model_has_trace(*dump, "open"));
}

TEST("game: unit_draw alle Typen der 25 Einsätze mit Modell oder belegt ohne") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const TypeCatalog catalog(type_table());
    gfx::ModelLibrary lib(fs, [](std::string_view) -> render::TextureId { return 1; });
    auto attrs = load_db_attr(fs);
    REQUIRE(attrs);
    UnitDrawer drawer(lib, type_table());
    drawer.set_attributes(&*attrs);
    // Wanzenlöcher: Form aus dem Zustand des Einhängers; hier je Form ausgebrochen, damit jedes Modell geprüft wird.
    BugholeShape shape = BugholeShape::Dynamic;
    drawer.set_bughole_state(
        [&shape](const Unit&) { return std::optional<BugholeDraw>(BugholeDraw{shape, BugholePhase::Erupting}); });

    std::map<TypeId, std::set<std::string>> where;  // Typ -> Level
    std::set<BugholeShape> shapes;
    int features = 0, twins = 0;
    for (const mission::LevelEntry& level : mission::level_table()) {
        const std::string lname(level.name);
        Diagnostics diag;
        auto mf = mission::load_mission_files(fs, level, catalog, &diag);
        REQUIRE(mf);
        if (mf->placement)
            for (const mission::PlacementUnit& pu : mf->placement->units)
                if (pu.type >= 0) where[static_cast<TypeId>(pu.type)].insert(lname);
        if (!mf->bugholes.empty()) {
            where[kBugholeType].insert(lname);
            if (level.bughole_workers > 0) where[27].insert(lname);
        }
        for (const mission::MissionBughole& b : mf->bugholes) {
            if (!b.file.replaces_bug_types) where[26].insert(lname);  // Vorgabe warrior 100 (0x34b(0xd, 100))
            for (const mission::BugholeBugType& t : b.file.bug_types) where[bug_kind_type(t.kind)].insert(lname);
            if (b.file.num_workers && *b.file.num_workers > 0) where[27].insert(lname);
            for (const mission::BugholeDesignator& d : b.file.designators) {
                if (d.key == mission::BugholeKey::Cage) shapes.insert(BugholeShape::Cage);
                if (d.key == mission::BugholeKey::HopperCage) shapes.insert(BugholeShape::HopperCage);
                if (d.key == mission::BugholeKey::TrainingCage) shapes.insert(BugholeShape::TrainingCage);
                if (d.key == mission::BugholeKey::Queen) shapes.insert(BugholeShape::Queen);
            }
        }
        auto map = world::load_map_file(fs, level.name, &diag);
        REQUIRE(map);
        for (const world::Instance& in : map->instances) {
            std::string cls = in.model < map->models.size() ? map->models[in.model].class_name : std::string();
            if (cls.empty()) cls = in.class_name;
            for (const FeatureType& f : kFeatureTypes) {
                if (cls != f.class_name) continue;
                where[f.type].insert(lname);
                ++features;
                if (f.type == 0xc6 || f.type == 0xc7) ++twins;
            }
        }
    }
    shapes.insert(BugholeShape::Dynamic);
    // Strike-Team: alle Typen, die ein Soldat haben kann (Anzüge, Terraner), und die Typen der beiden Züge.
    for (TypeId t = 92; t <= 142; ++t) where[t].insert("strike-team");
    for (TypeId t = 211; t <= 213; ++t) where[t].insert("strike-team");
    for (const int slot : {game_data::kSlotInPlay, game_data::kSlotTraining}) {
        auto plt = game_data::load_platoon(fs, slot);
        if (!plt) continue;
        const PlatoonSoldiers soldiers = soldiers_from_platoon(*plt, catalog);
        for (const auto& s : soldiers)
            if (s) where[s->effective_type()].insert("zug");
    }
    // Skripte: Käfig C1M1A (c1m1a_create_bugcage_4e84e0).
    std::vector<Unit> probes;
    {
        Unit cage;
        cage.kind = UnitKind::Object;
        cage.model = std::string(kBugCageModel.path);
        probes.push_back(cage);
    }

    std::map<TypeId, NoModelReason> without;
    int checked = 0;
    auto check_unit = [&](const Unit& u, const std::string& what) {
        const std::string path = drawer.model_path(u);
        if (path.empty()) {
            const std::optional<NoModelReason> r = drawer.no_model_reason(u);
            if (!r)
                test::fail(__FILE__, __LINE__, what + ": kein Modell und kein Beleg");
            else
                without[u.type] = *r;
            return;
        }
        ++checked;
        if (!fs.exists(model_file_path(path))) {
            test::fail(__FILE__, __LINE__, what + ": Datei fehlt " + path);
            return;
        }
        auto id = lib.load(path, drawer.model_scale(u));
        if (!id) test::fail(__FILE__, __LINE__, what + ": " + path + " " + id.error());
    };
    for (const auto& [type, levels] : where) {
        Unit u = structure_unit(type, {}, kind_of(type));
        const std::string what =
            std::string(type_table()[static_cast<size_t>(type)].name) + " (" + *levels.begin() + ")";
        if (type == kBugholeType) {
            // Ohne Einhänger kein Modell (Beleg), mit Einhänger jede Form der Daten.
            const UnitDrawer plain(lib, type_table());
            CHECK(plain.model_path(u).empty());
            CHECK(plain.no_model_reason(u) == NoModelReason::BugholeState);
            for (const BugholeShape s : shapes) {
                shape = s;
                check_unit(u, what + " " + std::string(bughole_shape_name(s)));
            }
            continue;
        }
        check_unit(u, what);
        if (const StructureModel* s = structure_model(type); s && !s->damaged.path.empty()) {
            u.flags |= UnitDead;
            u.anim = UnitAnim::Die;
            check_unit(u, what + " zerstört");
        }
    }
    for (const Unit& u : probes) check_unit(u, u.model);
    CHECK(checked >= 60);
    CHECK(features > 0);
    // Erwartete Liste ohne eigenes Modell (Typen der Einsätze, Grund aus dem Klassencode, Belege in
    // unit_anim_table.cpp). Typ 0x22 läuft über den Einhänger und steht hier nicht.
    const std::map<TypeId, NoModelReason> expected = {
        {TypeId{30}, NoModelReason::MapObject},  // Snow Mound
        {TypeId{33}, NoModelReason::MapObject},  // Egg Fall
        {TypeId{63}, NoModelReason::HiddenEffect}, {TypeId{65}, NoModelReason::HiddenPlaceholder},
        {TypeId{71}, NoModelReason::MapObject},
    };
    for (const auto& [type, reason] : without) {
        const auto it = expected.find(type);
        if (it == expected.end() || it->second != reason)
            test::fail(__FILE__, __LINE__,
                       std::string("ohne Modell unerwartet: ") +
                           std::string(type_table()[static_cast<size_t>(type)].name) + " " +
                           std::string(no_model_reason_name(reason)));
    }
    for (const auto& [type, reason] : expected) {
        if (!without.count(type))
            test::fail(__FILE__, __LINE__,
                       std::string("erwartet ohne Modell, kommt nicht vor oder hat eins: ") +
                           std::string(type_table()[static_cast<size_t>(type)].name));
    }
    std::printf(
        "unit_draw: %zu Typen, %d Modelle geprüft, %zu ohne eigenes Modell, %d Kartenobjekte mit Einheit "
        "(Geschütze %d), %zu Formen der Wanzenlöcher\n",
        where.size(), checked, without.size(), features, twins, shapes.size());
}
