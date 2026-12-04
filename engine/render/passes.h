// Die 13 Zeichendurchgänge als Tabelle (docs/engine/renderer.md 3.5). Ohne OpenGL.
//
// Quelle: display_create_10003110 legt je Durchgang über feature_create_10009870 einen Feature-Typ an (Schlüssel,
// Flags, Feld im Gerät, je 0x400 Fächer) und hängt ihn per list_insert_sorted_10015f20 in die nach Schlüssel
// aufsteigend sortierte Liste +0x118 des Geräts. In dieser Reihenfolge laufen alle Flushes
// (features_flush_opaque_10009eb0, features_flush_sorted_10009f70).
//
// Die Typen Pass und BlendMode stehen in render/types.h (gemeinsam, eingefroren); Pass-Wert = Index für
// SPPD_EnableLayer und SPPD_RenderFVFPolygonLayer = (Feld - 0x13c) / 4.
#pragma once

#include "render/types.h"

#include <cstdint>
#include <optional>
#include <span>

namespace restta::render {

// Bits der Durchgangsflags (belegt: feature_create_10009870, feature_set_render_state_100093a0).
inline constexpr uint32_t kPassFlagBlendMask = 0xff;          // Byte 0: Mischart
inline constexpr uint32_t kPassFlagReleaseDraws = 0x1000000;  // Rückruf 0x10009360 beim Batchwechsel: volle Batches sofort zeichnen
inline constexpr uint32_t kPassFlagCullCw = 0x2000000;        // CULLMODE = D3DCULL_CW, sonst D3DCULL_NONE
inline constexpr uint32_t kPassFlagSorted = 0x4000000;        // sortiert in 0x400 Fächern

// Blendfaktoren in Byte 1 und 2 der Flags bei Mischart 6 (D3DBLEND-Werte aus d3dtypes.h).
inline constexpr uint8_t kD3dBlendSrcAlpha = 5;
inline constexpr uint8_t kD3dBlendInvSrcAlpha = 6;

struct PassDesc {
    Pass pass;
    uint16_t key;          // Schlüssel: Reihenfolge beim Abschicken, aufsteigend
    uint32_t flags;        // Rohwert wie im Original
    BlendMode blend;       // flags & 0xff
    bool cull;             // flags & 0x2000000: Rückseiten weg (im Uhrzeigersinn auf dem Bildschirm)
    bool sorted;           // flags & 0x4000000
    bool release_draws;    // flags & 0x1000000
    uint16_t device_field; // Feld im Gerät (+0x13c + 4 * Index), Beleg in display_create_10003110
};

// Beschreibung eines Durchgangs.
const PassDesc& pass_desc(Pass p);
// Alle 13 Beschreibungen nach Index (Pass-Wert).
std::span<const PassDesc, kPassCount> pass_table();
// Alle 13 Durchgänge in Abschickreihenfolge (Schlüssel aufsteigend):
// 0, 1, 2, 3, 4, 5, 6, 7, 9 (World), 11, 8 (Additive), 12 (AlphaSorted), 10 (Hud).
std::span<const Pass, kPassCount> submit_order();
// Index 0..12 wie SPPD_EnableLayer / SPPD_RenderFVFPolygonLayer; sonst leer.
std::optional<Pass> pass_from_index(int index);

// Byte 1 und 2 der Flags (Quell- und Zielfaktor als D3DBLEND-Wert); nur bei Mischart 6 belegt, sonst 0.
constexpr uint8_t pass_src_blend(const PassDesc& d) { return uint8_t(d.flags >> 8); }
constexpr uint8_t pass_dst_blend(const PassDesc& d) { return uint8_t(d.flags >> 16); }

}  // namespace restta::render
