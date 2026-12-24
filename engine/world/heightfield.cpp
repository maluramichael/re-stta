#include "world/heightfield.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace restta::world {

namespace {

// Halbe Kastenzugabe beim Strahltest, damit Strahlen an der Kastenkante sicher geprüft werden.
constexpr float kBoxSlack = 1e-3f;
// Abstand des Kartenmaximums in z über dem Versatz (camera_points_4f02a0, Konstante 0x55c3e8 = 1000.0, in der
// Nvidia-Exe nachgelesen).
constexpr float kBoundsHeight = 1000.0f;

vec3 up_normal(const std::array<vec3, 3>& t) {
    vec3 n = normalize(cross(t[1] - t[0], t[2] - t[0]));
    if (n.z < 0.0f) n = -n;
    return n;
}

// Strahl gegen Kasten, Abschnitt [t0, t1] innerhalb [0, max_t]; false ohne Schnitt.
bool ray_box(const Ray& r, const Box& b, float max_t, float& t0) {
    float lo = 0.0f, hi = max_t;
    const float o[3] = {r.origin.x, r.origin.y, r.origin.z};
    const float d[3] = {r.dir.x, r.dir.y, r.dir.z};
    const float bmin[3] = {b.min.x, b.min.y, b.min.z};
    const float bmax[3] = {b.max.x, b.max.y, b.max.z};
    for (int k = 0; k < 3; ++k) {
        if (d[k] == 0.0f) {
            if (o[k] < bmin[k] || o[k] > bmax[k]) return false;
            continue;
        }
        const float inv = 1.0f / d[k];
        float ta = (bmin[k] - o[k]) * inv;
        float tb = (bmax[k] - o[k]) * inv;
        if (ta > tb) std::swap(ta, tb);
        if (ta > lo) lo = ta;
        if (tb < hi) hi = tb;
        if (lo > hi) return false;
    }
    t0 = lo;
    return true;
}

}  // namespace

vec2 surface_uv(uint32_t orientation, int row, int col) {
    // grid_tables_init_543c70: M = Zeile · 0.25, N = Spalte · 0.25 (0x55c418). Bit 29 dreht (X = 1 - M, Y = N),
    // danach spiegelt Bit 31 X und Bit 30 Y; Ausgabe (X, 1 - Y).
    const float m = static_cast<float>(row) * 0.25f;
    const float n = static_cast<float>(col) * 0.25f;
    float x = n, y = m;
    if (orientation & 1u) {
        x = 1.0f - m;
        y = n;
    }
    if (orientation & 4u) x = 1.0f - x;
    if (orientation & 2u) y = 1.0f - y;
    return {x, 1.0f - y};
}

uint8_t edge_fade_for_distance(int d) {
    // fn_544720: Rand 255; innen d = kleinster Abstand zu einem Rand, ab 10 (0x55c3ec) 0, sonst
    // (1 - d · 0.1) · 255 abgeschnitten, mindestens 1 (0x55c5bc = 0.1f, 0x55c314 = 255.0, in der Nvidia-Exe
    // nachgelesen). Gerechnet in float wie das Original; in double käme bei d = 2 und 4 ein Wert weniger heraus.
    if (d <= 0) return 255;
    if (d >= 10) return 0;
    const float v = (1.0f - static_cast<float>(d) * 0.1f) * 255.0f;
    const int i = static_cast<int>(v);
    return static_cast<uint8_t>(i < 1 ? 1 : i);
}

bool Heightfield::base_point(uint32_t gx, uint32_t gy) {
    const uint32_t xm = gx & 3u, ym = gy & 3u;
    return (xm == 0 && ym == 0) || (xm == 2 && ym == 2);
}

