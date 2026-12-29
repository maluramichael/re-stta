// Renderer-Fassade für das Spiel (docs/engine/renderer.md 3.2 bis 3.7, 4.3, 4.4, Arbeitspaket R7): ersetzt die
// SPPD_-Exporte der D3D.dll, über die die Exe alles zeichnet. Darunter liegen die Teile aus Welle 2: Ansicht,
// Projektion, Nebel, Clipping (scene_state, projection, clip), Durchgänge und Warteschlange (passes, draw_queue) und
// der GL-Teil (gl_api, gl_backend, blend_state). Nur render/gl_renderer.cpp setzt diese Klasse um und ruft OpenGL.
//
// Ablauf je gezeichnetem Bild (architektur.md 3, Zwischenbilder 13.2; renderer.md 3.2 und 4.4):
//   begin_frame()                         Bild beginnt: Fenstergröße, Bildrechteck, Ränder schwarz, Ansicht zurück
//   je Ansicht: set_view(fertige Ansicht)  SPPD_SetRenderState; Kamera schon interpoliert vom Aufrufer
//     submit_* / draw_line_*              Polygone mit fertigen (interpolierten) Positionen, Linien sofort
//     flush(false) nach jedem Rückruf      SPPD_FlushNoHud
//     flush_alpha(), flush_hud()           am Ende jedes Ansichtsknotens (view_draw STTA 0x5363c0)
//   end_frame()                           wie SPPD_EndScene 0x10003670: Rest abschicken; den swap macht die Schleife
// Der Renderer kennt alpha (DrawTime) nicht. Zwischen zwei Bildern behält er nur GL-Objekte und Einstellungen
// (logische Größe, Durchgangsschalter, Texturrückruf); Polygone, Linien, Ansicht und Zähler gelten je Bild.
//
// Unterschied zum Original, gewollt (renderer.md 4.4): Das Bild erscheint am Ende des eigenen Durchlaufs (swap der
// Schleife), nicht erst beim BeginScene des nächsten Bildes.
#pragma once

#include "core/math.h"
#include "core/result.h"
#include "render/clip.h"
#include "render/display.h"
#include "render/scene_state.h"
#include "render/types.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <vector>

namespace re::perf {
struct Image;
}

namespace restta::platform {
class Window;
}

namespace restta::render {

struct GlApi;  // render/gl_api.h (nur für den GL-Teil, z.B. das Texturbackend aus w3-tex)

// Polygonarten der Exporte (renderer.md 3.6).
enum class PolyKind : uint8_t {
    World,       // SPPD_RenderFVFPolygon: Durchgang World (9), mit Nebel; Textur mit Alpha (P7) geht an Alpha
    WorldNoFog,  // dasselbe mit Bit 31 in der Eckenzahl: ohne Nebel
    Alpha,       // SPPD_RenderFVFPolygonAlpha: sortierter Durchgang (12), mit Nebel
    AlphaNoFog,  // dasselbe mit Bit 31: ohne Nebel
    Additive,    // SPPD_RenderFVFPolygonAdditive: Durchgang Additive (8), ohne Nebel, Fernausblendung (3.4)
};

// Werte von SPPD_RenderFVFPolygonNearBlend (render_fvf_polygon_near_blend_1000b440, renderer.md 3.6).
struct NearBlend {
    float near_z = 0.0f;  // ab dieser Sichtraum-Tiefe (z >= near_z) wird das Alpha skaliert
    float scale = 0.0f;   // Alpha mal (z - Bezugs-z) · scale
    bool fog = true;      // false wie Bit 31 in der Eckenzahl: ohne Nebel
};

// GL-Textur zu einer Kennung, geliefert vom Aufrufer (Texturregister, w3-tex). name 0 = Weißtextur.
struct GlTextureRef {
    unsigned name = 0;
    bool has_mipmaps = false;  // alle Mip-Stufen vorhanden (sonst Filter ohne Mipmaps)
};
// Löst beim Zeichnen eine Kennung auf; darf dabei laden (Original: texture_slot_load_10010f40 erst beim Zeichnen).
using TextureResolver = std::function<GlTextureRef(TextureId)>;
// Hat die Textur Alpha (P7, Flag 0x10 aus texture_slot_register_10011060)? Gefragt beim Einreichen von World.
using TextureAlphaQuery = std::function<bool(TextureId)>;

// Zähler des laufenden Bildes (ab begin_frame).
struct FrameStats {
    uint32_t polygons = 0;  // angenommene Polygone (nach dem Clipping übrig)
    uint32_t culled = 0;    // vom Clipping ganz verworfene Polygone und Linien
    uint32_t rejected = 0;  // abgelehnt: außerhalb eines Bildes, weniger als 3 Ecken, falscher Durchgang
    uint32_t lines = 0;     // gezeichnete Linien
    uint32_t batches = 0;   // GL-Zeichenaufrufe der Durchgänge
    uint32_t vertices = 0;  // an GL übergebene Vertices der Durchgänge
};

// Unscharfe Ränder seit dem Start (render/gl_border.cpp).
struct BorderStats {
    uint32_t updates = 0;     // Neuberechnungen des Rasters
    double average_ms = 0.0;  // mittlere Zeit je Neuberechnung
};

// The arguments of Renderer::submit_polygon, for the calls that take them as one.
struct PolygonCall {
    PolyKind kind = PolyKind::World;
    std::span<const PolyVertex> vertices;
    TextureId texture = kNoTexture;
    uint32_t clip_mask = kAllClipPlanes;
};

// Polygons clipped and projected, waiting for the queue: what lets threads do the geometry and one thread hand the
// results in, in the order of the calls (SceneSink::prepare_polygon).
struct PreparedPolygons {
    struct Polygon {
        TextureId texture = kNoTexture;
        uint32_t first = 0;  // in screen and view_z (renderer) or view (recording sink)
        uint32_t count = 0;
        uint32_t clip_mask = kAllClipPlanes;
        PolyKind kind = PolyKind::World;
        bool sorted = false;  // into the depth sorted pass
    };
    std::vector<Polygon> polygons;
    std::vector<ScreenVertex> screen;  // projected corners
    std::vector<float> view_z;         // their view depth, for the sorted pass
    std::vector<PolyVertex> view;      // the corners as handed in (recording sink)
    PolygonClipper clipper;
    uint32_t culled = 0, rejected = 0;

