// Terrainnetz auf der CPU (world/terrain_mesh.h, Paket w5-terrainnetz): erfundene Karten mit 2 x 2 und 9 x 9 Zellen
// (Randkacheln), Konstanten gegen die Nvidia-Exe und alle 25 Karten der Installation (RESTTA_DATA).
#include "test.h"

#include "exe_image.h"

#include "assets/image.h"
#include "core/files.h"
#include "render/terrain_batch.h"
#include "world/frustum.h"
#include "world/heightfield.h"
#include "world/terrain_file.h"
#include "world/terrain_mesh.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

// Attrappe für TextureLookup: zählt Anfragen je Pfad, vergibt Kennungen ab 1, fehlende Pfade liefern kNoTexture.
struct FakeTextures {
    std::map<std::string, int> count;
    std::map<std::string, render::TextureId> ids;
    std::set<std::string> missing;
    render::TextureId next = 1;
    TextureLookup lookup() {
        return [this](std::string_view p) {
            const std::string s(p);
            ++count[s];
            if (missing.contains(s)) return render::kNoTexture;
            auto it = ids.find(s);
            if (it == ids.end()) it = ids.emplace(s, next++).first;
            return it->second;
        };
    }
};

// Erfundene Karte: Höhen aus einer festen Formel (0 bis knapp 20 m), Farben je Punkt verschieden, TSUR mit allen
// acht Ausrichtungen und drei Terrainmaterialien (dazu ein Objektmaterial dahinter).
MapFile make_map(uint32_t cx, uint32_t cy, vec3 offset = {}) {
    MapFile m;
    m.map = "testmap";
    TerrainFile& t = m.terrain;
    t.level = 2;
    t.cells_x = cx;
    t.cells_y = cy;
    t.step = kGridStep;
    t.offset = offset;
    const uint32_t px = t.points_x(), py = t.points_y();
    for (uint32_t y = 0; y < py; ++y)
        for (uint32_t x = 0; x < px; ++x) {
            t.heights.push_back(static_cast<float>((x * 7 + y * 13) % 41) * 0.475f);
            t.colours.push_back(0xff000000u | (x << 16) | (y << 8) | ((x + y) & 0xff));
        }
    for (uint32_t y = 0; y < cy; ++y)
        for (uint32_t x = 0; x < cx; ++x) {
            const uint32_t k = y * cx + x;
            t.surface.push_back(((k % 8) << 29) | ((k / 3) % 3));
        }
    t.terrain_materials = 3;
    const char* paths[] = {"tsource/_0.ppm", "tsource/_1.ppm", "tsource/_2.ppm", "tsource/obj.ppm"};
    for (uint32_t i = 0; i < 4; ++i) {
        Material mat;
        mat.id = i;
        mat.name = "_" + std::to_string(i) + ".bmp";
        mat.texture_count = 1;
        mat.texture_kind = 1;
        mat.texture = paths[i];
        m.materials.push_back(mat);
    }
    return m;
}

Heightfield make_field(const MapFile& m) {
    Heightfield f;
    const Status s = f.build(heightfield_desc(m.terrain));
    if (!s) test::fail(__FILE__, __LINE__, s.error());
    return f;
}

render::TerrainBatch build_ok(const MapFile& m, const Heightfield& f, FakeTextures& tex, Diagnostics* diag = nullptr) {
    auto r = build_terrain_batch(m, f, tex.lookup(), diag);
    if (!r) test::fail(__FILE__, __LINE__, r.error());
    REQUIRE(r.ok());
    return r.take();
}

// Zellen einer Kachel zeilenweise (Reihenfolge der Ecken).
std::vector<std::array<uint32_t, 2>> tile_cells(const render::TerrainBatch& b, const render::TerrainTile& t) {
    std::vector<std::array<uint32_t, 2>> out;
    const uint32_t x0 = t.tile_x * 8, y0 = t.tile_y * 8;
    for (uint32_t y = y0; y < std::min(y0 + 8, b.cells_y); ++y)
        for (uint32_t x = x0; x < std::min(x0 + 8, b.cells_x); ++x) out.push_back({x, y});
    return out;
}

using Tri = std::array<float, 9>;
Tri tri_of(vec3 a, vec3 b, vec3 c) {
    return {a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z};
}

