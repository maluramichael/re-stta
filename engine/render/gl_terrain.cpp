// GL-Teil des Terrains: render::TerrainRenderer (render/terrain_renderer.h, Paket w5-terrain-gl; architektur.md 10,
// docs/engine/renderer.md 3.11 und R10, docs/engine/welt-terrain.md 3.2 und W8).
//
// Belege am Nachbau der D3D.dll (src/d3d/game/*.cpp, Nvidia-Stand, Basis 0x10000000):
// - Zwei Stapel je Feld (terrain_fill_patch_dual_1000dc80, Eckpunkte über record_fill_dual_1000d970; der Weg mit
//   Clipping terrain_fill_patch_clipped_1000d4a0 schreibt dieselben Farben):
//     Stapel 1: Durchgang TerrainFirst (Feld +0x13c, Index 0, Schlüssel 5, Flags 0x3000001: Mischart 1 ONE/ZERO,
//               Rückseiten weg), Textur [patch+0x20] (Großtextur), UV aus der Tabelle plus Zellversatz
//               ([0x100bb280], [0x100bb29c]), Farbe = Umgebungsfarbe [0x1002847c] (SPPD_SetTerrainAmbientColour).
//     Stapel 2: Durchgang TerrainSecond (Feld +0x144, Index 2, Schlüssel 15, Flags 0x2000000: Mischart 0, Rückseiten
//               weg), Textur [patch+0x1c] & 0x1fffffff (Oberfläche), UV aus der Ausrichtungstabelle [0x100bb284],
//               Farbe 0xffffffff.
//   Die Punktfarbe des Gitters (TerrainVertex::colour, dobjsample.dat) schreibt 0x1000d970 nicht in den Stapel; sie
//   wird hier darum nicht gezeichnet.
// - Mischung: feature_set_render_state_100093a0 Fall 0 setzt SRCBLEND 9 (DESTCOLOR), solange Feld +0xc von
//   Durchgang 5 (+0x150) gesetzt ist, sonst 2 (ONE); DESTBLEND 1 (ZERO). feature_create_10009870 setzt +0xc = 1 für
//   alle Durchgänge. Einziger Aufruf von SPPD_EnableLayer in der Exe (Bytesuche renderer.md 3.1, Kandidat; im
//   Nachbau entry_d2_message_481da0, Aufruf [tabelle+0x30] bei STTA 0x48253b): Durchgang 5 wird bei der Kante von
//   Taste 0x32 umgeschaltet, Merker 0x5b1f68 beginnt mit 0 (.data der Exe), der erste Druck schaltet ihn aus
//   (vermutet eine Debugtaste). Im Einsatz ist Durchgang 5 also an, Stapel 2 multipliziert Stapel 1: Bild =
//   (Großtextur · Umgebungsfarbe) · Oberflächentextur. Gelesen wird der Schalter beim Zeichnen
//   (Renderer::pass_enabled), ausgeschaltete Terrain-Durchgänge zeichnen nicht (feature_flush_10009dc0).
// - Nebel: beide Stapel bekommen denselben Specular-Alpha aus der Tiefe (0x1000d970: depth > [0x100231cc] 0.997:
//   (1 - depth) · [0x100231d0] 84999.4 über __ftol, sonst [0x100231b8] 255; bei Randbyte 9 ≠ 0 höchstens 255 - Byte).
//   Mischart 0 und 1 setzen FOGCOLOR = rs[22] ohne Quadrat. Folge: Ganz im Nebel ergibt die Multiplikation
//   F · F / 255, also square_fog_colour(F), genau die Farbe, auf die Mischart 6 (Modelle, Kartenobjekte) zuläuft.
//   Das stützt unabhängig, dass die Multiplikation der Normalfall ist (Prüfung in tools/render/terrainshot.cpp).
// - Texturstufe 0 bei Mischart 0 und 1: ADDRESS 3 (CLAMP), MAGFILTER 2 und MINFILTER 2 (LINEAR), MIPFILTER 3
//   (LINEAR); ZWRITEENABLE 1, ZBIAS 0; CULLMODE 2 (CW) bei Flag 0x2000000 (feature_set_render_state_100093a0).
//   Hier aus render::blend_state und render::pass_desc genommen, damit es nur eine Tabelle gibt.
// - Projektion in 0x1000d970: w = [0x100231c0] (-1.0) / z, x = scale_x · x · w + center_x, y ebenso,
//   depth = rs[25] - rs[26] · w, rhw = w; gleich render::project (x87 mit 80-Bit-Zwischenwerten im Original).
//
// Umsetzung: Ein Shaderpaar für beide Stapel. Der Vertex-Shader rechnet den Weltpunkt mit dem 3x4-Teil von
// ViewParams::view in den Sichtraum (wie transform_affine bzw. vec3_transform_affine_10015c30, ohne Teilung durch w)
// und daraus die Clip-Raum-Lage in linearer Form: algebraisch dasselbe wie render::project und danach der
// Vertex-Shader von GlBackend (+0,5 für die Pixelmitte, /rhw), aber ohne 1/z, damit Punkte nahe der Kamera oder
// dahinter nicht entgleisen (dort schneidet die Hardware am Sichtvolumen wie bei jedem Dreieck):
//   clip.w = -z
//   clip.x = 2·scale_x/W · x + (2·(center_x + 0,5)/W - 1) · (-z)
//   clip.y = -2·scale_y/H · y + (1 - 2·(center_y + 0,5)/H) · (-z)
//   clip.z = (2·depth_offset - 1) · (-z) - 2·depth_scale        (ergibt ndc.z = 2·depth - 1)
// Der Nebel je Ecke wie render::fog_factor aus depth = depth_offset - depth_scale · (-1/z), Schwelle und Faktor als
// Uniform mit den Bitmustern des Originals. Die nahe und ferne Ebene (near_z, far_z der Ansicht, gleich depth_min und
// depth_max) schneidet der Fragment-Shader über die interpolierte Entfernung -z (discard); die Hardware allein
// schnitte erst bei Tiefe 0 und 1 (etwa 0,8 m und 534 m bei Eintrag 6). Beide Stapel laufen durch dasselbe Programm
// mit invariant gl_Position, damit Stapel 2 die Tiefe von Stapel 1 bitgleich trifft (Tiefentest LEQUAL).
//
// ABWEICHUNG: Nebel hinter Tiefe 1 (jenseits der fernen Ebene) ist 0 wie render::fog_factor; das Original nimmt das
// untere Byte von __ftol eines negativen Werts. Solche Punkte schneidet ohnehin die ferne Ebene weg.
// ABWEICHUNG: Das Original schneidet Felder, die eine Ebene der Ansicht kreuzen, auf der CPU
// (terrain_fill_patch_clipped_1000d4a0 mit den Ebenen [patch+0x48]). Hier schneidet der Fragment-Shader an der nahen
// und fernen Ebene (discard über -z) und Viewport und Scissor an den Seiten. Gleiches Bild, solange die Seitenebenen
// die Bildränder sind, wie es die Konvention in world/camera.h festlegt.
// ORIGINAL: Jeder Stapel wird vor dem Mischen genebelt (Direct3D nebelt vor dem Alpha-Blending), voller Nebel ergibt
// darum F · F / 255 = square_fog_colour(F). Test: restta_terrainshot "Kartenrand ganz im Nebel".
#include "render/terrain_renderer.h"