    void clear() {
        polygons.clear();
        screen.clear();
        view_z.clear();
        view.clear();
        culled = rejected = 0;
    }
};

class Renderer {
public:
    Renderer();
    ~Renderer();  // ruft kein GL: shutdown() vor dem Schließen des Fensters
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    // Erst nach Window::open: lädt die GL-Funktionen (OpenGL 2.1), legt Shaderpaar, Weißtextur und Puffer an.
    // Logische Größe 640 x 480 (Front End). Fehler, wenn OpenGL 2.1 fehlt.
    Status init(platform::Window& window);
    void shutdown();
    bool ready() const;
    const GlApi& gl_api() const;  // gültig nach init

    // Anzeige
    Display& display();
    const Display& display() const;
    // SPPD_Modify: logische Größe der Spielfläche (Front End 640x480, sonst Benutzermodus).
    bool set_logical_size(int width, int height);

    // Texturen
    void set_texture_resolver(TextureResolver fn);       // ohne Rückruf: jede Kennung zeichnet mit der Weißtextur
    void set_texture_alpha_query(TextureAlphaQuery fn);  // ohne: keine Textur hat Alpha
    // Hilfstextur des Renderers aus RGBA8-Pixeln (Zeilen von oben, w * h * 4 Byte), ohne Mipmaps, für Werkzeuge
    // und Tests; Spieltexturen lädt das Texturbackend (render/gl_texture_backend, w3-tex). Leer bei Fehler.
    // shutdown() gibt alle noch lebenden Hilfstexturen frei.
    GlTextureRef create_texture_rgba(int width, int height, std::span<const uint8_t> rgba);
    void destroy_texture(GlTextureRef texture);

    // Bild
    // Beginn eines gezeichneten Bildes (nicht eines Ticks): Fenstergröße übernehmen, ganzes Fenster schwarz und
    // Tiefe 1.0 löschen, Viewport auf das Bildrechteck der Anzeige (display().viewport()), Ansicht auf ViewParams{}
    // zurück, Zähler auf 0. Was vom vorigen Bild noch gesammelt war, wird verworfen.
    void begin_frame();
    // Ende des Bildes wie SPPD_EndScene 0x10003670: unsortierte Durchgänge (mit HUD), sortierter Durchgang, HUD;
    // danach die unscharfen Ränder (Display-Option borders).
    // Kein swap (macht die Hauptschleife, architektur.md 3 Schritt 8).
    void end_frame();
    // A small picture over the whole window after end_frame, before the swap (performance display).
    void draw_overlay(const re::perf::Image& image);
    bool in_frame() const;
    // SPPD_ClearScreen: innerhalb der logischen Fläche Farbe und/oder Tiefe 1.0 löschen.
    void clear(bool colour, bool depth, Argb colour_value);

    // Ansicht
    // SPPD_SetRenderState mit dem ganzen Block: Ansicht für alle folgenden Zeichenaufrufe dieses Bildes. Die Kamera
    // ist schon interpoliert (ViewParams::view); Nebelfarbe und Drahtgitter gelten ab dem nächsten Flush.
    void set_view(const ViewParams& view);
    const ViewParams& view() const;  // SPPD_GetRenderState
    // SPPD_EnableLayer (Einstellung, bleibt über Bilder): ausgeschaltete Durchgänge verwerfen beim Flush.
    void enable_pass(Pass pass, bool on);
    bool pass_enabled(Pass pass) const;

