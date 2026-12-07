// Canvas-Adapter der Oberfläche auf den Renderer (render/canvas_renderer.h), Paket w4-canvas. Die Rechnung (Ecken,
// Drehen, Beschneiden, Tiefe der Ebene) liegt in render/canvas_clip.h, hier nur Zustand und Renderer-Aufrufe.
//
// Ablauf eines Vierecks wie quad_submit_53a900 0x53a900: vier PolyVertex in logischen Pixeln mit gleicher Farbe und
// gleichem z an Renderer::submit_screen_polygon (SPPD_RenderFVFPolygonPhysical, Durchgang HUD). Mit Clip-Rechteck
// schneidet die CPU wie sprite_quad_clipped_in_rect_53b120 0x53b120 und rechnet UV anteilig mit; gedrehte Vierecke
// (quad_rotated_draw_53aa40 0x53aa40) werden als Polygon geschnitten. Die Ebene wird zur Tiefe (layer_depth) und über
// die Terme der aktuellen Ansicht zu pos.z.
//
// ABWEICHUNG (Reihenfolge): Der Treiber sammelt jeden unsortierten Durchgang in Fächern je Textur und zeichnet sie in
// der Reihenfolge der ersten Nutzung (render/draw_queue.h, node_draw_batches_10009b00); im Original ordnet darum nur
// das z der Aufrufe die Oberfläche (0x52a000: Rahmen 2.0, Knopfleiste 1.5, Text 1.0). Der Canvas verspricht dagegen
// Malerreihenfolge innerhalb einer Ebene. Darum schickt der Adapter den HUD-Durchgang ab (Renderer::flush_hud), bevor
// ein Viereck mit einer anderen Textur als das vorige kommt; so bleibt die Reihenfolge der Aufrufe erhalten.
// Voraussetzung wie im Original (view_draw 0x5363c0 schickt am Ende jedes Ansichtsknotens ab): was hinter der
// Oberfläche liegt (Welt), ist vor dem ersten Canvas-Aufruf eines Bildes schon abgeschickt.
#include "render/canvas_renderer.h"

#include "render/canvas_clip.h"
#include "render/scene_state.h"

#include <array>
#include <vector>

namespace restta::render {

namespace {

ClipRect to_clip(const ui::RectF& r) {
    return {r.x0, r.y0, r.x1, r.y1};
}

}  // namespace

struct CanvasRenderer::Impl {
    Renderer& renderer;
    std::vector<ClipRect> clips;  // wirksames Rechteck je Stufe (schon mit der äußeren geschnitten)
    int layer = 0;
    bool pending = false;  // seit dem letzten flush_hud Vierecke eingereicht
    TextureId pending_texture = kNoTexture;

    explicit Impl(Renderer& r) : renderer(r) {}

    void submit(TextureId texture, std::span<const CanvasVertex> poly, Argb colour) {
        if (poly.size() < 3) return;
        if (pending && texture != pending_texture) renderer.flush_hud();
        const ProjectionTerms terms = derive_terms(renderer.view());
        const float z = depth_to_screen_z(terms, layer_depth(layer));
        std::array<PolyVertex, kMaxCanvasVertices> v{};
        for (size_t i = 0; i < poly.size(); ++i) {
            v[i].pos = vec3{poly[i].x, poly[i].y, z};
            v[i].colour = colour;
            v[i].u = poly[i].u;
            v[i].v = poly[i].v;
        }
        if (renderer.submit_screen_polygon(std::span<const PolyVertex>(v.data(), poly.size()), texture)) {
            pending = true;
            pending_texture = texture;
        }
    }
};

CanvasRenderer::CanvasRenderer(Renderer& renderer) : impl_(std::make_unique<Impl>(renderer)) {}

CanvasRenderer::~CanvasRenderer() = default;

void CanvasRenderer::begin_frame() {
    impl_->clips.clear();
    impl_->layer = 0;
    impl_->pending = false;  // begin_frame des Renderers hat alles Gesammelte verworfen
    impl_->pending_texture = kNoTexture;
}

void CanvasRenderer::quad(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour) {
    Impl& m = *impl_;
    ClipRect d = to_clip(dst);
    ClipRect t = to_clip(uv);
    if (!m.clips.empty()) {
        if (!clip_quad(to_clip(dst), to_clip(uv), m.clips.back(), &d, &t)) return;
    } else if (!(d.x1 > d.x0) || !(d.y1 > d.y0)) {
        return;  // leeres Viereck: nichts (wie clip_quad)
    }
    const std::array<CanvasVertex, 4> c = quad_corners(d, t);
    m.submit(texture, c, colour);
}

void CanvasRenderer::quad_rotated(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour,
                                  float angle, float pivot_x, float pivot_y) {
    Impl& m = *impl_;
    if (!(dst.x1 > dst.x0) || !(dst.y1 > dst.y0)) return;
    const std::array<CanvasVertex, 4> c =
        rotate_corners(quad_corners(to_clip(dst), to_clip(uv)), angle, pivot_x, pivot_y);
    if (m.clips.empty()) {
        m.submit(texture, c, colour);
        return;
    }
    const ClipPolygon p = clip_polygon(c, m.clips.back());
    m.submit(texture, p.vertices(), colour);
}

void CanvasRenderer::push_clip(const ui::RectF& r) {
    Impl& m = *impl_;
    ClipRect c = to_clip(r);
    if (!m.clips.empty()) {
        // Geschachtelt: Schnitt mit dem äußeren Rechteck (leer bleibt leer, dann zeichnet nichts).
        const ClipRect& o = m.clips.back();
        c.x0 = c.x0 > o.x0 ? c.x0 : o.x0;
        c.y0 = c.y0 > o.y0 ? c.y0 : o.y0;
        c.x1 = c.x1 < o.x1 ? c.x1 : o.x1;
        c.y1 = c.y1 < o.y1 ? c.y1 : o.y1;
    }
    m.clips.push_back(c);
}

void CanvasRenderer::pop_clip() {
    // Fehler des Aufrufers (pop ohne push) bleibt ohne Wirkung, wie RecordingCanvas.
    if (!impl_->clips.empty()) impl_->clips.pop_back();
}

void CanvasRenderer::set_layer(int sort_key) {
    impl_->layer = sort_key;
}

int CanvasRenderer::clip_depth() const {
    return static_cast<int>(impl_->clips.size());
}

int CanvasRenderer::layer() const {
    return impl_->layer;
}

}  // namespace restta::render