Status Heightfield::build(const HeightfieldDesc& d) {
    *this = Heightfield{};
    if (d.cells_x == 0 || d.cells_y == 0) return Error{"Höhenfeld ohne Zellen"};
    if (!(d.step > 0.0f)) return Error{"Höhenfeld: Gitterschritt nicht positiv"};
    const uint32_t px = d.cells_x * kStepsPerCell + 1;
    const uint32_t py = d.cells_y * kStepsPerCell + 1;
    if (px > kMaxGridPoints || py > kMaxGridPoints)
        return Error{"Höhenfeld: mehr als 257 Punkte je Achse (" + std::to_string(px) + " x " + std::to_string(py) +
                     ")"};
    const size_t count = static_cast<size_t>(px) * py;
    if (d.heights.size() != count)
        return Error{"Höhenfeld: " + std::to_string(d.heights.size()) + " Höhen statt " + std::to_string(count)};
    if (!d.colours.empty() && d.colours.size() != count)
        return Error{"Höhenfeld: " + std::to_string(d.colours.size()) + " Farben statt " + std::to_string(count)};
    const size_t cells = static_cast<size_t>(d.cells_x) * d.cells_y;
    if (!d.surface.empty() && d.surface.size() != cells)
        return Error{"Höhenfeld: " + std::to_string(d.surface.size()) + " Zellwerte statt " + std::to_string(cells)};

    cells_x_ = d.cells_x;
    cells_y_ = d.cells_y;
    points_x_ = px;
    points_y_ = py;
    step_ = d.step;
    inv_step_ = 1.0f / d.step;  // Terrainfeld +0x1dac, als float wie im Original
    offset_ = d.offset;
    heights_ = d.heights;
    colours_ = d.colours.empty() ? std::vector<uint32_t>(count, kDefaultPointColour) : d.colours;
    surface_ = d.surface.empty() ? std::vector<uint32_t>(cells, 0u) : d.surface;
    build_fade();

    // Viererbaum: Blätter sind Zellen (4 x 4 Quadrate, 5 x 5 Punkte), darüber halbieren bis 1 x 1 wie
    // grid_downsample_until_1x1_543bd0 STTA 0x543bd0.
    levels_.push_back(cell_level());
    while (levels_.back().w > 1 || levels_.back().h > 1) levels_.push_back(merge_level(levels_.back()));
    return Ok{};
}

void Heightfield::build_fade() {
    const uint32_t px = points_x_, py = points_y_;
    fade_.resize(static_cast<size_t>(px) * py);
    for (uint32_t y = 0; y < py; ++y) {
        for (uint32_t x = 0; x < px; ++x) {
            const uint32_t dist = std::min(std::min(x, px - 1 - x), std::min(y, py - 1 - y));
            fade_[y * px + x] = edge_fade_for_distance(static_cast<int>(dist));
        }
    }
}

// Höhenbereich aus allen 25 Punkten, damit die 32 Dreiecke ganz im Kasten liegen. Eigene Regel:
// grid_min_max_543e20 STTA 0x543e20 nimmt laut Nachbau 4 x 4 Punkte (die fünfte Zeile und Spalte nur mit Flags in
// Zelle +0x44) und liest dabei Feld +4 des Punkts, das terrain_roughness_543140 beschreibt, nicht die Höhe bei +0;
// ob das Original seinen Strahltest damit begrenzt, ist nicht geprüft.
Heightfield::Level Heightfield::cell_level() const {
    Level l0;
    l0.w = cells_x_;
    l0.h = cells_y_;
    l0.nodes.resize(static_cast<size_t>(cells_x_) * cells_y_);
    for (uint32_t cy = 0; cy < cells_y_; ++cy)
        for (uint32_t cx = 0; cx < cells_x_; ++cx) l0.nodes[cy * cells_x_ + cx] = cell_node(cx, cy);
    return l0;
}

Heightfield::Node Heightfield::cell_node(uint32_t cx, uint32_t cy) const {
    Node n;
    n.x0 = cx;
    n.y0 = cy;
    n.x1 = cx + 1;
    n.y1 = cy + 1;
    n.zmin = 1e30f;
    n.zmax = -1e30f;
    for (uint32_t j = 0; j <= kStepsPerCell; ++j) {
        for (uint32_t i = 0; i <= kStepsPerCell; ++i) {
            const float h = point_height(cx * kStepsPerCell + i, cy * kStepsPerCell + j);
            n.zmin = std::min(n.zmin, h);
            n.zmax = std::max(n.zmax, h);
        }
    }
    return n;
}

Heightfield::Level Heightfield::merge_level(const Level& lo) {
    Level up;
    up.w = (lo.w + 1) / 2;
    up.h = (lo.h + 1) / 2;
    up.nodes.resize(static_cast<size_t>(up.w) * up.h);
    for (uint32_t j = 0; j < up.h; ++j)
        for (uint32_t i = 0; i < up.w; ++i) up.nodes[j * up.w + i] = merge_children(lo, i, j);
    return up;
}

