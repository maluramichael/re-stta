// Rechnung des Canvas-Adapters, Belege im Kopf von render/canvas_clip.h.
#include "render/canvas_clip.h"

#include <cmath>
#include <utility>

namespace restta::render {

namespace {

// Punkt auf der Kante a-b beim Anteil t.
CanvasVertex lerp_vertex(const CanvasVertex& a, const CanvasVertex& b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.u + (b.u - a.u) * t, a.v + (b.v - a.v) * t};
}

// Eine Kante des Rechtecks: innen, wenn sign * (wert - grenze) >= 0.
struct Edge {
    bool vertical;  // true: x-Grenze, false: y-Grenze
    float limit;
    float sign;  // +1: wert >= grenze ist innen, -1: wert <= grenze ist innen
    float distance(const CanvasVertex& p) const { return sign * ((vertical ? p.x : p.y) - limit); }
};

size_t clip_edge(const CanvasVertex* in, size_t n, CanvasVertex* out, const Edge& e) {
    size_t m = 0;
    for (size_t i = 0; i < n; ++i) {
        const CanvasVertex& a = in[i];
        const CanvasVertex& b = in[(i + 1) % n];
        const float da = e.distance(a);
        const float db = e.distance(b);
        if (da >= 0) out[m++] = a;
        if ((da >= 0) != (db >= 0)) out[m++] = lerp_vertex(a, b, da / (da - db));
    }
    return m;
}

// Punkte der Kurve Schlüssel zu Tiefe (Tabelle 0x560990, je Schlüssel der kleinste Tiefenbeginn), aufsteigend.
struct LayerPoint {
    int key;
    float depth;
};

}  // namespace

std::array<CanvasVertex, 4> quad_corners(const ClipRect& dst, const ClipRect& uv) {
    // quad_submit_53a900: links oben, links unten, rechts unten, rechts oben.
    return {CanvasVertex{dst.x0, dst.y0, uv.x0, uv.y0}, CanvasVertex{dst.x0, dst.y1, uv.x0, uv.y1},
            CanvasVertex{dst.x1, dst.y1, uv.x1, uv.y1}, CanvasVertex{dst.x1, dst.y0, uv.x1, uv.y0}};
}

std::array<CanvasVertex, 4> rotate_corners(const std::array<CanvasVertex, 4>& corners, float angle, float pivot_x,
                                           float pivot_y) {
    // matrix4_rotation_53cb30 + matrix_transform_vec3_53c7d0: x' = x cos - y sin, y' = x sin + y cos (Zeilenvektor).
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    std::array<CanvasVertex, 4> out = corners;
    for (CanvasVertex& p : out) {
        const float x = p.x - pivot_x;
        const float y = p.y - pivot_y;
        p.x = pivot_x + (x * c - y * s);
        p.y = pivot_y + (x * s + y * c);
    }
    return out;
}

bool clip_quad(const ClipQuad& quad, const ClipRect& clip, ClipRect* out_dst, ClipRect* out_uv) {
    const ClipRect& dst = quad.dst;
    const ClipRect& uv = quad.uv;
    const float w = dst.x1 - dst.x0;
    const float h = dst.y1 - dst.y0;
    // ABWEICHUNG: leeres oder verdrehtes dst und bloßes Berühren zeichnen nichts (Kopf von canvas_clip.h).
    if (!(w > 0) || !(h > 0)) return false;
    if (!(dst.x0 < clip.x1) || !(dst.x1 > clip.x0) || !(dst.y0 < clip.y1) || !(dst.y1 > clip.y0)) return false;
    const float du = uv.x1 - uv.x0;
    const float dv = uv.y1 - uv.y0;
    ClipRect d = dst;
    ClipRect t = uv;
    // sprite_quad_clipped_in_rect_53b120: jede Kante getrennt, Anteil der abgeschnittenen Länge mal UV-Ausdehnung.
    if (dst.x0 < clip.x0) {
        t.x0 = uv.x0 + (clip.x0 - dst.x0) * du / w;
        d.x0 = clip.x0;
    }
    if (dst.y0 < clip.y0) {
        t.y0 = uv.y0 + (clip.y0 - dst.y0) * dv / h;
        d.y0 = clip.y0;
    }
    if (dst.y1 > clip.y1) {
        t.y1 = uv.y1 - (dst.y1 - clip.y1) * dv / h;
        d.y1 = clip.y1;
    }
    if (dst.x1 > clip.x1) {
        t.x1 = uv.x1 - (dst.x1 - clip.x1) * du / w;
        d.x1 = clip.x1;
    }
    if (out_dst) *out_dst = d;
    if (out_uv) *out_uv = t;
    return true;
}

