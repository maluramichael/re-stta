// Renderer-Fassade (renderer.h): CPU-Pipeline aus Welle 2 (Clipping, Projektion, Nebel, Warteschlange) und GL-Teil.
// Belege der einzelnen Schritte stehen an den Funktionen; Nachbau der D3D.dll in src/d3d/game/d3d_08.cpp und
// d3d_0b.cpp (nur gelesen, nichts übernommen, was an Adressen hängt).
#include "render/renderer.h"

#include "core/log.h"
#include "core/parallel.h"

#include "platform/platform.h"
#include "render/draw_queue.h"
#include "render/gl_api.h"
#include "render/gl_backend.h"
#include "render/gl_overlay.h"
#include "render/passes.h"
#include "render/projection.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace restta::render {

namespace {

// Rundung wie colour_scale_alpha_10015bf0 (Kanal + 2^23 als float): zur nächsten ganzen Zahl, bei .5 zur geraden.
// ABWEICHUNG: das Original nimmt das untere Byte des Ergebnisses, Werte unter 0 oder über 255 laufen um (ein
// Polygon hinter der Bezugsebene würde wieder fast deckend); hier auf 0..255 geklemmt.
Argb scale_alpha(Argb colour, float factor) {
    const double p = static_cast<double>(argb_a(colour)) * static_cast<double>(factor);
    double r = std::nearbyint(p);
    if (!(r > 0.0)) r = 0.0;  // auch NaN
    if (r > 255.0) r = 255.0;
    return (colour & 0x00ffffffu) | (static_cast<Argb>(r) << 24);
}

// Punkt mit dem oberen 3x4-Teil einer Matrix (vec3_transform_affine_10015c30: ohne Teilung durch w).
vec3 transform_affine(const mat4& m, vec3 p) {
    return (m * vec4{p.x, p.y, p.z, 1.0f}).xyz();
}

// Herkunft einer Linie: SPPD_RenderLine (Weltpunkte, mit ZBIAS 2) oder SPPD_RenderLineV (Sichtraum).
enum class LineSource { World, View };

}  // namespace

struct Renderer::Impl {
    platform::Window* window = nullptr;
    GlApi gl;
    GlBackend backend;
    GlBorderBlur border;
    GlOverlay overlay;
    BorderStats border_stats;
    bool ready = false;

    Display display;
    TextureResolver resolver;
    TextureAlphaQuery alpha_query;
    std::vector<unsigned> own_textures;

    bool in_frame = false;
    ViewParams view;
    ViewDerived derived;
    DrawQueue queue;
    PolygonClipper clipper;
    FrameStats stats;

    // Arbeitspuffer, je Aufruf geleert (nur der Speicher bleibt).
    DrawList list;
    std::vector<ScreenVertex> screen;
    std::vector<float> view_z;
    std::vector<uint16_t> fan;
    unsigned threads = hardware_threads();

    bool warned_outside = false;
    bool warned_layer = false;

    bool accept() {
        if (in_frame) return true;
        ++stats.rejected;
        if (!warned_outside) {
            log::warn("Renderer: Zeichenaufruf außerhalb von begin_frame/end_frame verworfen");
            warned_outside = true;
        }
        return false;
    }

    std::span<const PolyVertex> clip(std::span<const PolyVertex> in, uint32_t mask) {
        // Ohne Maske kein Schneiden (Aufrufer mit planes = 0, z.B. render_polygon_biased_1000aa00).
        if (mask == 0) return in;
        return clipper.clip(in, derived.clip_planes(), mask);
    }

    SortParams sort_params() const {
        // Faktor k: Feld +0x18 des Objekts hinter Kamera +8, vermutet 1 / (far - near) (renderer.md 7 Frage 6).
        return SortParams{view.near_z, 1.0f / (view.far_z - view.near_z)};
    }

    // Into the depth sorted pass? render_fvf_polygon_1000ad80: Textur mit Flag 0x10 (P7) geht ganz an
    // SPPD_RenderFVFPolygonAlpha, Bit 31 (ohne Nebel) bleibt dabei erhalten.
    bool goes_sorted(PolyKind kind, TextureId texture) const {
        if (kind == PolyKind::Alpha || kind == PolyKind::AlphaNoFog) return true;
        return (kind == PolyKind::World || kind == PolyKind::WorldNoFog) && texture != kNoTexture && alpha_query &&
               alpha_query(texture);
    }

