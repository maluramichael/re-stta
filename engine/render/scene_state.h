// Ansichtszustand der CPU-Pipeline: die 0x18 Felder von SPPD_SetRenderState mit Namen, die Tiefenebenen der
// Bildschirmansichten und die daraus abgeleiteten Terme für Projektion, Tiefe, Nebel und Clipping.
//
// Belege (docs/engine/renderer.md 3.3, Nachbau set_render_state_10003810 in src/d3d/game/d3d_00.cpp):
// Die Exe übergibt einen Block aus 0x18 Dwords, der Treiber hält einen Systemzustand aus 0x200 Dwords (0x100baa80),
// dessen erste 0x18 Dwords gleich aufgeteilt sind. Feld 0 ist eine Maske: welche Felder übernommen werden und
// welche Schalter im Systemzustand gelten.
#pragma once

#include "core/math.h"
#include "render/blend_state.h"  // kDefaultFogColour (eine Definition für beide Header)
#include "render/clip.h"
#include "render/types.h"

#include <array>
#include <cstdint>
#include <span>

namespace restta::render {

// ---------------------------------------------------------------- Bits in Feld 0

inline constexpr uint32_t kViewNear = 0x01;             // Feld 1
inline constexpr uint32_t kViewFar = 0x02;              // Feld 2
inline constexpr uint32_t kViewDepthMin = 0x04;         // Feld 3
inline constexpr uint32_t kViewDepthMax = 0x08;         // Feld 4
inline constexpr uint32_t kViewScaleX = 0x10;           // Feld 5
inline constexpr uint32_t kViewScaleY = 0x20;           // Feld 6
inline constexpr uint32_t kViewCenterX = 0x40;          // Feld 7
inline constexpr uint32_t kViewCenterY = 0x80;          // Feld 8
inline constexpr uint32_t kViewMatrices = 0x100;        // Felder 9, 10
inline constexpr uint32_t kViewClipPlanes = 0x200;      // Felder 11 bis 13
inline constexpr uint32_t kViewUnknown19 = 0x400;       // Feld 19
inline constexpr uint32_t kViewColourRgb = 0x800;       // RGB von Feld 20
inline constexpr uint32_t kViewColourAlpha = 0x1000;    // Alpha von Feld 20
inline constexpr uint32_t kViewTerrainDetail = 0x2000;  // Feld 21; im Systemzustand: Detailstufe ist gesetzt
// RGB-Wahl (schließen sich aus): 0x4000 RGB aus Feld 20, 0x10000 Weiß. 0x4000 in der Maske unterdrückt außerdem
// das Setzen der Nebelfarbe (Feld 22).
inline constexpr uint32_t kViewRgbFromColour = 0x4000;
inline constexpr uint32_t kViewRgbWhite = 0x10000;
// Alpha-Wahl (schließen sich aus). Im Nachbau setzt 0x8000 das abgeleitete Alpha fest auf 0xff000000 (der Wert aus
// Feld 20 wird sofort überschrieben), 0x20000 setzt es gar nicht. renderer.md 3.3 nennt "Alpha aus Feld 20 bzw.
// 0xff"; der Code zeigt das so nicht (Befund).
inline constexpr uint32_t kViewAlphaFixed = 0x8000;
inline constexpr uint32_t kViewAlphaUnset = 0x20000;
inline constexpr uint32_t kViewWireframe = 0x40000;       // Drahtgitter ohne Textur (Debug), schließt 0x80000 aus
inline constexpr uint32_t kViewUnknown80000 = 0x80000;    // Gegenstück zu 0x40000, Bedeutung offen
inline constexpr uint32_t kViewDetailZero = 0x100000;     // Feld 21 = 0
inline constexpr uint32_t kViewDetailOne = 0x200000;      // Feld 21 = 1.0
inline constexpr uint32_t kViewDetailDefault = 0x400000;  // Feld 21 = 0.72 beim ersten Mal, dann Feld 21 aus Block

// Vorgabe der Terrain-Detailstufe (0x3f3851ec).
inline constexpr float kDefaultTerrainDetail = 0.72f;
// Nebelfarbe des Grundzustands (set_default_render_states_100058d0): kDefaultFogColour aus render/blend_state.h.

// Clip-Ebene wie im Block: Normale (Feld 12) und Punkt (Feld 13), im Sichtraum.
struct ClipPlaneDef {
    vec3 normal;
    vec3 point;
};

// Gehaltener Ansichtszustand (Systemzustand 0x100baa80, erste 0x18 Dwords), Feldindex und Byte-Versatz im Kommentar.
struct ViewParams {
    uint32_t flags = 0;             // [0]  +0x00 Schalter (Bits oben), im Original sammelt es auch Maske & 0x7fff
    float near_z = 1.0f;            // [1]  +0x04 nahe Ebene
    float far_z = 2.0f;             // [2]  +0x08 ferne Ebene
    float depth_min = 0.0f;         // [3]  +0x0c Tiefe vorn (Ausschnitt des Z-Puffers)
    float depth_max = 1.0f;         // [4]  +0x10 Tiefe hinten
    float scale_x = 1.0f;           // [5]  +0x14 Maßstab x
    float scale_y = 1.0f;           // [6]  +0x18 Maßstab y
    float center_x = 0.0f;          // [7]  +0x1c Mitte x (Bildschirmpixel)
    float center_y = 0.0f;          // [8]  +0x20 Mitte y
    mat4 model;                     // [9]  +0x24 Modellmatrix (im Original Zeiger, Kopie in rs[475])
    mat4 view;                      // [10] +0x28 Kameramatrix (Zeiger, Kopie in rs[491])
    uint32_t clip_plane_count = 0;  // [11] +0x2c Anzahl Clip-Ebenen, höchstens 32
    std::array<ClipPlaneDef, kMaxClipPlanes> clip_planes{};  // [12] +0x30 Normalen, [13] +0x34 Punkte
    uint32_t unknown_14 = 0;                                 // [14] +0x38 übernommen bei Maske & 0x303, Bedeutung offen
    uint32_t unknown_15 = 0;                                 // [15] +0x3c immer übernommen, Bedeutung offen
    uint32_t unknown_16 = 0;                                 // [16] +0x40 immer übernommen, Bedeutung offen
    uint32_t unknown_17 = 0;                                 // [17] +0x44 immer übernommen, Bedeutung offen
    uint32_t unknown_18 = 0;                                 // [18] +0x48 immer übernommen, Bedeutung offen
    uint32_t unknown_19 = 0;                                 // [19] +0x4c bei 0x400, Bedeutung offen
    Argb colour = 0xffffffff;                                // [20] +0x50 Farbe, RGB bei 0x800, Alpha bei 0x1000
    float terrain_detail = kDefaultTerrainDetail;  // [21] +0x54 Terrain-Detailstufe (terrain_lod_set STTA 0x403070)
    Argb fog_colour = kDefaultFogColour;           // [22] +0x58 Nebelfarbe (im Original sofort FOGCOLOR am Gerät)
    // [23] +0x5c: im Systemzustand Zeiger auf das Ansichtsobjekt des Aufrufs. Nicht übernommen: im Neubau kennt der
    // Renderer seine Ansicht selbst.

