// Höhenfeld des Terrains zur Laufzeit (docs/engine/welt-terrain.md 3.2, 3.7, Arbeitspaket W3).
//
// Eingabe ist ein neutraler Typ ohne Dateistruktur (HeightfieldDesc); den füllt der Kartenleser (w3-terrain) aus
// TERI, TZFD, TSUR und dobjsample.dat. Das Gitter hat (4·cells_x + 1) x (4·cells_y + 1) Punkte, x läuft innen.
//
// Dreiecke: je Gitterquadrat (Ecken a = (x, y), b = (x+1, y), c = (x+1, y+1), d = (x, y+1)) zwei Dreiecke, die
// Diagonale wechselt im Schachbrett: gerades Quadrat ((x ^ y) & 1 == 0) Diagonale a-c, ungerades Quadrat
// Diagonale b-d (grid_tri_height_544540 STTA 0x544540, grid_patch_ray_hit_549af0 STTA 0x549af0).
#pragma once

#include "core/math.h"
#include "core/result.h"
#include "world/units.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace restta::world {

// Farbe aller Punkte ohne dobjsample.dat (fn_544720 STTA 0x544720).
inline constexpr uint32_t kDefaultPointColour = 0xff6d6f65u;

struct HeightfieldDesc {
    uint32_t cells_x = 0;           // TERI+0x14
    uint32_t cells_y = 0;           // TERI+0x18
    float step = kGridStep;         // Gitterschritt in m (TERI+0x1c mal 0.01)
    vec3 offset;                    // TERI+0x20..0x28 mal 0.01, in allen Karten 0
    std::vector<float> heights;     // in m, (4·cells_x+1)·(4·cells_y+1), x innen
    std::vector<uint32_t> colours;  // 0xAARRGGBB je Punkt; leer: kDefaultPointColour
    std::vector<uint32_t> surface;  // je Zelle (cells_x·cells_y): Bits 0..28 Material, 29..31 Ausrichtung; leer: 0
};

// Teile eines Oberflächenwerts (TSUR, fn_545d60 STTA 0x545d60).
constexpr uint32_t surface_material(uint32_t v) {
    return v & 0x1fffffffu;
}
constexpr uint32_t surface_orientation(uint32_t v) {
    return v >> 29;
}
// Oberflächen-UV des Punkts (Zeile row, Spalte col, je 0..4) im 5 x 5-Block einer Zelle für die Ausrichtung
// orientation (0..7 = Bits 29..31 des Oberflächenwerts), Regel aus grid_tables_init_543c70 STTA 0x543c70.
vec2 surface_uv(uint32_t orientation, int row, int col);

// Randabblendung eines Punkts aus seinem Abstand d (in Punkten) zum nächsten Rand, wie fn_544720.
uint8_t edge_fade_for_distance(int d);

struct HeightfieldHit {
    float t = 0.0f;  // Strahlparameter
    vec3 point;
    vec3 normal;  // Normale des getroffenen Dreiecks (z > 0)
    uint32_t square_x = 0, square_y = 0;
};

class Heightfield {
public:
    // Baut das Feld; Fehler bei falschen Größen (Punktzahl, Farben, Zellen, mehr als 257 Punkte je Achse).
    Status build(const HeightfieldDesc& desc);

    bool empty() const { return heights_.empty(); }
    uint32_t cells_x() const { return cells_x_; }
    uint32_t cells_y() const { return cells_y_; }
    uint32_t points_x() const { return points_x_; }
    uint32_t points_y() const { return points_y_; }
    float step() const { return step_; }
    float cell_edge() const { return step_ * kStepsPerCell; }
    vec3 offset() const { return offset_; }

    // Werte je Gitterpunkt bzw. Zelle (Indizes ungeprüft, Aufrufer bleibt im Gitter).
    float point_height(uint32_t gx, uint32_t gy) const { return heights_[gy * points_x_ + gx]; }
    uint32_t point_colour(uint32_t gx, uint32_t gy) const { return colours_[gy * points_x_ + gx]; }
    // Randabblendung: 255 am Rand, innen 255 · (1 - 0.1·d) bei Abstand d < 10 (mindestens 1), sonst 0.
    uint8_t edge_fade(uint32_t gx, uint32_t gy) const { return fade_[gy * points_x_ + gx]; }
    // Grundpunkt der adaptiven Auflösung (Flag 0xa0 in fn_544720): (x mod 4, y mod 4) = (0, 0) oder (2, 2).
    static bool base_point(uint32_t gx, uint32_t gy);
    uint32_t cell_surface(uint32_t cx, uint32_t cy) const { return surface_[cy * cells_x_ + cx]; }
    // Kleinste und größte Höhe der 5 x 5 Punkte einer Zelle.
    float cell_min_height(uint32_t cx, uint32_t cy) const { return leaf(cx, cy).zmin; }
    float cell_max_height(uint32_t cx, uint32_t cy) const { return leaf(cx, cy).zmax; }