float cross_z(vec3 a, vec3 b, vec3 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

using Cells = std::vector<std::array<uint32_t, 2>>;

// Eine Karte mit ihrem Netz und der Attrappe, die die Texturen vergeben hat.
struct BatchCase {
    const MapFile& m;
    const Heightfield& f;
    const render::TerrainBatch& b;
    const FakeTextures& tex;
};

// Ecken einer Kachel: Lage, Höhe, UV, Farbe, Randbyte; Hüllkasten der Kachel.
void check_tile_vertices(const Heightfield& f, const render::TerrainBatch& b, const render::TerrainTile& t,
                         const Cells& cells) {
    vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (size_t c = 0; c < cells.size(); ++c) {
        const uint32_t cx = cells[c][0], cy = cells[c][1];
        const uint32_t orient = surface_orientation(f.cell_surface(cx, cy));
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) {
                const render::TerrainVertex& v = b.vertices[t.first_vertex + c * 25 + static_cast<size_t>(i * 5 + j)];
                const uint32_t gx = cx * 4 + static_cast<uint32_t>(j), gy = cy * 4 + static_cast<uint32_t>(i);
                CHECK_EQ(v.pos.x, static_cast<float>(gx) * f.step() + f.offset().x);
                CHECK_EQ(v.pos.y, static_cast<float>(gy) * f.step() + f.offset().y);
                CHECK_EQ(v.pos.z, f.point_height(gx, gy) + f.offset().z);
                CHECK(v.uv_detail == surface_uv(orient, i, j));
                // Großtextur: u = (x & 7)/8 + j/32, v = 1 - (y & 7)/8 - i/32 (fn_543820, D3D
                // 0x1000dc80/0x1000d970).
                CHECK_EQ(v.uv_base.x, static_cast<float>((cx & 7) * 4 + static_cast<uint32_t>(j)) / 32.0f);
                CHECK_EQ(v.uv_base.y, 1.0f - static_cast<float>((cy & 7) * 4 + static_cast<uint32_t>(i)) / 32.0f);
                CHECK_EQ(v.colour, f.point_colour(gx, gy));
                CHECK_EQ(v.edge_fade, f.edge_fade(gx, gy));
                lo = {std::min(lo.x, v.pos.x), std::min(lo.y, v.pos.y), std::min(lo.z, v.pos.z)};
                hi = {std::max(hi.x, v.pos.x), std::max(hi.y, v.pos.y), std::max(hi.z, v.pos.z)};
            }
    }
    CHECK(t.box_min == lo);
    CHECK(t.box_max == hi);
}

// detail zerlegt den Bereich von base genau, jede Textur ein Aufruf.
void check_detail_order(const render::TerrainTile& t) {
    uint32_t at = t.base.first_index;
    std::set<render::TextureId> seen;
    for (const render::TerrainDraw& d : t.detail) {
        CHECK_EQ(d.first_index, at);
        CHECK(d.index_count > 0);
        CHECK_EQ(d.index_count % 3, 0u);
        CHECK(seen.insert(d.texture).second);  // jede Textur ein Aufruf
        at += d.index_count;
    }
    CHECK_EQ(at, t.base.first_index + t.base.index_count);
}

// Gezeichnete Dreiecke einer Kachel: innerhalb einer Zelle, von oben gegen den Uhrzeigersinn, Textur der Zelle.
std::vector<Tri> drawn_triangles(const BatchCase& bc, const render::TerrainTile& t, const Cells& cells) {
    const render::TerrainBatch& b = bc.b;
    std::vector<Tri> got;
    for (const render::TerrainDraw& d : t.detail) {
        for (uint32_t k = d.first_index; k < d.first_index + d.index_count; k += 3) {
            const uint32_t i0 = b.indices[k], i1 = b.indices[k + 1], i2 = b.indices[k + 2];
            CHECK(i0 < t.vertex_count && i1 < t.vertex_count && i2 < t.vertex_count);
            if (i0 >= t.vertex_count || i1 >= t.vertex_count || i2 >= t.vertex_count) continue;
            CHECK(i0 / 25 == i1 / 25 && i0 / 25 == i2 / 25);  // Dreieck innerhalb einer Zelle
            const auto& cell = cells[i0 / 25];
            const uint32_t mat = surface_material(bc.f.cell_surface(cell[0], cell[1]));
            CHECK_EQ(d.texture, bc.tex.ids.at(surface_texture_path(bc.m.map, bc.m.materials[mat])));
            const vec3 a = b.vertices[t.first_vertex + i0].pos, bb = b.vertices[t.first_vertex + i1].pos,
                       c = b.vertices[t.first_vertex + i2].pos;
            CHECK(cross_z(a, bb, c) > 0.0f);
            got.push_back(tri_of(a, bb, c));
        }
    }
    return got;
}

