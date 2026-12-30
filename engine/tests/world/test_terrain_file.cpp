// Kartendatei (world/terrain_file.h) mit erfundenen Dateien: Felder, Einheiten, Zuordnung der Instanzen,
// Diagnosen und Fehler, dobjsample.dat. Echte Karten in test_world_maps.cpp.
#include "terrain_writer.h"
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
using namespace test::terrain;

namespace {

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