#include "core/log.h"
#include "render/blend_state.h"
#include "render/gl_api.h"
#include "render/gl_backend.h"
#include "render/passes.h"
#include "render/projection.h"
#include "render/scene_state.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

namespace restta::render {

namespace {

// Ecke im VBO, 32 Byte.
struct GpuVertex {
    float x, y, z;             // Weltkoordinaten
    float base_u, base_v;      // Stapel 1
    float detail_u, detail_v;  // Stapel 2
    uint8_t edge_fade;         // Randabblendung, als ganze Zahl 0..255 an den Shader
    uint8_t pad[3];
};
static_assert(sizeof(GpuVertex) == 32, "GpuVertex: 32 Byte erwartet");

enum Attrib : GLuint { kAttrPos = 0, kAttrUv = 1, kAttrEdge = 2 };

constexpr GLenum kTextureUnit0 = 0x84C0;  // GL_TEXTURE0 (1.3)

// Höchstzahl Ecken je Kachel bei 16-Bit-Indizes.
constexpr uint32_t kMaxTileVertices = 65536;

constexpr const char* kVertexShader = R"(#version 120
attribute vec3 a_pos;      // Weltpunkt
attribute vec2 a_uv;       // UV des Stapels (Großtextur bzw. Oberfläche)
attribute float a_edge;    // Randabblendung 0..255
uniform vec3 u_view0;      // Spalten des 3x4-Teils von ViewParams::view
uniform vec3 u_view1;
uniform vec3 u_view2;
uniform vec3 u_view3;
uniform vec2 u_clip_x;     // clip.x = u_clip_x.x * p.x + u_clip_x.y * (-p.z)
uniform vec2 u_clip_y;     // clip.y = u_clip_y.x * p.y + u_clip_y.y * (-p.z)
uniform vec2 u_clip_z;     // clip.z = u_clip_z.x * (-p.z) - u_clip_z.y
uniform vec2 u_depth;      // depth_offset, depth_scale (rs[25], rs[26])
uniform vec2 u_fog;        // Schwelle 0.997, Faktor 84999.4
varying vec2 v_uv;
varying float v_fog;
varying float v_dist;
varying vec2 v_world;
invariant gl_Position;
void main() {
    vec3 p = u_view0 * a_pos.x + u_view1 * a_pos.y + u_view2 * a_pos.z + u_view3;
    float d = -p.z;
    gl_Position = vec4(u_clip_x.x * p.x + u_clip_x.y * d, u_clip_y.x * p.y + u_clip_y.y * d,
                       u_clip_z.x * d - u_clip_z.y, d);
    float w = -1.0 / p.z;
    float depth = u_depth.x - u_depth.y * w;
    float f = 255.0;
    if (depth > u_fog.x) {
        float g = (1.0 - depth) * u_fog.y;
        f = g > 0.0 ? min(floor(g), 255.0) : 0.0;
    }
    v_fog = min(f, 255.0 - a_edge) / 255.0;
    v_uv = a_uv;
    v_dist = d;
    v_world = a_pos.xy;
}
)";

// Textur mal Stapelfarbe (Stufe 0 MODULATE), Nebel nur auf RGB wie im Shader des GlBackend.
// Lamps: the original projects a torchlight quad of 10 m x 25 m ahead of each unit (light_cone_quad_create_409140,
// black at the unit, 0xfffff0d9 at the far end) and adds it in layer 1 (ONE/ONE) between the two terrain stacks, so
// the surface texture multiplies ground colour plus lamp. Here the fragment shader of stack 1 adds it per pixel.
// The 16 is render::kMaxLamps.
constexpr const char* kFragmentShader = R"(#version 120
uniform sampler2D u_torch;
uniform int u_lamps;
uniform vec4 u_lamp[16];   // xy position, zw direction
uniform sampler2D u_tex;
uniform vec3 u_colour;     // Stapelfarbe RGB
uniform vec2 u_alpha;      // x: Alpha der Stapelfarbe
uniform vec3 u_fog_colour;
uniform vec2 u_range;      // nahe und ferne Ebene (Entfernung -z)
varying vec2 v_uv;
varying float v_fog;
varying float v_dist;
varying vec2 v_world;
void main() {
    if (v_dist < u_range.x || v_dist > u_range.y) discard;
    vec4 c = texture2D(u_tex, v_uv) * vec4(u_colour, u_alpha.x);
    for (int i = 0; i < 16; ++i) {
        if (i >= u_lamps) break;
        vec2 rel = v_world - u_lamp[i].xy;
        float along = dot(rel, u_lamp[i].zw) / 25.0;
        float side = dot(rel, vec2(-u_lamp[i].w, u_lamp[i].z)) / 10.0;
        if (along < 0.0 || along > 1.0 || abs(side) > 0.5) continue;
        c.rgb += texture2D(u_torch, vec2(0.5 + side, 1.0 - along)).rgb * vec3(1.0, 0.9412, 0.851) * along;
    }
    c.rgb = min(c.rgb, vec3(1.0));
    gl_FragColor = vec4(mix(u_fog_colour, c.rgb, v_fog), c.a);
}
)";