// Dreiecke der Zellen nach square_triangles, Ecken umgekehrt.
std::vector<Tri> grid_triangles(const Heightfield& f, const Cells& cells) {
    std::vector<Tri> want;
    for (const auto& cell : cells)
        for (uint32_t sy = cell[1] * 4; sy < cell[1] * 4 + 4; ++sy)
            for (uint32_t sx = cell[0] * 4; sx < cell[0] * 4 + 4; ++sx)
                for (const auto& st : f.square_triangles(sx, sy)) want.push_back(tri_of(st[0], st[2], st[1]));
    return want;
}

// Jede Datei genau einmal angefragt, und genau die gebrauchten.
void check_requested_once(const MapFile& m, const Heightfield& f, const FakeTextures& tex) {
    std::set<std::string> expect;
    for (uint32_t cy = 0; cy < m.terrain.cells_y; ++cy)
        for (uint32_t cx = 0; cx < m.terrain.cells_x; ++cx) {
            expect.insert(big_texture_path(m.map, cx, cy));
            expect.insert(surface_texture_path(m.map, m.materials[surface_material(f.cell_surface(cx, cy))]));
        }
    CHECK_EQ(tex.count.size(), expect.size());
    for (const auto& [path, n] : tex.count) {
        CHECK_EQ(n, 1);
        CHECK(expect.count(path) == 1);
    }
}

// Alle Abnahmeprüfungen ohne Daten an einer Karte.
void check_batch(const MapFile& m, const Heightfield& f, const render::TerrainBatch& b, const FakeTextures& tex) {
    const BatchCase bc{m, f, b, tex};
    const uint32_t tx = (m.terrain.cells_x + 7) / 8, ty = (m.terrain.cells_y + 7) / 8;
    CHECK_EQ(b.cells_x, m.terrain.cells_x);
    CHECK_EQ(b.cells_y, m.terrain.cells_y);
    REQUIRE(b.tiles.size() == static_cast<size_t>(tx) * ty);
    CHECK_EQ(b.vertices.size(), static_cast<size_t>(m.terrain.cells_x) * m.terrain.cells_y * 25);
    CHECK_EQ(b.indices.size(), static_cast<size_t>(m.terrain.cells_x) * m.terrain.cells_y * 32 * 3);

    uint32_t next_vertex = 0, next_index = 0;
    for (size_t ti = 0; ti < b.tiles.size(); ++ti) {
        const render::TerrainTile& t = b.tiles[ti];
        CHECK_EQ(t.tile_x, static_cast<uint32_t>(ti % tx));
        CHECK_EQ(t.tile_y, static_cast<uint32_t>(ti / tx));
        const auto cells = tile_cells(b, t);
        const uint32_t w = std::min(8u, m.terrain.cells_x - t.tile_x * 8);
        const uint32_t h = std::min(8u, m.terrain.cells_y - t.tile_y * 8);
        CHECK_EQ(cells.size(), static_cast<size_t>(w) * h);
        CHECK_EQ(t.first_vertex, next_vertex);
        CHECK_EQ(t.vertex_count, static_cast<uint32_t>(cells.size() * 25));
        CHECK(t.vertex_count <= 65536u);
        next_vertex += t.vertex_count;
        check_tile_vertices(f, b, t, cells);

        // Indizes: base umfasst den Bereich der Kachel, detail zerlegt ihn genau.
        CHECK_EQ(t.base.first_index, next_index);
        CHECK_EQ(t.base.index_count, static_cast<uint32_t>(cells.size() * 32 * 3));
        next_index += t.base.index_count;
        CHECK_EQ(t.base.texture, tex.ids.at(big_texture_path(m.map, t.tile_x * 8, t.tile_y * 8)));
        check_detail_order(t);

        // Dreiecke: gleich square_triangles (Ecken umgekehrt), von oben gegen den Uhrzeigersinn, Textur der Zelle.
        std::vector<Tri> got = drawn_triangles(bc, t, cells);
        std::vector<Tri> want = grid_triangles(f, cells);
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end());
        CHECK(got == want);
    }
    CHECK_EQ(next_vertex, static_cast<uint32_t>(b.vertices.size()));
    CHECK_EQ(next_index, static_cast<uint32_t>(b.indices.size()));
    check_requested_once(m, f, tex);
}

}  // namespace

