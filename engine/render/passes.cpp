// Durchgangstabelle (docs/engine/renderer.md 3.5).
#include "render/passes.h"

#include <array>

namespace restta::render {

namespace {

constexpr PassDesc make(Pass p, uint16_t key, uint32_t flags) {
    return PassDesc{p,
                    key,
                    flags,
                    static_cast<BlendMode>(flags & kPassFlagBlendMask),
                    (flags & kPassFlagCullCw) != 0,
                    (flags & kPassFlagSorted) != 0,
                    (flags & kPassFlagReleaseDraws) != 0,
                    static_cast<uint16_t>(0x13c + 4 * static_cast<int>(p))};
}

// Schlüssel und Flags aus display_create_10003110 (Aufrufe von feature_create_10009870 mit 0x400 Fächern),
// hier nach Index geordnet. Das Original legt sie schon in Schlüsselreihenfolge an (die letzten fünf in die Felder
// +0x160, +0x168, +0x15c, +0x16c, +0x164); die Abschickreihenfolge ergibt sich aber aus list_insert_sorted_10015f20.
constexpr std::array<PassDesc, kPassCount> kTable{{
    make(Pass::TerrainFirst, 5, 0x3000001),    // +0x13c, Terrain erster Stapel (terrain_fill_patch_dual_1000dc80)
    make(Pass::Layer1, 10, 0x2000002),         // +0x140
    make(Pass::TerrainSecond, 15, 0x2000000),  // +0x144, Terrain zweiter Stapel
    make(Pass::Layer3, 20, 0x2000007),         // +0x148
    make(Pass::Layer4, 25, 0x2000003),         // +0x14c
    make(Pass::Layer5, 50, 0x1000001),         // +0x150, eingeschaltet: Mischart 0 multipliziert
    make(Pass::Layer6, 100, 0x2),              // +0x154
    make(Pass::Layer7, 200, 0x0),              // +0x158
    make(Pass::Additive, 600, 0x3),            // +0x15c, SPPD_RenderFVFPolygonAdditive
    make(Pass::World, 400, 0x60506),           // +0x160, SPPD_RenderFVFPolygon, Modell-Dreiecke
    make(Pass::Hud, 800, 0x8),                 // +0x164, SPPD_RenderFVFPolygonPhysical
    make(Pass::Layer11, 500, 0x7),             // +0x168
    make(Pass::AlphaSorted, 700, 0x4060506),   // +0x16c, SPPD_RenderFVFPolygonAlpha/NearBlend, sortiert
}};

constexpr std::array<Pass, kPassCount> make_order() {
    std::array<Pass, kPassCount> order{};
    for (int i = 0; i < kPassCount; ++i) order[static_cast<size_t>(i)] = static_cast<Pass>(i);
    // Einfügesortierung nach Schlüssel (constexpr, 13 Einträge).
    for (size_t i = 1; i < order.size(); ++i) {
        for (size_t j = i; j > 0 && kTable[static_cast<size_t>(order[j - 1])].key >
                                        kTable[static_cast<size_t>(order[j])].key;
             --j) {
            const Pass t = order[j];
            order[j] = order[j - 1];
            order[j - 1] = t;
        }
    }
    return order;
}

constexpr std::array<Pass, kPassCount> kOrder = make_order();

static_assert(kTable[0].blend == BlendMode::Opaque1 && kTable[0].cull && kTable[0].release_draws);
static_assert(kTable[12].sorted && kTable[12].blend == BlendMode::Alpha6);
static_assert(kOrder[0] == Pass::TerrainFirst && kOrder[kPassCount - 1] == Pass::Hud);

}  // namespace

const PassDesc& pass_desc(Pass p) { return kTable[static_cast<size_t>(p)]; }

std::span<const PassDesc, kPassCount> pass_table() { return kTable; }

std::span<const Pass, kPassCount> submit_order() { return kOrder; }

std::optional<Pass> pass_from_index(int index) {
    if (index < 0 || index >= kPassCount) return std::nullopt;
    return static_cast<Pass>(index);
}

}  // namespace restta::render
