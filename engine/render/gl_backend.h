// GL-Teil des Renderers (docs/engine/renderer.md 4.2, Arbeitspaket R1): Shaderpaar GLSL 1.20 für ScreenVertex,
// 1x1-Weißtextur, Streaming-VBO, BlendState auf GL anwenden, Bildrechteck aus render::Display über glViewport und
// glScissor, unscharfe Ränder (GlBorderBlur, render/gl_border.cpp), Zeichnen
// von ScreenVertex-Dreiecken mit 16-Bit-Indizes. Texturen hochladen kommt mit w3-tex (render/gl_texture_backend.cpp);
// hier nimmt bind_texture einen fertigen GL-Texturnamen.
//
// Gerätezustand, der für alle Mischarten gleich ist (set_default_render_states_100058d0, renderer.md 3.5):
// Mischen immer an, Tiefentest LEQUAL mit Löschwert 1.0, glDepthRange(0, 1), kein Alphatest, Nebel je Vertex.
// Rückseiten: glFrontFace(GL_CCW) mit glCullFace(GL_BACK) entfernt dieselben Dreiecke wie Direct3D CULL_CW
// (Herleitung renderer.md 4.2, Test "render: Rückseiten-Testdreieck ..." und restta_gltest).
#pragma once

#include "core/result.h"
#include "render/blend_state.h"
#include "render/border_blur.h"
#include "render/display.h"
#include "render/gl_api.h"
#include "render/types.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace restta::render {

// ZBIAS (D3D7, 0..16) in Einheiten von glPolygonOffset: glPolygonOffset(0, -zbias · kZBiasUnits).
// Annahme (renderer.md 4.2 und offene Frage 12): Faktor 1, im Bildvergleich mit dem Original abzustimmen.
inline constexpr float kZBiasUnits = 1.0f;

// Werte für cull_cw von GlBackend::set_state und has_mipmaps von GlBackend::bind_texture mit Namen.
inline constexpr bool kCullOff = false;
inline constexpr bool kWithoutMipmaps = false;

// Gemeinsam für die gl_*.cpp (GlBackend, TerrainRenderer, GlTextureBackend):
// Mischfaktor als GL-Wert.
GLenum gl_blend_factor(BlendFactor f);
// Farbkanal 0..255 als 0..1.
float colour_channel(uint8_t c);
// Adressierung und Filter der gebundenen Textur (in GL Teil des Texturobjekts, in Direct3D Zustand der Stufe).
// mipmaps: Mip-Filter, MIPFILTER LINEAR des Originals ist *_MIPMAP_LINEAR.
void set_texture_filter(TextureWrap wrap, TextureFilter filter, bool mipmaps);

class GlBackend {
public:
    GlBackend() = default;
    ~GlBackend() = default;  // ruft kein GL: shutdown() vor dem Schließen des Fensters
    GlBackend(const GlBackend&) = delete;
    GlBackend& operator=(const GlBackend&) = delete;
    GlBackend(GlBackend&&) = delete;
    GlBackend& operator=(GlBackend&&) = delete;

    // Shaderpaar, Weißtextur und Puffer anlegen. gl muss geladen sein (load_gl_api) und länger leben als das Backend.
    Status init(const GlApi& gl);
    void shutdown();
    bool ready() const { return program_ != 0; }

    // Beginn eines Bildes: ganzes Fenster schwarz und Tiefe 1.0 löschen (Ränder), dann Viewport und Scissor auf
    // display.viewport() und Grundzustand setzen.
    void begin_frame(const Display& display);
    // Dasselbe mit den Vorgaben der Anzeige (ganzzahlig ohne Beschnitt); für die Testprogramme des GL-Teils.
    void begin_frame(int window_w, int window_h, int logical_w, int logical_h);
    // Bis zum nächsten begin_frame bzw. invalidate_state im ganzen Fenster zeichnen (für die Ränder): Viewport und
    // Koordinaten sind Fensterpixel, ohne Scissor und Tiefentest.
    void begin_window_space();
    // Löschen innerhalb der logischen Fläche (wie SPPD_ClearScreen: Farbe und/oder Tiefe 1.0).
    void clear(bool colour, bool depth, Argb colour_value);

    // Nebelfarbe der Ansicht (rs[22], Vorgabe 0xca6138); Mischart 6 quadriert sie (effective_fog_colour).
    void set_fog_colour(Argb fog);
    // Drahtgitter (rs[0] & 0x40000), Debugschalter.
    void set_wireframe(bool on);
    // Zustand einer Mischart und Rückseitentest des Durchgangs (Flag 0x2000000).
    void set_state(const BlendState& state, bool cull_cw);
    // Textur für die folgenden Dreiecke; 0 = Weißtextur. has_mipmaps: Textur hat alle Mip-Stufen (sonst Filter ohne
    // Mipmaps, damit die Textur vollständig bleibt).
    void bind_texture(unsigned texture, bool has_mipmaps);
    // Vergisst die gemerkte Bindung und bindet die Weißtextur (seit Vorbereitung Welle 4). Aufrufen, nachdem eine
    // Textur außerhalb des Backends gelöscht wurde: GL darf ihren Namen neu vergeben, und bind_texture würde sonst das
    // Binden des neuen Objekts überspringen.
    void invalidate_texture();

