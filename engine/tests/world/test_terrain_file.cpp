// Kartendatei (world/terrain_file.h) mit erfundenen Dateien: Felder, Einheiten, Zuordnung der Instanzen,
// Diagnosen und Fehler, dobjsample.dat. Echte Karten in test_world_maps.cpp.
#include "test.h"

#include "core/binary.h"
#include "core/files.h"
#include "data/pow.h"
#include "world/heightfield.h"
#include "world/object_class_table.h"
#include "world/sphere_tree.h"
#include "world/terrain_file.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

// Schreiber

struct W {
    std::vector<uint8_t> b;
    W& u32(uint32_t v) {
        for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>(v >> (8 * i)));
        return *this;
    }
    W& i32(int32_t v) { return u32(static_cast<uint32_t>(v)); }
    W& f32(float v) { return u32(std::bit_cast<uint32_t>(v)); }
    W& chars(std::string_view s, size_t n) {
        for (size_t i = 0; i < n; ++i) b.push_back(i < s.size() ? static_cast<uint8_t>(s[i]) : 0);
        return *this;
    }
    W& zeros(size_t n) {
        b.insert(b.end(), n, 0);
        return *this;
    }
};

struct SynEntry {
    std::string tag;
    std::vector<uint8_t> data;
};
struct SynBlock {
    std::string tag;
    std::vector<SynEntry> entries;
};

void put32(std::vector<uint8_t>& b, size_t at, uint32_t v) {
    store_le32(b.data() + at, v);
}

// POW-Datei wie der Exporter (Aufbau in data/pow.h).
std::vector<uint8_t> build_pow(const std::vector<SynBlock>& blocks) {
    std::vector<uint8_t> b(data::kPowHeaderSize, 0);
    const std::string_view name = "terrain.ter";
    std::copy(name.begin(), name.end(), b.begin());
    put32(b, 0x128, 0x130);
    uint32_t total = 0;
    for (const SynBlock& blk : blocks) {
        const size_t bp = b.size();
        b.resize(bp + data::kPowBlockHeaderSize, 0);
        std::copy(blk.tag.begin(), blk.tag.begin() + 4, b.begin() + static_cast<std::ptrdiff_t>(bp + 8));
        uint32_t len = 0;
        for (const SynEntry& e : blk.entries) {
            const size_t ep = b.size();
            b.resize(ep + data::kPowEntryHeaderSize, 0);
            std::copy(e.tag.begin(), e.tag.begin() + 4, b.begin() + static_cast<std::ptrdiff_t>(ep + 4));
            put32(b, ep + 8, static_cast<uint32_t>(e.data.size()));
            put32(b, ep + 0xc, static_cast<uint32_t>(ep + data::kPowEntryHeaderSize));
            b.insert(b.end(), e.data.begin(), e.data.end());
            len += static_cast<uint32_t>(data::kPowEntryHeaderSize + e.data.size());
            ++total;
        }
        put32(b, bp + 0xc, len);
        put32(b, bp + 0x10, static_cast<uint32_t>(blk.entries.size()));
        put32(b, bp + 0x14, static_cast<uint32_t>(bp + data::kPowBlockHeaderSize));
    }
    put32(b, 0x100, static_cast<uint32_t>(b.size() - data::kPowHeaderSize));
    put32(b, 0x104, static_cast<uint32_t>(blocks.size()));
    put32(b, 0x108, total);
    return b;
}

// Einträge

constexpr uint32_t kCellsX = 2, kCellsY = 1, kPointsX = 9, kPointsY = 5;

std::vector<uint8_t> teri(uint32_t cx = kCellsX, uint32_t cy = kCellsY, uint32_t mats = 2, int32_t off_x = 0) {
    W w;
    w.chars("z:/projects/star", 16).u32(2).u32(cx).u32(cy).u32(500).i32(off_x).i32(0).i32(-100).u32(mats);
    return w.b;
}
std::vector<uint8_t> tzfd(uint32_t count = kPointsX * kPointsY) {
    W w;
    w.u32(count);
    for (uint32_t k = 0; k < count; ++k) w.f32(static_cast<float>(k) * 10.0f);  // cm
    return w.b;
}
std::vector<uint8_t> tsur(const std::vector<uint32_t>& cells = {0u | (1u << 29), 1u}) {
    W w;
    w.zeros(0x14).u32(static_cast<uint32_t>(cells.size()));
    for (const uint32_t c : cells) w.u32(c);
    return w.b;
}
std::vector<uint8_t> mats(uint32_t id, std::string_view name, std::string_view tex, uint32_t refs = 1) {
    W w;
    w.u32(id).chars(name, 64);
    for (const uint32_t v : {0x7f7f7fu, 0x070707u, 0xffffffu, 1u, 2u, 3u}) w.u32(v);
    w.u32(refs);
    // Verweis in der Datei: i32 Art, char[256] Pfad (0x104 Byte).
    for (uint32_t i = 0; i < refs; ++i) w.i32(i == 0 ? 1 : 0).chars(i == 0 ? tex : "tsource/zweit.ppm", 256);
    return w.b;
}

