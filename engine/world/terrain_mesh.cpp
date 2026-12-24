// Terrainnetz auf der CPU (world/terrain_mesh.h; docs/engine/welt-terrain.md 3.2, 4.1, Arbeitspaket W7).
//
// Belege am Nachbau (src/re/game/text_54.cpp, src/d3d/game/*.cpp) und an der Nvidia-Exe:
//
// Großtextur: fn_543820 STTA 0x543820 baut den Namen mit sprintf(0x5ad254 "tsource/mar%02d%02d128.ppm", x >> 3,
// y >> 3); die erste Zahl ist x (Zellspalte), die zweite y (Zellzeile). Die Dateien bestätigen es: c1m1a hat 30 x 20
// Zellen und mar0000 bis mar0302 (erste Zahl bis 3, zweite bis 2).
//
// Zellversatz und v-Richtung der Großtextur (welt-terrain.md 7 Frage 1): fn_543820 legt in die Zelle +0x28 =
// (x & 7) · 0.125 und +0x2c = (y & 7) · 0.125 (0x55c55c = 0.125). terrain_fill_patch_dual_1000dc80 D3D 0x1000dc80
// nimmt daraus [0x100bb280] = Zelle+0x28 und [0x100bb29c] = 1.0 - Zelle+0x2c. record_fill_dual_1000d970 D3D
// 0x1000d970 schreibt je Ecke a (a = i · 5 + j, Zeile i in y, Spalte j in x) u = [0x100bb280] + Quelle+0 und
// v = [0x100bb29c] + Quelle+4, Quelle = Terrain+0x145c + a · 0x1c (terrain_render_setup_1000e230 D3D 0x1000e230
// setzt [0x100bb3d8] auf genau diese erste Tabelle von grid_tables_init_543c70 STTA 0x543c70: +0 = j · 0.03125
// aus 0x55ca10, +4 = i · -0.03125 aus 0x55ca14). Zusammen:
//     u = (x & 7) · 0.125 + j · 0.03125,   v = 1 - (y & 7) · 0.125 - i · 0.03125.
// Das negative Vorzeichen der Tabelle passt also zum Zellversatz, weil die D3D.dll den Versatz von 1 abzieht: v fällt
// gleichmäßig mit y, an Zellgrenzen springt nichts (Test). Ob das Bild dadurch richtig herum liegt (Zeile 0 der PPM
// bei v = 0 oder 1), prüft der Bildvergleich bei der Integration; die Zahlen hier sind die des Originals.
//
// Oberflächen-UV: terrain_fill_patch_dual_1000dc80 setzt [0x100bb284] = Terrain + (TSUR >> 29) · 200 + 0x1718, die
// zweite Tabelle von grid_tables_init_543c70 (je Ausrichtung 25 Paare, Zeile m außen, Spalte n innen);
// record_fill_dual_1000d970 nimmt daraus das Paar a. Das ist world::surface_uv(TSUR >> 29, i, j).
//
// Material einer Zelle (fn_545d60 STTA 0x545d60): Index = TSUR & 0x1fffffff, gezählt ab 0 in die ersten
// TERI+0x2c MATS (nur so viele kopiert der Lader, cnt >= n bricht ab). Geladen wird nur der erste Texturverweis
// (Pfad relativ zum Kartenordner), Zelle für Zelle in TSUR-Reihenfolge. Material ohne Verweis: siehe ORIGINAL unten.
//
// Ecken je Feld (record_fill_dual_1000d970): Stapel 1 Großtextur-UV und Farbe = Umgebungsfarbe 0x1002847c, Stapel 2
// Oberflächen-UV und Farbe 0xffffffff; in beiden das Specular-Alpha aus der Tiefe, bei Byte 9 des Gitterpunkts
// (Terrain+0x1dcc, 16 Byte je Punkt, Randabblendung aus fn_544720) ungleich 0 höchstens 0xff - Byte 9. Lage aus
// Höhe des Punkts b (Terrain+0x1dcc + b · 16) und Tabellenversatz ((j - 2) · g, (i - 2) · g, Quelle+8/+0xc) plus
// [0x100bb3e0..0x100bb3e8] (vermutet: Zellmitte in der Ansicht), also der Gitterpunkt (4·x + j, 4·y + i).
// Umgebungsfarbe und Nebel setzt der GL-Teil; hier stehen Punktfarbe und Randbyte je Ecke.
//
// Umlaufsinn: Heightfield::square_triangles liefert jedes Dreieck von oben (+z) gesehen im Uhrzeigersinn. Die
// Durchgänge TerrainFirst und TerrainSecond entfernen auf dem Bildschirm im Uhrzeigersinn laufende Dreiecke
// (render/passes.h, CULL_CW), und mit der Kamera aus world/camera.h (rechtshändig, Bildschirm y unten) erscheint ein
// von oben im Uhrzeigersinn laufendes Dreieck auch auf dem Bildschirm im Uhrzeigersinn. Darum schreibt das Netz jedes
// Dreieck mit denselben drei Ecken in umgekehrter Reihenfolge (von oben gegen den Uhrzeigersinn, Normale nach oben);
// die Diagonale bleibt die von square_triangles. Eigene Festlegung, kein Beleg im Original (die Fächer der D3D.dll
// sind adaptiv); ob die Welt gegenüber dem Original gespiegelt ist, zeigt der Bildvergleich.
#include "world/terrain_mesh.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

