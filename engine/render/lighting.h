// Vertexlicht und Rückseitentest für Modelle (Lichtteil von SPPD_RenderNode).
//
// Belege (docs/engine/renderer.md 3.8, Nachbau src/d3d/game/d3d_08.cpp light_colour_for_normal_1000bd90 mit
// x87_ambient_minus und x87_light_add, d3d_0b.cpp render_node_1000ccf0 und render_tri_batch_1000bec0,
// d3d_10.cpp vec3_transform_transposed_scaled_10015db0):
// - Kanäle als float in der Skala 0..255: das Original vergleicht nur mit 255.0 (0x100231b8) und wandelt dann über
//   0x10015a60 (Kanal 0..255 nach Byte); mit 255 multipliziert wird nirgends.
// - Grundfarbe RGBA (0x10039fd0). Gegenrichtung c (0x10039fa8) mit Stärke g (0x100ba008): ist c · n < 0 (oder NaN),
//   wird rgb -= (c · n) · g, also heller, weil c · n negativ ist. Herkunft: c aus dem Ansichtsursprung 0x10039fc0,
//   g aus Kamera +0x148 (Bedeutung vermutet: Licht von hinten bzw. Gegenlicht).
// - Je Licht mit L · n > 0 (NaN nicht): rgb += (L · n) · Stärke · Farbe.
// - RGB über 255 wird 255. Alpha kommt unverändert aus der Grundfarbe.
// - Richtungen in den Modellraum: 0x10015db0 rechnet -(R^T · v) (Faktor 0x1002881c = -1.0) mit R = oberer 3x3-Teil
//   der Modell-zu-Sicht-Matrix; so entstehen Augpunkt (aus der Translation) und Lichtrichtungen (+0x34 nach +0x40).
#pragma once

#include "core/math.h"
#include "render/types.h"

#include <optional>
#include <span>

namespace restta::render {

// Licht wie die Lichtstruktur des Originals (Exe-Seite offen, renderer.md 7.9).
struct Light {
    // +0x34: Richtung im Sichtraum, in die das Licht fällt (vermutet aus dem Vorzeichen: im Modellraum wird
    // -(R^T · direction) mit der Normale verglichen, beleuchtet sind also Flächen, die gegen direction zeigen).
    vec3 direction;
    float intensity = 1.0f;  // +0x5c
    vec3 colour;             // +0xa0..+0xa8, Skala 0..255 wie die Grundfarbe (vermutet)
};

// Licht im Modellraum eines Knotens (+0x40): Richtung zum Licht hin.
struct ModelLight {
    vec3 to_light;
    float intensity = 1.0f;
    vec3 colour;
};

// Search light of a soldier (game/lamps.h, docs/engine/lampen.md). World coordinates.
struct Lamp {
    vec3 position;   // unit position plus 2 m (lights_place_409500, 0x55c358)
    vec2 direction;  // facing, length 1
};

inline constexpr int kMaxLamps = 16;        // 3 squad leaders and up to 12 scout suits are drawn on the ground
inline constexpr float kLampRange = 25.0f;  // length of the patch and radius of the light (sprite_effects_init)
inline constexpr float kLampHalfWidth = 5.0f;
inline constexpr float kLampConeCos = 0.81915204f;          // cos 35° (lights_setup_408ea0, 0x3f1c61aa)
inline constexpr vec3 kLampColour{255.0f, 240.0f, 217.0f};  // 0xfffff0d9

// Strength of the cone light on a model with this bounding sphere (object_draw_prepare_540eb0): falls with the
// distance beyond the radius and with the angle to the axis. Empty outside.
std::optional<float> lamp_intensity(const Lamp& lamp, vec3 centre, float radius);

// Colour of a map object vertex at world point p plus the lamps that reach it, clamped to 255, alpha kept
// (vertex_light_color_54ba30, cone lights).
Argb lamp_vertex_colour(Argb colour, std::span<const Lamp> lamps, vec3 p);

// -(R^T · v) mit R = oberer 3x3-Teil von model_view (vec3_transform_transposed_scaled_10015db0, Faktor -1.0).
// Komponente i = -((v.x · m[4i] + v.y · m[4i+1]) + v.z · m[4i+2]).
vec3 view_to_model_negated(const mat4& model_view, vec3 v);
// Augpunkt im Modellraum: view_to_model_negated der Translation m[12..14] (= Kehrmatrix · Ursprung bei
// orthonormalem R).
vec3 eye_in_model(const mat4& model_view);
// Licht in den Modellraum (+0x34 nach +0x40).
ModelLight light_to_model(const mat4& model_view, const Light& light);

// Beleuchtung eines Knotens, schon im Modellraum.
struct NodeLighting {
    vec4 ambient;         // Grundfarbe R, G, B, A, Skala 0..255 (0x10039fd0)
    vec3 back_direction;  // Gegenrichtung (0x10039fa8)
    vec3 back_colour;     // ihre Stärke je Kanal (0x100ba008)
    std::span<const ModelLight> lights;
};

// Farbe eines Vertex mit Normale normal (light_colour_for_normal_1000bd90).
// ABWEICHUNG: Kanäle unter 0 werden 0 und Alpha über 255 wird 255 (das Original klemmt nur RGB nach oben; sonst
// liefe der Wert in 0x10015a60 um).
Argb vertex_colour(const NodeLighting& lighting, vec3 normal);

// Rückseitentest (render_tri_batch_1000bec0): sichtbar, wenn beidseitig (Bit 0 in Dreieck +0x10) oder
// ((e.z · n.z + e.y · n.y) + e.x · n.x) > 0 mit e = Auge - Eckpunkt 0; 0 und NaN gelten als Rückseite.
bool face_visible(vec3 face_normal, vec3 vertex0, vec3 eye_model, bool two_sided);

}  // namespace restta::render
