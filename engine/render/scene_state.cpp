// Ansichtszustand (Belege in scene_state.h).
#include "render/scene_state.h"

namespace restta::render {

namespace {

// Tabelle 0x560990 der Exe (Nvidia-Stand), Werte als float gelesen; die Literale ergeben genau die Bitmuster der
// Datei (z.B. 0.001f = 0x3a83126f, 0.9999f = 0x3f7ff972, geprüft in tests/render/test_scene_state.cpp).
// clang-format off
constexpr DepthLayer kDepthLayers[kDepthLayerCount] = {
    {1.0f, 2.0f, 0.001f, 0.009f, 1100},   // 0: send_35fff_table560990_0_52c2a0
    {1.0f, 2.0f, 0.009f, 0.03f, 1000},    // 1: msg_35fff_404040
    {1.0f, 2.0f, 0.04f, 0.07f, 900},      // 2: text_47.cpp:1939, text_w23_2.cpp:694
    {1.0f, 2.0f, 0.08f, 0.14f, 300},      // 3: send_35fff_table560990_3_52ce00
    {1.0f, 2.0f, 0.08f, 0.16f, 300},      // 4: send_cmd_35fff_4cdac0
    {1.0f, 2.0f, 0.17f, 0.19f, 200},      // 5
    {1.0f, 500.0f, 0.2f, 0.9999f, 100},   // 6: vermutet 3D-Ansicht (Einsatz)
    {1.0f, 2.0f, 0.08f, 0.19f, 300},      // 7: send_35fff_table560990_7_51d490
    {1.0f, 525.0f, 0.2f, 0.7f, 200},      // 8: vermutet 3D-Ansicht (Vorschau)
    {1.0f, 2.0f, 0.75f, 0.9999f, 100},    // 9: send_35fff_table560990_9_5239f0
};
// clang-format on

// Maske der Tabellen-Aufrufer (msg_35fff_404040 u. a.).
constexpr uint32_t kDepthLayerMask = 0x35fff;

// Bits, die set_render_state_10003810 aus der Maske in den Systemzustand übernimmt: 0x7fff, alle bis 0x4000.
constexpr uint32_t kStickyMaskBits = (kViewRgbFromColour << 1) - 1;
static_assert(kStickyMaskBits == 0x7fffu, "Maske wie set_render_state_10003810");
constexpr uint32_t kDetailBits = kViewDetailZero | kViewDetailOne | kViewDetailDefault;

// Felder 1 bis 8 und die Nebelfarbe.
void apply_values(ViewParams& v, const ViewUpdate& u) {
    const uint32_t m = u.mask;
    // Im Original nur mit Ansichtsobjekt (obj != 0) und dann sofort am Gerät (SetRenderState FOGCOLOR).
    if (!(m & kViewRgbFromColour)) v.fog_colour = u.fog_colour;
    if (m & kViewNear) v.near_z = u.near_z;
    if (m & kViewFar) v.far_z = u.far_z;
    if (m & kViewDepthMin) v.depth_min = u.depth_min;
    if (m & kViewDepthMax) v.depth_max = u.depth_max;
    if (m & kViewScaleX) v.scale_x = u.scale_x;
    if (m & kViewScaleY) v.scale_y = u.scale_y;
    if (m & kViewCenterX) v.center_x = u.center_x;
    if (m & kViewCenterY) v.center_y = u.center_y;
}

// Felder 11 bis 13 (bei 0x200).
void apply_clip_planes(ViewParams& v, const ViewUpdate& u) {
    // ABWEICHUNG: höchstens 32 Ebenen (Platz im Systemzustand), das Original prüft nicht.
    const uint32_t count = u.clip_plane_count < kMaxClipPlanes ? u.clip_plane_count : kMaxClipPlanes;
    for (uint32_t i = 0; i < count; ++i) {
        if (u.plane_normals) v.clip_planes[i].normal = u.plane_normals[i];
        if (u.plane_points) v.clip_planes[i].point = u.plane_points[i];
    }
    v.clip_plane_count = count;
}

// Felder 9 und 10 (bei 0x100); ohne beide Matrizen die Einheitsmatrix.
void apply_matrices(ViewParams& v, const ViewUpdate& u) {
    if (u.model && u.view) {
        v.model = *u.model;
        v.view = *u.view;
    } else {
        v.model = mat4::identity();
        v.view = mat4::identity();
    }
}

// Detail-Art und Feld 21; f sind die Flags des Systemzustands bis hierher, Rückgabe die neuen.
uint32_t apply_detail(ViewParams& v, const ViewUpdate& u, uint32_t f) {
    const uint32_t m = u.mask;
    if (m & kViewDetailZero) {
        f = (f | kViewDetailZero) & ~(kViewDetailOne | kViewDetailDefault);
        v.terrain_detail = 0.0f;
    }
    if (m & kViewDetailOne) {
        f = (f | kViewDetailOne) & ~(kViewDetailZero | kViewDetailDefault);
        v.terrain_detail = 1.0f;
    }
    // ORIGINAL: Ohne 0x400000 in der Maske und mit schon gewählter Detail-Art gilt nur Feld 21 (bei 0x2000).
    // Sonst Art "Vorgabe": beim ersten Mal (0x2000 noch nicht im Zustand) 0.72, Feld 21 bei 0x2000; danach ist
    // 0x2000 | 0x400000 gesetzt. Folge: der erste SetRenderState überhaupt setzt die Detailstufe auf 0.72.
    if (!(m & kViewDetailDefault) && (f & kDetailBits)) {
        if (m & kViewTerrainDetail) v.terrain_detail = u.terrain_detail;
    } else {
        if (!(f & kViewTerrainDetail)) v.terrain_detail = kDefaultTerrainDetail;
        if (m & kViewTerrainDetail) v.terrain_detail = u.terrain_detail;
        f = (f | kViewTerrainDetail | kViewDetailDefault) & ~(kViewDetailOne | kViewDetailZero);
    }
    return f;
}

}  // namespace

void apply_update(ViewParams& v, const ViewUpdate& u) {
    const uint32_t m = u.mask;
    apply_values(v, u);
    if (m & kViewClipPlanes) apply_clip_planes(v, u);
    if (m & kViewMatrices) apply_matrices(v, u);
    if (m & kViewUnknown19) v.unknown_19 = u.unknown_19;
    if (m & kViewColourRgb) v.colour = (v.colour & 0xff000000u) | (u.colour & 0x00ffffffu);
    if (m & kViewColourAlpha) v.colour = (u.colour & 0xff000000u) | (v.colour & 0x00ffffffu);

    uint32_t f = v.flags;
    if (m & kViewRgbFromColour) f = (f & ~kViewRgbWhite) | kViewRgbFromColour;
    if (m & kViewRgbWhite) f = (f | kViewRgbWhite) & ~kViewRgbFromColour;
    if (m & kViewAlphaFixed) f = (f & ~kViewAlphaUnset) | kViewAlphaFixed;
    if (m & kViewAlphaUnset) f = (f | kViewAlphaUnset) & ~kViewAlphaFixed;
    f = apply_detail(v, u, f);
    f |= m & kStickyMaskBits;
    v.unknown_15 = u.unknown_15;
    v.unknown_16 = u.unknown_16;
    v.unknown_17 = u.unknown_17;
    v.unknown_18 = u.unknown_18;
    if (m & (kViewNear | kViewFar | kViewMatrices | kViewClipPlanes)) v.unknown_14 = u.unknown_14;
    if (f & kViewRgbFromColour) v.derived_rgb = v.colour & 0x00ffffffu;
    if (f & kViewRgbWhite) v.derived_rgb = 0x00ffffffu;
    // ORIGINAL: 0x8000 schreibt colour & 0xff000000 und gleich danach 0xff000000; 0x20000 schreibt nichts.
    if (f & kViewAlphaFixed) v.derived_alpha = 0xff000000u;
    if (m & kViewWireframe) f = (f | kViewWireframe) & ~kViewUnknown80000;
    if (m & kViewUnknown80000) f = (f | kViewUnknown80000) & ~kViewWireframe;
    v.flags = f;
}

ViewUpdate view_block(const ViewParams& v) {
    ViewUpdate u;
    u.mask = v.flags;
    u.near_z = v.near_z;
    u.far_z = v.far_z;
    u.depth_min = v.depth_min;
    u.depth_max = v.depth_max;
    u.scale_x = v.scale_x;
    u.scale_y = v.scale_y;
    u.center_x = v.center_x;
    u.center_y = v.center_y;
    u.model = &v.model;
    u.view = &v.view;
    u.clip_plane_count = v.clip_plane_count;
    u.unknown_14 = v.unknown_14;
    u.unknown_15 = v.unknown_15;
    u.unknown_16 = v.unknown_16;
    u.unknown_17 = v.unknown_17;
    u.unknown_18 = v.unknown_18;
    u.unknown_19 = v.unknown_19;
    u.colour = v.colour;
    u.terrain_detail = v.terrain_detail;
    u.fog_colour = v.fog_colour;
    return u;
}

std::span<const DepthLayer, kDepthLayerCount> depth_layers() {
    return std::span<const DepthLayer, kDepthLayerCount>(kDepthLayers);
}

const DepthLayer& depth_layer(int index) {
    const int i = index < 0 ? 0 : (index >= kDepthLayerCount ? kDepthLayerCount - 1 : index);
    return kDepthLayers[i];
}

ViewUpdate depth_layer_update(int index, float center_x, float center_y) {
    const DepthLayer& d = depth_layer(index);
    ViewUpdate u;
    u.mask = kDepthLayerMask;
    u.near_z = d.near_z;
    u.far_z = d.far_z;
    u.depth_min = d.depth_min;
    u.depth_max = d.depth_max;
    u.scale_x = 1.0f;
    u.scale_y = 1.0f;
    u.center_x = center_x;
    u.center_y = center_y;
    return u;
}

ProjectionTerms derive_terms(const ViewParams& v) {
    ProjectionTerms t;
    t.scale_x = v.scale_x;
    t.scale_y = v.scale_y;
    t.center_x = v.center_x;
    t.center_y = v.center_y;
    t.near_z = v.near_z;
    t.far_z = v.far_z;
    // fog_terms_x87: (d - c) · (b / (b - a)) mit a = near, b = far, c = zmin, d = zmax.
    const float ratio = v.far_z / (v.far_z - v.near_z);
    t.range = (v.depth_max - v.depth_min) * ratio;
    t.depth_offset = v.depth_min + t.range;
    t.depth_scale = v.near_z * t.range;
    return t;
}

ViewDerived derive_view(const ViewParams& v) {
    ViewDerived d;
    d.terms = derive_terms(v);
    d.plane_count = v.clip_plane_count < kMaxClipPlanes ? v.clip_plane_count : kMaxClipPlanes;
    d.camera_pos = transform_point(v.model, vec3{0.0f, 0.0f, 0.0f});
    for (uint32_t i = 0; i < d.plane_count; ++i) {
        const ClipPlaneDef& p = v.clip_planes[i];
        d.planes[i] = plane_through(p.normal, p.point);
        // vec3_transform_bias_10015ca0 (Normale, Zusatzwert 0x100bc2f8 vermutet 0) und vec3_transform_affine_10015c30
        // (Punkt); Abstand per dot3_210_x87: (n2·p2 + n1·p1) + n0·p0.
        const vec3 n = transform_dir(v.model, p.normal);
        const vec3 q = transform_point(v.model, p.point);
        d.planes_model[i] = Plane{n, (n.z * q.z + n.y * q.y) + n.x * q.x};
    }
    return d;
}

}  // namespace restta::render
