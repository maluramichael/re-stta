// Rechnung des Canvas-Adapters ohne Renderer-Aufrufe: Ecken eines Vierecks, Drehen, Beschneiden mit anteiligem UV
// und Tiefe einer Ebene (Paket w4-canvas). Getestet in tests/render/test_canvas_clip.cpp; render/canvas_renderer.cpp
// gibt die Ergebnisse an Renderer::submit_screen_polygon. Bewusst ohne ui-Header (eigener Rechtecktyp), damit die
// Ausnahme der Modulkarte (architektur.md 2) bei canvas_renderer bleibt.
//
// Belege (Nvidia-Stand, Basis 0x400000, Nachbau src/re/game/text_53.cpp):
// - quad_submit_53a900 0x53a900: vier Eckpunkte (x, y), (x, y + h), (x + w, y + h), (x + w, y) mit UV (u, v),
//   (u, v + dv), (u + du, v + dv), (u + du, v); y ist die obere Kante, alle Ecken gleiche Farbe und gleiches z.
// - sprite_quad_clipped_in_rect_53b120 0x53b120: Beschneiden an einem Rechteck (x0, y0, x1, y1). Verworfen wird bei
//   x > x1, x + w < x0, y > y1 oder y + h < y0; sonst wird jede Kante auf das Rechteck gezogen und UV anteilig mit:
//   links u0 + (x0 - x) * du / w, oben v0 + (y0 - y) * dv / h, unten v1 - (y + h - y1) * dv / h,
//   rechts u1 - (x + w - x1) * du / w.
// - quad_rotated_draw_53aa40 0x53aa40: Drehmatrix matrix4_rotation_53cb30 0x53cb30 (m0 = cos, m1 = sin, m4 = -sin,
//   m5 = cos; cos über fpu_cos 0x53c9d0, sin über fpu_sin 0x53c9e0), angewandt als Zeilenvektor mal Matrix
//   (matrix_transform_vec3_53c7d0 0x53c7d0, addiert dabei 0x5be660 = 0.0): x' = x cos - y sin, y' = x sin + y cos,
//   danach um den Drehpunkt (tx, ty) verschoben. Mit y nach unten dreht ein positiver Winkel im Uhrzeigersinn
//   (belegt, nicht mehr vermutet).
// - Ebenentabelle 0x560990 (render::depth_layers(), table_560990_entry 0x403600): near 1.0, far 2.0 (500.0, 525.0),
//   Tiefenbereich, Sortierschlüssel. Ansichten hängen per list_insert_sorted 0x53c050 aufsteigend nach dem Schlüssel
//   ein (view_node_create_535ce0 0x535ce0), views_render 0x5361e0 zeichnet in Listenreihenfolge. Größerer Schlüssel:
//   später gezeichnet und kleinerer Tiefenbereich (1100: 0.001..0.009, 100: 0.2..0.9999), also weiter vorn. Die
//   Vermutung "größer = weiter hinten" (oberflaeche.md 3.6, ui/canvas.h) ist damit widerlegt.
#pragma once

#include "render/scene_state.h"

#include <array>
#include <cstddef>
#include <span>

namespace restta::render {

// Rechteck in logischen Pixeln oder UV (x0, y0 links oben), wie ui::RectF.
struct ClipRect {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool operator==(const ClipRect&) const = default;
};

// Eckpunkt eines Bildschirmpolygons des Adapters.
struct CanvasVertex {
    float x = 0, y = 0;
    float u = 0, v = 0;
    bool operator==(const CanvasVertex&) const = default;
};

// Höchstens 8 Ecken: ein konvexes Viereck an vier Kanten geschnitten.
inline constexpr size_t kMaxCanvasVertices = 8;
struct ClipPolygon {
    std::array<CanvasVertex, kMaxCanvasVertices> v{};
    size_t count = 0;
    std::span<const CanvasVertex> vertices() const { return {v.data(), count}; }
};

// Die vier Ecken in der Reihenfolge von quad_submit_53a900: links oben, links unten, rechts unten, rechts oben.
std::array<CanvasVertex, 4> quad_corners(const ClipRect& dst, const ClipRect& uv);

// Ecken um (pivot_x, pivot_y) um angle (Bogenmaß) drehen wie quad_rotated_draw_53aa40: positiver Winkel im
// Uhrzeigersinn auf dem Bildschirm (y nach unten).
std::array<CanvasVertex, 4> rotate_corners(const std::array<CanvasVertex, 4>& corners, float angle, float pivot_x,
                                           float pivot_y);

// Achsparalleles Viereck an clip beschneiden wie sprite_quad_clipped_in_rect_53b120, UV anteilig. false: nichts
// zu zeichnen. ABWEICHUNG: Das Original verwirft erst, wenn das Viereck ganz jenseits einer Kante liegt, und schickt
// ein Viereck, das die Kante nur berührt, mit Breite oder Höhe 0 an den Renderer (zeichnet nichts). Hier ist schon
// das Berühren "nichts", ebenso ein leeres dst (das Original teilte dann durch 0).
struct ClipQuad {
    ClipRect dst;  // Viereck in logischen Pixeln
    ClipRect uv;   // Texturausschnitt
};
bool clip_quad(const ClipQuad& quad, const ClipRect& clip, ClipRect* out_dst, ClipRect* out_uv);

// Beliebiges konvexes Polygon (gedrehtes Viereck) an clip schneiden (Sutherland-Hodgman, UV linear über die Kante).
// Für achsparallele Vierecke dasselbe Ergebnis wie clip_quad. Das Original beschneidet gedrehte Bilder nie
// (glyphs_draw_538550 0x538550 nimmt bei gesetztem Rahmen immer 0x53b120 ohne Drehung); hier geht beides zusammen.
// Leeres Ergebnis (count < 3): nichts zu zeichnen.
ClipPolygon clip_polygon(std::span<const CanvasVertex> polygon, const ClipRect& clip);

// Tiefe (0 vorn, 1 hinten) einer Ebene mit Sortierschlüssel sort_key: für einen Schlüssel der Tabelle 0x560990 der
// kleinste Tiefenbeginn seiner Einträge (300: 0.08, 100: 0.2, 1100: 0.001); zwischen den Schlüsseln linear, Schlüssel 0
// (Ebene nach begin_frame) und darunter 0.9999 (hinteres Ende der Tabelle), über 1100 bleibt 0.001. Monoton fallend:
// größerer Schlüssel liegt weiter vorn. Eigene Regel: das Original hat je Zeichenaufruf ein z zwischen near 1.0 und
// far 2.0 innerhalb des Tiefenbereichs seiner Ansicht (Oberfläche: Text 1.0, Rahmen 2.0, 0x52a000); der Canvas kennt
// nur Ebene und Reihenfolge.
float layer_depth(int sort_key);

// z für submit_screen_polygon, damit hud_vertex (render/projection.h: depth = depth_offset - depth_scale / z) die Tiefe
// depth ergibt. Bei unbrauchbaren Termen (z nicht endlich oder nicht positiv) 1.0.
float depth_to_screen_z(const ProjectionTerms& terms, float depth);

}  // namespace restta::render