TEST("world: Texturpfade der Großtextur (x zuerst) und der Oberfläche") {
    CHECK_EQ(big_texture_path("c1m1a", 0, 0), std::string("Export/Terrain/c1m1a/tsource/mar0000128.ppm"));
    CHECK_EQ(big_texture_path("c1m1a", 7, 7), std::string("Export/Terrain/c1m1a/tsource/mar0000128.ppm"));
    CHECK_EQ(big_texture_path("c1m1a", 29, 19), std::string("Export/Terrain/c1m1a/tsource/mar0302128.ppm"));
    CHECK_EQ(big_texture_path("c2m3", 8, 63), std::string("Export/Terrain/c2m3/tsource/mar0107128.ppm"));
    Material mat;
    mat.texture_count = 1;
    mat.texture = "tsource/_0.ppm";
    CHECK_EQ(surface_texture_path("c1m1a", mat), std::string("Export/Terrain/c1m1a/tsource/_0.ppm"));
    mat.texture_count = 0;
    CHECK(surface_texture_path("c1m1a", mat).empty());
}

TEST("world: Terrainnetz 2 x 2 Zellen (eine Kachel)") {
    const MapFile m = make_map(2, 2);
    const Heightfield f = make_field(m);
    FakeTextures tex;
    Diagnostics diag;
    const render::TerrainBatch b = build_ok(m, f, tex, &diag);
    CHECK(diag.empty());
    CHECK(!b.empty());
    REQUIRE(b.tiles.size() == 1);
    CHECK_EQ(b.tiles[0].vertex_count, 100u);
    CHECK_EQ(b.tiles[0].base.index_count, 4u * 32u * 3u);
    check_batch(m, f, b, tex);
}

TEST("world: Terrainnetz 9 x 9 Zellen (Randkacheln) mit Versatz") {
    const MapFile m = make_map(9, 9, {3.0f, -2.0f, 1.5f});
    const Heightfield f = make_field(m);
    FakeTextures tex;
    Diagnostics diag;
    const render::TerrainBatch b = build_ok(m, f, tex, &diag);
    CHECK(diag.empty());
    REQUIRE(b.tiles.size() == 4);
    CHECK_EQ(b.tiles[0].vertex_count, 64u * 25u);
    CHECK_EQ(b.tiles[1].vertex_count, 8u * 25u);  // Spalte 8
    CHECK_EQ(b.tiles[2].vertex_count, 8u * 25u);  // Zeile 8
    CHECK_EQ(b.tiles[3].vertex_count, 25u);       // Ecke
    // Vier Großtexturen, die Kachel (1, 0) nimmt mar0100.
    CHECK_EQ(b.tiles[1].base.texture, tex.ids.at("Export/Terrain/testmap/tsource/mar0100128.ppm"));
    CHECK_EQ(b.tiles[2].base.texture, tex.ids.at("Export/Terrain/testmap/tsource/mar0001128.ppm"));
    check_batch(m, f, b, tex);
}

TEST("world: Terrainnetz Oberflächen-UV für alle acht Ausrichtungen") {
    MapFile m = make_map(8, 1);
    for (uint32_t k = 0; k < 8; ++k) m.terrain.surface[k] = (k << 29) | 1u;
    const Heightfield f = make_field(m);
    FakeTextures tex;
    const render::TerrainBatch b = build_ok(m, f, tex);
    for (uint32_t k = 0; k < 8; ++k)
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) {
                const vec2 uv = b.vertices[k * 25 + static_cast<size_t>(i * 5 + j)].uv_detail;
                CHECK(uv == surface_uv(k, i, j));
            }
    // Regel aus grid_tables_init_543c70 an zwei Ecken nachgerechnet: Ausrichtung 1 (Drehung) bei Zeile 0, Spalte 4
    // ergibt X = 1 - 0, Y = 1, also (1, 0); Ausrichtung 6 (beide Spiegel) bei Zeile 0, Spalte 0 ergibt (1, 0).
    CHECK(b.vertices[1 * 25 + 4].uv_detail == (vec2{1.0f, 0.0f}));
    CHECK(b.vertices[6 * 25 + 0].uv_detail == (vec2{1.0f, 0.0f}));
    CHECK(b.vertices[0 * 25 + 0].uv_detail == (vec2{0.0f, 1.0f}));
    check_batch(m, f, b, tex);
}