namespace restta::world {

namespace {

constexpr int kPts = render::kTerrainCellPoints;  // 5
constexpr int kTile = render::kTerrainTileCells;  // 8

// Großtextur-UV der Ecke (Zeile i, Spalte j) der Zelle (cx, cy), Rechenweg wie oben: Versatz der Zelle und Schritt
// der ersten Tabelle in float (alle Werte sind Vielfache von 1/32 und damit genau).
vec2 big_uv(uint32_t cx, uint32_t cy, int i, int j) {
    const float off_u = static_cast<float>(cx & 7u) * 0.125f;         // Zelle+0x28
    const float off_v = 1.0f - static_cast<float>(cy & 7u) * 0.125f;  // [0x100bb29c] = 1 - Zelle+0x2c
    return {off_u + static_cast<float>(j) * 0.03125f, off_v + static_cast<float>(i) * -0.03125f};
}

void add_diag(Diagnostics* diag, std::string code, std::string text) {
    if (diag) diag->push_back({0, std::move(code), std::move(text)});
}

// Jede Datei genau einmal anfragen; kNoTexture für einen nicht leeren Pfad heißt "Datei fehlt" (Diagnose).
class Requests {
public:
    Requests(const TextureLookup& lookup, Diagnostics* diag) : lookup_(lookup), diag_(diag) {}
    render::TextureId get(const std::string& path, const char* what) {
        const auto it = ids_.find(path);
        if (it != ids_.end()) return it->second;
        const render::TextureId id = lookup_ ? lookup_(path) : render::kNoTexture;
        ids_.emplace(path, id);
        if (id == render::kNoTexture) add_diag(diag_, "terrain_mesh", std::string(what) + " fehlt: " + path);
        return id;
    }

private:
    const TextureLookup& lookup_;
    Diagnostics* diag_;
    std::map<std::string, render::TextureId> ids_;
};

// Oberflächentextur je Zelle in TSUR-Reihenfolge wie fn_545d60 (Schritt 1 von build_terrain_batch).
class SurfaceTextures {
public:
    SurfaceTextures(const MapFile& map, Requests& req, Diagnostics* diag)
        : map_(map),
          req_(req),
          diag_(diag),
          usable_(std::min<uint32_t>(map.terrain.terrain_materials, static_cast<uint32_t>(map.materials.size()))) {}