    // Zeichnen
    // Punkte im Sichtraum der aktuellen Ansicht (außer submit_screen_polygon). clip_mask: Bit i schneidet an
    // Ebene i der Ansicht (0 = nicht schneiden, kAllClipPlanes = alle). Rückgabe false: nichts gesammelt
    // (außerhalb eines Bildes, weniger als 3 Ecken, ganz weggeschnitten).
    bool submit_polygon(PolyKind kind, std::span<const PolyVertex> vertices, TextureId texture,
                        uint32_t clip_mask = kAllClipPlanes);
    // submit_polygon in two steps. prepare_polygon clips and projects into out; several threads may call it at once,
    // each with its own out, while nothing else uses the renderer. submit_prepared queues what out holds.
    bool prepare_polygon(const PolygonCall& polygon, PreparedPolygons& out) const;
    void submit_prepared(const PreparedPolygons& prepared);
    // Threads that draw the geometry of the units (0: one per core, at most 8).
    void set_threads(unsigned threads);
    unsigned threads() const;
    // SPPD_RenderFVFPolygonLayer: in einen unsortierten Durchgang nach Wahl, ohne Nebel, Tiefe mit der Vorspannung
    // seiner Mischart (render_polygon_biased_1000aa00).
    bool submit_polygon_layer(Pass pass, std::span<const PolyVertex> vertices, TextureId texture,
                              uint32_t clip_mask = kAllClipPlanes);
    // SPPD_RenderFVFPolygonNearBlend: sortiert wie Alpha, Alpha nah an der Kamera ausgeblendet.
    bool submit_polygon_near_blend(std::span<const PolyVertex> vertices, TextureId texture, uint32_t clip_mask,
                                   NearBlend near_blend);
    // SPPD_RenderFVFPolygonPhysical: HUD und Oberfläche, Position in Pixeln der logischen Fläche (pos.x, pos.y)
    // und Tiefe über pos.z (positiv, Tiefe aus der aktuellen Ansicht), ohne Clipping und Nebel, Punktfilter.
    bool submit_screen_polygon(std::span<const PolyVertex> vertices, TextureId texture);
    // SPPD_RenderLine: Punkte in Weltkoordinaten, erst mit der Kameramatrix ViewParams::view umgerechnet.
    void draw_line_world(vec3 a, vec3 b, Argb colour_a, Argb colour_b);
    // SPPD_RenderLineV: Punkte im Sichtraum.
    void draw_line_view(vec3 a, vec3 b, Argb colour_a, Argb colour_b);

    // Terrain und Modelle (Vorbereitung Welle 5, architektur.md 10): Das Terrain zeichnet render::TerrainRenderer
    // (render/terrain_renderer.h, eigener GL-Teil mit festen Netzen) mitten im Bild in die Tiefe dieses Renderers;
    // danach ruft er restore_gl_state(). Kartenobjekte und Modelle gehen als Polygone über submit_polygon (CPU-Weg),
    // erzeugt über die Zeichenschnittstelle render::SceneSink (render/scene_sink.h).
    //
    // Gemerkten GL-Zustand verwerfen und den Grundzustand des Bildes neu setzen (GlBackend::invalidate_state), ohne
    // zu löschen und ohne Gesammeltes zu verwerfen. Pflicht nach jedem fremden GL-Zeichnen innerhalb eines Bildes.
    void restore_gl_state();

    // Abschicken
    void flush(bool include_hud);  // SPPD_Flush (true) bzw. SPPD_FlushNoHud (false): unsortierte Durchgänge
    void flush_alpha();            // SPPD_FlushAlpha: sortierter Durchgang
    void flush_hud();              // SPPD_FlushHUD: nur HUD

    const FrameStats& stats() const;

    // Farbe eines Fensterpixels (y von oben) im Rückpuffer vor dem swap; für Werkzeuge und Bildvergleich.
    Argb read_pixel(int window_x, int window_y) const;
    // Farbe des logischen Pixels (x, y): Fensterpixel unter seiner Mitte.
    Argb read_logical_pixel(int x, int y) const;
    // Die ganze logische Fläche am Stück (seit Vorbereitung Welle 5): RGB, logische Breite · Höhe · 3 Byte, Zeilen von
    // oben, je logischem Pixel das Fensterpixel unter seiner Mitte wie read_logical_pixel, aber mit einem einzigen
    // Lesen des Rückpuffers. Leer ohne Bild.
    std::vector<uint8_t> read_logical_rgb() const;
    // Das ganze Fenster mit Rändern (seit Welle 9, Debug "display shot"): RGB, Zeilen von oben; Größe nach width und
    // height. Leer ohne Bild.
    std::vector<uint8_t> read_window_rgb(int& width, int& height) const;
    const BorderStats& border_stats() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::render