Heightfield::Node Heightfield::merge_children(const Level& lo, uint32_t i, uint32_t j) {
    Node n;
    n.zmin = 1e30f;
    n.zmax = -1e30f;
    n.x0 = n.y0 = UINT32_MAX;
    n.x1 = n.y1 = 0;
    for (uint32_t dj = 0; dj < 2; ++dj) {
        for (uint32_t di = 0; di < 2; ++di) {
            const uint32_t ci = 2 * i + di, cj = 2 * j + dj;
            if (ci >= lo.w || cj >= lo.h) continue;
            const Node& c = lo.nodes[cj * lo.w + ci];
            n.zmin = std::min(n.zmin, c.zmin);
            n.zmax = std::max(n.zmax, c.zmax);
            n.x0 = std::min(n.x0, c.x0);
            n.y0 = std::min(n.y0, c.y0);
            n.x1 = std::max(n.x1, c.x1);
            n.y1 = std::max(n.y1, c.y1);
        }
    }
    return n;
}

std::array<std::array<vec3, 3>, 2> Heightfield::square_triangles(uint32_t sx, uint32_t sy) const {
    const float x0 = static_cast<float>(sx) * step_ + offset_.x;
    const float y0 = static_cast<float>(sy) * step_ + offset_.y;
    const float x1 = static_cast<float>(sx + 1) * step_ + offset_.x;
    const float y1 = static_cast<float>(sy + 1) * step_ + offset_.y;
    const vec3 a{x0, y0, point_height(sx, sy) + offset_.z};
    const vec3 b{x1, y0, point_height(sx + 1, sy) + offset_.z};
    const vec3 c{x1, y1, point_height(sx + 1, sy + 1) + offset_.z};
    const vec3 d{x0, y1, point_height(sx, sy + 1) + offset_.z};
    if (((sx ^ sy) & 1u) == 0) return {{{a, c, b}, {a, d, c}}};
    return {{{a, d, b}, {b, d, c}}};
}

// Gitterquadrat und Dreieck zu (x, y), Rechenweg wie grid_tri_height_544540: Grenzen [0, Zellen · Zellkante]
// geschlossen (NaN fällt heraus), x mal Kehrwert in double, y mal Kehrwert auf float gerundet, Quadrat durch
// Abschneiden, Dreieckswahl mit >= (gerade: fy >= fx, ungerade: fy >= 1 - fx).
//
// ABWEICHUNG: Das Original prüft gegen 0 und ignoriert den Versatz TERI+0x20..0x28, während Grenzen
// (camera_points_4f02a0) und Strahltest (ray_vs_bounds_54a280) ihn addieren. Hier gilt der Versatz überall (x, y
// und z), damit alle Abfragen dieselbe Welt sehen. Alle 25 Karten haben Versatz 0, sichtbar ändert sich nichts.
bool Heightfield::locate(float wx, float wy, Locate& out) const {
    if (empty()) return false;
    const float x = wx - offset_.x;
    const float y = wy - offset_.y;
    if (!(x >= 0.0f) || !(y >= 0.0f)) return false;
    const double edge = static_cast<double>(cell_edge());
    if (!(static_cast<double>(cells_x_) * edge >= static_cast<double>(x))) return false;
    if (!(static_cast<double>(cells_y_) * edge >= static_cast<double>(y))) return false;
    const double a = static_cast<double>(inv_step_) * x;
    const float bf = static_cast<float>(static_cast<double>(inv_step_) * y);
    uint32_t sx = static_cast<uint32_t>(a);
    uint32_t sy = static_cast<uint32_t>(bf);
    // ABWEICHUNG: Auf der oberen Kante (x = Zellen · Zellkante) ergibt das Original das Quadrat 4·Zellen, das es
    // nicht gibt; der Index läuft in die nächste Gitterzeile, in der letzten Zeile über das Feld hinaus. Hier wird
    // auf das letzte Quadrat begrenzt (Anteil 1).
    if (sx > points_x_ - 2) sx = points_x_ - 2;
    if (sy > points_y_ - 2) sy = points_y_ - 2;
    out.sx = sx;
    out.sy = sy;
    out.fx = std::min(a - static_cast<double>(sx), 1.0);
    out.fy = std::min(static_cast<double>(bf) - static_cast<double>(sy), 1.0);
    if (((sx ^ sy) & 1u) == 0)
        out.upper = out.fy >= out.fx;
    else
        out.upper = out.fy >= 1.0 - out.fx;
    return true;
}