    // Screen corners of a clipped polygon, out as long as poly.
    void project(PolyKind kind, std::span<const PolyVertex> poly, std::span<ScreenVertex> out) const {
        const bool fog = kind == PolyKind::World || kind == PolyKind::Alpha;
        for (size_t i = 0; i < poly.size(); ++i) {
            out[i] = kind == PolyKind::Additive ? additive_vertex(derived.terms, poly[i])
                                                : polygon_vertex(derived.terms, poly[i], fog);
        }
    }

    bool submit_sorted(TextureId texture, std::span<const PolyVertex> poly) {
        view_z.resize(poly.size());
        for (size_t i = 0; i < poly.size(); ++i) view_z[i] = poly[i].pos.z;
        return queue.submit_sorted(texture, screen, view_z, sort_params());
    }

    void bind(TextureId texture) {
        if (texture == kNoTexture || !resolver || view.wireframe()) {
            backend.bind_texture(0, kWithoutMipmaps);
            return;
        }
        const GlTextureRef r = resolver(texture);
        backend.bind_texture(r.name, r.has_mipmaps);
    }

    // Gesammelte Batches an GL (node_draw_batches_10009b00, bucket_draw_fans_10009c80): Zustand der Mischart,
    // Textur, Dreiecke. Nebelfarbe und Drahtgitter aus der Ansicht, die beim Flush gilt (wie FOGCOLOR am Gerät).
    void draw_list() {
        if (list.batches.empty()) return;
        backend.set_fog_colour(view.fog_colour);
        backend.set_wireframe(view.wireframe());
        const std::span<const ScreenVertex> all_v(list.vertices);
        const std::span<const uint16_t> all_i(list.indices);
        for (size_t i = 0; i < list.batches.size();) {
            const DrawBatch& b = list.batches[i];
            backend.set_state(blend_state(b.blend, b.multiply), b.cull);
            bind(b.texture);
            uint32_t count = b.vertex_count;
            if (b.primitive == Primitive::Triangles) {
                backend.draw_triangles(all_v.subspan(b.first_vertex, count),
                                       all_i.subspan(b.first_index, b.index_count));
                ++i;
            } else {
                // Fächer (DrawPrimitive TRIANGLEFAN) als Dreiecke (0, i, i + 1); gleiche Nachbarn in einem Aufruf.
                const FanRun run = join_fans(list, i, fan);
                count = run.vertex_count;
                backend.draw_triangles(all_v.subspan(b.first_vertex, count), fan);
                i = run.end;
            }
            ++stats.batches;
            stats.vertices += count;
        }
        if (view.wireframe()) backend.set_wireframe(false);
    }

    void flush(FlushKind kind) {
        if (!in_frame) return;
        list.clear();
        queue.flush(kind, list);
        draw_list();
    }

    // line_emit (D3D.dll, Nachbau d3d_08.cpp): an allen Ebenen schneiden (Maske 0xffffffff), beide Enden
    // projizieren, ohne Nebel (Specular 0xff000000), ohne Textur; bei offener Szene sofort zeichnen, also vor den
    // gesammelten Polygonen desselben Bildes. SPPD_RenderLine setzt vorher SRCBLEND ONE, DESTBLEND ZERO, ZBIAS 2.
    void line(const LineSegment& segment, LineSource source) {
        if (!accept()) return;
        const std::optional<LineSegment> seg = clip_line(segment, derived.clip_planes(), kAllClipPlanes);
        if (!seg) {
            ++stats.culled;
            return;
        }
        const ScreenVertex p0 = line_vertex(derived.terms, seg->a, seg->colour_a);
        const ScreenVertex p1 = line_vertex(derived.terms, seg->b, seg->colour_b);

        // D3DPT_LINELIST wie das Original, über GlBackend::draw_lines (GL_LINES, ein Pixel breit; seit Vorbereitung
        // Welle 4, vorher ein Band aus zwei Dreiecken). Endpunkte und schräge Kanten folgen der Rasterregel von GL
        // (Raute), Direct3D 7 nutzt dieselbe Regel für Linien (vermutet, nicht am Original gemessen).
        const ScreenVertex q[2] = {p0, p1};
        static constexpr uint16_t kLine[2] = {0, 1};

        BlendState st = blend_state(BlendMode::Opaque1, kPass5Off);  // ONE / ZERO
        // ZBIAS 2 nur bei SPPD_RenderLine. ABWEICHUNG: SPPD_RenderLineV setzt keinen Zustand und erbt den des
        // zuletzt gezeichneten Batches; hier gilt fest ONE / ZERO ohne ZBIAS.
        if (source == LineSource::World) st.zbias = 2;
        backend.set_wireframe(false);
        backend.set_state(st, kCullOff);
        backend.bind_texture(0, kWithoutMipmaps);
        backend.draw_lines(std::span<const ScreenVertex>(q, 2), std::span<const uint16_t>(kLine, 2));
        ++stats.lines;
    }
};