struct Geo {
    std::vector<vec3> pos;  // cm
    std::vector<std::array<uint32_t, 3>> faces;
};

// Name und Klasse eines Modells bzw. einer Instanz (je char[20] in FOBJ und FOBI).
struct Names {
    std::string_view name;
    std::string_view cls;
};

constexpr float kModelRadiusCm = 5000.0f;  // Modellkugel jedes erfundenen FOBJ

// FOBJ mit Kugelbaum: je Fläche ein Blatt, dann paarweise von vorn zusammengefasst, Wurzel zuletzt.
std::vector<uint8_t> fobj(const Names& model, uint32_t parts, uint32_t index, const Geo& g) {
    struct N {
        int32_t face;
        Sphere s;
        int32_t parent = -1, c0 = -1, c1 = -1;
    };
    std::vector<N> nodes;
    std::deque<int32_t> q;
    // Ein Fall setzt absichtlich einen Eckpunktindex außerhalb; die Hilfskugel nimmt dann den letzten Punkt.
    const auto point = [&g](uint32_t i) { return g.pos[std::min<size_t>(i, g.pos.size() - 1)]; };
    for (uint32_t f = 0; f < g.faces.size(); ++f) {
        const vec3 a = point(g.faces[f][0]), b = point(g.faces[f][1]), c = point(g.faces[f][2]);
        const vec3 m = (a + b + c) / 3.0f;
        const float r = std::max(distance(m, a), std::max(distance(m, b), distance(m, c))) + 1.0f;
        nodes.push_back({static_cast<int32_t>(f), {m, r}});
        q.push_back(static_cast<int32_t>(f));
    }
    while (q.size() > 1) {
        const int32_t a = q.front();
        q.pop_front();
        const int32_t b = q.front();
        q.pop_front();
        const int32_t id = static_cast<int32_t>(nodes.size());
        Sphere s = merge_spheres(nodes[static_cast<size_t>(a)].s, nodes[static_cast<size_t>(b)].s);
        s.radius += 1.0f;
        nodes.push_back({-1, s, -1, a, b});
        nodes[static_cast<size_t>(a)].parent = id;
        nodes[static_cast<size_t>(b)].parent = id;
        q.push_back(id);
    }
    W w;
    w.chars(model.name, 20).chars(model.cls, 20).u32(7).u32(parts).u32(index).u32(0).u32(0).zeros(16);
    w.u32(static_cast<uint32_t>(g.pos.size())).u32(static_cast<uint32_t>(g.faces.size())).u32(3).u32(1);
    w.u32(static_cast<uint32_t>(nodes.size()));
    w.f32(100).f32(200).f32(300).f32(400);          // Teilkugel (cm)
    w.f32(10).f32(20).f32(30).f32(kModelRadiusCm);  // Modellkugel (cm)
    for (const vec3& p : g.pos) w.f32(p.x).f32(p.y).f32(p.z).f32(0.25f).f32(0.75f);
    for (size_t i = 0; i < g.pos.size(); ++i) w.f32(0).f32(0).f32(1);
    for (const auto& f : g.faces) w.i32(-1).f32(0).f32(0).f32(1).u32(0x80000001u).u32(f[0]).u32(f[1]).u32(f[2]);
    for (size_t i = 0; i < nodes.size(); ++i) {
        const N& n = nodes[i];
        w.i32(static_cast<int32_t>(i)).i32(n.face).f32(n.s.center.x).f32(n.s.center.y).f32(n.s.center.z);
        w.f32(n.s.radius).i32(n.parent).i32(n.c0).i32(n.c1);
    }
    return w.b;
}

// Kehrmatrix in der FOBI: aus der Matrix gerechnet oder die Einheitsmatrix.
enum class StoredInverse { Computed, Identity };

