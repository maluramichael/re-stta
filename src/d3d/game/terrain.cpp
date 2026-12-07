// Nachbauten der Terrain-Funktionen in D3D.dll, Beleg ghidra/dump.py --modul D3D <adresse>.
#include "../hook.h"

namespace {
uint32_t& g_terrain_ambient_colour() {
    return d3d::global<uint32_t>(0x1002847c);
}
}  // namespace

// Setzt die Umgebungsfarbe des Terrains und gibt die vorige zurück (einziger Aufrufer im Original:
// SPPD_InitTerrain 0x1000e850; Export Ordinal 61).
// FUNCTION: D3D 0x1000e8d0
uint32_t __cdecl terrain_set_ambient_colour_1000e8d0(uint32_t colour) {
    uint32_t old = g_terrain_ambient_colour();
    g_terrain_ambient_colour() = colour;
    return old;
}
D3D_HOOK(0x1000e8d0, terrain_set_ambient_colour_1000e8d0, "8b 4c 24 04 a1 7c 84 02 10");