Renderer::Renderer() : impl_(std::make_unique<Impl>()) {}

Renderer::~Renderer() = default;

Status Renderer::init(platform::Window& window) {
    shutdown();
    Impl& m = *impl_;
    if (Status st = load_gl_api(m.gl); !st) return st;
    if (Status st = m.backend.init(m.gl); !st) return st;
    m.window = &window;
    m.ready = true;
    m.display.set_front_end_size();
    int w = 0, h = 0;
    window.size(w, h);
    m.display.set_window_size(w, h);
    m.view = ViewParams{};
    m.derived = derive_view(m.view);
    log::info("Renderer bereit: logische Fläche %dx%d, Fenster %dx%d", m.display.logical_width(),
              m.display.logical_height(), w, h);
    return Ok{};
}

void Renderer::shutdown() {
    Impl& m = *impl_;
    if (!m.ready) return;
    if (!m.own_textures.empty()) {
        m.backend.bind_texture(0, kWithoutMipmaps);
        glDeleteTextures(static_cast<GLsizei>(m.own_textures.size()), m.own_textures.data());
        m.own_textures.clear();
    }
    m.border.shutdown();
    m.overlay.shutdown();
    m.backend.shutdown();
    m.queue.clear();
    m.in_frame = false;
    m.ready = false;
    m.window = nullptr;
}

bool Renderer::ready() const {
    return impl_->ready;
}

const GlApi& Renderer::gl_api() const {
    return impl_->gl;
}

Display& Renderer::display() {
    return impl_->display;
}

const Display& Renderer::display() const {
    return impl_->display;
}

bool Renderer::set_logical_size(int width, int height) {
    return impl_->display.set_logical_size(width, height);
}

void Renderer::set_texture_resolver(TextureResolver fn) {
    impl_->resolver = std::move(fn);
}

void Renderer::set_texture_alpha_query(TextureAlphaQuery fn) {
    impl_->alpha_query = std::move(fn);
}

GlTextureRef Renderer::create_texture_rgba(int width, int height, std::span<const uint8_t> rgba) {
    Impl& m = *impl_;
    if (!m.ready || width < 1 || height < 1) return {};
    const size_t need = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
    if (rgba.size() < need) {
        log::error("Renderer: Hilfstextur %dx%d mit %zu statt %zu Byte", width, height, rgba.size(), need);
        return {};
    }
    // Bindung des Backends danach wiederherstellen: es merkt sich die gebundene Textur.
    GLint previous = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
    GLuint name = 0;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, kGlTextureMaxLevel, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous));
    if (!check_gl_errors("Renderer::create_texture_rgba")) {
        glDeleteTextures(1, &name);
        return {};
    }
    m.own_textures.push_back(name);
    return GlTextureRef{name, false};
}

void Renderer::destroy_texture(GlTextureRef texture) {
    Impl& m = *impl_;
    const auto it = std::find(m.own_textures.begin(), m.own_textures.end(), texture.name);
    if (!m.ready || texture.name == 0 || it == m.own_textures.end()) return;
    const GLuint name = texture.name;
    glDeleteTextures(1, &name);
    m.backend.invalidate_texture();  // GL darf den Namen neu vergeben; das Backend darf ihn nicht für gebunden halten
    m.own_textures.erase(it);
}

void Renderer::begin_frame() {
    Impl& m = *impl_;
    if (!m.ready) return;
    if (m.in_frame) log::warn("Renderer: begin_frame ohne end_frame, Gesammeltes verworfen");
    int w = 0, h = 0;
    m.window->size(w, h);
    m.display.set_window_size(w, h);
    m.backend.begin_frame(m.display);
    m.queue.clear();
    m.view = ViewParams{};
    m.derived = derive_view(m.view);
    m.stats = FrameStats{};
    m.backend.set_fog_colour(m.view.fog_colour);
    m.backend.set_wireframe(false);
    m.in_frame = true;
}

