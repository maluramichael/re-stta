// Kartenobjekte und Himmel zeichnen (docs/engine/welt-terrain.md 3.3, 3.5, 3.6; Arbeitspaket W9; Paket w5-welt).
// Eigener Header von w5-welt (nicht eingefroren): Regeln, die world::World (world/world.cpp) nutzt, einzeln testbar.
//
// Belege am Nachbau (src/re/game/text_54.cpp, text_w23_2.cpp, text_4e.cpp, text_53.cpp; Nvidia-Stand):
// - bsp_render_begin_54c710 STTA 0x54c710: Kameramatrizen nach 0x862820 (Kamera +0x1c) und 0x8628a0 (Kamera +0x5c,
//   Welt nach Sicht), Renderer-Tabelle nach 0x5c6f38, dann bsp_render_walk_54aeb0 ab der Wurzel des Instanzbaums.
// - bsp_render_walk_54aeb0 STTA 0x54aeb0: Ebenen der Ansicht vom Gerät, Maske (1 << Ebenenzahl) - 1,
//   bsp_node_walk_54adc0, danach der Himmel (object_draw_batches_54b020 STTA 0x54b020, Instanz 0x5c7dc4).
// - bsp_node_walk_54adc0 STTA 0x54adc0: Ebenentest je Knoten (plane_side_54ad60), ein Blatt wird nur gezeichnet, wenn
//   (Instanzflags +0x20 & 0xc) == 0, sonst übergangen (kInstanceNotDrawn).
// - bsp_leaf_process_54bc90 STTA 0x54bc90 (eine Instanz):
//   * Modell-zu-Sicht = 0x8628a0 · Instanz +0x2c (Objekt nach Welt). Tiefe = -z der Modellkugelmitte (Modell +0x54,
//     FOBJ+0x70) im Sichtraum. Detailstufe level_by_threshold_535860(Ansicht, Tiefe², Teile - 1) nach Instanz +0xb8.
//     Die Detailstufe wählt den Teil (Modell +0x64 + Stufe · 0x38) und die Eckpunktfarben (Instanz +0xc4 [Stufe]):
//     die Teile eines Modells (FOBJ+0x2c = 1, 7 oder 8) sind Detailstufen (Befund zu welt-terrain.md 7 Frage 7).
//   * Augpunkt im Modell aus der Modell-zu-Sicht-Matrix: -(R^T · t) über matrix_transform_vec3_transposed_53d6a0
//     (Faktor 0x5ad058 = -1); ORIGINAL: bei skalierten Instanzen ist das s² mal der wahre Augpunkt (eye_in_instance).
//   * Ebenen in den Modellraum (Instanz +0x6c, Normale mal Skalierung +0xac), Lauf über den Knotenbaum des Teils ab
//     dem letzten Knoten: je gesetztem Bit Abstand (n · c) - d; über +r löscht das Bit, unter -r (auch NaN) verwirft
//     den Zweig. Innere Knoten: Kind +0x20 auf den Stapel, weiter mit Kind +0x1c.
//   * Fläche: ohne Bit 31 in den Flächenflags (0x80000000, kFaceTwoSided) nur, wenn (Auge - Ecke 0) · Normale > 0
//     (Vergleich mit 0x55c324 = 0.0, 0 und NaN gelten als Rückseite); mit Bit 31 beidseitig.
//   * Ecken (Index 0, 1, 2) mit Modell-zu-Sicht in den Sichtraum (vec3_transform), UV aus dem Eckpunkt (+0xc, +0x10),
//     Farbe aus den Eckpunktfarben der Instanz; mit Lichtern (Liste Kontext +0xf0, list_f0_transform_54b720)
//     stattdessen vertex_light_color_54ba30 (Punkt- und Kegellichter der Effekte, Alpha 255). Lichter gibt es erst
//     mit den Effekten (welt-terrain.md W12); hier gilt der Weg ohne Licht.
//   * Abschicken über Renderer-Tabelle +0xd4 = SPPD_RenderFVFPolygon (Offset aus display_create 0x5351e0: Ablage
//     [ESP+0xec] mit zwei Pushes, Basis 0x10) mit 3 Ecken (Bit 31 nicht gesetzt: mit Nebel), Textur Fläche +0, Ebenen-
//     maske des Knotens, also PolyKind::World. Durchscheinend wird ein Objekt nur über eine Textur mit Alpha (P7), die
//     der Renderer in den sortierten Durchgang legt; eine Sonderbehandlung von Klassen wie Water, Fog oder Light Shaft
//     gibt es im Zeichenlauf nicht (Befund gegen welt-terrain.md 4.4 "durchscheinende Klassen zuletzt").
//   * Nahausblendung: Hat die Klasse Bit 0x20 (Modell +0x40, z.B. Building 0xf7, Tree 0x6a, Bridge 0xfb, Light Shaft
//     0x20) und ragt die Teilkugel (Radius +0x20 mal Skalierung) näher als 10 m heran (Radius · s > Tiefe - 10,
//     0x5ad718 = -10.0), geht jede Fläche mit einer Ecke über z = -10 über +0xe0 = SPPD_RenderFVFPolygonNearBlend
//     (nah -10, Faktor 0x5ad71c = 1 / (-10 - Bezugswert der Ansicht), bsp_render_walk_54aeb0).
// - level_by_threshold_535860 STTA 0x535860: Wert = (Kamera +0xa8 · 2.7474775)² · Tiefe² mit Kamera +0xa8 =
//   tan(p18 · 0.5) aus view_create_535680; fn_4edb00 übergibt p18 = 0x3f32b8c2 (40 Grad, waagerecht), der Faktor ist
//   also tan(20°) · 1/tan(20°) = 1. Schwellen 0x55c9dc 800, 0x55c740 3600, 0x55c9d8 14200, 0x55c9d4 87600,
//   0x55c9d0 150000, 0x55c9cc 220000; Ergebnis höchstens Teile - 1, ohne weitere Teile 0.
// - object_draw_batches_54b020 STTA 0x54b020 (Himmel): Teil der Instanz +0xb8 (der Himmel liegt nicht im Baum, also
//   Teil 0), alle Flächen ohne Rückseitentest, Ecken mit Instanz +0x2c in die Welt, dazu (0x862850, 0x862854) in x und
//   y, dann mit 0x8628a0 in den Sichtraum; Farbe 0xffffffff, UV aus dem Eckpunkt, Eckenzahl | 0x80000000 (ohne Nebel),
//   Maske aller Ebenen. 0x862850/0x862854 sind die Verschiebung der Kameramatrix 0x862820 (Kamera +0x1c), vermutet
//   der Augpunkt: der Himmel folgt der Kamera in x und y, nicht in z.
// - vertex_array_recenter_scale_4efa50 STTA 0x4efa50 (Himmel einpassen, aus terrain_load_4efc80 mit Kontext +0xf0 - 1).
#pragma once