struct FobiSpec {
    std::string_view name;
    std::string_view cls;
    uint32_t id = 0;
    mat4 to_world;
    std::vector<uint32_t> colours;
    uint32_t parts = 1;
    StoredInverse inverse_kind = StoredInverse::Computed;
};

// FOBI mit Matrix (Engine-Form, Verschiebung in m) und Farben je Teil.
std::vector<uint8_t> fobi(const FobiSpec& f) {
    const mat4 inv = f.inverse_kind == StoredInverse::Computed ? inverse(f.to_world) : mat4{};
    W w;
    w.chars(f.name, 20).chars(f.cls, 20).u32(7).u32(f.parts).u32(f.id);
    // Datei: dieselben 16 Werte, Verschiebung in cm (matrix_from_file stellt nur die Einheit um).
    for (int i = 0; i < 16; ++i) w.f32(i >= 12 && i <= 14 ? f.to_world.m[i] * 100.0f : f.to_world.m[i]);
    for (int i = 0; i < 16; ++i) w.f32(i >= 12 && i <= 14 ? inv.m[i] * 100.0f : inv.m[i]);
    for (const uint32_t c : f.colours) w.u32(c);
    return w.b;
}

const Geo quad_geo{{{0, 0, 0}, {1000, 0, 0}, {1000, 1000, 0}, {0, 1000, 0}}, {{0, 1, 2}, {0, 2, 3}}};
const Geo tri_geo{{{0, 0, 0}, {500, 0, 0}, {0, 500, 0}}, {{0, 1, 2}}};

std::vector<SynBlock> sample_blocks() {
    const mat4 box1 = mat4::translate({50.0f, 10.0f, 2.0f});
    const mat4 box2 = mat4::translate({20.0f, 15.0f, 1.0f}) * mat4::rotate_z(deg_to_rad(30.0f));
    const mat4 tower = mat4::translate({5.0f, 5.0f, 0.0f});
    return {
        {"TERR", {{"TERI", teri()}, {"TZFD", tzfd()}, {"TSUR", tsur()}}},
        {"FOBF",
         {{"FOBJ", fobj({"Box01", "Building"}, 1, 0, quad_geo)},
          {"FOBI", fobi({"Box01", "Building", 1, box1, {1, 2, 3, 4}})},
          {"FOBI", fobi({"Box02", "Building", 2, box2, {5, 6, 7, 8}})}}},
        {"FOBF",
         {{"FOBJ", fobj({"Sky01", "sky"}, 1, 0, tri_geo)}, {"FOBI", fobi({"Sky01", "sky", 3, mat4{}, {9, 9, 9}})}}},
        {"FOBF",
         {{"FOBJ", fobj({"Tower", "Tree"}, 2, 1, tri_geo)},
          {"FOBJ", fobj({"Tower", "Tree"}, 2, 0, quad_geo)},
          {"FOBI", fobi({"Tower01", "Tree", 4, tower, {11, 12, 13, 14, 21, 22, 23}, 2})}}},
        {"MATF",
         {{"MATS", mats(0, "_0.bmp", "tsource/_0.ppm")},
          {"MATS", mats(20, "_1.bmp", "tsource/_1.ppm", 2)},
          {"MATS", mats(5, "lightbox", "", 0)}}},
    };
}

bool has_code(const Diagnostics& d, std::string_view code) {
    return std::any_of(d.begin(), d.end(), [&](const Diagnostic& x) { return x.code == code; });
}
bool has_text(const Diagnostics& d, std::string_view part) {
    return std::any_of(d.begin(), d.end(), [&](const Diagnostic& x) { return x.text.find(part) != std::string::npos; });
}

Result<MapFile> parse(const std::vector<SynBlock>& blocks, Diagnostics* diag) {
    return parse_terrain_ter(build_pow(blocks), diag);
}

std::vector<uint8_t> bytes_of(std::string_view s) {
    return {s.begin(), s.end()};
}

// Gitter und Zellen der Beispielkarte.
void check_sample_terrain(const MapFile& m) {
    const TerrainFile& t = m.terrain;
    CHECK_EQ(t.level, 2u);
    CHECK_EQ(t.cells_x, kCellsX);
    CHECK_EQ(t.cells_y, kCellsY);
    CHECK_EQ(t.points_x(), kPointsX);
    CHECK_EQ(t.points_y(), kPointsY);
    CHECK_NEAR(t.step, 5.0f, 0.0);
    CHECK_NEAR(t.offset.z, -1.0f, 1e-6);
    CHECK_EQ(t.terrain_materials, 2u);
    REQUIRE(t.heights.size() == kPointsX * kPointsY);
    CHECK_EQ(t.heights[3], 30.0f * 0.01f);  // genau einmal mal 0.01f
    CHECK_EQ(t.surface.size(), 2u);
    CHECK_EQ(surface_orientation(t.surface[0]), 1u);
    CHECK(t.colours.empty());  // ohne dobjsample.dat
}