// Wert für wireframe von Impl::bind_texture: Textur zeichnen.
constexpr bool kTextured = false;

struct TileDraw {
    TextureId texture = kNoTexture;
    uint32_t first_index = 0;
    uint32_t index_count = 0;
};

struct Tile {
    uint32_t first_vertex = 0;
    TileDraw base;
    std::vector<TileDraw> detail;
};

// Kachel und Stapel eines Zeichenaufrufs, nur für den Fehlertext.
struct DrawSite {
    size_t tile_index = 0;
    const char* what = "";
};

// Prüft einen Zeichenaufruf gegen Indexliste und Kachel; leer bei Erfolg.
std::string check_draw(const TerrainBatch& b, const TerrainTile& t, const TerrainDraw& d, DrawSite site) {
    const size_t tile_index = site.tile_index;
    const char* const what = site.what;
    char buf[200];
    if (d.index_count % 3 != 0) {
        std::snprintf(buf, sizeof buf, "Kachel %zu, %s: %u Indizes sind kein Vielfaches von 3", tile_index, what,
                      unsigned(d.index_count));
        return buf;
    }
    if (static_cast<uint64_t>(d.first_index) + d.index_count > b.indices.size()) {
        std::snprintf(buf, sizeof buf, "Kachel %zu, %s: Indizes %u bis %u außerhalb der Liste (%zu)", tile_index, what,
                      unsigned(d.first_index), unsigned(d.first_index + d.index_count), b.indices.size());
        return buf;
    }
    for (uint32_t i = 0; i < d.index_count; ++i) {
        const uint16_t k = b.indices[d.first_index + i];
        if (k >= t.vertex_count) {
            std::snprintf(buf, sizeof buf, "Kachel %zu, %s: Index %u außerhalb der Kachel (%u Ecken)", tile_index, what,
                          unsigned(k), unsigned(t.vertex_count));
            return buf;
        }
    }
    return {};
}

