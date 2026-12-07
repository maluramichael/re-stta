// Anbindung an den Renderer-Treiber (D3D.dll, SPPD-Schnittstelle). Beleg: ghidra/dump.py 0x4013e0 0x401500
// 0x402450 0x402460 0x4010f0 0x5351e0, Beschreibung in docs/renderer.md.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
void*& g_display = re::global<void*>(0x5b18a4);                   // Anzeige-Objekt aus display_create 0x5351e0
FARPROC& g_terrain_render = re::global<FARPROC>(0x5b1890);        // SPPD_TERRAIN_RenderTerrainData
FARPROC& g_terrain_render_setup = re::global<FARPROC>(0x5b1894);  // SPPD_TERRAIN_RenderTerrainDataSetup
int& g_cd_check_skip = re::global<int>(0x5b1770);
int& g_cd_texture = re::global<int>(0x5b1780);
char (&g_cd_root)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5b1788);

auto* const install_option_read = re::orig<int __cdecl(const char*)>(0x401030);
auto* const sub_5318b0 = re::orig<int __cdecl(void* guid, int)>(0x5318b0);  // gespeicherte Treiber-GUID lesen?
// Treiber suchen: alle *.dll im Arbeitsordner, nur "d3d.dll", mit SPPD_DriverInfo/SPPD_GUID/SPPD_Configure
auto* const driver_enumerate = re::orig<int __cdecl(int, int, void* guid_out)>(0x401500);
auto* const driver_load = re::orig<int __cdecl(void* guid, HMODULE* out)>(0x531a30);

struct SppdTable;  // Funktionstabelle, Layout in docs/renderer.md
}  // namespace

// FUNCTION: STTA 0x402450
void* __cdecl display_get() {
    return g_display;
}
RE_HOOK(0x402450, display_get, "a1 a4 18 5b 00 c3");

// Funktionstabelle des Treibers: display+0x74 ist der Treiber, dessen +0x8 die Tabelle der SPPD-Funktionen.
// FUNCTION: STTA 0x402460
uint8_t* __cdecl renderer_table() {
    auto* driver = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(g_display) + 0x74);
    return *reinterpret_cast<uint8_t**>(driver + 0x8);
}
RE_HOOK(0x402460, renderer_table, "a1 a4 18 5b 00 8b 48 74 8b 41 08 c3");

// Install-Option CDTexture: Texturen von CD, Pfad über SPPD_SetL4Path (Tabelle +0xa0) an den Treiber.
// FUNCTION: STTA 0x4010f0
void __cdecl install_option_cdtexture(void* display) {
    if (install_option_read("CDTexture") && !g_cd_check_skip) {
        g_cd_texture = 1;
    } else if (!g_cd_texture) {
        return;
    }
    char path[260];
    _makepath_s(path, g_cd_root, "\\", nullptr, nullptr);
    auto* driver = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(display) + 0x74);
    auto* table = *reinterpret_cast<uint8_t**>(driver + 0x8);
    (*reinterpret_cast<void(__cdecl**)(void*, const char*)>(table + 0xa0))(display, path);
}
RE_HOOK(0x4010f0, install_option_cdtexture, "81 ec 04 01 00 00 68 64 00 56 00");

// Treiber finden und laden, die beiden Terrain-Funktionen holen. Gibt das Modul zurück (nullptr bei Fehler,
// jeweils mit MessageBox wie im Original).
// FUNCTION: STTA 0x4013e0
HMODULE __cdecl driver_open() {
    uint8_t guid[16];
    HMODULE module = nullptr;
    if (sub_5318b0(guid, 0) != 1) return nullptr;
    if (driver_enumerate(0, 0, guid) != 1) {
        MessageBoxA(nullptr, "Unable to find the Blue Tongue D3D driver!", "D3D Driver not found", MB_ICONWARNING);
        return nullptr;
    }
    if (driver_load(guid, &module) != 1) {
        MessageBoxA(nullptr, "There was an error loading driver file! Please check file permissions.",
                    "Driver File Load Error", MB_ICONWARNING);
        return nullptr;
    }
    const char* no_terrain = "This driver does not support terrains rendering! Please re-install this package.";
    g_terrain_render = GetProcAddress(module, "SPPD_TERRAIN_RenderTerrainData");
    if (!g_terrain_render) {
        MessageBoxA(nullptr, no_terrain, "Fatal Setup Error", MB_ICONWARNING);
        return nullptr;
    }
    g_terrain_render_setup = GetProcAddress(module, "SPPD_TERRAIN_RenderTerrainDataSetup");
    if (!g_terrain_render_setup) {
        MessageBoxA(nullptr, no_terrain, "Fatal Setup Error", MB_ICONWARNING);
        return nullptr;
    }
    return module;
}
RE_HOOK(0x4013e0, driver_open, "83 ec 14 8d 44 24 04 56");