// MATS der Beispielkarte.
void check_sample_materials(const MapFile& m) {
    REQUIRE(m.materials.size() == 3u);
    CHECK_EQ(m.materials[1].id, 20u);
    CHECK_EQ(m.materials[1].name, std::string("_1.bmp"));
    CHECK_EQ(m.materials[1].values[0], 0x7f7f7fu);
    CHECK_EQ(m.materials[1].texture_count, 2u);
    CHECK_EQ(m.materials[1].texture, std::string("tsource/_1.ppm"));  // ORIGINAL: nur der erste Verweis
    CHECK_EQ(m.materials[1].texture_kind, 1);
    CHECK(!m.materials[2].has_texture());
    // Längen wie in den Karten: 0x164 Byte mit einem Verweis, 0x268 mit zweien.
    CHECK_EQ(mats(0, "a", "b").size(), size_t{0x164});
    CHECK_EQ(mats(0, "a", "b", 2).size(), size_t{0x268});
}

// Modelle der Beispielkarte in der Reihenfolge des Anlegens; Teile nach FOBJ+0x30 einsortiert.
void check_sample_models(const MapFile& m) {
    REQUIRE(m.models.size() == 3u);
    CHECK_EQ(m.models[0].name, std::string("Box01"));
    CHECK_EQ(m.models[1].class_name, std::string("sky"));
    const Model& tower = m.models[2];
    REQUIRE(tower.parts.size() == 2u);
    CHECK(tower.parts[0].loaded && tower.parts[1].loaded);
    CHECK_EQ(tower.parts[0].vertices.size(), 4u);
    CHECK_EQ(tower.parts[1].vertices.size(), 3u);
    CHECK_EQ(tower.key, 7u);
    CHECK_NEAR(tower.bounds.radius, 50.0f, 1e-5);
    CHECK_NEAR(tower.bounds.center.y, 0.2f, 1e-6);
    const ModelPart& q = m.models[0].parts[0];
    CHECK_NEAR(q.bounds.radius, 4.0f, 1e-5);
    CHECK_NEAR(q.vertices[1].pos.x, 10.0f, 1e-5);
    CHECK_NEAR(q.vertices[1].uv.y, 0.75f, 0.0);
    CHECK_EQ(q.faces.size(), 2u);
    CHECK_EQ(q.faces[0].material, -1);
    CHECK_EQ(q.faces[1].flags, 0x80000001u);
    CHECK_EQ(q.faces[1].index[2], 3u);
    REQUIRE(q.nodes.size() == 3u);
    CHECK_EQ(q.nodes[2].child[0], 0);
    CHECK_EQ(q.nodes[2].parent, -1);
    CHECK(q.nodes[2].sphere.radius > 9.0f && q.nodes[2].sphere.radius < 11.0f);  // in m
}

// Instanzen der Beispielkarte: Box02 gehört zum Modell ihres Blocks (Box01), obwohl ihr Name anders ist.
void check_sample_instances(const MapFile& m) {
    REQUIRE(m.instances.size() == 4u);
    CHECK_EQ(m.instances[1].name, std::string("Box02"));
    CHECK_EQ(m.instances[1].model, 0u);
    CHECK_EQ(m.instances[1].id, 2u);
    CHECK_EQ(m.instances[3].model, 2u);
    CHECK_NEAR(m.instances[0].to_world.at(0, 3), 50.0f, 1e-4);
    CHECK_NEAR(m.instances[0].to_local.at(0, 3), -50.0f, 1e-4);
    CHECK(near_equal(m.instances[1].to_world * m.instances[1].to_local, mat4{}, 1e-5f));
    CHECK_NEAR(m.instances[1].scale, 1.0f, 1e-6);
    REQUIRE(m.instances[3].colours.size() == 2u);
    CHECK_EQ(m.instances[3].colours[0].size(), 4u);
    CHECK_EQ(m.instances[3].colours[1][2], 23u);
}