// Erst alles prüfen, dann GL anfassen: bei einem Fehler bleibt der vorher geladene Stapel stehen.
Result<std::vector<Tile>> check_tiles(const TerrainBatch& batch) {
    std::vector<Tile> tiles;
    tiles.reserve(batch.tiles.size());
    for (size_t i = 0; i < batch.tiles.size(); ++i) {
        const TerrainTile& t = batch.tiles[i];
        if (t.vertex_count > kMaxTileVertices) {
            return Error{"TerrainRenderer::upload: Kachel " + std::to_string(i) + " hat " +
                         std::to_string(t.vertex_count) + " Ecken, höchstens 65536 (16-Bit-Indizes)"};
        }
        if (static_cast<uint64_t>(t.first_vertex) + t.vertex_count > batch.vertices.size()) {
            return Error{"TerrainRenderer::upload: Ecken der Kachel " + std::to_string(i) + " außerhalb der Liste"};
        }
        if (const std::string e = check_draw(batch, t, t.base, DrawSite{i, "Stapel 1"}); !e.empty()) {
            return Error{"TerrainRenderer::upload: " + e};
        }
        Tile out;
        out.first_vertex = t.first_vertex;
        out.base = TileDraw{t.base.texture, t.base.first_index, t.base.index_count};
        out.detail.reserve(t.detail.size());
        for (const TerrainDraw& d : t.detail) {
            if (const std::string e = check_draw(batch, t, d, DrawSite{i, "Stapel 2"}); !e.empty()) {
                return Error{"TerrainRenderer::upload: " + e};
            }
            out.detail.push_back(TileDraw{d.texture, d.first_index, d.index_count});
        }
        tiles.push_back(std::move(out));
    }
    return tiles;
}

std::vector<GpuVertex> gpu_vertices(const TerrainBatch& batch) {
    std::vector<GpuVertex> verts(batch.vertices.size());
    for (size_t i = 0; i < verts.size(); ++i) {
        const TerrainVertex& s = batch.vertices[i];
        GpuVertex& d = verts[i];
        d.x = s.pos.x;
        d.y = s.pos.y;
        d.z = s.pos.z;
        d.base_u = s.uv_base.x;
        d.base_v = s.uv_base.y;
        d.detail_u = s.uv_detail.x;
        d.detail_v = s.uv_detail.y;
        d.edge_fade = s.edge_fade;
        d.pad[0] = d.pad[1] = d.pad[2] = 0;
    }
    return verts;
}

// Mischung, Tiefe, Vorspannung und Rückseiten eines Stapels.
void apply_stack_state(const BlendState& st, bool cull) {
    glBlendFunc(gl_blend_factor(st.src), gl_blend_factor(st.dst));
    glDepthMask(st.depth_write ? GL_TRUE : GL_FALSE);
    if (st.zbias) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(0.0f, -static_cast<float>(st.zbias));
    } else {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }
    if (cull)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);
}

