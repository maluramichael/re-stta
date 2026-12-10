# Renderer: SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1: Umsetzung auf OpenGL 2.1 (4)

Teil von [docs/engine/renderer.md](../renderer.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Keine Funktionstabelle, keine Treiber-DLL, keine Adressen: Spielcode ruft `restta::render::Renderer` direkt.
- Die Vertex-Pipeline des Originals bleibt auf der CPU (Umrechnung, Clipping, Projektion, Nebel, Licht): gleiche Mathematik wie das Original, testbar ohne GL, und sie braucht keine Shader-Funktionen über GLSL 1.20. GL rastert nur noch.
- Bis zu 32 Clip-Ebenen (Platz im Systemzustand) passen nicht in GL-Clip-Ebenen (in 2.1 garantiert 6); deshalb CPU-Clipping wie im Original. Ohne Ebenen schneidet die GL-Hardware ohnehin am Sichtvolumen.
- OpenGL 2.1 / GLSL 1.20 und Windows XP: nur Funktionen bis 2.1, alles über 1.1 über `platform::gl_proc`. Keine FBOs (erst 3.0 bzw. `GL_EXT_framebuffer_object`; nur mit Prüfung und Ersatzweg). Briefkasten über `glViewport` und `glScissor`. Mipmaps auf der CPU (Kastenfilter) oder `GL_GENERATE_MIPMAP` (Kern seit 1.4), nicht `glGenerateMipmap` (3.0). VBOs (Kern 1.5) mit `GL_STREAM_DRAW`, Inhalt je Bild neu.
- float wie im Original; Ergebnisse dürfen in der letzten Stelle abweichen (x87-Zwischenwerte), Tests vergleichen mit Toleranz.

### 4.2 Module und Header unter `engine/render/`

| Header | Inhalt | hängt ab von |
|---|---|---|
| `render/gl_api.h` | GL-2.1-Funktionszeiger (Shader, Programme, Uniforms, Attribute, VBO), Laden über `platform::gl_proc`, Versionsprüfung, Fehlerlog | `platform/gl.h`, `platform/platform.h` |
| `render/ppm.h` | PPM-Leser `P6`/`P7` (Kommentare, Maxwert, Zweierpotenz-Prüfung), Ergebnis RGBA8 in Dateizeilenfolge, Alpha-Kennung | nur Standardbibliothek |
| `render/mipmap.h` | Mip-Kette auf der CPU (2x2-Mittel) | |
| `render/texture_names.h` | Namensregeln: `_l`-Suffix, Vergleichs-/Ersatzendung, Normierung, Schlüssel ohne Groß-/Kleinschreibung | |
| `render/textures.h` | `TextureRegistry`: Name → ID, Zustände (angemeldet, geladen, hochgeladen), Vorladen, Alpha-Flag, Purge, Neuladen, Streaming-Textur | `core/files.h`, `ppm.h`, `gl_api.h` |
| `render/scene_state.h` | `ViewParams` (die 0x18 Dwords mit Namen), `DepthLayer`-Tabelle (3.3), abgeleitete Terme | `core/math.h` |
| `render/projection.h` | `project()`, `depth()`, `fog_factor()`, `additive_fade()`, `screen_vertex()`, Tiefenvorspannung | `scene_state.h` |
| `render/clip.h` | Polygon- und Linienclipping an Ebenen (Farbe und UV mitgeschnitten), bis 32 Ebenen | `core/math.h` |
| `render/lighting.h` | Vertexfarbe aus Normale, Grundfarbe, Lichtern; Rückseitentest | `core/math.h` |
| `render/passes.h` | `enum class Pass` (13 Werte), Tabelle `PassDesc` (Schlüssel, Mischart, Cull, Sortierung), `BlendMode`-Beschreibung als GL-Zustand | |
| `render/draw_queue.h` | Sammeln je Pass und Textur, sortierter Pass mit 0x400 Fächern, Flush-Arten | `passes.h` |
| `render/gl_backend.h` | Zustandsabbild Mischart → GL, Shaderpaar, Streaming-VBO, Zeichnen der Warteschlangen, Linien, Löschen | `gl_api.h`, `draw_queue.h` |
| `render/display.h` | logische Größe (640x480 bzw. Benutzermodus), Briefkasten-Rechteck, Modusliste, Vollbild | `platform/platform.h` |
| `render/renderer.h` | Fassade für das Spiel (4.3) | alle obigen |
| `render/stats.h` | Zähler je Bild (Dreiecke, Batches, Texturwechsel) für das Debug-Overlay | |

Shaderpaar (GLSL 1.20, Beschreibung, keine Implementierung): Attribute Bildschirmposition (x, y in Pixeln der logischen Fläche), `depth`, `rhw`, Farbe RGBA, Nebelfaktor, UV. Der Vertex-Shader rechnet `ndc = (2·x/W - 1, 1 - 2·y/H, 2·depth - 1)` und setzt `gl_Position = vec4(ndc, 1.0) / rhw`, damit GL perspektivisch korrekt interpoliert wie Direct3D bei `XYZRHW` (eine affine Interpolation wäre falsch). Der Fragment-Shader: `texel · farbe`, dann `mix(nebelfarbe, rgb, nebel)`; ohne Textur eine 1x1-Textur in Weiß. Die Bildschirmebene (Pass HUD) bekommt `rhw = 1/z` wie in `x87_physical_vertex`; bei gleicher Tiefe aller Ecken eines Polygons ist die Interpolation dann affin wie im Original.

Mischart → GL (Herleitung aus 3.5):

| Mischart | `glBlendFunc` | `glDepthMask` | Tiefenversatz | Wrap | Filter |
|---|---|---|---|---|---|
| 0 | `GL_ONE, GL_ZERO`, mit Pass 5 aktiv `GL_DST_COLOR, GL_ZERO` | true | 0 | `GL_CLAMP_TO_EDGE` | `GL_LINEAR_MIPMAP_LINEAR` / `GL_LINEAR` |
| 1 | `GL_ONE, GL_ZERO` | true | 0 | `GL_CLAMP_TO_EDGE` | wie 0 |
| 2 | `GL_ONE, GL_ONE` | false | `depth - 0.0003`, dazu `ZBIAS 1` | `GL_CLAMP_TO_EDGE` | wie 0 |
| 3 | `GL_ONE, GL_ONE` | false | `ZBIAS 16` | `GL_CLAMP_TO_EDGE` | wie 0 |
| 6 | `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` | true | 0 | `GL_REPEAT` | wie 0, Nebelfarbe quadriert |
| 7 | `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` | false | `depth - 0.0001`, dazu `ZBIAS 15` | `GL_REPEAT` | wie 0 |
| 8 | `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` | true | 0 | `GL_CLAMP_TO_EDGE` | `GL_NEAREST` / `GL_NEAREST`, keine Mipmaps |

- `ZBIAS` (D3D7: ganzzahlig 0 bis 16, Wirkung treiberabhängig) wird zu `glPolygonOffset(0, -k)` (Annahme, im Bildvergleich abstimmen).
- `GL_CLAMP_TO_EDGE` ist Kern seit 1.2; Direct3D-`CLAMP` entspricht ihm.
- Rückseiten: Direct3D `CULL_CW` entfernt Dreiecke, die auf dem Bildschirm im Uhrzeigersinn laufen. Die Abbildung `ndc.y = 1 - 2·y/H` lässt jeden Punkt an seiner Stelle auf dem Bildschirm, die sichtbare Windung bleibt also gleich (Beispiel A(320,50), B(500,400), C(140,400): Kreuzprodukt in y-unten-Koordinaten +126000, nach `y' = H - y` -126000, beide Male "im Uhrzeigersinn"). Daher `glFrontFace(GL_CCW)` mit `glCullFace(GL_BACK)`, die GL-Vorgabe (Herleitung, Test mit genau diesem Dreieck in R1).
- Tiefentest `GL_LEQUAL`, Löschwert 1.0; `glDepthRange(0, 1)`.
- `rs[0] & 0x40000` (Drahtgitter, ohne Textur) als Debugschalter `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)`.
- Halbes Pixel: Direct3D-7-Bildschirmkoordinate `sx` entspricht OpenGL-Fensterkoordinate `sx + 0.5` (Pixelmitten auf ganzen bzw. halben Werten); im Vertex-Shader oder beim Abbilden ausgleichen.

### 4.3 Kernschnittstelle (Skizze)

```cpp
// engine/render/scene_state.h
namespace restta::render {

// Ansichtszustand, Felder wie der 0x18-Dword-Block von SPPD_SetRenderState (D3D 0x10003810), mit Namen.
struct ViewParams {
    float near_z = 1.0f, far_z = 2.0f;      // [1], [2]
    float depth_min = 0.0f, depth_max = 1.0f; // [3], [4]: Ausschnitt des Z-Puffers
    float scale_x = 1.0f, scale_y = 1.0f;   // [5], [6]
    float center_x = 0.0f, center_y = 0.0f; // [7], [8]: Bildschirmpixel
    mat4 model, view;                       // [9], [10]
    std::vector<Plane> clip_planes;         // [11..13], höchstens 32
    uint32_t colour = 0xffffffff;           // [20]
    float terrain_detail = 0.72f;           // [21]
    uint32_t fog_colour = 0x00ca6138;       // [22], Vorgabe aus set_default_render_states_100058d0
    bool wireframe = false;                 // rs[0] & 0x40000
};

// Tabelle 0x560990 (10 Einträge): Tiefenebenen der Bildschirmansichten.
struct DepthLayer { float near_z, far_z, depth_min, depth_max; int priority; };
std::span<const DepthLayer> depth_layers();

// Aus ViewParams abgeleitet (fog_terms_x87): depth = depth_bias_a - depth_bias_b * w.
struct ProjectionTerms { float k, a, b; };
ProjectionTerms derive_terms(const ViewParams& v);

}  // namespace restta::render

// engine/render/projection.h
namespace restta::render {

struct ScreenVertex { float x, y, depth, rhw; uint32_t colour; uint8_t fog; float u, v; };

ScreenVertex project(const ViewParams& v, const ProjectionTerms& t, vec3 view_pos);  // 3.4
uint8_t fog_factor(float depth);            // > 0.997: (1 - depth) * 84999.4, sonst 255
float additive_fade(float depth);           // > 0.997: (1 - depth) * 333.331, sonst 1
float biased_depth(float depth, BlendMode m);  // Mischart 2: -0.0003, 7: -0.0001, nicht unter 0
ScreenVertex screen_vertex(const ProjectionTerms& t, vec3 pixel_pos);  // Physical: trunc, Tiefe aus z

}  // namespace restta::render

// engine/render/passes.h
namespace restta::render {

enum class Pass : uint8_t {  // Reihenfolge = Schlüssel aufsteigend (3.5)
    TerrainBase,  // Schlüssel 5
    Layer10, TerrainDetail /*15*/, Layer20, Layer25, Modulate50 /*Index 5*/, Layer100, Layer200,
    World /*400*/, Layer500, Additive /*600*/, AlphaSorted /*700*/, Hud /*800*/,
};
enum class BlendMode : uint8_t { Opaque0 = 0, Opaque1 = 1, Add2 = 2, Add3 = 3, Alpha6 = 6, Alpha7 = 7, Hud8 = 8 };
struct PassDesc { uint16_t key; BlendMode blend; bool cull_cw; bool sorted; uint8_t layer_index; };
const PassDesc& pass_desc(Pass p);
Pass pass_from_layer_index(int index);  // Index 0..12 wie SPPD_EnableLayer / RenderFVFPolygonLayer

}  // namespace restta::render

// engine/render/textures.h
namespace restta::render {

using TextureId = uint32_t;
inline constexpr TextureId kNoTexture = 0xffffffff;

struct TextureNameRules {
    bool low_res_all = false;      // SPPD_SetLowResTextureState
    bool low_res_effects = true;   // SPPD_SetLowResEffectTextureState, Vorgabe nach SPPD_Create
    std::string compare_ext, replace_ext;  // SPPD_SetTextureComparison/ReplaceExtension
};
std::string apply_name_rules(std::string_view name, const TextureNameRules& r);  // 3.9 Schritte 1 und 2

class TextureRegistry {
public:
    explicit TextureRegistry(const files::FileSystem& fs);
    TextureId get_id(std::string_view name, bool create = true);  // wie SPPD_TextureGetID, Regeln angewandt
    bool has_alpha(TextureId id) const;                           // P7
    void set_preload(bool on);
    void ensure_uploaded(TextureId id);                           // spätestens beim Zeichnen
    void reload(TextureId id);                                    // SPPD_ForceTextureL2
    void purge();                                                 // SPPD_PurgeTextures: alle IDs ungültig
    TextureId create_streaming(int width, int height);           // Videobild
    void update_rgb(TextureId id, const uint8_t* rgb, int stride);
    TextureNameRules& rules();
};

}  // namespace restta::render

// engine/render/renderer.h
namespace restta::render {

struct PolyVertex { vec3 pos; uint32_t colour; float u, v; };  // ARGB wie D3DCOLOR
enum class PolyKind { World, WorldNoFog, Alpha, AlphaNoFog, Additive };
struct NearBlend { float near_z, scale; };

struct MeshView {                   // aus dem Modell-Subsystem, ohne Dateiformat
    std::span<const vec3> positions;
    std::span<const MeshTriangle> triangles;  // Textur, Flächennormale, beidseitig, drei Indizes
    std::span<const vec3> vertex_normals;     // falls vorhanden (Layout im Original vermutet)
    std::span<const vec2> uvs;
    float fade_distance = 0; bool no_fade = false;
};
struct Light { vec3 direction; float intensity; vec4 colour; };

class Renderer {
public:
    bool init(platform::Window& window, const files::FileSystem& fs);
    void shutdown();

    // Anzeige
    void set_logical_size(int w, int h);       // 640x480 Front End, sonst Benutzermodus (SPPD_Modify)
    std::vector<DisplayMode> display_modes() const;
    void begin_frame();                        // entspricht EndScene des Vorgängers + Present + BeginScene
    void end_frame();                          // Flush aller Pässe, Linien, swap
    void clear(bool colour, bool depth, uint32_t argb);

    // Ansicht
    void set_view(const ViewParams& v);        // SPPD_SetRenderState
    const ViewParams& view() const;            // SPPD_GetRenderState
    void enable_pass(Pass p, bool on);         // SPPD_EnableLayer

    // Zeichnen (Punkte im Sichtraum, außer submit_screen_polygon)
    void submit_polygon(PolyKind k, std::span<const PolyVertex> v, TextureId t, uint32_t clip_mask);
    void submit_polygon_layer(Pass p, std::span<const PolyVertex> v, TextureId t, uint32_t clip_mask);
    void submit_polygon_near_blend(std::span<const PolyVertex> v, TextureId t, uint32_t clip_mask, NearBlend nb);
    void submit_screen_polygon(std::span<const PolyVertex> v, TextureId t);  // HUD, Pixel + Tiefe
    void draw_line_world(vec3 a, vec3 b, uint32_t ca, uint32_t cb);
    void draw_line_view(vec3 a, vec3 b, uint32_t ca, uint32_t cb);
    void draw_mesh(const MeshView& m, const mat4& model_view, vec4 ambient,
                   std::span<const Light> lights, uint32_t clip_mask, bool always_alpha);
    void submit_terrain_batch(std::span<const TerrainVertex> v, std::span<const uint16_t> idx,
                              TextureId base, TextureId detail);  // Pässe TerrainBase und TerrainDetail
    void set_terrain_ambient(uint32_t argb);  // SPPD_SetTerrainAmbientColour

    // Abschicken
    void flush(bool include_hud);              // SPPD_Flush / SPPD_FlushNoHud
    void flush_alpha();                        // SPPD_FlushAlpha
    void flush_hud();                          // SPPD_FlushHUD

    TextureRegistry& textures();
    const FrameStats& stats() const;
};

}  // namespace restta::render
```

### 4.4 Datenfluss

1. Start: Plattform öffnet Fenster und GL-Kontext; `Renderer::init` lädt GL-Funktionen, baut das Shaderpaar, die 1x1-Weißtextur und die Pässe. Logische Größe 640 x 480 (Front End).
2. Laden: Spielcode und Nachbarn melden Texturen per Name an (`get_id`); mit Vorladen liest `ppm.h` über `core/files` sofort und lädt hoch, sonst beim ersten Zeichnen.
3. Je Bild (Ablauf vom Nachbarn Start/Schleife): `begin_frame`; je Ansicht in Reihenfolge `set_view` (Tiefenebene oder 3D-Kamera), dann Zeichenaufrufe der Knoten mit `flush(false)` nach jedem Rückruf und `flush_alpha` + `flush_hud` je Knoten (wie `view_draw`); `end_frame` schickt den Rest und tauscht die Puffer.
4. Innen: Zeichenaufruf → CPU: Clipping (`clip.h`) → Projektion, Nebel, Licht (`projection.h`, `lighting.h`) → Warteschlange je Pass und Textur bzw. Sortierfach (`draw_queue.h`) → beim Flush `gl_backend.h`: Zustand je Mischart, Streaming-VBO, `glDrawElements(GL_TRIANGLES)` bzw. je sortiertem Polygon ein Fächer.

Unterschied zum Original, gewollt: Das Bild wird am Ende des eigenen Frames gezeigt statt am Anfang des nächsten (eine Frame weniger Verzögerung). Inhalt und Reihenfolge innerhalb des Bildes bleiben gleich.

### 4.5 Abhängigkeiten

- braucht: `platform/platform.h` (Fenster, `gl_proc`, Größe, Vollbild; neu: Liste der Bildschirmmodi), `platform/gl.h`, `core/files.h`, `core/math.h` (`mat4` spaltenweise; die Matrizen des Originals passen ohne Umrechnung, 4.3), `core/log.h`.
- wird gebraucht von: Ablauf/Ansichten, Oberfläche und Schrift, Effekte, Modelle, Terrain, Video, Debug-Overlay.
