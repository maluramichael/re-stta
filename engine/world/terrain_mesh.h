// Terrainnetz auf der CPU (docs/engine/welt-terrain.md 3.2, 4.1, Arbeitspaket W7; Vorbereitung Welle 5). Baut aus
// Kartendatei und Höhenfeld den render::TerrainBatch (render/terrain_batch.h), den render::TerrainRenderer zeichnet.
// Eingefroren seit der Vorbereitung von Welle 5, Umsetzung Paket w5-terrainnetz (world/terrain_mesh.cpp).
//
// Belege: fn_544720 (Gitterpunkte, Farbe, Randabblendung), fn_543820 (Großtexturen tsource/mar%02d%02d128.ppm und
// Zellversatz ((x & 7) · 0.125, (y & 7) · 0.125)), grid_tables_init_543c70 (UV-Tabellen: Großtextur je Punkt
// (i, j) u-Schritt j · 0.03125, v-Schritt i · -0.03125; Oberfläche über die Ausrichtung, world::surface_uv),
// fn_545d60 (Oberflächenmaterial je Zelle aus TSUR, Textur aus MATS), terrain_fill_patch_dual_1000dc80 und
// record_fill_dual_1000d970 (zwei Stapel je Feld). Das Vorzeichen der v-Richtung der Großtextur ist offen
// (welt-terrain.md 7 Frage 1); w5-terrainnetz legt es fest und nennt den Beleg.
#pragma once

#include "core/result.h"
#include "render/terrain_batch.h"
#include "render/types.h"
#include "world/frustum.h"
#include "world/heightfield.h"
#include "world/terrain_file.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::world {

// Texturkennung zu einem Spielpfad (in der Engine gfx::TextureRegistry::get_id, im Test eine Attrappe).
using TextureLookup = std::function<render::TextureId(std::string_view game_path)>;

// Spielpfad der Großtextur der Zelle (cx, cy) der Karte map (fn_543820, Muster "tsource/mar%02d%02d128.ppm" mit
// (cx >> 3, cy >> 3) im Kartenordner; welche der beiden Zahlen x ist, belegt w5-terrainnetz).
std::string big_texture_path(std::string_view map, uint32_t cx, uint32_t cy);

// Spielpfad der Oberflächentextur eines Terrainmaterials (erster MATS-Verweis, relativ zum Kartenordner wie
// world::map_path); leer, wenn das Material keinen Verweis hat.
std::string surface_texture_path(std::string_view map, const Material& material);

// Ganzer Stapel einer Karte: Kacheln zu höchstens 8 x 8 Zellen, je Zelle 25 Ecken und 32 Dreiecke mit der
// Diagonale von Heightfield::square_triangles, Lage aus field (gleich Heightfield::point_height plus Versatz),
// Punktfarbe und Randabblendung je Ecke, Texturen über textures (jede Datei genau einmal angefragt). field muss aus
// map.terrain gebaut sein (heightfield_desc). Fehler: field leer oder Größe passt nicht zu map.terrain. Fehlende
// Texturdateien sind kein Fehler (die Kennung zeichnet dann weiß), aber eine Diagnose.
Result<render::TerrainBatch> build_terrain_batch(const MapFile& map, const Heightfield& field,
                                                 const TextureLookup& textures, Diagnostics* diag = nullptr);

// Sichtbare Kacheln: Hüllkasten jeder Kachel gegen die Pyramide (Frustum::test_box), aufsteigend nach Index. out wird
// vorher geleert.
void visible_tiles(const render::TerrainBatch& batch, const Frustum& frustum, std::vector<uint32_t>& out);

}  // namespace restta::world