void check_cell_material_diagnostics() {
    auto blocks = sample_blocks();
    blocks[0].entries[0].data = teri(kCellsX, kCellsY, 3);
    blocks[0].entries[2].data = tsur({2u, 7u});
    Diagnostics d;
    REQUIRE(parse(blocks, &d).ok());
    CHECK_EQ(std::count_if(d.begin(), d.end(), [](const Diagnostic& x) { return x.code == "0x5ad4d0"; }), 2);
}

void check_fobj_too_long() {
    auto blocks = sample_blocks();
    blocks[1].entries[0].data.push_back(0);  // ein Byte zu lang: Diagnose, Teil bleibt
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(has_text(d, "nach der Formel"));
    CHECK(r->models[0].parts[0].loaded);
}

void check_fobj_too_short() {
    auto blocks = sample_blocks();
    auto& data = blocks[1].entries[0].data;
    data.resize(data.size() - 4);  // zu kurz: Teil übergangen
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(!r->models[0].parts[0].loaded);
    CHECK(r->models[0].parts[0].faces.empty());
}

void check_fobj_vertex_index() {
    auto blocks = sample_blocks();
    Geo g = quad_geo;
    g.faces[1][2] = 9;  // Eckpunkt außerhalb
    blocks[1].entries[0].data = fobj({"Box01", "Building"}, 1, 0, g);
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(has_text(d, "Eckpunktindex"));
    CHECK(!r->models[0].parts[0].loaded);
}

void check_fobj_tree_loop() {
    auto blocks = sample_blocks();
    auto& data = blocks[1].entries[0].data;
    // Wurzel (Knoten 2) zeigt auf sich selbst: Lauf würde nicht enden.
    const size_t root = data.size() - kFobjNodeSize;
    put32(data, root + 0x1c, 2);
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(has_text(d, "Kugelbaum"));
    CHECK(r->models[0].parts[0].loaded);
    CHECK(r->models[0].parts[0].nodes.empty());
}

void check_fobj_part_index() {
    auto blocks = sample_blocks();
    blocks[3].entries[0].data = fobj({"Tower", "Tree"}, 2, 5, tri_geo);
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(has_text(d, "Teilindex"));
    CHECK(!r->models[2].parts[1].loaded);
}

void check_fobi_parts_and_colours() {
    auto blocks = sample_blocks();
    blocks[1].entries[1].data = fobi({"Box01", "Building", 1, mat4{}, {1, 2, 3, 4}, 3});
    blocks[1].entries[2].data = fobi({"Box02", "Building", 2, mat4{}, {5, 6}});
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(has_text(d, "3 Teile"));
    CHECK_EQ(r->instances[0].colours.size(), 1u);
    CHECK(has_text(d, "kürzer als 0xb4"));
    CHECK_EQ(r->instances[1].colours[0][1], 6u);
    CHECK_EQ(r->instances[1].colours[0][3], 0u);
}

void check_fobi_unequal_scale() {
    auto blocks = sample_blocks();
    blocks[1].entries[1].data = fobi({"Box01", "Building", 1, mat4::scale({1.0f, 1.5f, 1.0f}), {1, 2, 3, 4}});
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(has_code(d, "0x5ad5e0"));
    CHECK(has_code(d, "0x5ad57c"));
    CHECK_NEAR(r->instances[0].scale, 1.5f, 1e-6);
}

// Gleichmäßig 1.05: Achsen gleich (keine 0x5ad5e0), aber Werte über 1.0001 (0x5ad57c).
void check_fobi_uniform_scale() {
    auto blocks = sample_blocks();
    blocks[1].entries[1].data = fobi({"Box01", "Building", 1, mat4::scale({1.05f, 1.05f, 1.05f}), {1, 2, 3, 4}});
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK(!has_code(d, "0x5ad5e0"));
    CHECK(has_code(d, "0x5ad57c"));
}

// Nullmatrix: Skalierung 1 (fn_546480 bei Achslänge 0).
void check_fobi_zero_matrix() {
    auto blocks = sample_blocks();
    mat4 zero;
    for (float& v : zero.m) v = 0.0f;
    blocks[1].entries[1].data = fobi({"Box01", "Building", 1, zero, {1, 2, 3, 4}, 1, StoredInverse::Identity});
    auto r = parse(blocks, nullptr);
    REQUIRE(r.ok());
    CHECK_EQ(r->instances[0].scale, 1.0f);
}

