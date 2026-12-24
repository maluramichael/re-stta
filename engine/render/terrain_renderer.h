// GL-Teil des Terrains (Vorbereitung Welle 5, architektur.md 10; docs/engine/renderer.md 3.11, Arbeitspaket R10;
// docs/engine/welt-terrain.md W8). Eingefroren seit der Vorbereitung von Welle 5, Umsetzung Paket w5-terrain-gl in
// render/gl_terrain.cpp (einzige Datei mit den GL-Aufrufen dafür, liegt in restta_gl).
//
// Lädt einen render::TerrainBatch einmal je Karte in feste Puffer (VBO und 16-Bit-IBO) und zeichnet je Bild die
// sichtbaren Kacheln in der aktuellen Ansicht des Renderers, und zwar sofort, nicht in einen Durchgang gesammelt.
// Grund: Im Original liegt das Terrain in den Durchgängen TerrainFirst (0) und TerrainSecond (2), die beim Flush als
// erste abgeschickt werden (Schlüssel 5 und 15, render/types.h); wer draw nach set_view und vor dem ersten Flush der
// Ansicht ruft, bekommt dieselbe Reihenfolge.
//
// Vertrag mit der CPU-Pipeline (render/projection.h), damit Terrain und Polygone in derselben Tiefe gleich testen:
// - Ecken sind Weltkoordinaten; Sichtraum = Renderer::view().view · Ecke (ViewParams::view bildet Welt in den
//   Sichtraum ab, Konvention in world/camera.h). Bildschirmlage, Tiefe und rhw genau wie render::project mit den
//   ProjectionTerms aus derive_terms(Renderer::view()), Pixelzentren wie der Shader des GlBackend (+0,5).
// - Nebel je Ecke wie render::fog_factor(depth), höchstens 255 - edge_fade; Nebelfarbe aus Renderer::view().
// - Geschnitten wird wie im Original an der nahen und fernen Ebene der Ansicht (Tiefe außerhalb [depth_min,
//   depth_max] erscheint nicht).
// - Nach draw ruft TerrainRenderer selbst Renderer::restore_gl_state(); eigene Vertex-Attribute sind dann aus, Puffer
//   nicht gebunden, Textureinheit 0 aktiv, Polygonmodus unverändert.
#pragma once

#include "core/result.h"
#include "render/lighting.h"
#include "render/renderer.h"
#include "render/terrain_batch.h"
#include "render/types.h"

#include <cstdint>
#include <memory>
#include <span>

namespace restta::render {

// Vorgabe der Umgebungsfarbe (SPPD_InitTerrain setzt 0xffffffff, renderer.md 3.11).
inline constexpr Argb kDefaultTerrainAmbient = 0xffffffffu;

struct TerrainDrawStats {
    uint32_t tiles = 0;      // gezeichnete Kacheln
    uint32_t draws = 0;      // GL-Zeichenaufrufe
    uint32_t triangles = 0;  // Dreiecke je Stapel gezählt (beide Stapel zusammen)
};

class TerrainRenderer {
public:
    // renderer muss initialisiert sein (Renderer::init) und länger leben als dieser Teil.
    explicit TerrainRenderer(Renderer& renderer);
    ~TerrainRenderer();  // ruft kein GL: release() vor Renderer::shutdown
    TerrainRenderer(const TerrainRenderer&) = delete;
    TerrainRenderer& operator=(const TerrainRenderer&) = delete;
    TerrainRenderer(TerrainRenderer&&) = delete;
    TerrainRenderer& operator=(TerrainRenderer&&) = delete;

    // Texturkennungen der Kacheln beim Zeichnen auflösen (in der Engine derselbe Rückruf wie beim Renderer, über
    // gfx::TextureRegistry und GlTextureBackend). Ohne Rückruf zeichnet jede Kennung mit der Weißtextur.
    void set_texture_resolver(TextureResolver fn);

    // Puffer anlegen, ein vorher geladener Stapel wird ersetzt. Fehler: kein GL-Kontext, Indizes außerhalb ihrer
    // Kachel, mehr als 65536 Ecken in einer Kachel, GL-Fehler. Der Stapel selbst wird nicht behalten.
    Status upload(const TerrainBatch& batch);
    // Puffer freigeben (Karte entladen, vor Renderer::shutdown).
    void release();
    bool ready() const;
    uint32_t tile_count() const;

    // SPPD_SetTerrainAmbientColour (D3D 0x1000e8d0): Farbe des Stapels 1, gibt die alte zurück. Gilt ab dem nächsten
    // draw. Vorgabe kDefaultTerrainAmbient, upload setzt nicht zurück.
    Argb set_ambient(Argb colour);

    // Search lights on the ground (render/lighting.h), from the next draw on; torch is sprites/effects/torchlight.ppm.
    // At most kMaxLamps, the rest is left out.
    void set_lamps(std::span<const Lamp> lamps, TextureId torch);

    // Kacheln tiles (Indizes in TerrainBatch::tiles, z.B. aus world::visible_tiles) in der aktuellen Ansicht des
    // Renderers zeichnen: innerhalb Renderer::begin_frame/end_frame, nach set_view. Indizes außerhalb werden
    // übergangen. Ohne geladenen Stapel nichts.
    void draw(std::span<const uint32_t> tiles);
    const TerrainDrawStats& stats() const;  // Zählung des letzten draw

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::render