// Was ein Stapel aus TerrainRenderer::draw braucht.
struct StackDraw {
    std::span<const uint32_t> tiles;
    Argb fog_colour = 0;
    int lamps = 0;
    bool multiply = false;
    bool wireframe = false;
};

}  // namespace

struct TerrainRenderer::Impl {
    Renderer& renderer;
    TextureResolver resolver;
    Argb ambient = kDefaultTerrainAmbient;
    TerrainDrawStats stats;

    GLuint program = 0, vs = 0, fs = 0;
    GLuint vbo = 0, ibo = 0;
    GLuint white = 0;
    GLint u_view[4] = {-1, -1, -1, -1};
    GLint u_clip_x = -1, u_clip_y = -1, u_clip_z = -1, u_depth = -1, u_fog = -1;
    GLint u_tex = -1, u_colour = -1, u_alpha = -1, u_fog_colour = -1, u_range = -1;
    GLint u_torch = -1, u_lamps = -1;
    GLint u_lamp[kMaxLamps] = {};

    std::vector<Lamp> lamps;
    TextureId torch = kNoTexture;

    std::vector<Tile> tiles;
    bool warned_outside = false;

    explicit Impl(Renderer& r) : renderer(r) {}

    const GlApi& gl() const { return renderer.gl_api(); }

