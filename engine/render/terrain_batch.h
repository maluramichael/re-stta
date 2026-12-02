// Terrain-Stapel als reiner Datentyp (Vorbereitung Welle 5, architektur.md 10). world/terrain_mesh baut ihn einmal je
// Karte auf der CPU (Paket w5-terrainnetz), render::TerrainRenderer lädt ihn in feste GL-Puffer und zeichnet je Bild
// die sichtbaren Kacheln (Paket w5-terrain-gl). Keiner der beiden kennt den anderen; beide kennen nur diesen Header.
// Eingefroren seit der Vorbereitung von Welle 5.
//
// Belege (docs/engine/welt-terrain.md 3.2, docs/engine/renderer.md 3.11):
// - Je Zelle 5 x 5 Gitterpunkte (Unterteilungsstufe 2), je Gitterquadrat zwei Dreiecke mit Diagonale im
//   Schachbrett wie world::Heightfield::square_triangles (grid_patch_ray_hit_549af0).
// - Zwei Stapel je Feld (terrain_fill_patch_dual_1000dc80 D3D 0x1000dc80, record_fill_dual_1000d970 D3D 0x1000d970):
//     Stapel 1 (base)   Großtextur der Zelle (tsource/mar%02d%02d128.ppm, ein Bild je 8 x 8 Zellen), UV aus der
//                       ersten Tabelle von fn_543820 plus Zellversatz, Farbe = Umgebungsfarbe des Terrains
//                       (SPPD_SetTerrainAmbientColour, TerrainRenderer::set_ambient)
//     Stapel 2 (detail) Oberflächentextur der Zelle (TSUR Bits 0..28 -> MATS), UV aus der Ausrichtungstabelle
//                       (world::surface_uv), Farbe Weiß
//     beide             Nebel je Ecke aus der Tiefe wie die CPU-Pipeline (render/projection.h fog_factor), bei
//                       Randabblendung höchstens 255 - edge_fade (Byte 9 des Eckpunkts im Original)
//   Wie die Stapel gemischt werden, belegt w5-terrain-gl (renderer.md R10: Multiplikation über Durchgang 5
//   vermutet). Die Punktfarbe aus dobjsample.dat (colour) steht mit drin; ob und wie das Original sie beim Terrain
//   nutzt, ist offen (welt-terrain.md 3.2).
// - Ecken: je Zelle eigene 25 Ecken, weil die Oberflächen-UV an der Ausrichtung der Zelle hängt und Nachbarzellen
//   darum keine Ecken teilen. Eine Kachel hat höchstens 8 x 8 Zellen, also 1600 Ecken und 2048 Dreiecke; Indizes
//   sind 16 Bit und zählen ab der ersten Ecke ihrer Kachel (OpenGL 2.1 ohne 32-Bit-Indizes auf der 7800 GTX
//   gesichert, welt-terrain.md 4.1).
#pragma once

#include "core/math.h"
#include "render/types.h"

#include <cstdint>
#include <vector>

namespace restta::render {

inline constexpr int kTerrainTileCells = 8;   // Zellen je Kachelkante: eine Großtextur deckt 8 x 8 Zellen
inline constexpr int kTerrainCellPoints = 5;  // Gitterpunkte je Zellkante (Stufe 2)
inline constexpr int kTerrainVerticesPerCell = kTerrainCellPoints * kTerrainCellPoints;  // 25
inline constexpr int kTerrainTrianglesPerCell = 32;  // 4 x 4 Gitterquadrate zu je zwei Dreiecken

struct TerrainVertex {
    vec3 pos;                  // Weltkoordinaten in m (Versatz der Karte eingerechnet)
    vec2 uv_base;              // Stapel 1: Großtextur
    vec2 uv_detail;            // Stapel 2: Oberflächentextur
    Argb colour = 0xffffffff;  // Punktfarbe (world::Heightfield::point_colour), Nutzung offen
    uint8_t edge_fade = 0;     // Randabblendung (world::Heightfield::edge_fade): Nebel höchstens 255 - edge_fade
};

// Ein Zeichenaufruf: die Dreiecke indices[first_index, first_index + index_count) mit einer Textur.
struct TerrainDraw {
    TextureId texture = kNoTexture;
    uint32_t first_index = 0;  // Index in TerrainBatch::indices
    uint32_t index_count = 0;  // Vielfaches von 3
};

struct TerrainTile {
    uint32_t tile_x = 0, tile_y = 0;  // Lage in Kacheln (Zelle / kTerrainTileCells)
    vec3 box_min, box_max;            // Hüllkasten in Weltkoordinaten (Sichtprüfung, world::visible_tiles)
    uint32_t first_vertex = 0;        // erste Ecke der Kachel in TerrainBatch::vertices
    uint32_t vertex_count = 0;        // höchstens 65536
    // Die Indizes einer Kachel liegen am Stück, nach Oberflächentextur geordnet. base umfasst sie alle (Stapel 1,
    // eine Großtextur je Kachel), detail teilt denselben Bereich nach Oberflächentextur auf (Stapel 2).
    TerrainDraw base;
    std::vector<TerrainDraw> detail;
};

struct TerrainBatch {
    std::vector<TerrainVertex> vertices;
    std::vector<uint16_t> indices;   // je Kachel relativ zu ihrer first_vertex
    std::vector<TerrainTile> tiles;  // Zeilen ab tile_y = 0, tile_x läuft innen
    uint32_t cells_x = 0, cells_y = 0;
    bool empty() const { return tiles.empty(); }
};

}  // namespace restta::render