void Renderer::end_frame() {
    Impl& m = *impl_;
    if (!m.in_frame) return;
    // SPPD_EndScene 0x10003670: unsortiert mit HUD, sortiert, HUD noch einmal; aufgeschobene Linien gibt es nicht,
    // weil innerhalb eines Bildes jede Linie sofort gezeichnet wird.
    m.flush(FlushKind::EndScene);
    // Ränder neben dem Bild (Handbuch 6); begin_frame hat sie schwarz gelöscht, dabei bleibt es bei Borders = black.
    if (m.display.options().borders == Borders::Blur) {
        m.border.draw(m.backend, m.display);
        m.border_stats = {m.border.stats().updates, m.border.stats().average_ms()};
    }
    m.in_frame = false;
}

void Renderer::draw_overlay(const re::perf::Image& image) {
    Impl& m = *impl_;
    if (m.ready && !m.in_frame) m.overlay.draw(m.backend, image);
}

bool Renderer::in_frame() const {
    return impl_->in_frame;
}

void Renderer::clear(bool colour, bool depth, Argb colour_value) {
    Impl& m = *impl_;
    if (!m.accept()) return;
    m.backend.clear(colour, depth, colour_value);
}

void Renderer::set_view(const ViewParams& view) {
    Impl& m = *impl_;
    m.view = view;
    m.derived = derive_view(view);
    m.backend.set_fog_colour(view.fog_colour);
}

const ViewParams& Renderer::view() const {
    return impl_->view;
}

void Renderer::enable_pass(Pass pass, bool on) {
    impl_->queue.enable_pass(pass, on);
}

bool Renderer::pass_enabled(Pass pass) const {
    return impl_->queue.pass_enabled(pass);
}

bool Renderer::submit_polygon(PolyKind kind, std::span<const PolyVertex> vertices, TextureId texture,
                              uint32_t clip_mask) {
    Impl& m = *impl_;
    if (!m.accept()) return false;
    if (vertices.size() < 3) {
        ++m.stats.rejected;
        return false;
    }
    const bool sorted = m.goes_sorted(kind, texture);
    const std::span<const PolyVertex> poly = m.clip(vertices, clip_mask);
    if (poly.size() < 3) {
        ++m.stats.culled;
        return false;
    }
    m.screen.resize(poly.size());
    m.project(kind, poly, m.screen);
    const bool ok = sorted
                        ? m.submit_sorted(texture, poly)
                        : m.queue.submit(kind == PolyKind::Additive ? Pass::Additive : Pass::World, texture, m.screen);
    if (ok)
        ++m.stats.polygons;
    else
        ++m.stats.rejected;
    return ok;
}

void Renderer::set_threads(unsigned threads) {
    impl_->threads = threads ? threads : hardware_threads();
}

unsigned Renderer::threads() const {
    return impl_->threads;
}

bool Renderer::prepare_polygon(const PolygonCall& polygon, PreparedPolygons& out) const {
    const Impl& m = *impl_;
    const auto [kind, vertices, texture, clip_mask] = polygon;
    if (!m.in_frame) return false;
    if (vertices.size() < 3) {
        ++out.rejected;
        return false;
    }
    const bool sorted = m.goes_sorted(kind, texture);
    // As Impl::clip, with the clipper of out.
    const std::span<const PolyVertex> poly =
        clip_mask == 0 ? vertices : out.clipper.clip(vertices, m.derived.clip_planes(), clip_mask);
    if (poly.size() < 3) {
        ++out.culled;
        return false;
    }
    const auto first = static_cast<uint32_t>(out.screen.size());
    out.screen.resize(first + poly.size());
    out.view_z.resize(first + poly.size());
    m.project(kind, poly, std::span(out.screen).subspan(first));
    for (size_t i = 0; i < poly.size(); ++i) out.view_z[first + i] = poly[i].pos.z;
    out.polygons.push_back({texture, first, static_cast<uint32_t>(poly.size()), clip_mask, kind, sorted});
    return true;
}

void Renderer::submit_prepared(const PreparedPolygons& prepared) {
    Impl& m = *impl_;
    if (!m.accept()) return;
    m.stats.culled += prepared.culled;
    m.stats.rejected += prepared.rejected;
    const std::span<const ScreenVertex> screen(prepared.screen);
    const std::span<const float> view_z(prepared.view_z);
    for (const PreparedPolygons::Polygon& p : prepared.polygons) {
        const std::span<const ScreenVertex> corners = screen.subspan(p.first, p.count);
        const bool ok =
            p.sorted ? m.queue.submit_sorted(p.texture, corners, view_z.subspan(p.first, p.count), m.sort_params())
                     : m.queue.submit(p.kind == PolyKind::Additive ? Pass::Additive : Pass::World, p.texture, corners);
        if (ok)
            ++m.stats.polygons;
        else
            ++m.stats.rejected;
    }
}