    Status create_program() {
        if (program) return Ok{};
        const GlApi& g = gl();
        const GlAttribBinding attribs[] = {{"a_pos", kAttrPos}, {"a_uv", kAttrUv}, {"a_edge", kAttrEdge}, {nullptr, 0}};
        auto built = build_program(g, GlProgramSource{kVertexShader, kFragmentShader, attribs, "terrain"});
        if (!built) return Error{built.error()};
        vs = built->shaders.vertex;
        fs = built->shaders.fragment;
        program = built->program;
        static constexpr const char* kViewNames[4] = {"u_view0", "u_view1", "u_view2", "u_view3"};
        for (int i = 0; i < 4; ++i) u_view[i] = g.get_uniform_location(program, kViewNames[i]);
        u_clip_x = g.get_uniform_location(program, "u_clip_x");
        u_clip_y = g.get_uniform_location(program, "u_clip_y");
        u_clip_z = g.get_uniform_location(program, "u_clip_z");
        u_depth = g.get_uniform_location(program, "u_depth");
        u_fog = g.get_uniform_location(program, "u_fog");
        u_tex = g.get_uniform_location(program, "u_tex");
        u_colour = g.get_uniform_location(program, "u_colour");
        u_alpha = g.get_uniform_location(program, "u_alpha");
        u_fog_colour = g.get_uniform_location(program, "u_fog_colour");
        u_range = g.get_uniform_location(program, "u_range");
        u_torch = g.get_uniform_location(program, "u_torch");
        u_lamps = g.get_uniform_location(program, "u_lamps");
        for (int i = 0; i < kMaxLamps; ++i)
            u_lamp[i] = g.get_uniform_location(program, ("u_lamp[" + std::to_string(i) + "]").c_str());

        // Eigene 1x1-Weißtextur für Kennung 0 und Zeichnen ohne Rückruf (die des GlBackend ist privat).
        GLint previous = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        const uint8_t px[4] = {255, 255, 255, 255};
        glGenTextures(1, &white);
        glBindTexture(GL_TEXTURE_2D, white);
        glTexParameteri(GL_TEXTURE_2D, kGlTextureMaxLevel, 0);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous));
        return Ok{};
    }

    void release_buffers() {
        const GlApi& g = gl();
        if (vbo) g.delete_buffers(1, &vbo);
        if (ibo) g.delete_buffers(1, &ibo);
        vbo = ibo = 0;
        tiles.clear();
    }

    void release_all() {
        if (!renderer.ready()) {
            // Ohne Kontext keine GL-Aufrufe; die Objekte sind mit dem Kontext ohnehin fort.
            program = vs = fs = vbo = ibo = white = 0;
            tiles.clear();
            return;
        }
        const GlApi& g = gl();
        release_buffers();
        if (program) {
            g.use_program(0);
            g.detach_shader(program, vs);
            g.detach_shader(program, fs);
            g.delete_program(program);
        }
        if (vs) g.delete_shader(vs);
        if (fs) g.delete_shader(fs);
        if (white) {
            glDeleteTextures(1, &white);
            // GL darf den Namen neu vergeben; das Backend hält ihn nicht (eigene Weißtextur), aber es bindet nach
            // restore_gl_state ohnehin neu.
        }
        program = vs = fs = white = 0;
    }

    // Textur binden und ihre Parameter für den Zustand der Mischart setzen (in GL Teil des Texturobjekts, in
    // Direct3D Zustand der Stufe; darum bei jeder Bindung).
    void bind_texture(TextureId id, const BlendState& st, bool wireframe, GLuint& bound) {
        GlTextureRef ref{white, false};
        if (!wireframe && id != kNoTexture && resolver) {
            const GlTextureRef r = resolver(id);
            if (r.name != 0) ref = r;
        }
        // Immer binden: der Rückruf darf beim Auflösen laden und dabei eine andere Textur gebunden lassen.
        glBindTexture(GL_TEXTURE_2D, ref.name);
        if (ref.name == bound) return;
        bound = ref.name;
        set_texture_filter(st.wrap, st.filter, st.mipmaps && ref.has_mipmaps);
    }

    // Vertex-Attribute auf die Ecken einer Kachel zeigen lassen (OpenGL 2.1 kennt kein BaseVertex).
    void point_attributes(uint32_t first_vertex, bool detail_uv) const {
        const GlApi& g = gl();
        constexpr GLsizei kStride = sizeof(GpuVertex);
        const size_t base = static_cast<size_t>(first_vertex) * sizeof(GpuVertex);
        const auto at = [base](size_t off) { return reinterpret_cast<const void*>(base + off); };
        g.vertex_attrib_pointer(kAttrPos, 3, GL_FLOAT, GL_FALSE, kStride, at(offsetof(GpuVertex, x)));
        g.vertex_attrib_pointer(kAttrUv, 2, GL_FLOAT, GL_FALSE, kStride,
                                at(detail_uv ? offsetof(GpuVertex, detail_u) : offsetof(GpuVertex, base_u)));
        g.vertex_attrib_pointer(kAttrEdge, 1, GL_UNSIGNED_BYTE, GL_FALSE, kStride, at(offsetof(GpuVertex, edge_fade)));
    }

    // Puffer für Ecken und Indizes anlegen und füllen.
    Status upload_buffers(const std::vector<GpuVertex>& verts, const TerrainBatch& batch) {
        const GlApi& g = gl();
        g.gen_buffers(1, &vbo);
        g.gen_buffers(1, &ibo);
        g.bind_buffer(kGlArrayBuffer, vbo);
        g.buffer_data(kGlArrayBuffer, static_cast<std::ptrdiff_t>(verts.size() * sizeof(GpuVertex)), verts.data(),
                      kGlStaticDraw);
        g.bind_buffer(kGlElementArrayBuffer, ibo);
        g.buffer_data(kGlElementArrayBuffer, static_cast<std::ptrdiff_t>(batch.indices.size() * sizeof(uint16_t)),
                      batch.indices.data(), kGlStaticDraw);
        g.bind_buffer(kGlArrayBuffer, 0);
        g.bind_buffer(kGlElementArrayBuffer, 0);
        if (!check_gl_errors("TerrainRenderer::upload")) {
            release_buffers();
            return Error{"TerrainRenderer::upload: OpenGL-Fehler beim Anlegen der Puffer"};
        }
        return Ok{};
    }

    // Sicht, Projektion, Nebel und Schnittebenen als Uniforms des gebundenen Programms.
    void set_view_uniforms(const ViewParams& v) const {
        const ProjectionTerms t = derive_terms(v);
        const int lw = renderer.display().logical_width();
        const int lh = renderer.display().logical_height();
        const double w = lw > 0 ? lw : 1, h = lh > 0 ? lh : 1;
        const GlApi& g = gl();
        for (int c = 0; c < 4; ++c) {
            g.uniform3f(u_view[c], v.view.at(0, c), v.view.at(1, c), v.view.at(2, c));
        }
        g.uniform2f(u_clip_x, static_cast<float>(2.0 * t.scale_x / w),
                    static_cast<float>(2.0 * (static_cast<double>(t.center_x) + 0.5) / w - 1.0));
        g.uniform2f(u_clip_y, static_cast<float>(-2.0 * t.scale_y / h),
                    static_cast<float>(1.0 - 2.0 * (static_cast<double>(t.center_y) + 0.5) / h));
        g.uniform2f(u_clip_z, static_cast<float>(2.0 * t.depth_offset - 1.0), static_cast<float>(2.0 * t.depth_scale));
        g.uniform2f(u_depth, t.depth_offset, t.depth_scale);
        g.uniform2f(u_fog, kFogThreshold, kFogScale);
        g.uniform2f(u_range, v.near_z, v.far_z);
        g.uniform1i(u_tex, 0);
    }

    // Lampen als Uniforms, Fackeltextur auf Einheit 1; ohne sie wird keine Lampe gezeichnet. Rückgabe: Zahl der Lampen.
    int bind_lamps() {
        const GlApi& g = gl();
        int count = 0;
        if (torch != kNoTexture && resolver) {
            count = std::min<int>(static_cast<int>(lamps.size()), kMaxLamps);
            for (int i = 0; i < count; ++i) {
                const Lamp& l = lamps[static_cast<size_t>(i)];
                g.uniform4f(u_lamp[i], l.position.x, l.position.y, l.direction.x, l.direction.y);
            }
        }
        if (count > 0) {
            g.active_texture(kTextureUnit0 + 1);
            GLuint unit1 = 0;
            bind_texture(torch, blend_state(pass_desc(Pass::Layer1).blend, kPass5Off), kTextured, unit1);
            g.active_texture(kTextureUnit0);
        }
        g.uniform1i(u_torch, 1);
        return count;
    }

    // Aufräumen: eigene Attribute aus, Puffer lösen, Polygonmodus zurück (Werte vor draw); den Rest setzt
    // restore_gl_state.
    void end_draw(GLint front_mode, GLint back_mode) {
        const GlApi& g = gl();
        g.disable_vertex_attrib_array(kAttrPos);
        g.disable_vertex_attrib_array(kAttrUv);
        g.disable_vertex_attrib_array(kAttrEdge);
        g.bind_buffer(kGlArrayBuffer, 0);
        g.bind_buffer(kGlElementArrayBuffer, 0);
        glPolygonMode(GL_FRONT, static_cast<GLenum>(front_mode));
        glPolygonMode(GL_BACK, static_cast<GLenum>(back_mode));
        glDepthMask(GL_TRUE);
        renderer.restore_gl_state();
    }

    // Ein Zeichenaufruf einer Kachel; leere übergangen.
    void emit(const TileDraw& d, const BlendState& st, bool wireframe, GLuint& bound) {
        if (d.index_count == 0) return;
        bind_texture(d.texture, st, wireframe, bound);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(d.index_count), GL_UNSIGNED_SHORT,
                       reinterpret_cast<const void*>(static_cast<size_t>(d.first_index) * sizeof(uint16_t)));
        ++stats.draws;
        stats.triangles += d.index_count / 3;
    }

    // Stapel 1 (stack 0, Großtextur) oder Stapel 2 (stack 1, Oberflächen) aller Kacheln in s.tiles.
    void draw_stack(int stack, const StackDraw& s) {
        const GlApi& g = gl();
        const PassDesc& desc = pass_desc(stack == 0 ? Pass::TerrainFirst : Pass::TerrainSecond);
        const BlendState st = blend_state(desc.blend, s.multiply);
        apply_stack_state(st, desc.cull);
        const Argb fog = effective_fog_colour(st, s.fog_colour);
        g.uniform3f(u_fog_colour, colour_channel(argb_r(fog)), colour_channel(argb_g(fog)),
                    colour_channel(argb_b(fog)));
        const Argb colour = stack == 0 ? ambient : 0xffffffffu;
        g.uniform3f(u_colour, colour_channel(argb_r(colour)), colour_channel(argb_g(colour)),
                    colour_channel(argb_b(colour)));
        g.uniform2f(u_alpha, colour_channel(argb_a(colour)), 0.0f);
        g.uniform1i(u_lamps, stack == 0 ? s.lamps : 0);
        GLuint bound = 0;  // Parameter je Mischart neu setzen

        for (const uint32_t index : s.tiles) {
            if (index >= tiles.size()) continue;  // Indizes außerhalb werden übergangen
            const Tile& tile = tiles[index];
            point_attributes(tile.first_vertex, stack == 1);
            if (stack == 0)
                emit(tile.base, st, s.wireframe, bound);
            else
                for (const TileDraw& d : tile.detail) emit(d, st, s.wireframe, bound);
        }
    }
};

