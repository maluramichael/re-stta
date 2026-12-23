// Modelle zeichnen: ein Abschnitt (Detailstufe) eines PDO-Modells in einer Pose als Polygone über render::SceneSink,
// mit Licht, Rückseitentest, Knotennebel und Ausblendung wie SPPD_RenderNode der D3D.dll. Kein OpenGL; die Polygone
// gehen in den CPU-Weg des Renderers (architektur.md 10).
//
// Belege (D3D.dll Nvidia-Stand, Basis 0x10000000, Nachbau src/d3d/game/d3d_0b.cpp; renderer.md 3.8 mit den Korrekturen
// aus architektur.md 16):
// - render_node_1000ccf0 (SPPD_RenderNode(anzeige, knoten, m, grundfarbe, ebenen, p6, lichter, anzahl)): m ist die
//   Matrix Knoten nach Sicht (TQS-Stapel der Exe, spw_instance_draw_recursive_541200 STTA 0x541200: top + 0x20).
//   Lichter und Augpunkt in den Knotenraum über vec3_transform_transposed_scaled_10015db0 (render/lighting.h), die
//   Gegenrichtung aus 0x10039fc0 nach 0x10039fa8, Stärke aus Kamera +0x148.
//   Entfernung d = -m[14] (Ursprung des Knotens entlang der Blickrichtung), r = Knoten +0x78 (Daten: größte halbe
//   Kantenlänge der Box um die Ecken des Knotens, ihre Mitte steht in +0x6c..+0x74; alle 4744 Knoten mit Ecken in den
//   322 Dateien; 0x5340e0 multipliziert beides nicht mit dem Maßstab).
//   Die "Ausblendung" ist eine Nahausblendung: der Knoten wird durchsichtig, wenn die Kamera näher als r + 6 m an
//   seinen Ursprung kommt, und verschwindet ab r + nah.
//   * Mit Wert 0x4 in den Flags +0x2c (assets::kNodeFlagNoFade): Nebel = render::node_fog(d), sonst nichts.
//   * Ohne ihn: d - r <= nah (auch NaN): der Knoten wird nicht gezeichnet. Nebel: d > fern: 0, sonst wie node_fog.
//     r - d >= -6.0 (0x10028420): Ausblendung, alle Dreiecke sortiert (SPPD_RenderNode...AlwaysAlpha 0x1000c930,
//     0x1000c970) mit Alpha ((r - d) + nah) · -0.2 (0x10028424) · (Grundfarbe.a · 1/255) · 255 (__ftol).
// - Ohne Ausblendung je Dreieck: Textur mit Alpha (Flag 0x10, P7) sortiert (render_tri_sorted_1000c0d0 bzw.
//   ..._clipped_sorted_1000c610), sonst Durchgang 9 (render_tri_batch_1000bec0 bzw. ..._clipped_batch_1000c410).
//   Rückseitentest render::face_visible mit der Flächennormale (+0x04) und Eckpunkt 0; Farbe aller drei Ecken
//   render::vertex_colour der Flächennormale (light_colour_for_normal_1000bd90), UV aus Eckpunkt +0x1c, +0x20.
// - Clip-Maske: mit Ebenen die Varianten ...Clipped (clip_mesh_face_10001b40), ohne ...NonClipped.
//
// Pose: je Knoten eine Matrix Knoten nach Modell (spaltenweise wie core/math.h). Ruhelage siehe rest_pose.
#pragma once

#include "assets/pdo.h"
#include "core/math.h"
#include "render/clip.h"
#include "render/lighting.h"
#include "render/projection.h"
#include "render/scene_state.h"
#include "render/types.h"

#include <bit>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace restta::render {

class SceneSink;

inline constexpr float kNodeFadeRange = std::bit_cast<float>(0xc0c00000u);  // -6.0, 0x10028420
inline constexpr float kNodeFadeScale = std::bit_cast<float>(0xbe4ccccdu);  // -0.2, 0x10028424

// ---------------------------------------------------------------- Ruhelage