bool Renderer::submit_polygon_layer(Pass pass, std::span<const PolyVertex> vertices, TextureId texture,
                                    uint32_t clip_mask) {
    Impl& m = *impl_;
    if (!m.accept()) return false;
    const PassDesc& desc = pass_desc(pass);
    if (desc.sorted) {
        // ABWEICHUNG: render_fvf_polygon_layer_1000b400 nimmt jeden Index 0..12 und schreibt auch beim sortierten
        // Durchgang (12) in die Fächer der unsortierten Form, die es dort nicht gibt. Hier abgelehnt.
        ++m.stats.rejected;
        if (!m.warned_layer) {
            log::warn("Renderer: submit_polygon_layer in den sortierten Durchgang abgelehnt");
            m.warned_layer = true;
        }
        return false;
    }
    if (vertices.size() < 3) {
        ++m.stats.rejected;
        return false;
    }
    const std::span<const PolyVertex> poly = m.clip(vertices, clip_mask);
    if (poly.size() < 3) {
        ++m.stats.culled;
        return false;
    }
    m.screen.resize(poly.size());
    for (size_t i = 0; i < poly.size(); ++i) m.screen[i] = layer_vertex(m.derived.terms, poly[i], desc.blend);
    const bool ok = m.queue.submit(pass, texture, m.screen);
    if (ok)
        ++m.stats.polygons;
    else
        ++m.stats.rejected;
    return ok;
}

bool Renderer::submit_polygon_near_blend(std::span<const PolyVertex> vertices, TextureId texture, uint32_t clip_mask,
                                         NearBlend near_blend) {
    Impl& m = *impl_;
    if (!m.accept()) return false;
    if (vertices.size() < 3) {
        ++m.stats.rejected;
        return false;
    }
    // ORIGINAL: render_fvf_polygon_near_blend_1000b440 bezieht sich auf z von Punkt 0 der Clip-Ebenen, geschnitten
    // auf die Punkte wie übergeben (0x100badf4, rs[221]), ungeschnitten auf die mit der Modellmatrix umgerechneten
    // (0x100baf74, rs[317]). Bei Einheitsmatrix ist beides gleich. Test: Prüfungen "NearBlend geschnitten" und
    // "NearBlend ungeschnitten" in tools/render/scenetest.cpp (Modellmatrix verschiebt den Bezug auf z -10).
    const vec3 p0 = m.view.clip_planes[0].point;
    const float ref_z = clip_mask != 0 ? p0.z : transform_point(m.view.model, p0).z;
    const std::span<const PolyVertex> poly = m.clip(vertices, clip_mask);
    if (poly.size() < 3) {
        ++m.stats.culled;
        return false;
    }
    m.screen.resize(poly.size());
    for (size_t i = 0; i < poly.size(); ++i) {
        PolyVertex v = poly[i];
        // fcomp mit near: C0 (kleiner oder ungeordnet) lässt die Farbe; sonst Alpha mal (z - Bezug) · scale, der
        // Faktor als float abgelegt (Rechnung im x87, hier in double).
        if (v.pos.z >= near_blend.near_z) {
            const float factor = static_cast<float>((static_cast<double>(v.pos.z) - static_cast<double>(ref_z)) *
                                                    static_cast<double>(near_blend.scale));
            v.colour = scale_alpha(v.colour, factor);
        }
        m.screen[i] = polygon_vertex(m.derived.terms, v, near_blend.fog);
    }
    const bool ok = m.submit_sorted(texture, poly);
    if (ok)
        ++m.stats.polygons;
    else
        ++m.stats.rejected;
    return ok;
}

bool Renderer::submit_screen_polygon(std::span<const PolyVertex> vertices, TextureId texture) {
    Impl& m = *impl_;
    if (!m.accept()) return false;
    if (vertices.size() < 3) {
        ++m.stats.rejected;
        return false;
    }
    // render_fvf_polygon_physical_1000a450: ohne Schneiden, x87_physical_vertex, Specular 0xff000000.
    m.screen.resize(vertices.size());
    for (size_t i = 0; i < vertices.size(); ++i) m.screen[i] = hud_vertex(m.derived.terms, vertices[i]);
    const bool ok = m.queue.submit(Pass::Hud, texture, m.screen);
    if (ok)
        ++m.stats.polygons;
    else
        ++m.stats.rejected;
    return ok;
}