TEST("world: Terrainnetz Großtextur ohne Sprung an Zellgrenzen") {
    const MapFile m = make_map(9, 9);
    const Heightfield f = make_field(m);
    FakeTextures tex;
    const render::TerrainBatch b = build_ok(m, f, tex);
    // In Kachel 0: gleiche Lage ergibt gleiche Großtextur-UV, auch über Zellgrenzen.
    const render::TerrainTile& t = b.tiles[0];
    std::map<std::pair<float, float>, vec2> uv_at;
    size_t shared = 0;
    for (uint32_t k = 0; k < t.vertex_count; ++k) {
        const render::TerrainVertex& v = b.vertices[t.first_vertex + k];
        const auto key = std::make_pair(v.pos.x, v.pos.y);
        const auto it = uv_at.find(key);
        if (it == uv_at.end())
            uv_at.emplace(key, v.uv_base);
        else {
            CHECK(it->second == v.uv_base);
            ++shared;
        }
    }
    CHECK(shared > 0);
    CHECK_EQ(uv_at.size(), static_cast<size_t>(33 * 33));
    // Die Großtextur deckt die Kachel genau: u von 0 bis 1 nach x, v von 1 bis 0 nach y.
    CHECK(b.vertices[t.first_vertex].uv_base == (vec2{0.0f, 1.0f}));
    CHECK(b.vertices[t.first_vertex + 63 * 25 + 24].uv_base == (vec2{1.0f, 0.0f}));
    // Erste Zelle der nächsten Kachel beginnt wieder bei u = 0.
    CHECK(b.vertices[b.tiles[1].first_vertex].uv_base == (vec2{0.0f, 1.0f}));
}

TEST("world: Terrainnetz Material ohne Verweis nimmt die Textur der vorigen Zelle (ORIGINAL)") {
    MapFile m = make_map(4, 1);
    m.materials[1].texture_count = 0;
    m.materials[1].texture.clear();
    // Zellen: Material 1 (noch keine Textur geladen), 0, 1, 2.
    m.terrain.surface = {1u, 0u | (3u << 29), 1u, 2u};
    const Heightfield f = make_field(m);
    FakeTextures tex;
    Diagnostics diag;
    const render::TerrainBatch b = build_ok(m, f, tex, &diag);
    size_t pow_error = 0;
    for (const auto& d : diag) pow_error += d.code == "0x5ad4d0" ? 1u : 0u;
    CHECK_EQ(pow_error, 1u);  // einmal je Material
    const render::TextureId t0 = tex.ids.at("Export/Terrain/testmap/tsource/_0.ppm");
    const render::TextureId t2 = tex.ids.at("Export/Terrain/testmap/tsource/_2.ppm");
    CHECK(!tex.ids.contains("Export/Terrain/testmap/tsource/_1.ppm"));
    // Textur je Zelle aus den Zeichenaufrufen: Zelle 0 kNoTexture (ABWEICHUNG), Zelle 2 die von Zelle 1.
    std::map<uint32_t, render::TextureId> cell_tex;
    for (const auto& d : b.tiles[0].detail)
        for (uint32_t k = d.first_index; k < d.first_index + d.index_count; ++k)
            cell_tex[b.indices[k] / 25] = d.texture;
    CHECK_EQ(cell_tex.at(0), render::kNoTexture);
    CHECK_EQ(cell_tex.at(1), t0);
    CHECK_EQ(cell_tex.at(2), t0);
    CHECK_EQ(cell_tex.at(3), t2);
    // Geordnet nach Textur: kNoTexture, t0 (Zellen 1 und 2), t2.
    REQUIRE(b.tiles[0].detail.size() == 3);
    CHECK_EQ(b.tiles[0].detail[0].texture, render::kNoTexture);
    CHECK_EQ(b.tiles[0].detail[1].index_count, 2u * 96u);
}