TerrainRenderer::TerrainRenderer(Renderer& renderer) : impl_(std::make_unique<Impl>(renderer)) {}

TerrainRenderer::~TerrainRenderer() = default;

void TerrainRenderer::set_texture_resolver(TextureResolver fn) {
    impl_->resolver = std::move(fn);
}

Status TerrainRenderer::upload(const TerrainBatch& batch) {
    Impl& m = *impl_;
    if (!m.renderer.ready()) return Error{"TerrainRenderer::upload: kein GL-Kontext (Renderer nicht bereit)"};

    auto tiles = check_tiles(batch);
    if (!tiles) return Error{tiles.error()};

    if (Status st = m.create_program(); !st) return st;
    m.release_buffers();
    if (tiles->empty()) return Ok{};  // leerer Stapel: nichts geladen

    if (Status st = m.upload_buffers(gpu_vertices(batch), batch); !st) return st;
    m.tiles = tiles.take();
    log::info("TerrainRenderer: %zu Kacheln, %zu Ecken, %zu Indizes geladen", m.tiles.size(), batch.vertices.size(),
              batch.indices.size());
    return Ok{};
}

void TerrainRenderer::release() {
    impl_->release_all();
}

bool TerrainRenderer::ready() const {
    return impl_->vbo != 0 && !impl_->tiles.empty();
}