    // Dreiecksliste: je drei Indizes ein Dreieck. Indizes außerhalb von vertices: nichts zeichnen, Fehler im Log.
    void draw_triangles(std::span<const ScreenVertex> vertices, std::span<const uint16_t> indices);
    // Linienliste wie D3DPT_LINELIST (seit Vorbereitung Welle 4): je zwei Indizes eine Linie von einem Pixel Breite.
    // Indizes außerhalb von vertices: nichts zeichnen, Fehler im Log.
    void draw_lines(std::span<const ScreenVertex> vertices, std::span<const uint16_t> indices);

    // Farbe eines Fensterpixels (y von oben) im Rückpuffer, vor dem swap. Für Testprogramme und Bildvergleich.
    Argb read_pixel(int window_x, int window_y) const;
    // Ganzer Rückpuffer am Stück (seit Vorbereitung Welle 5, Wunsch aus Welle 4: --shot las Pixel einzeln, 7 bis
    // 10 s je Foto): RGBA8, window_w * window_h * 4 Byte, Zeilen von oben. Leer ohne Bild.
    std::vector<uint8_t> read_window_rgba() const;

    // Gemerkten GL-Zustand verwerfen und den Grundzustand von begin_frame ohne Löschen neu setzen (seit Vorbereitung
    // Welle 5): Shaderpaar, Briefkasten, Mischen, Tiefe, Weißtextur, keine Puffer gebunden. Aufrufen, nachdem ein
    // anderer GL-Teil mitten im Bild gezeichnet hat (render::TerrainRenderer), sonst hält das Backend fremde Bindungen
    // für die eigenen.
    void invalidate_state();

    ViewportRect viewport() const { return viewport_; }
    unsigned white_texture() const { return white_; }

private:
    void apply_base_state();  // Briefkasten, Grundzustand, Shaderpaar (begin_frame ohne Löschen)
    void apply_texture_params();
    void draw_indexed(unsigned mode, size_t per_primitive, std::span<const ScreenVertex> vertices,
                      std::span<const uint16_t> indices);

    const GlApi* gl_ = nullptr;
    GLuint program_ = 0, vs_ = 0, fs_ = 0;
    GLuint vbo_ = 0, ibo_ = 0;
    GLuint white_ = 0;
    GLint u_scale_ = -1, u_tex_ = -1, u_fog_ = -1;

    int window_w_ = 0, window_h_ = 0;
    int logical_w_ = 0, logical_h_ = 0;
    ViewportRect viewport_;

    BlendState state_;
    bool cull_ = false;
    bool state_valid_ = false;
    Argb fog_ = kDefaultFogColour;
    Argb fog_sent_ = 0;
    bool fog_valid_ = false;
    unsigned texture_ = 0;
    bool texture_mips_ = false;
    bool tex_params_valid_ = false;
    bool index_error_logged_ = false;
};

// Unscharfe Ränder (Handbuch 6; Rechnung in render/border_blur.h, Umsetzung render/gl_border.cpp): Das Bild geht per
// glCopyTexSubImage2D in eine Textur mit automatischen Mip-Stufen (GL_GENERATE_MIPMAP, GL 1.4, kein FBO), eine kleine
// Stufe wird zurückgelesen, auf der CPU auf 32x24 gemittelt und bilinear neben das Bild gezeichnet. Neu gerechnet
// wird nur alle kInterval Bilder; zurückgelesen wird die Kopie vom letzten Mal (die GPU ist damit längst fertig),
// nur nach einem Größenwechsel sofort.
class GlBorderBlur {
public:
    static constexpr int kInterval = 4;

    struct Stats {
        uint32_t updates = 0;   // Neuberechnungen des Rasters
        double total_ms = 0.0;  // Zeit darin (Rücklesen, Mitteln, Hochladen, Kopieren)
        double average_ms() const { return updates ? total_ms / updates : 0.0; }
    };

    void shutdown();  // Texturen freigeben, solange der GL-Kontext lebt
    // Nach dem letzten Zeichnen des Bildes, vor dem swap: Ränder neben display.viewport() füllen. Ohne Ränder
    // (Bild deckt das Fenster) kostet der Aufruf nichts.
    void draw(GlBackend& backend, const Display& display);
    const Stats& stats() const { return stats_; }

private:
    void read_grid();        // aus der Mip-Stufe der letzten Kopie rechnen und hochladen
    void create_textures();  // Kopie und Raster beim ersten Rand
    // Sichtbaren Teil des Bildes (visible, y von oben) kopieren und das Raster neu rechnen.
    void update_grid(const DisplayRect& visible, int window_h, bool resized);
    // Randrechtecke mit dem Raster über das ganze Fenster zeichnen.
    void draw_rects(GlBackend& backend, const Display& display) const;

    GLuint copy_ = 0, grid_texture_ = 0;
    int copy_w_ = 0, copy_h_ = 0;
    int age_ = 0;  // Bilder seit der letzten Kopie
    bool pending_ = false;
    bool grid_valid_ = false;
    BlurGrid grid_;
    std::vector<uint8_t> pixels_;
    Stats stats_;
};

}  // namespace restta::render