ClipPolygon clip_polygon(std::span<const CanvasVertex> polygon, const ClipRect& clip) {
    ClipPolygon result;
    if (polygon.size() < 3 || polygon.size() > 4) return result;  // der Adapter schneidet nur Vierecke
    std::array<CanvasVertex, kMaxCanvasVertices> a{};
    std::array<CanvasVertex, kMaxCanvasVertices> b{};
    size_t n = polygon.size();
    for (size_t i = 0; i < n; ++i) a[i] = polygon[i];
    const Edge edges[4] = {
        {true, clip.x0, 1.0f}, {true, clip.x1, -1.0f}, {false, clip.y0, 1.0f}, {false, clip.y1, -1.0f}};
    CanvasVertex* in = a.data();
    CanvasVertex* out = b.data();
    for (const Edge& e : edges) {
        n = clip_edge(in, n, out, e);
        if (n < 3) return result;
        std::swap(in, out);
    }
    // Fläche prüfen: ein Polygon, das nur eine Kante berührt, hat Fläche 0 (wie clip_quad: nichts zeichnen).
    float area2 = 0;
    for (size_t i = 0; i < n; ++i) {
        const CanvasVertex& p = in[i];
        const CanvasVertex& q = in[(i + 1) % n];
        area2 += p.x * q.y - q.x * p.y;
    }
    if (!(std::fabs(area2) > 0)) return result;
    for (size_t i = 0; i < n; ++i) result.v[i] = in[i];
    result.count = n;
    return result;
}

float layer_depth(int sort_key) {
    // Schlüssel 0 vorne angefügt (0.9999 = depth_max der Einträge 6 und 9), dann die Schlüssel der Tabelle.
    constexpr int kMaxPoints = kDepthLayerCount + 1;
    LayerPoint pts[kMaxPoints];
    int n = 0;
    pts[n++] = {0, depth_layers()[kDepthLayerCount - 1].depth_max};
    for (const DepthLayer& l : depth_layers()) {
        int i = 0;
        while (i < n && pts[i].key != l.priority) ++i;
        if (i < n) {
            if (l.depth_min < pts[i].depth) pts[i].depth = l.depth_min;
            continue;
        }
        // aufsteigend nach Schlüssel einsortieren
        int at = n;
        while (at > 0 && pts[at - 1].key > l.priority) {
            pts[at] = pts[at - 1];
            --at;
        }
        pts[at] = {l.priority, l.depth_min};
        ++n;
    }
    if (sort_key <= pts[0].key) return pts[0].depth;
    for (int i = 1; i < n; ++i) {
        if (sort_key <= pts[i].key) {
            const float t =
                static_cast<float>(sort_key - pts[i - 1].key) / static_cast<float>(pts[i].key - pts[i - 1].key);
            return pts[i - 1].depth + (pts[i].depth - pts[i - 1].depth) * t;
        }
    }
    return pts[n - 1].depth;
}

float depth_to_screen_z(const ProjectionTerms& terms, float depth) {
    const float z = terms.depth_scale / (terms.depth_offset - depth);
    if (!std::isfinite(z) || !(z > 0)) return 1.0f;
    return z;
}

}  // namespace restta::render