void check_fobi_without_fobj() {
    auto blocks = sample_blocks();
    blocks.insert(blocks.begin() + 1, SynBlock{"FOBF", {{"FOBI", fobi({"Lost", "Tree", 9, mat4{}, {}})}}});
    Diagnostics d;
    auto r = parse(blocks, &d);
    REQUIRE(r.ok());
    CHECK_EQ(r->instances.size(), 4u);
    CHECK(has_text(d, "kein FOBJ davor"));
}

}  // namespace

TEST("world: terrain.ter Felder, Einheiten und Matrizen") {
    Diagnostics diag;
    auto r = parse(sample_blocks(), &diag);
    if (!r) test::fail(__FILE__, __LINE__, r.error());
    REQUIRE(r.ok());
    const MapFile& m = *r;
    CHECK(diag.empty());
    for (const Diagnostic& d : diag) test::fail(__FILE__, __LINE__, d.code + ": " + d.text);

    check_sample_terrain(m);
    check_sample_materials(m);
    check_sample_models(m);
    check_sample_instances(m);
}

TEST("world: Höhenfeld und Kugelbaum aus der Kartendatei") {
    auto r = parse(sample_blocks(), nullptr);
    REQUIRE(r.ok());
    Heightfield h;
    REQUIRE(h.build(heightfield_desc(r->terrain)).ok());
    CHECK_NEAR(*h.height_at(5.0f, 0.0f), 0.1f - 1.0f, 1e-5);  // Punkt (1, 0): 10 cm, Versatz z -100 cm

    Diagnostics diag;
    const InstanceLeaves leaves = instance_leaves(*r, &diag);
    // Himmel per strcmpi ("sky" = "Sky") ausgenommen; die Klassentabelle vergleicht dagegen mit Groß-/Kleinschreibung
    // und kennt "sky" nicht (Diagnose 0x585790).
    CHECK_EQ(leaves.sky, 2);
    REQUIRE(leaves.spheres.size() == 3u);
    CHECK_EQ(leaves.instances[0], 0u);
    CHECK_EQ(leaves.instances[1], 1u);
    CHECK_EQ(leaves.instances[2], 3u);
    CHECK_EQ(leaves.masks[0], 0xf7u);
    CHECK_EQ(leaves.masks[2], 0x6au);
    CHECK(has_code(diag, "0x585790"));
    // Kugel: Modellmitte (0.1, 0.2, 0.3) verschoben, Radius mal Skalierung.
    CHECK_NEAR(leaves.spheres[0].center.x, 50.1f, 1e-4);
    CHECK_NEAR(leaves.spheres[0].center.z, 2.3f, 1e-4);
    CHECK_NEAR(leaves.spheres[0].radius, 50.0f, 1e-4);
    SphereTree tree;
    tree.build(leaves.spheres, leaves.masks);
    CHECK_EQ(tree.leaf_count(), 3u);
}

TEST("world: terrain.ter Fehler bei unbrauchbarer Datei") {
    auto blocks = sample_blocks();
    // Kein POW.
    CHECK(!parse_terrain_ter(bytes_of("kaputt"), nullptr).ok());
    // Kein TERI.
    auto b1 = blocks;
    b1[0].entries.erase(b1[0].entries.begin());
    CHECK(!parse(b1, nullptr).ok());
    // TERI zu kurz.
    auto b2 = blocks;
    b2[0].entries[0].data.resize(0x2c);
    CHECK(!parse(b2, nullptr).ok());
    // Höhenzahl passt nicht.
    auto b3 = blocks;
    b3[0].entries[1].data = tzfd(44);
    CHECK(!parse(b3, nullptr).ok());
    // TZFD kürzer als seine Anzahl.
    auto b4 = blocks;
    b4[0].entries[1].data.resize(20);
    CHECK(!parse(b4, nullptr).ok());
    // Zellzahl passt nicht.
    auto b5 = blocks;
    b5[0].entries[2].data = tsur({1, 2, 3});
    CHECK(!parse(b5, nullptr).ok());
    // Keine Instanz außer dem Himmel.
    const std::vector<SynBlock> only_sky = {blocks[0], blocks[2], blocks[4]};
    const auto r = parse(only_sky, nullptr);
    CHECK(!r.ok());
    CHECK(r.error().find("0x585394") != std::string::npos);
}