TEST("world: Terrainnetz Diagnosen für fehlende Dateien und Material außerhalb") {
    MapFile m = make_map(9, 2);
    m.terrain.surface[0] = 3u;   // Objektmaterial: außerhalb der Terrainmaterialien
    m.terrain.surface[1] = 77u;  // außerhalb der ganzen Tabelle
    const Heightfield f = make_field(m);
    FakeTextures tex;
    tex.missing.insert("Export/Terrain/testmap/tsource/_2.ppm");
    tex.missing.insert("Export/Terrain/testmap/tsource/mar0100128.ppm");
    Diagnostics diag;
    const render::TerrainBatch b = build_ok(m, f, tex, &diag);
    size_t missing = 0, outside = 0;
    for (const auto& d : diag) {
        if (d.text.find("fehlt") != std::string::npos) ++missing;
        if (d.text.find("außerhalb") != std::string::npos) ++outside;
    }
    CHECK_EQ(missing, 2u);
    CHECK_EQ(outside, 2u);
    CHECK_EQ(b.tiles[1].base.texture, render::kNoTexture);
    for (const auto& [path, n] : tex.count) CHECK_EQ(n, 1);
    CHECK(!tex.count.contains("Export/Terrain/testmap/tsource/obj.ppm"));
}

TEST("world: Terrainnetz Fehler bei leerem oder fremdem Höhenfeld") {
    const MapFile m = make_map(2, 2);
    FakeTextures tex;
    const Heightfield empty;
    CHECK(!build_terrain_batch(m, empty, tex.lookup()).ok());
    const Heightfield other = make_field(make_map(3, 2));
    CHECK(!build_terrain_batch(m, other, tex.lookup()).ok());
    CHECK(tex.count.empty());
}

TEST("world: visible_tiles gegen eine Pyramide von Hand") {
    // 9 x 9 Zellen = 180 m: Kachel 0 x und y in [0, 160], 1 x in [160, 180], 2 y in [160, 180], 3 die Ecke.
    const MapFile m = make_map(9, 9);
    const Heightfield f = make_field(m);
    FakeTextures tex;
    const render::TerrainBatch b = build_ok(m, f, tex);
    std::vector<uint32_t> out{99, 98};

    // Schmale Kamera bei x = 170 südlich der Karte, Blick nach +y in Höhe 10 m: nur die Spalte x 160..180.
    FrustumCamera cam;
    cam.eye = {170.0f, -50.0f, 10.0f};
    cam.forward = {0.0f, 1.0f, 0.0f};
    cam.hfov = deg_to_rad(4.0f);
    cam.vfov = deg_to_rad(4.0f);
    cam.far_m = 500.0f;
    visible_tiles(b, Frustum::from_camera(cam), out);
    CHECK(out == (std::vector<uint32_t>{1, 3}));

    // Blick nach -y: nichts.
    cam.forward = {0.0f, -1.0f, 0.0f};
    visible_tiles(b, Frustum::from_camera(cam), out);
    CHECK(out.empty());

    // Ferne Ebene vor der Karte: nichts.
    cam.forward = {0.0f, 1.0f, 0.0f};
    cam.far_m = 40.0f;
    visible_tiles(b, Frustum::from_camera(cam), out);
    CHECK(out.empty());

    // Weite Kamera hoch über der Mitte, Blick nach unten: alles.
    FrustumCamera top;
    top.eye = {90.0f, 90.0f, 300.0f};
    top.forward = {0.0f, 0.0f, -1.0f};
    top.up = {0.0f, 1.0f, 0.0f};
    top.hfov = deg_to_rad(60.0f);
    top.vfov = deg_to_rad(60.0f);
    visible_tiles(b, Frustum::from_camera(top), out);
    CHECK(out == (std::vector<uint32_t>{0, 1, 2, 3}));

    // Ebenen von Hand: x > 165 und y < 150 trifft nur Kachel 1; dazu z > 30 (über allen Höhen) nichts.
    Frustum hand;
    hand.add_plane({1.0f, 0.0f, 0.0f}, 165.0f);
    hand.add_plane({0.0f, -1.0f, 0.0f}, -150.0f);
    visible_tiles(b, hand, out);
    CHECK(out == (std::vector<uint32_t>{1}));
    hand.add_plane({0.0f, 0.0f, 1.0f}, 30.0f);
    visible_tiles(b, hand, out);
    CHECK(out.empty());
}