std::optional<float> Heightfield::height_at(float x, float y) const {
    Locate l;
    if (!locate(x, y, l)) return std::nullopt;
    // Höhe aus den Eckpunkten des Dreiecks (an Gitterpunkten genau die Punkthöhe); gleich der Ebenengleichung,
    // die das Original aus der gespeicherten Flächennormale rechnet.
    const double ha = point_height(l.sx, l.sy), hb = point_height(l.sx + 1, l.sy);
    const double hc = point_height(l.sx + 1, l.sy + 1), hd = point_height(l.sx, l.sy + 1);
    const double fx = l.fx, fy = l.fy;
    double z = 0.0;
    if (((l.sx ^ l.sy) & 1u) == 0) {
        z = l.upper ? ha + fy * (hd - ha) + fx * (hc - hd) : ha + fx * (hb - ha) + fy * (hc - hb);
    } else {
        z = l.upper ? hc + (1.0 - fx) * (hd - hc) + (1.0 - fy) * (hb - hc) : ha + fx * (hb - ha) + fy * (hd - ha);
    }
    return static_cast<float>(z) + offset_.z;
}

std::optional<vec3> Heightfield::normal_at(float x, float y) const {
    Locate l;
    if (!locate(x, y, l)) return std::nullopt;
    return up_normal(square_triangles(l.sx, l.sy)[l.upper ? 1 : 0]);
}

std::optional<uint32_t> Heightfield::colour_at(float x, float y) const {
    Locate l;
    if (!locate(x, y, l)) return std::nullopt;
    // terrain_color_at_545150 STTA 0x545150 ruft grid_color_bilerp_544c60 mit (x, y) mal Kehrwert als float;
    // dort Punkt durch Abschneiden, Anteile t = x - ix, u = y - iy, je Kanal
    // ((c00·(1-t) + c10·t)·(1-u) + (c01·(1-t) + c11·t)·u) abgeschnitten (color_bilerp_53d820).
    const float gx = (x - offset_.x) * inv_step_;
    const float gy = (y - offset_.y) * inv_step_;
    uint32_t ix = static_cast<uint32_t>(gx);
    uint32_t iy = static_cast<uint32_t>(gy);
    // ABWEICHUNG: am oberen Rand wie in locate auf den letzten Punkt davor begrenzt (Original liest über den Rand).
    if (ix > points_x_ - 2) ix = points_x_ - 2;
    if (iy > points_y_ - 2) iy = points_y_ - 2;
    const double t = std::min(static_cast<double>(gx - static_cast<float>(ix)), 1.0);
    const double u = std::min(static_cast<double>(gy - static_cast<float>(iy)), 1.0);
    const uint32_t c00 = point_colour(ix, iy), c10 = point_colour(ix + 1, iy);
    const uint32_t c01 = point_colour(ix, iy + 1), c11 = point_colour(ix + 1, iy + 1);
    uint32_t out = 0;
    // ABWEICHUNG: Das Original mischt nur R, G, B und liefert Alpha 0 (0x00RRGGBB). Hier wird Alpha wie die anderen
    // Kanäle gemischt; alle Punktfarben haben Alpha 0xff (fn_544720), das Ergebnis also auch.
    for (int shift = 0; shift < 32; shift += 8) {
        const double a = (c00 >> shift) & 0xffu, b = (c10 >> shift) & 0xffu;
        const double c = (c01 >> shift) & 0xffu, d = (c11 >> shift) & 0xffu;
        const double v = (a * (1.0 - t) + b * t) * (1.0 - u) + (c * (1.0 - t) + d * t) * u;
        out |= (static_cast<uint32_t>(v) & 0xffu) << shift;
    }
    return out;
}

Box Heightfield::bounds() const {
    // ORIGINAL: camera_points_4f02a0 nimmt als Maximum Punktzahl · Schritt, also einen Gitterschritt über den letzten
    // Punkt hinaus (c1m1a: 121 · 5 = 605, Terrain endet bei 600); z von Versatz z bis Versatz z + 1000.
    Box b;
    b.min = offset_;
    b.max = {static_cast<float>(points_x_) * step_ + offset_.x, static_cast<float>(points_y_) * step_ + offset_.y,
             offset_.z + kBoundsHeight};
    return b;
}