    // Textur der Zelle (cx, cy) mit Terrainmaterial m.
    render::TextureId cell(uint32_t m, uint32_t cx, uint32_t cy) {
        if (m >= usable_) {
            // ABWEICHUNG: fn_545d60 liest hinter seiner Tabelle (n = TERI+0x2c Einträge). Hier Weiß und Diagnose.
            if (bad_index_.insert(m).second)
                add_diag(diag_, "terrain_mesh",
                         "Zelle " + std::to_string(cx) + "," + std::to_string(cy) + ": Terrainmaterial " +
                             std::to_string(m) + " außerhalb (" + std::to_string(usable_) + " Terrainmaterialien)");
            return render::kNoTexture;
        }
        const std::string path = surface_texture_path(map_.map, map_.materials[m]);
        if (path.empty()) {
            // ORIGINAL: Material ohne Verweis nimmt das zuletzt geladene Handle (g_dat_5c6c0c), also die Textur der
            // vorigen Zelle mit Verweis in TSUR-Reihenfolge, und meldet 0x5ad4d0 "POW ERROR: The terrain pow file
            // [%s] has a missing texture!!!" (dort je Zelle, hier einmal je Material).
            // ABWEICHUNG: Vor der ersten Zelle mit Verweis hängt das Original am Wert der zuletzt geladenen Karte;
            // hier kNoTexture.
            if (no_ref_.insert(m).second)
                add_diag(diag_, "0x5ad4d0",
                         "Terrainmaterial " + std::to_string(m) + " ohne Texturverweis (" + map_.map + ")");
            return last_;
        }
        last_ = req_.get(path, "Oberflächentextur");
        return last_;
    }

private:
    const MapFile& map_;
    Requests& req_;
    Diagnostics* diag_;
    uint32_t usable_;
    std::set<uint32_t> bad_index_, no_ref_;
    render::TextureId last_ = render::kNoTexture;  // g_dat_5c6c0c
};

struct CellRef {
    render::TextureId tex;
    uint32_t local;  // Zelle in der Kachel (Reihenfolge der Ecken)
    uint32_t cx, cy;
};

// Ecken und Indizes der Kacheln (Schritt 3 von build_terrain_batch).
struct TileBuilder {
    const Heightfield& field;
    render::TerrainBatch& batch;
    const std::vector<render::TextureId>& cell_tex;