uint32_t TerrainRenderer::tile_count() const {
    return static_cast<uint32_t>(impl_->tiles.size());
}

void TerrainRenderer::set_lamps(std::span<const Lamp> lamps, TextureId torch) {
    impl_->lamps.assign(lamps.begin(), lamps.end());
    impl_->torch = torch;
}

Argb TerrainRenderer::set_ambient(Argb colour) {
    const Argb old = impl_->ambient;
    impl_->ambient = colour;
    return old;
}

void TerrainRenderer::draw(std::span<const uint32_t> tiles) {
    Impl& m = *impl_;
    m.stats = TerrainDrawStats{};
    if (!ready() || tiles.empty() || !m.renderer.ready()) return;
    if (!m.renderer.in_frame()) {
        if (!m.warned_outside) {
            log::warn("TerrainRenderer::draw außerhalb von begin_frame/end_frame übergangen");
            m.warned_outside = true;
        }
        return;
    }
    // Durchgänge 0 und 2 (SPPD_EnableLayer); Durchgang 5 macht Mischart 0 zur Multiplikation.
    const bool first_on = m.renderer.pass_enabled(Pass::TerrainFirst);
    const bool second_on = m.renderer.pass_enabled(Pass::TerrainSecond);
    if (!first_on && !second_on) return;
    const bool multiply = m.renderer.pass_enabled(Pass::Layer5);
    for (const uint32_t index : tiles) {
        if (index < m.tiles.size()) ++m.stats.tiles;
    }
    if (m.stats.tiles == 0) return;

    const ViewParams& v = m.renderer.view();
    const GlApi& g = m.gl();
    g.use_program(m.program);
    m.set_view_uniforms(v);
    const int lamps = m.bind_lamps();

    // Grundzustand wie set_default_render_states_100058d0 (GlBackend hält ihn auch, wird hier aber nicht
    // vorausgesetzt): Mischen an, Tiefentest LEQUAL, keine Vorspannung, Rückseiten wie Direct3D CULL_CW.
    glEnable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);
    const bool wireframe = v.wireframe();
    GLint polygon_mode[2] = {GL_FILL, GL_FILL};
    glGetIntegerv(GL_POLYGON_MODE, polygon_mode);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

    g.bind_buffer(kGlArrayBuffer, m.vbo);
    g.bind_buffer(kGlElementArrayBuffer, m.ibo);
    g.enable_vertex_attrib_array(kAttrPos);
    g.enable_vertex_attrib_array(kAttrUv);
    g.enable_vertex_attrib_array(kAttrEdge);

    const StackDraw stack_draw{tiles, v.fog_colour, lamps, multiply, wireframe};
    if (first_on) m.draw_stack(0, stack_draw);
    if (second_on) m.draw_stack(1, stack_draw);
    m.end_draw(polygon_mode[0], polygon_mode[1]);
}

const TerrainDrawStats& TerrainRenderer::stats() const {
    return impl_->stats;
}

}  // namespace restta::render