TEST("world: terrain.ter Diagnosen für Überstandenes") {
    // Terrainzelle auf Material ohne Textur und außerhalb der Tabelle (0x5ad4d0).
    check_cell_material_diagnostics();
    // FOBJ: falsche Länge, Index außerhalb, kaputter Baum, Teilindex außerhalb.
    check_fobj_too_long();
    check_fobj_too_short();
    check_fobj_vertex_index();
    check_fobj_tree_loop();
    check_fobj_part_index();
    // FOBI: mehr Teile als das Modell, Farben zu kurz.
    check_fobi_parts_and_colours();
    // Achsen ungleich skaliert (0x5ad5e0) und nicht orthonormal (0x5ad57c); Skalierung ist die größte Achse.
    check_fobi_unequal_scale();
    check_fobi_uniform_scale();
    check_fobi_zero_matrix();
    // FOBI ohne FOBJ davor wird übergangen.
    check_fobi_without_fobj();
}

TEST("world: Modelle über Blöcke zusammengeführt, höchstens 500") {
    // list_e4_find_slot_546140: gleiches Paar (Name, Klasse) in zwei Blöcken ist ein Modell; gleicher Name mit
    // anderer Klasse ein neues.
    {
        const std::vector<SynBlock> blocks = {
            {"TERR", {{"TERI", teri()}, {"TZFD", tzfd()}, {"TSUR", tsur()}}},
            {"FOBF", {{"FOBJ", fobj({"M", "Tree"}, 2, 0, quad_geo)}}},
            {"FOBF",
             {{"FOBJ", fobj({"M", "Tree"}, 2, 1, tri_geo)},
              {"FOBI", fobi({"M1", "Tree", 1, mat4{}, {1, 2, 3, 4, 5, 6, 7}, 2})}}},
            {"FOBF",
             {{"FOBJ", fobj({"M", "Rock"}, 1, 0, tri_geo)}, {"FOBI", fobi({"M2", "Rock", 2, mat4{}, {1, 2, 3}})}}},
        };
        Diagnostics d;
        auto r = parse(blocks, &d);
        REQUIRE(r.ok());
        REQUIRE(r->models.size() == 2u);
        CHECK(r->models[0].parts[0].loaded && r->models[0].parts[1].loaded);
        CHECK_EQ(r->instances[0].model, 0u);
        CHECK_EQ(r->instances[1].model, 1u);
        CHECK(has_text(d, "kein MATF"));
    }
    {
        std::vector<SynBlock> blocks = {{"TERR", {{"TERI", teri()}, {"TZFD", tzfd()}, {"TSUR", tsur()}}}};
        for (int i = 0; i < 502; ++i) {
            const std::string name = "M" + std::to_string(i);
            blocks.push_back({"FOBF",
                              {{"FOBJ", fobj({name, "Rock"}, 1, 0, tri_geo)},
                               {"FOBI", fobi({name, "Rock", static_cast<uint32_t>(i), mat4{}, {1, 2, 3}})}}});
        }
        Diagnostics d;
        auto r = parse(blocks, &d);
        REQUIRE(r.ok());
        CHECK_EQ(r->models.size(), static_cast<size_t>(kMaxModels));
        CHECK_EQ(r->instances.size(), static_cast<size_t>(kMaxModels));
        CHECK(has_text(d, "mehr als 500"));
    }
}