    // Die beiden Dreiecke des Gitterquadrats (sx, sy), Eckpunkte in Weltkoordinaten (mit Versatz) in derselben
    // Reihenfolge wie grid_patch_ray_hit_549af0. Gerade: (a, c, b), (a, d, c); ungerade: (a, d, b), (b, d, c).
    // Dreieck 1 ist das, welches height_at bei fy >= fx (gerade) bzw. fy >= 1 - fx (ungerade) wählt.
    std::array<std::array<vec3, 3>, 2> square_triangles(uint32_t sx, uint32_t sy) const;

    // Höhe am Punkt (x, y), leer außerhalb von [0, cells_x·20] x [0, cells_y·20] (grid_tri_height_544540).
    std::optional<float> height_at(float x, float y) const;
    // Normale des getroffenen Dreiecks (grid_tri_vec3_543f60 STTA 0x543f60).
    std::optional<vec3> normal_at(float x, float y) const;
    // Punktfarbe bilinear (grid_color_bilerp_544c60 STTA 0x544c60, color_bilerp_53d820 STTA 0x53d820).
    std::optional<uint32_t> colour_at(float x, float y) const;
    // Kartengrenzen wie camera_points_4f02a0 STTA 0x4f02a0.
    Box bounds() const;
    // Nächster Treffer des Strahls mit t in [0, max_t] über den Viererbaum der Zellen (ray_vs_bounds_54a280
    // STTA 0x54a280, fn_549ee0 STTA 0x549ee0). dir muss nicht normiert sein.
    std::optional<HeightfieldHit> raycast(const Ray& ray, float max_t) const;

    // Strahl gegen ein Dreieck (Möller-Trumbore, beidseitig, Kanten eingeschlossen). Liefert t in [0, max_t].
    static std::optional<float> intersect_triangle(const Ray& ray, const std::array<vec3, 3>& tri, float max_t);

private:
    struct Node {
        float zmin = 0.0f, zmax = 0.0f;
        uint32_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // Zellbereich [x0, x1) x [y0, y1)
    };
    struct Level {
        uint32_t w = 0, h = 0;
        std::vector<Node> nodes;
    };

    // Gitterquadrat und Lage im Quadrat für (x, y); false außerhalb.
    struct Locate {
        uint32_t sx = 0, sy = 0;
        double fx = 0.0, fy = 0.0;
        bool upper = false;  // Dreieck 1 von square_triangles (Ecke d bei gerade, Ecke c bei ungerade)
    };
    bool locate(float x, float y, Locate& out) const;
    const Node& leaf(uint32_t cx, uint32_t cy) const { return levels_[0].nodes[cy * cells_x_ + cx]; }
    Box node_box(const Node& n) const;
    // Laufender Strahltest: best ist die Länge des nächsten Treffers bisher (anfangs max_t).
    struct RayState {
        const Ray& ray;
        float best = 0.0f;
        std::optional<HeightfieldHit> hit;
    };
    void ray_node(RayState& st, size_t level, uint32_t i, uint32_t j) const;
    void ray_cell(RayState& st, uint32_t cx, uint32_t cy) const;
    // Teile von build: Randabdunklung, unterste Ebene des Viererbaums (Zellen), Ebene darüber.
    void build_fade();
    Level cell_level() const;
    Node cell_node(uint32_t cx, uint32_t cy) const;
    static Level merge_level(const Level& lo);
    static Node merge_children(const Level& lo, uint32_t i, uint32_t j);

    uint32_t cells_x_ = 0, cells_y_ = 0, points_x_ = 0, points_y_ = 0;
    float step_ = kGridStep;
    float inv_step_ = 1.0f / kGridStep;
    vec3 offset_;
    std::vector<float> heights_;
    std::vector<uint32_t> colours_;
    std::vector<uint8_t> fade_;
    std::vector<uint32_t> surface_;
    std::vector<Level> levels_;  // [0] = Zellen, letzte Stufe 1 x 1
};

}  // namespace restta::world