void Renderer::draw_line_world(vec3 a, vec3 b, Argb colour_a, Argb colour_b) {
    Impl& m = *impl_;
    // render_line_1000a220: beide Punkte mit der Kameramatrix (rs[491], 0x100bb22c) über 0x10015c30.
    m.line(LineSegment{transform_affine(m.view.view, a), transform_affine(m.view.view, b), colour_a, colour_b},
           LineSource::World);
}

void Renderer::draw_line_view(vec3 a, vec3 b, Argb colour_a, Argb colour_b) {
    impl_->line(LineSegment{a, b, colour_a, colour_b}, LineSource::View);
}

void Renderer::flush(bool include_hud) {
    impl_->flush(include_hud ? FlushKind::All : FlushKind::NoHud);
}

void Renderer::flush_alpha() {
    impl_->flush(FlushKind::Alpha);
}

void Renderer::flush_hud() {
    impl_->flush(FlushKind::Hud);
}

const FrameStats& Renderer::stats() const {
    return impl_->stats;
}

Argb Renderer::read_pixel(int window_x, int window_y) const {
    return impl_->backend.read_pixel(window_x, window_y);
}

Argb Renderer::read_logical_pixel(int x, int y) const {
    const vec2 c = impl_->display.logical_pixel_centre(x, y);
    return read_pixel(static_cast<int>(std::floor(c.x)), static_cast<int>(std::floor(c.y)));
}

std::vector<uint8_t> Renderer::read_logical_rgb() const {
    const Impl& m = *impl_;
    std::vector<uint8_t> out;
    if (!m.ready) return out;
    int ww = 0, wh = 0;
    m.window->size(ww, wh);
    const std::vector<uint8_t> rgba = m.backend.read_window_rgba();
    if (ww <= 0 || wh <= 0 || rgba.size() != static_cast<size_t>(ww) * static_cast<size_t>(wh) * 4) return out;
    const int w = m.display.logical_width(), h = m.display.logical_height();
    if (w < 1 || h < 1) return out;
    out.reserve(static_cast<size_t>(w) * static_cast<size_t>(h) * 3);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            // Gleiche Wahl wie read_logical_pixel: Fensterpixel unter der Mitte, außerhalb schwarz (read_pixel gibt 0).
            const vec2 c = m.display.logical_pixel_centre(x, y);
            const int px = static_cast<int>(std::floor(c.x)), py = static_cast<int>(std::floor(c.y));
            if (px < 0 || py < 0 || px >= ww || py >= wh) {
                out.insert(out.end(), {0, 0, 0});
                continue;
            }
            const size_t i = (static_cast<size_t>(py) * static_cast<size_t>(ww) + static_cast<size_t>(px)) * 4;
            out.insert(out.end(), {rgba[i], rgba[i + 1], rgba[i + 2]});
        }
    }
    return out;
}

std::vector<uint8_t> Renderer::read_window_rgb(int& width, int& height) const {
    const Impl& m = *impl_;
    width = height = 0;
    std::vector<uint8_t> out;
    if (!m.ready) return out;
    const int w = m.display.window_width(), h = m.display.window_height();
    const std::vector<uint8_t> rgba = m.backend.read_window_rgba();
    if (w <= 0 || h <= 0 || rgba.size() != static_cast<size_t>(w) * static_cast<size_t>(h) * 4) return out;
    // Mit Zeigern statt insert je Pixel: bei 1920x1080 sonst 30 ms je Bild (-showcase-record).
    out.resize(rgba.size() / 4 * 3);
    uint8_t* to = out.data();
    for (const uint8_t* from = rgba.data(); from != rgba.data() + rgba.size(); from += 4, to += 3)
        std::copy_n(from, 3, to);
    width = w;
    height = h;
    return out;
}

const BorderStats& Renderer::border_stats() const {
    return impl_->border_stats;
}

void Renderer::restore_gl_state() {
    Impl& m = *impl_;
    if (!m.ready) return;
    m.backend.invalidate_state();
    m.backend.set_fog_colour(m.view.fog_colour);
}

}  // namespace restta::render
