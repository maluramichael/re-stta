// Eigene D3D.dll (SPPD-Renderer-Treiber). Nachgebaute Exporte stehen hier und sind mit "// EXPORT: name"
// markiert; alle übrigen leitet src/d3d/d3d.def (erzeugt von tools/gen_d3d_def.py) an D3D_orig.dll weiter, die
// umbenannte Original-DLL. STTA_D3D_OFF=all oder eine Komma-Liste schickt auch nachgebaute Exporte ans Original.
// Beleg: ghidra/dump.py --modul D3D <adresse>, Beschreibung in docs/renderer.md.
#include <windows.h>

#include <cstdlib>
#include <cstring>

namespace {

HMODULE g_orig = nullptr;

bool off(const char* name) {
    char v[512] = {};
    size_t n = 0;
    getenv_s(&n, v, sizeof v, "STTA_D3D_OFF");
    if (!std::strcmp(v, "all")) return true;
    for (char* ctx = nullptr, *t = strtok_s(v, ",", &ctx); t; t = strtok_s(nullptr, ",", &ctx)) {
        if (!std::strcmp(t, name)) return true;
    }
    return false;
}

template <class F>
F* orig(const char* name) {
    if (!g_orig) g_orig = LoadLibraryA("D3D_orig.dll");
    return reinterpret_cast<F*>(GetProcAddress(g_orig, name));
}

}  // namespace

extern "C" {

// Kennung des Treibers, auch in der Registry unter SPPD\v1.00.000\Display\General\Driver.
// EXPORT: SPPD_GUID (Original 0x10026ee0, Daten)
extern const GUID SPPD_GUID = {0x5d81dc88, 0xa7d2, 0x4bfe, {0xaf, 0x63, 0x9c, 0xa4, 0xc0, 0x8b, 0x4b, 0xee}};

// Beschreibung des Treibers in buf (Original: String-Ressource 1 der DLL). Immer 1.
// EXPORT: SPPD_DriverInfo (Original 0x10003ea0)
int __cdecl SPPD_DriverInfo(char* buf, int size) {
    if (off("SPPD_DriverInfo")) return orig<int __cdecl(char*, int)>("SPPD_DriverInfo")(buf, size);
    if (size > 0) {
        strncpy_s(buf, static_cast<size_t>(size), "Direct3D-DX7 (v1.000.00a)", _TRUNCATE);
    }
    return 1;
}

// Speicherbedarf des Treibers für das Anzeige-Objekt (Original: fest 0x3bc).
// EXPORT: SPPD_GetRequirements (Original 0x100033a0)
int __cdecl SPPD_GetRequirements() {
    if (off("SPPD_GetRequirements")) return orig<int __cdecl()>("SPPD_GetRequirements")();
    return 0x3bc;
}

}  // extern "C"

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_DETACH && g_orig) FreeLibrary(g_orig);
    return TRUE;
}