TEST("world: Terrainnetz Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x5ad254), std::string("tsource/mar%02d%02d128.ppm"));  // fn_543820
    CHECK_EQ(exe.f32(0x55c55c), 0.125f);                                         // Zellversatz der Großtextur
    CHECK_EQ(exe.f32(0x55ca10), 0.03125f);                                       // u-Schritt der ersten Tabelle
    CHECK_EQ(exe.f32(0x55ca14), -0.03125f);                                      // v-Schritt der ersten Tabelle
    CHECK_EQ(exe.f32(0x55c418), 0.25f);                                          // Schritt der Oberflächen-UV
    CHECK_EQ(exe.cstring(0x5ad4d0).rfind("POW ERROR: The terrain pow file [%s] has a missing texture", 0), size_t{0});
}

namespace {

// Attrappe: Kennung nur für vorhandene Dateien (files::FileSystem::find), sonst kNoTexture.
struct FileTextures {
    const files::FileSystem& fs;
    std::map<std::string, int> count;
    std::set<std::string> lower;
    render::TextureId next = 1;
    TextureLookup lookup() {
        return [this](std::string_view p) {
            const std::string s(p);
            ++count[s];
            std::string l = s;
            std::transform(l.begin(), l.end(), l.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            lower.insert(l);
            return fs.find(s) ? next++ : render::kNoTexture;
        };
    }
};

struct BatchTotals {
    double total = 0.0, slowest = 0.0;
    size_t requests = 0, tiles = 0, vertices = 0, diagnostics = 0, no_ref = 0;
};

// Höchstens 65536 Ecken je Kachel, jeder Index innerhalb seiner Kachel.
void check_tile_indices(const render::TerrainBatch& b, const char* name) {
    for (const auto& t : b.tiles) {
        CHECK(t.vertex_count <= 65536u);
        for (uint32_t k = t.base.first_index; k < t.base.first_index + t.base.index_count; ++k)
            if (b.indices[k] >= t.vertex_count) {
                test::fail(__FILE__, __LINE__, std::string(name) + ": Index außerhalb der Kachel");
                break;
            }
    }
}

// Jede Datei genau einmal angefragt (auch ohne Groß-/Kleinschreibung), jede vorhanden oder als Diagnose.
void check_requests(const FileTextures& tex, const Diagnostics& diag) {
    CHECK_EQ(tex.lower.size(), tex.count.size());
    for (const auto& [path, n] : tex.count) {
        CHECK_EQ(n, 1);
        if (!tex.fs.find(path)) {
            bool listed = false;
            for (const auto& d : diag) listed = listed || d.text.find(path) != std::string::npos;
            CHECK(listed);
        }
    }
}

// Netz einer Karte der Installation bauen und prüfen; Summen für die Ausgabe.
void check_map_batch(const files::FileSystem& fs, const char* name, BatchTotals& totals) {
    auto mr = load_map_file(fs, name);
    if (!mr) test::fail(__FILE__, __LINE__, std::string(name) + ": " + mr.error());
    REQUIRE(mr.ok());
    const MapFile& m = *mr;
    Heightfield f;
    REQUIRE(f.build(heightfield_desc(m.terrain)).ok());
    for (uint32_t i = 0; i < m.terrain.terrain_materials && i < m.materials.size(); ++i)
        totals.no_ref += surface_texture_path(m.map, m.materials[i]).empty() ? 1u : 0u;

    FileTextures tex{fs};
    const TextureLookup lookup = tex.lookup();
    Diagnostics diag;
    const auto t0 = std::chrono::steady_clock::now();
    auto br = build_terrain_batch(m, f, lookup, &diag);
    const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    totals.total += sec;
    totals.slowest = std::max(totals.slowest, sec);
    if (!br) test::fail(__FILE__, __LINE__, std::string(name) + ": " + br.error());
    REQUIRE(br.ok());
    const render::TerrainBatch& b = *br;
    const size_t want_tiles = static_cast<size_t>((m.terrain.cells_x + 7) / 8) * ((m.terrain.cells_y + 7) / 8);
    CHECK_EQ(b.tiles.size(), want_tiles);
    CHECK_EQ(b.vertices.size(), static_cast<size_t>(m.terrain.cells_x) * m.terrain.cells_y * 25);
    check_tile_indices(b, name);
    check_requests(tex, diag);
    for (const auto& d : diag) std::printf("             %s: %s %s\n", name, d.code.c_str(), d.text.c_str());
    totals.requests += tex.count.size();
    totals.tiles += b.tiles.size();
    totals.vertices += b.vertices.size();
    totals.diagnostics += diag.size();
}

}  // namespace

TEST("world: Terrainnetz aller 25 Karten") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const char* const maps[] = {"c1m1a", "c1m1b", "c1m1c", "c1m1d", "c1m2", "c1m3", "c1m4",   "c1m5", "c1m6",
                                "c1m7",  "c2m1",  "c2m2",  "c2m3",  "c2m4", "c2m5", "c2m6",   "c2m7", "c3m1",
                                "c3m2",  "c3m3",  "c3m4",  "c3m5",  "c3m6", "c3m7", "endgame"};
    const files::FileSystem fs(dir);
    BatchTotals totals;
    for (const char* name : maps) check_map_batch(fs, name, totals);
    std::printf(
        "             25 Karten: %zu Kacheln, %zu Ecken, %zu Texturen, %zu Diagnosen, %zu Terrainmaterialien "
        "ohne Verweis; Bauzeit %.3f s (langsamste Karte %.3f s)\n",
        totals.tiles, totals.vertices, totals.requests, totals.diagnostics, totals.no_ref, totals.total,
        totals.slowest);
}