TEST("world: dobjsample.dat Kopf und Farben wie fn_544720") {
    // Bild 3 x 2 für ein Gitter 9 x 5: am Rand begrenzt.
    std::vector<uint8_t> f = bytes_of("3 2\n");
    for (uint8_t i = 0; i < 6; ++i) {
        f.push_back(static_cast<uint8_t>(0x10 + i));
        f.push_back(static_cast<uint8_t>(0x20 + i));
        f.push_back(static_cast<uint8_t>(0x30 + i));
    }
    Diagnostics d;
    const auto s = parse_point_samples(f, &d);
    REQUIRE(s.ok());
    CHECK(d.empty());
    CHECK_EQ(s->width, 3u);
    CHECK_EQ(s->height, 2u);
    CHECK_EQ(s->rgb.size(), 18u);
    const auto c = point_colours(*s, kPointsX, kPointsY);
    REQUIRE(c.size() == kPointsX * kPointsY);
    CHECK_EQ(c[0], 0xff102030u);
    CHECK_EQ(c[1], 0xff112131u);
    CHECK_EQ(c[2], 0xff122232u);
    CHECK_EQ(c[8], 0xff122232u);                 // x begrenzt auf 2
    CHECK_EQ(c[kPointsX + 1], 0xff142434u);      // Zeile 1
    CHECK_EQ(c[4 * kPointsX + 8], 0xff152535u);  // x und y begrenzt

    // ORIGINAL: Das Leerzeichen am Ende von " %d %d " verschluckt ein Bildbyte, das wie Leerraum aussieht.
    std::vector<uint8_t> g = bytes_of("1 1\n");
    for (int v : {0x20, 0x0a, 0x41, 0x42, 0x43}) g.push_back(static_cast<uint8_t>(v));
    const auto sg = parse_point_samples(g, nullptr);
    CHECK_EQ(sg->rgb.size(), 3u);
    CHECK_EQ(point_colours(*sg, 1, 1)[0], 0xff414243u);

    // Kopf unlesbar: Breite und Höhe 0, alle Punkte schwarz (Puffer mit Nullen), Diagnose.
    Diagnostics d2;
    const auto bad = parse_point_samples(bytes_of("xx"), &d2);
    REQUIRE(bad.ok());
    CHECK_EQ(d2.size(), 1u);
    CHECK_EQ(bad->width, 0u);
    const auto cb = point_colours(*bad, kPointsX, kPointsY);
    CHECK(std::all_of(cb.begin(), cb.end(), [](uint32_t v) { return v == kMissingPointColour; }));

    // Datei kürzer als ihr Kopf sagt: fread liest, was da ist, der Rest bleibt schwarz.
    std::vector<uint8_t> h = bytes_of("2 1 ");
    for (int v : {0x01, 0x02, 0x03, 0x04}) h.push_back(static_cast<uint8_t>(v));
    const auto ch = point_colours(*parse_point_samples(h, nullptr), 2, 1);
    CHECK_EQ(ch[0], 0xff010203u);
    CHECK_EQ(ch[1], 0xff040000u);

    // Höchstens so viele Bildpunkte wie Gitterpunkte (terrain_load_4efc80): Bild 4 x 2 für ein Gitter 2 x 1 nimmt
    // die ersten beiden Pixel; ABWEICHUNG: ein Pixel hinter dem Puffer wäre schwarz statt Speicherinhalt.
    std::vector<uint8_t> k = bytes_of("4 2\n");
    for (uint8_t i = 1; i <= 24; ++i) k.push_back(i);
    const auto ck = point_colours(*parse_point_samples(k, nullptr), 2, 1);
    CHECK_EQ(ck[0], 0xff010203u);
    CHECK_EQ(ck[1], 0xff040506u);
    const auto cwide = point_colours(*parse_point_samples(k, nullptr), 2, 2);  // Zeile 1 liegt hinter dem Puffer
    CHECK_EQ(cwide[2], kMissingPointColour);
}

TEST("world: Karte über die Dateischicht") {
    const std::string dir = test::temp_dir("w3_terrain");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_all("export/terrain/test/terrain.ter", build_pow(sample_blocks())));
    // Ohne dobjsample.dat: Diagnose, Farben leer.
    Diagnostics d;
    auto r = load_map_file(fs, "test", &d);
    REQUIRE(r.ok());
    CHECK_EQ(r->map, std::string("test"));
    CHECK(r->terrain.colours.empty());
    CHECK(has_code(d, "dobjsample.dat"));
    // Mit dobjsample.dat (Pfad aus "Export/Terrain/%s", gefunden ohne Groß-/Kleinschreibung).
    std::vector<uint8_t> f = bytes_of("9 5\n");
    for (uint32_t i = 0; i < kPointsX * kPointsY; ++i) {
        f.push_back(static_cast<uint8_t>(i));
        f.push_back(0x80);
        f.push_back(0xff);
    }
    REQUIRE(fs.write_all("export/terrain/test/dobjsample.dat", f));
    Diagnostics d2;
    r = load_map_file(fs, "test", &d2);
    REQUIRE(r.ok());
    CHECK(d2.empty());
    CHECK_EQ(r->terrain.sample_width, 9u);
    REQUIRE(r->terrain.colours.size() == kPointsX * kPointsY);
    CHECK_EQ(r->terrain.colours[10], 0xff0a80ffu);
    CHECK_EQ(map_path("c1m1a", "terrain.ter"), std::string("Export/Terrain/c1m1a/terrain.ter"));
    // Fehlende Karte: Fehler mit Pfad.
    const auto missing = load_map_file(fs, "fehlt", nullptr);
    CHECK(!missing.ok());
    CHECK(missing.error().find("Export/Terrain/fehlt/terrain.ter") != std::string::npos);
}