#include "core/math.h"
#include "render/lighting.h"
#include "render/scene_sink.h"
#include "render/types.h"
#include "world/camera.h"
#include "world/terrain_file.h"
#include "world/terrain_mesh.h"  // world::TextureLookup (nur der Typ)

#include <cstdint>
#include <span>
#include <vector>

namespace restta::world {

// Flächenflag: beidseitig (Bit 31, bsp_leaf_process_54bc90; in den Dateien 1 oder 0x80000001).
inline constexpr uint32_t kFaceTwoSided = 0x80000000u;
// Instanzflags, mit denen bsp_node_walk_54adc0 eine Instanz nicht zeichnet (+0x20 & 0xc). Bit 0x4 setzen auch die
// Missionsskripte zum Verbergen (c2m2_hide_objects_visit_grid_4c4650 STTA 0x4c4650: |= 4, &= ~4).
inline constexpr uint32_t kInstanceNotDrawn = 0xc;
// Klassenbit für die Nahausblendung (Modell +0x40 & 0x20, bsp_leaf_process_54bc90).
inline constexpr uint32_t kClassNearBlend = 0x20;
// Grenze der Nahausblendung im Sichtraum (0x5ad718 = -10.0).
inline constexpr float kNearBlendZ = -10.0f;
// Faktor der Detailstufe (0x55c9e0 = 2.7474775 = 1 / tan(20°)).
inline constexpr float kLodFovScale = 2.7474775f;
// Schwellen der Detailstufen 1 bis 6 (0x55c9dc, 0x55c740, 0x55c9d8, 0x55c9d4, 0x55c9d0, 0x55c9cc).
inline constexpr float kLodThresholds[6] = {800.0f, 3600.0f, 14200.0f, 87600.0f, 150000.0f, 220000.0f};
// UV, die der Himmel am höchsten Punkt bekommt (0x3c000000 = 1/128).
inline constexpr float kSkyPoleUv = 0.0078125f;
// Startwert der kleinsten Höhe beim Einpassen (1000.0 in vertex_array_recenter_scale_4efa50).
inline constexpr float kSkyMinZStart = 1000.0f;

// Detailstufe wie level_by_threshold_535860: depth_sq = Tiefe², tan_half_fov = Kamera +0xa8 (tan des halben
// Sichtfelds, im Einsatz tan(20°)), max_level = Teile - 1.
uint32_t lod_level(float depth_sq, float tan_half_fov, uint32_t max_level);

// Augpunkt im Modellraum wie bsp_leaf_process_54bc90: -(R^T · t) der Modell-zu-Sicht-Matrix (render::eye_in_model).
// ORIGINAL: bei einer Instanz mit Skalierung s ist das s² mal der wahre Augpunkt; der Rückseitentest nutzt ihn so.
vec3 eye_in_instance(const mat4& model_view);

// Himmel einpassen wie vertex_array_recenter_scale_4efa50 (ändert den Teil):
// 1. Höchster Eckpunkt (z > 0, der erste bei Gleichstand): seine UV merken, dann auf (1/128, 1/128) setzen.
//    ORIGINAL: danach bekommen alle Flächen, deren Ecken alle noch die gemerkte UV haben, ebenfalls 1/128; der
//    höchste Punkt selbst hat sie schon nicht mehr (Vergleich nach dem Setzen). Ohne Punkt über 0 entfällt Schritt 1.
// 2. Mitte = (Teilkugel x, y, kleinstes z ab 1000), weitester Abstand zur Mitte, Faktor = max_dist / weitester.
//    x' = (x - Mitte.x) · f, y' = (y - Mitte.y) · f, z' = (z - kleinstes z) · f + kleinstes z; Teilkugel x, y = 0.
// ABWEICHUNG: ohne Eckpunkte oder mit weitestem Abstand 0 bleibt der Teil unverändert (das Original teilt durch 0).
void fit_sky(ModelPart& part, float max_dist);

// Textur je Material wie fn_546480: erster Texturverweis (map_path(map.map, texture)), Material ohne Verweis
// kNoTexture. Angefragt wird nur, was eine Fläche eines Kartenobjekts nutzt, jede Datei einmal, in der Reihenfolge
// Modelle, Teile, Flächen. Ergebnis hat so viele Einträge wie map.materials.
std::vector<render::TextureId> object_material_textures(const MapFile& map, const TextureLookup& textures,
                                                        uint32_t* lookups = nullptr);

// Textur einer Fläche: Material -1 (fn_546480 setzt dann 0) oder außerhalb: kNoTexture.
render::TextureId face_texture(const ModelFace& face, std::span<const render::TextureId> material_textures);

// Zählung je gezeichneter Instanz.
struct InstanceDraw {
    uint32_t level = 0;       // Detailstufe (Teil)
    uint32_t polygons = 0;    // an den Sink gegeben
    uint32_t back_faces = 0;  // vom Rückseitentest verworfen
    uint32_t near_blend = 0;  // im Original NearBlend, hier als World gezeichnet (ABWEICHUNG, siehe .cpp)
};

// Modell und eine Instanz davon.
struct ModelInstance {
    const Model& model;
    const Instance& inst;
};

// Werte für draw_instance. class_flags: Klassenwert des Modells; plane_mask: noch offene Ebenen von view.frustum.
struct InstanceDrawParams {
    uint32_t class_flags = 0;
    uint32_t plane_mask = 0;
    std::span<const render::TextureId> material_textures;
    std::span<const render::Lamp> lamps;
};

// Eine Instanz wie bsp_leaf_process_54bc90 ohne Lichter: Detailstufe, Knotenbaum des Teils gegen view.frustum ab
// plane_mask, Rückseiten, Ecken im Sichtraum (view.world_to_view · inst.to_world · Eckpunkt), Farben der Instanz,
// Textur der Fläche, Clip-Maske = noch offene Ebenen.
InstanceDraw draw_instance(render::SceneSink& sink, const CameraView& view, ModelInstance object,
                           const InstanceDrawParams& params);

// Himmel wie object_draw_batches_54b020 (Teil 0, schon eingepasst). Rückgabe: Zahl der Polygone.
uint32_t draw_sky(render::SceneSink& sink, const CameraView& view, ModelInstance sky,
                  std::span<const render::TextureId> material_textures);

// Hilfsansicht für Werkzeuge und Tests nach der Konvention aus world/camera.h (Sichtraum Blick -z, x rechts, y oben,
// Bildschirm y unten, waagerecht kMissionHfov, senkrecht vertical_fov, Tiefenebene 6, Ebenen nah, fern, links,
// rechts, unten, oben). Im Spiel baut world::make_camera_view (w5-kamera) die Ansicht aus der Kamerapose.
CameraView look_at_view(vec3 eye, vec3 target, int width, int height);

}  // namespace restta::world