// Drehung aus einem Quaternion (x, y, z, w) wie quat_to_matrix4_53cb90 (STTA 0x53cb90, Faktor 2.0 aus 0x5ad03c, 1.0
// aus 0x5ad040, ohne Normieren). Im Speicher legt das Original die Matrix so ab, dass sie spaltenweise gelesen die
// übliche Drehung R(q) mit v' = R · v ist (x87-Folge nachgerechnet); Translation 0.
mat4 quat_to_mat4(vec4 q);

// Ruhelage eines Knotens: Knoten +0x44 Verschiebung, +0x50 Quaternion (x, y, z, w); +0x60 (Daten meist 1.0) liest der
// TQS-Stapel nicht (tqs_stack_push_53d780 STTA 0x53d780 nimmt nur Position und Drehung).
vec3 node_rest_translation(const assets::PdoNode& node);
vec4 node_rest_rotation(const assets::PdoNode& node);
mat4 node_rest_local(const assets::PdoNode& node);  // translate(Verschiebung) · quat_to_mat4(Drehung)

// Pose der Ruhelage eines Abschnitts: Knoten nach Modell. Die Wurzel (Knoten 0) ist die Einheitsmatrix, weil das
// Original für sie die Lage des Objekts nimmt (0x541200: Index 0 nimmt obj + 0x18, das ist hier Modell nach Welt);
// jeder andere Knoten ist Pose(Elter) · node_rest_local, wie tqs_stack_push_53d780 (Drehung = vorige · eigene,
// Position = vorige + Drehung(vorige) · eigene). Die Knoten liegen in Vorordnung (Daten: alle 322 Dateien), ein Elter
// mit größerem Index zählt wie die Wurzel.
std::vector<mat4> rest_pose(const assets::PdoLevel& level);
// Ruhelage eines Modells, wie die Exe sie beim Anlegen eines Objekts in die Knochen schreibt
// (spw_create_dynamic_object_data_53faa0 STTA 0x53faa0 kopiert Knoten +0x44..+0x63 je Abschnitt, jeder Abschnitt
// überschreibt die Knochen des vorigen).
// ORIGINAL: Es gilt die Ruhelage des letzten Abschnitts, auch wenn ein anderer gezeichnet wird; die Verschiebungen
// sind nicht mit dem Maßstab des Modells multipliziert (0x5340e0 skaliert nur Eckpunkte, Radius und Kopf +0x38;
// abgetastete Schlüssel dagegen schon, anim_track_sample_53f5d0). Leer ohne Abschnitte.
// Hinweis: Ein neues Objekt tastet beim Zeichnen Animation 0 zur Zeit 0 ab (0x5400b0 setzt Kanal 0 mit
// anim_track_sample_53f5d0), die Ruhelage sieht man also nur bei Knoten ohne Schlüssel oder mit Art-Bit 1.
std::vector<mat4> rest_pose(const assets::PdoModel& model);

// ---------------------------------------------------------------- Knoten

struct NodeDrawState {
    bool visible = true;        // false: nah an der Kamera, der Knoten wird nicht gezeichnet
    uint8_t fog = kNoFog;       // Specular-Alpha des ganzen Knotens (0x10039fb4)
    bool always_alpha = false;  // Ausblendung: alle Dreiecke sortiert mit fade_alpha
    uint8_t fade_alpha = 255;   // 0x10039fcc >> 24
};

// Zustand eines Knotens wie render_node_1000ccf0 (Kopf). distance = -m[14], fade_radius = Knoten +0x78, no_fade =
// Wert 0x4 in Knoten +0x2c, ambient_alpha = Grundfarbe.a (0..255).
// ABWEICHUNG: fade_alpha wird auf 0..255 geklemmt; das Original nimmt das untere Byte von __ftol (bei nah < 1 m kann
// der Wert über 255 gehen und umlaufen).
NodeDrawState node_draw_state(const ProjectionTerms& terms, float distance, float fade_radius, bool no_fade,
                              float ambient_alpha);

// ---------------------------------------------------------------- Zeichnen