    // Abgeleitet, von apply_update gepflegt (rs[507], rs[508]); Nutzer im Treiber nicht gefunden.
    Argb derived_rgb = 0;    // 0x4000: colour & 0xffffff, 0x10000: 0xffffff
    Argb derived_alpha = 0;  // 0x8000: 0xff000000

    bool wireframe() const { return (flags & kViewWireframe) != 0; }
};

// Block der Exe für SPPD_SetRenderState (0x18 Dwords): welche Felder gelten, sagt mask.
// Achtung: Nebelfarbe (ohne 0x4000) und unknown_15..18 (immer) werden unabhängig von den übrigen Bits übernommen.
// Wer nur einzelne Felder ändern will, holt den Block erst mit view_block() und ändert dann (so terrain_lod_set
// STTA 0x403070: SPPD_GetRenderState, Feld 21, Maske 0x402000, SPPD_SetRenderState).
struct ViewUpdate {
    uint32_t mask = 0;                    // [0]
    float near_z = 0, far_z = 0;          // [1], [2]
    float depth_min = 0, depth_max = 0;   // [3], [4]
    float scale_x = 0, scale_y = 0;       // [5], [6]
    float center_x = 0, center_y = 0;     // [7], [8]
    const mat4* model = nullptr;          // [9]  beide 0: Einheitsmatrizen
    const mat4* view = nullptr;           // [10]
    uint32_t clip_plane_count = 0;        // [11]
    const vec3* plane_normals = nullptr;  // [12] 0: Normalen bleiben
    const vec3* plane_points = nullptr;   // [13] 0: Punkte bleiben
    uint32_t unknown_14 = 0, unknown_15 = 0, unknown_16 = 0, unknown_17 = 0, unknown_18 = 0, unknown_19 = 0;
    Argb colour = 0;           // [20]
    float terrain_detail = 0;  // [21]
    Argb fog_colour = 0;       // [22]
};

// SPPD_SetRenderState (0x10003810) ohne Gerät: übernimmt die Felder nach der Maske, führt die Schalter in flags
// nach und pflegt die abgeleiteten Farben. Reihenfolge und Sonderfälle wie im Original (Detailstufe: siehe .cpp).
// ABWEICHUNG: mehr als 32 Ebenen werden auf 32 gekürzt (das Original kopiert ohne Prüfung).
void apply_update(ViewParams& v, const ViewUpdate& u);

// SPPD_GetRenderState (0x10003d80, liest die 0x18 Dwords): Block aus dem gehaltenen Zustand, mask = flags.
// Matrixzeiger zeigen in v (gültig, solange v lebt); Ebenenzeiger bleiben 0 (Ebenen bleiben beim Übernehmen).
ViewUpdate view_block(const ViewParams& v);

// ---------------------------------------------------------------- Tiefenebenen der Bildschirmansichten

// Eintrag der Tabelle 0x560990 (10 Einträge zu 20 Byte, Zugriff table_560990_entry STTA 0x403600).
struct DepthLayer {
    float near_z, far_z, depth_min, depth_max;
    int32_t priority;  // 5. Wert, vermutet Sortierpriorität der Ansicht (text_47.cpp:502 liest ihn)
};
inline constexpr int kDepthLayerCount = 10;

std::span<const DepthLayer, kDepthLayerCount> depth_layers();
// ABWEICHUNG: Index außerhalb 0..9 wird geklemmt (das Original rechnet ohne Prüfung über die Tabelle hinaus).
const DepthLayer& depth_layer(int index);

// Block wie bei den Aufrufern mit Maske 0x35fff (z.B. msg_35fff_404040 STTA 0x404040, Eintrag 1): Felder 1 bis 4
// aus der Tabelle, Maßstab 1.0/1.0, Mitte aus der Ansicht (+0x14/+0x18), keine Ebenen, Einheitsmatrizen, Rest 0.
ViewUpdate depth_layer_update(int index, float center_x, float center_y);

// ---------------------------------------------------------------- abgeleitete Terme

// Terme der Projektion (rs[5..8], rs[1..2] und fog_terms_x87: rs[24..26]).
// depth = depth_offset - depth_scale · w mit w = -1/z (Sichtraum) bzw. 1/Entfernung.
struct ProjectionTerms {
    float scale_x = 1, scale_y = 1, center_x = 0, center_y = 0;
    float near_z = 1, far_z = 2;
    float range = 0;         // rs[24] = (zmax - zmin) · (far / (far - near))
    float depth_offset = 0;  // rs[25] = zmin + rs[24]
    float depth_scale = 0;   // rs[26] = near · rs[24]
};
// far == near ergibt Unendlich bzw. NaN wie im Original (keine Prüfung, kein Absturz).
ProjectionTerms derive_terms(const ViewParams& v);

// Alles, was set_render_state_10003810 aus dem Zustand ableitet.
struct ViewDerived {
    ProjectionTerms terms;
    uint32_t plane_count = 0;
    // Ebenen im Sichtraum für das Clipping (Normalen rs[123..], Abstände rs[443..] per dot3_012_x87).
    std::array<Plane, kMaxClipPlanes> planes{};
    // Ebenen mit der Modellmatrix umgerechnet (Normalen rs[27..], Punkte rs[315..], Abstände rs[411..] per
    // dot3_210_x87). Ein Leser der Abstände rs[411..] (0x100bb0ec) ist nicht gefunden. Die Terrain-Sichtprüfung
    // im Treiber (box_plane_side, d3d_10.cpp) nimmt die umgerechneten Normalen 0x100baaec zusammen mit den
    // Abständen im Sichtraum 0x100bb16c (planes[i].dist), nicht mit diesen.
    std::array<Plane, kMaxClipPlanes> planes_model{};
    vec3 camera_pos;  // rs[509..511] = Modellmatrix · (0, 0, 0)

    std::span<const Plane> clip_planes() const { return {planes.data(), plane_count}; }
};
ViewDerived derive_view(const ViewParams& v);

}  // namespace restta::render