    render::TerrainTile make_tile(uint32_t tx, uint32_t ty, render::TextureId base, std::vector<CellRef>& cells) const;
    void add_cell_vertices(uint32_t cx, uint32_t cy, vec3& lo, vec3& hi) const;
    void add_cell_indices(const CellRef& c, render::TerrainTile& tile) const;
};

render::TerrainTile TileBuilder::make_tile(uint32_t tx, uint32_t ty, render::TextureId base,
                                           std::vector<CellRef>& cells) const {
    const uint32_t cx_n = field.cells_x(), cy_n = field.cells_y();
    render::TerrainTile tile;
    tile.tile_x = tx;
    tile.tile_y = ty;
    tile.first_vertex = static_cast<uint32_t>(batch.vertices.size());
    const uint32_t x0 = tx * kTile, y0 = ty * kTile;
    const uint32_t x1 = std::min(x0 + kTile, cx_n), y1 = std::min(y0 + kTile, cy_n);

    // Ecken: Zellen der Kachel zeilenweise, je Zelle 25 Ecken (Zeile i in y, Spalte j in x).
    cells.clear();
    vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (uint32_t cy = y0; cy < y1; ++cy) {
        for (uint32_t cx = x0; cx < x1; ++cx) {
            cells.push_back(
                {cell_tex[static_cast<size_t>(cy) * cx_n + cx], static_cast<uint32_t>(cells.size()), cx, cy});
            add_cell_vertices(cx, cy, lo, hi);
        }
    }
    tile.vertex_count = static_cast<uint32_t>(batch.vertices.size()) - tile.first_vertex;
    tile.box_min = lo;
    tile.box_max = hi;

    // Indizes nach Oberflächentextur geordnet (stabil: innerhalb einer Textur zeilenweise).
    std::stable_sort(cells.begin(), cells.end(), [](const CellRef& a, const CellRef& b) { return a.tex < b.tex; });
    const uint32_t first_index = static_cast<uint32_t>(batch.indices.size());
    for (const CellRef& c : cells) add_cell_indices(c, tile);
    tile.base = {base, first_index, static_cast<uint32_t>(batch.indices.size()) - first_index};
    return tile;
}

void TileBuilder::add_cell_vertices(uint32_t cx, uint32_t cy, vec3& lo, vec3& hi) const {
    const float step = field.step();
    const vec3 off = field.offset();
    const uint32_t orient = surface_orientation(field.cell_surface(cx, cy));
    for (int i = 0; i < kPts; ++i) {
        for (int j = 0; j < kPts; ++j) {
            const uint32_t gx = cx * kStepsPerCell + static_cast<uint32_t>(j);
            const uint32_t gy = cy * kStepsPerCell + static_cast<uint32_t>(i);
            render::TerrainVertex v;
            // Wie Heightfield::square_triangles, damit Lage und Höhe genau gleich sind.
            v.pos = {static_cast<float>(gx) * step + off.x, static_cast<float>(gy) * step + off.y,
                     field.point_height(gx, gy) + off.z};
            v.uv_base = big_uv(cx, cy, i, j);
            v.uv_detail = surface_uv(orient, i, j);
            v.colour = field.point_colour(gx, gy);
            v.edge_fade = field.edge_fade(gx, gy);
            lo = {std::min(lo.x, v.pos.x), std::min(lo.y, v.pos.y), std::min(lo.z, v.pos.z)};
            hi = {std::max(hi.x, v.pos.x), std::max(hi.y, v.pos.y), std::max(hi.z, v.pos.z)};
            batch.vertices.push_back(v);
        }
    }
}

void TileBuilder::add_cell_indices(const CellRef& c, render::TerrainTile& tile) const {
    if (tile.detail.empty() || tile.detail.back().texture != c.tex)
        tile.detail.push_back({c.tex, static_cast<uint32_t>(batch.indices.size()), 0});
    const uint32_t base = c.local * render::kTerrainVerticesPerCell;
    for (int si = 0; si < kPts - 1; ++si) {
        for (int sj = 0; sj < kPts - 1; ++sj) {
            const uint32_t a = base + static_cast<uint32_t>(si * kPts + sj);
            const uint32_t b = a + 1;
            const uint32_t d = a + kPts;
            const uint32_t cc = d + 1;
            const uint32_t sx = c.cx * kStepsPerCell + static_cast<uint32_t>(sj);
            const uint32_t sy = c.cy * kStepsPerCell + static_cast<uint32_t>(si);
            // square_triangles: gerade (a, c, b), (a, d, c); ungerade (a, d, b), (b, d, c); hier je Dreieck
            // umgekehrt (Umlaufsinn, Kopf der Datei).
            uint32_t tri[6];
            if (((sx ^ sy) & 1u) == 0) {
                const uint32_t v[6] = {a, b, cc, a, cc, d};
                std::copy(v, v + 6, tri);
            } else {
                const uint32_t v[6] = {a, b, d, b, cc, d};
                std::copy(v, v + 6, tri);
            }
            for (uint32_t k : tri) batch.indices.push_back(static_cast<uint16_t>(k));
        }
    }
    tile.detail.back().index_count = static_cast<uint32_t>(batch.indices.size()) - tile.detail.back().first_index;
}

}  // namespace

std::string big_texture_path(std::string_view map, uint32_t cx, uint32_t cy) {
    char name[64];
    std::snprintf(name, sizeof(name), "tsource/mar%02u%02u128.ppm", static_cast<unsigned>(cx >> 3),
                  static_cast<unsigned>(cy >> 3));
    return map_path(map, name);
}

std::string surface_texture_path(std::string_view map, const Material& material) {
    // fn_545d60: Tabelle +0x124 ist ohne Verweis (k = 0) null. ABWEICHUNG: ein leerer Pfad zählt ebenfalls als
    // kein Verweis (das Original lüde dann den Kartenordner selbst); kommt in den 25 Karten nicht vor.
    if (!material.has_texture() || material.texture.empty()) return {};
    return map_path(map, material.texture);
}

Result<render::TerrainBatch> build_terrain_batch(const MapFile& map, const Heightfield& field,
                                                 const TextureLookup& textures, Diagnostics* diag) {
    const TerrainFile& t = map.terrain;
    if (field.empty()) return Error{"Terrainnetz: Höhenfeld leer"};
    if (field.cells_x() != t.cells_x || field.cells_y() != t.cells_y)
        return Error{"Terrainnetz: Höhenfeld " + std::to_string(field.cells_x()) + " x " +
                     std::to_string(field.cells_y()) + " Zellen, Kartendatei " + std::to_string(t.cells_x) + " x " +
                     std::to_string(t.cells_y)};

    const uint32_t cx_n = field.cells_x(), cy_n = field.cells_y();
    Requests req(textures, diag);

    // 1. Oberflächentexturen Zelle für Zelle in TSUR-Reihenfolge wie fn_545d60.
    SurfaceTextures surface(map, req, diag);
    std::vector<render::TextureId> cell_tex(static_cast<size_t>(cx_n) * cy_n, render::kNoTexture);
    for (uint32_t cy = 0; cy < cy_n; ++cy)
        for (uint32_t cx = 0; cx < cx_n; ++cx)
            cell_tex[static_cast<size_t>(cy) * cx_n + cx] =
                surface.cell(surface_material(field.cell_surface(cx, cy)), cx, cy);

    // 2. Großtexturen in der Reihenfolge von fn_543820 (Zeilen, x innen), je Kachel eine.
    const uint32_t tiles_x = (cx_n + kTile - 1) / kTile, tiles_y = (cy_n + kTile - 1) / kTile;
    std::vector<render::TextureId> tile_tex(static_cast<size_t>(tiles_x) * tiles_y, render::kNoTexture);
    for (uint32_t cy = 0; cy < cy_n; ++cy)
        for (uint32_t cx = 0; cx < cx_n; ++cx)
            tile_tex[static_cast<size_t>(cy / kTile) * tiles_x + cx / kTile] =
                req.get(big_texture_path(map.map, cx, cy), "Großtextur");

    // 3. Kacheln.
    render::TerrainBatch batch;
    batch.cells_x = cx_n;
    batch.cells_y = cy_n;
    batch.tiles.reserve(static_cast<size_t>(tiles_x) * tiles_y);
    batch.vertices.reserve(static_cast<size_t>(cx_n) * cy_n * render::kTerrainVerticesPerCell);
    batch.indices.reserve(static_cast<size_t>(cx_n) * cy_n * render::kTerrainTrianglesPerCell * 3);
    const TileBuilder builder{field, batch, cell_tex};
    std::vector<CellRef> cells;
    for (uint32_t ty = 0; ty < tiles_y; ++ty)
        for (uint32_t tx = 0; tx < tiles_x; ++tx)
            batch.tiles.push_back(builder.make_tile(tx, ty, tile_tex[static_cast<size_t>(ty) * tiles_x + tx], cells));
    return batch;
}

void visible_tiles(const render::TerrainBatch& batch, const Frustum& frustum, std::vector<uint32_t>& out) {
    out.clear();
    for (size_t i = 0; i < batch.tiles.size(); ++i) {
        const render::TerrainTile& tile = batch.tiles[i];
        uint32_t mask = frustum.full_mask();
        if (frustum.test_box(Box{tile.box_min, tile.box_max}, mask)) out.push_back(static_cast<uint32_t>(i));
    }
}

}  // namespace restta::world