namespace {

// Surface textures of a map, one per terrain material; empty if one is missing or broken.
std::vector<assets::Image> surface_images(const files::FileSystem& fs, const MapFile& map) {
    std::vector<assets::Image> images;
    for (uint32_t i = 0; i < map.terrain.terrain_materials; ++i) {
        const auto bytes = fs.read_all(surface_texture_path(map.map, map.materials[i]));
        if (!bytes) return {};
        auto img = assets::decode_ppm(*bytes);
        if (!img) return {};
        images.push_back(std::move(*img));
    }
    return images;
}

// RGB of a cell (TSUR value) at the grid point (row, col), limited to the last texel.
std::array<int, 3> cell_texel(const std::vector<assets::Image>& images, uint32_t cell, int row, int col) {
    const assets::Image& img = images[cell & 0x1fffffffu];
    const vec2 uv = surface_uv(cell >> 29, row, col);
    const int x = std::min(static_cast<int>(uv.x * static_cast<float>(img.width)), img.width - 1);
    const int y = std::min(static_cast<int>(uv.y * static_cast<float>(img.height)), img.height - 1);
    const size_t at = static_cast<size_t>((y * img.width + x) * img.channels());
    return {img.pixels[at], img.pixels[at + 1], img.pixels[at + 2]};
}

int texel_distance(const std::array<int, 3>& a, const std::array<int, 3>& b) {
    return std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]);
}

// Mean difference per channel (0..255) between neighbouring cells along their common borders. flip changes the
// reading of the orientation bits, 0 is the one of the original.
double border_mismatch(const TerrainFile& t, const std::vector<assets::Image>& images, uint32_t flip) {
    long long sum = 0, count = 0;
    for (uint32_t i = 0; i < (t.cells_x * (t.cells_y - 1)); ++i) {
        if (i % t.cells_x == t.cells_x - 1) continue;
        const uint32_t cell = t.surface[i] ^ (flip << 29);
        const uint32_t east = t.surface[i + 1] ^ (flip << 29);
        const uint32_t north = t.surface[i + t.cells_x] ^ (flip << 29);
        for (int k = 0; k <= 4; ++k) {
            sum += texel_distance(cell_texel(images, cell, k, 4), cell_texel(images, east, k, 0));
            sum += texel_distance(cell_texel(images, cell, 4, k), cell_texel(images, north, 0, k));
            count += 6;
        }
    }
    return static_cast<double>(sum) / static_cast<double>(count);
}

}  // namespace

// RST-3896: the cell borders visible in C1M7 are in the original textures. Checks that no other reading of the
// orientation bits makes neighbouring cells fit better than surface_uv, and that the rest is in the files.
TEST("world: C1M7 surface textures fit best with the orientation of the original") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto map = load_map_file(fs, "c1m7");
    REQUIRE(map.ok());
    const std::vector<assets::Image> images = surface_images(fs, *map);
    REQUIRE(!images.empty());
    const double original = border_mismatch(map->terrain, images, 0);
    CHECK(original > 1.0);  // not zero: the borders do not match in the files themselves
    for (uint32_t flip = 1; flip < 8; ++flip) CHECK(original < border_mismatch(map->terrain, images, flip));
    std::printf("             border mismatch %.1f of 255\n", original);
}
