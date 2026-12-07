// Projektion, Tiefe, Nebel, additive Ausblendung und Tiefenvorspannung der CPU-Pipeline.
//
// Belege (docs/engine/renderer.md 3.4, Nachbau src/d3d/game/d3d_08.cpp: x87_project_screen, x87_project_bias,
// x87_project_fog, x87_project_additive, x87_physical_vertex; render_node_1000ccf0 in d3d_0b.cpp). Konstanten aus
// der D3D.dll (Nvidia-Stand) gelesen, hier bitgenau.
//
// Bildschirmkoordinaten wie Direct3D 7 (XYZRHW): Pixelmitten liegen auf ganzen Zahlen. Der GL-Teil muss auf jede
// ScreenVertex-Position +0.5 rechnen (renderer.md 4.2 "Halbes Pixel"), für Welt und HUD gleich.
#pragma once

#include "core/math.h"
#include "render/scene_state.h"
#include "render/types.h"

#include <bit>
#include <cstdint>

namespace restta::render {

inline constexpr float kFogThreshold = std::bit_cast<float>(0x3f7f3b64u);       // 0.997, 0x100231cc
inline constexpr float kFogScale = std::bit_cast<float>(0x47a603b4u);           // 84999.4, 0x100231d0
inline constexpr float kAdditiveFadeScale = std::bit_cast<float>(0x43a6aa5eu);  // 333.331, 0x100231c8
inline constexpr float kDepthBiasAdditive2 =
    std::bit_cast<float>(0x399d4952u);                                        // 0.0003, render_polygon_biased_1000aa00
inline constexpr float kDepthBiasAlpha7 = std::bit_cast<float>(0x38d1b717u);  // 0.0001, ebenda
inline constexpr uint8_t kNoFog = 255;                                        // Specular-Alpha 0xff: kein Nebel

// Punkt im Sichtraum (Blick entlang -z) auf den Bildschirm (x87_project_screen):
// w = -1/z, x = (scale_x·x)·w + center_x, y = (scale_y·y)·w + center_y, depth = depth_offset - depth_scale·w,
// rhw = w. Farbe, Nebel und UV bleiben auf den Vorgaben.
ScreenVertex project(const ProjectionTerms& t, vec3 view_pos);

// Tiefe eines Punkts in der Entfernung distance vor der Kamera (= -z): depth_offset - depth_scale · (1/distance).
// Ergibt depth_min an der nahen und depth_max an der fernen Ebene.
float depth_at_distance(const ProjectionTerms& t, float distance);

// Nebelfaktor je Vertex (x87_project_fog): depth > 0.997: (1 - depth) · 84999.4 abgeschnitten, sonst (auch NaN) 255.
// ABWEICHUNG: Hinter depth 1 (Punkte jenseits der fernen Ebene) wird der Wert negativ; das Original nimmt davon das
// untere Byte ((f & 0xff) << 24), ferne Punkte bekämen so wieder weniger Nebel. Hier 0 (voller Nebel).
uint8_t fog_factor(float depth);

// Nebel eines Modellknotens (render_node_1000ccf0, Knoten mit Wert 0x4 in den Flags +0x2c, test al, 4; ohne ihn
// kommt die Ausblendung über +0x78 dazu, die gehört zu draw_mesh): Entfernung d = -m[14];
// d <= near (auch NaN): 255; d > far: 0; sonst fog_factor(depth_at_distance(d)).
uint8_t node_fog(const ProjectionTerms& t, float distance);

// Ausblendung additiver Polygone (x87_project_additive): depth > 0.997: (1 - depth) · 333.331, sonst 1.
// ABWEICHUNG: nicht unter 0 (hinter depth 1 würden die Kanäle im Original umlaufen).
float additive_fade(float depth);
// Farbe eines additiven Vertex: bei depth > 0.997 alle vier Kanäle (auch Alpha) mal additive_fade, gerundet wie
// 0x10015a60; sonst unverändert (additive_vertex).
Argb additive_colour(Argb colour, float depth);

// Vorspannung je Mischart (render_polygon_biased_1000aa00): 2: 0.0003, 7: 0.0001, sonst 0.
float depth_bias(BlendMode mode);
// depth - Vorspannung, aber 0, wenn depth nicht größer als die Vorspannung ist (auch NaN, x87_project_bias).
// Folge: Bei allen Mischarten werden negative Tiefen zu 0.
float biased_depth(float depth, BlendMode mode);

// Bildschirmpolygon (x87_physical_vertex): x = trunc(x) - 0.5, y = trunc(y) - 0.5, w = +1/z (z positiv),
// depth = depth_offset - depth_scale · w, rhw = w.
// ORIGINAL: -0.5 legt die Pixelmitte nach Direct3D-7-Regel; der GL-Teil gleicht das mit +0.5 für alle Vertices aus.
// Abschneiden über std::trunc (das Original nimmt das untere Dword von __ftol; gleich für |x| < 2^31).
ScreenVertex screen_vertex(const ProjectionTerms& t, vec3 pixel_pos);

// ---------------------------------------------------------------- ganze Vertices der Polygonarten

// SPPD_RenderFVFPolygon / ...Alpha (polygon_vertex): Farbe und UV übernommen, Nebel aus der Tiefe oder ohne Nebel
// (Bit 31 der Eckenzahl).
ScreenVertex polygon_vertex(const ProjectionTerms& t, const PolyVertex& v, bool fog);
// SPPD_RenderFVFPolygonAdditive (additive_vertex): ohne Nebel, Farbe über additive_colour.
ScreenVertex additive_vertex(const ProjectionTerms& t, const PolyVertex& v);
// SPPD_RenderFVFPolygonLayer (render_polygon_biased_1000aa00): ohne Nebel, Tiefe mit Vorspannung der Mischart.
ScreenVertex layer_vertex(const ProjectionTerms& t, const PolyVertex& v, BlendMode mode);
// SPPD_RenderFVFPolygonPhysical: Position in Bildschirmpixeln und Tiefe, ohne Nebel.
ScreenVertex hud_vertex(const ProjectionTerms& t, const PolyVertex& v);
// Endpunkt einer Linie (line_emit): projiziert, ohne Nebel, ohne Textur.
ScreenVertex line_vertex(const ProjectionTerms& t, vec3 view_pos, Argb colour);

}  // namespace restta::render