// Licht im Sichtraum der Ansicht (wie die Lichter an SPPD_RenderNode).
struct MeshLighting {
    vec4 ambient{255.0f, 255.0f, 255.0f, 255.0f};  // Grundfarbe RGBA 0..255 (Objekt +0x128.., Vorgabe 255.0, 0x53faa0)
    vec3 back_direction;                           // Gegenrichtung im Sichtraum (0x10039fc0)
    vec3 back_colour;                              // ihre Stärke je Kanal (Kamera +0x148); 0 = kein Gegenlicht
    std::span<const Light> lights;
};

struct MeshDrawParams {
    // Modell nach Welt: nur Drehung und Verschiebung (der Maßstab steckt schon in den Eckpunkten, apply_scale);
    // render/lighting.h rechnet mit der transponierten Drehung.
    mat4 model_to_world;
    mat4 world_to_view;     // Welt nach Sicht (ViewParams::view der Ansicht)
    ProjectionTerms terms;  // derive_terms der Ansicht: nah, fern, Tiefe für den Knotennebel
    MeshLighting lighting;
    uint32_t clip_mask = kAllClipPlanes;  // an submit_polygon; 0 = ohne Clipping (Variante NonClipped)
    // Textur mit Alpha (P7)? Leer: das entscheidet der Renderer (PolyKind::World mit Alpha-Textur geht sortiert).
    std::function<bool(TextureId)> texture_alpha;
    // Below 1 the whole model is translucent and every triangle goes sorted (object flag 0x2000000, alpha +0x134).
    float opacity = 1.0f;
};

struct MeshDrawStats {
    uint32_t nodes = 0;         // Knoten mit Dreiecken
    uint32_t nodes_hidden = 0;  // nicht gezeichnet (nah an der Kamera)
    uint32_t nodes_faded = 0;   // mit Ausblendung (alle Dreiecke sortiert)
    uint32_t triangles = 0;     // geprüfte Dreiecke gezeichneter Knoten
    uint32_t back_faces = 0;    // vom Rückseitentest verworfen
    uint32_t submitted = 0;     // von submit_polygon angenommen
    uint32_t rejected = 0;      // von submit_polygon abgelehnt (z.B. ganz weggeschnitten)
};

// Zeichnet alle Knoten des Abschnitts in Index-Reihenfolge (Vorordnung wie 0x541200). pose[j] ist Knoten j nach
// Modell (fehlende Einträge: Einheitsmatrix). material_textures[i] ist die Textur zu Materialindex i
// (gfx::LoadedModel::material_textures), außerhalb kNoTexture.
// Polygonart: Ausblendung oder Alpha-Textur: PolyKind::Alpha, sonst PolyKind::World; mit Nebel 255 (kein Nebel) die
// Varianten ...NoFog.
// ABWEICHUNG: PolyVertex trägt keinen Nebelwert. Das Original gibt allen Ecken eines Knotens den Knotennebel; hier
// zeichnet ein Knoten mit Nebel 255 ohne Nebel (gleich), einer mit Nebel bekommt vom Renderer den Nebel je Ecke aus
// ihrer Tiefe (gleiche Formel, Tiefe der Ecke statt des Knotenursprungs).
// ORIGINAL: Ohne Clip-Ebenen (clip_mask 0) und ohne Ausblendung behält eine Ecke im Durchgang 9 die Farbe der ersten
// Fläche, die sie in diesem Knoten mit derselben Textur benutzt hat (Zwischenspeicher je Ecke 0x10039fd8 mit Stempel
// je Knoten 0x10039fb8 und Batch-Kennung, render_tri_batch_1000bec0); mit Clip-Ebenen und im sortierten Weg hat jede
// Fläche ihre eigene Farbe. Neue Batches, wenn einer voll ist, bildet die Engine nicht nach.
MeshDrawStats draw_mesh(SceneSink& sink, const assets::PdoLevel& level, std::span<const mat4> pose,
                        std::span<const TextureId> material_textures, const MeshDrawParams& params);

}  // namespace restta::render