std::optional<float> Heightfield::intersect_triangle(const Ray& r, const std::array<vec3, 3>& tri, float max_t) {
    const vec3 e1 = tri[1] - tri[0];
    const vec3 e2 = tri[2] - tri[0];
    const vec3 p = cross(r.dir, e2);
    const float det = dot(e1, p);
    if (det == 0.0f) return std::nullopt;
    const float inv = 1.0f / det;
    const vec3 s = r.origin - tri[0];
    const float u = dot(s, p) * inv;
    if (u < 0.0f || u > 1.0f) return std::nullopt;
    const vec3 q = cross(s, e1);
    const float v = dot(r.dir, q) * inv;
    if (v < 0.0f || u + v > 1.0f) return std::nullopt;
    const float t = dot(e2, q) * inv;
    if (!(t >= 0.0f) || t > max_t) return std::nullopt;
    return t;
}

void Heightfield::ray_cell(RayState& st, uint32_t cx, uint32_t cy) const {
    const Ray& r = st.ray;
    float& best = st.best;
    std::optional<HeightfieldHit>& hit = st.hit;
    // Je Zelle 4 x 4 Quadrate zu zwei Dreiecken (grid_patch_ray_hit_549af0), nächster Treffer gewinnt.
    for (uint32_t j = 0; j < kStepsPerCell; ++j) {
        for (uint32_t i = 0; i < kStepsPerCell; ++i) {
            const uint32_t sx = cx * kStepsPerCell + i, sy = cy * kStepsPerCell + j;
            const auto tris = square_triangles(sx, sy);
            for (const auto& tri : tris) {
                const auto t = intersect_triangle(r, tri, best);
                if (!t || (hit && !(*t < best))) continue;
                best = *t;
                HeightfieldHit h;
                h.t = *t;
                h.point = r.at(*t);
                h.normal = up_normal(tri);
                h.square_x = sx;
                h.square_y = sy;
                hit = h;
            }
        }
    }
}

Box Heightfield::node_box(const Node& n) const {
    const float edge = cell_edge();
    Box b;
    b.min = {static_cast<float>(n.x0) * edge + offset_.x - kBoxSlack,
             static_cast<float>(n.y0) * edge + offset_.y - kBoxSlack, n.zmin + offset_.z - kBoxSlack};
    b.max = {static_cast<float>(n.x1) * edge + offset_.x + kBoxSlack,
             static_cast<float>(n.y1) * edge + offset_.y + kBoxSlack, n.zmax + offset_.z + kBoxSlack};
    return b;
}

// Abstieg im Viererbaum; der Kasten des Knotens ist schon geprüft (Eintritt vor best).
void Heightfield::ray_node(RayState& st, size_t level, uint32_t i, uint32_t j) const {
    if (level == 0) {
        ray_cell(st, i, j);
        return;
    }
    // Kinder nach Eintrittspunkt sortiert, damit nahe Treffer ferne Zweige früh abschneiden.
    struct Child {
        float t;
        uint32_t i, j;
    };
    Child kids[4];
    int count = 0;
    const Level& lo = levels_[level - 1];
    for (uint32_t dj = 0; dj < 2; ++dj) {
        for (uint32_t di = 0; di < 2; ++di) {
            const uint32_t ci = 2 * i + di, cj = 2 * j + dj;
            if (ci >= lo.w || cj >= lo.h) continue;
            float t0 = 0.0f;
            if (ray_box(st.ray, node_box(lo.nodes[cj * lo.w + ci]), st.best, t0)) kids[count++] = {t0, ci, cj};
        }
    }
    // Einfügesortierung statt std::sort: bei höchstens vier Kindern gleich (std::sort sortiert so kleine Felder in
    // MSVC und libstdc++ ebenfalls per Einfügen, also stabil), und g++ 13 meldet bei std::sort auf dem festen Feld
    // fälschlich -Warray-bounds (Zweig für mehr als 16 Elemente).
    for (int a = 1; a < count; ++a) {
        const Child c = kids[a];
        int b = a;
        for (; b > 0 && c.t < kids[b - 1].t; --b) kids[b] = kids[b - 1];
        kids[b] = c;
    }
    for (int k = 0; k < count; ++k) {
        if (kids[k].t > st.best) break;
        ray_node(st, level - 1, kids[k].i, kids[k].j);
    }
}

std::optional<HeightfieldHit> Heightfield::raycast(const Ray& ray, float max_t) const {
    if (empty() || !(max_t >= 0.0f)) return std::nullopt;
    RayState st{ray, max_t, std::nullopt};
    const size_t top = levels_.size() - 1;
    float t0 = 0.0f;
    if (!ray_box(ray, node_box(levels_[top].nodes[0]), st.best, t0)) return std::nullopt;
    ray_node(st, top, 0, 0);
    return st.hit;
}

}  // namespace restta::world
