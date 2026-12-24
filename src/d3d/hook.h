// Nachbauten innerhalb der Original-D3D.dll: Hooks, Originalfunktionen und Globals relativ zur Ladeadresse.
//
// Die Original-DLL liegt als D3D_orig.dll neben unserer D3D.dll und wird beim ersten Bedarf geladen
// (ensure_orig, auch aus den Sprung-Thunks in forward.cpp). Adressen stehen wie in Ghidra (Basis 0x10000000);
// unter dgVoodoo lädt die DLL verschoben, darum rechnet alles mit delta() = Ladeadresse - 0x10000000.
//   D3D_HOOK(0x10003ea0, funktion, "erwartete Bytes am Anfang");
// setzt beim Laden einen JMP von der Originalfunktion auf den Nachbau. Die erwarteten Bytes werden vor dem
// Vergleich um delta() korrigiert, wo die Relocation-Tabelle der DLL eine absolute Adresse ausweist.
// STTA_D3D_OFF=all oder eine Komma-Liste von Namen lässt Hooks und nachgebaute Exporte beim Original.
// Anders als in der Exe nie als statische Initialisierung verwenden (T& g = d3d::global<T>(...)): Das liefe beim
// Laden unserer DLL unter dem Loader-Lock und vor der Registrierung aller Hooks. Globals und Originalfunktionen
// darum als Zugriffsfunktion: uint32_t& g_name() { return d3d::global<uint32_t>(0x1002847c); }
#pragma once
#include <windows.h>

#include <cstdint>

namespace d3d {

constexpr uint32_t kGhidraBase = 0x10000000;

// D3D_orig.dll selbst anlegen (einmal, hook.cpp map_dll) und alle Hooks setzen. Liefert die Basis, nullptr wenn
// die Datei fehlt. Kein Modul des Windows-Laders: GetProcAddress und FreeLibrary gehen darauf nicht.
HMODULE ensure_orig();
// Export der Original-DLL per Name (Ersatz für GetProcAddress), nullptr wenn er fehlt.
void* orig_export(const char* name);
// Ladeadresse von D3D_orig.dll minus 0x10000000 (0, solange sie nicht geladen ist).
intptr_t delta();
// true, wenn name in STTA_D3D_OFF steht oder STTA_D3D_OFF=all.
bool off(const char* name);
int register_hook(uint32_t va, void* fn, const char* name, const char* expect);
// fn läuft einmal nach dem Laden von D3D_orig.dll, bevor die Hooks gesetzt werden (delta() steht dann fest).
// Für Zellen mit Adresse + delta, die naked-Nachbauten ohne C++-Hülle brauchen: D3D_INIT(fill_cells);
int register_init(void (*fn)());
void log(const char* fmt, ...);
// Testmodus STTA_RE_BACKGROUND=1 (tools/run.ps1, wie re::background_mode in stta-re.dll): kein Vollbild, keine
// Einstellungen in die Registry, Fenster nie aktivieren. Nur für Testläufe, damit der Auftraggeber nebenher arbeiten
// kann.
inline bool background_mode() {
    static const int on = [] {
        char v[8] = {};
        return GetEnvironmentVariableA("STTA_RE_BACKGROUND", v, sizeof v) > 0 && v[0] == '1' ? 1 : 0;
    }();
    return on == 1;
}

// Testmodus: nie Vollbild. STTA_RE_FULLSCREEN=1 lässt den Vollbild-Weg trotzdem laufen, nur für Testordner, deren
// dgVoodoo.conf ihn als Fenster zeigt (FullScreenMode und AppControlledScreenMode = false).
inline bool test_forces_window() {
    return background_mode() && GetEnvironmentVariableA("STTA_RE_FULLSCREEN", nullptr, 0) == 0;
}

// Originalfunktion an der Ghidra-Adresse va, z.B. d3d::orig<int __cdecl(int)>(0x10003ea0)(5).
template <class F>
inline F* orig(uint32_t va) {
    ensure_orig();
    return reinterpret_cast<F*>(static_cast<uintptr_t>(va) + delta());
}

// Global der Original-DLL an der Ghidra-Adresse va.
template <class T>
inline T& global(uint32_t va) {
    ensure_orig();
    return *reinterpret_cast<T*>(static_cast<uintptr_t>(va) + delta());
}

}  // namespace d3d

#define D3D_CAT2(a, b) a##b
#define D3D_CAT(a, b) D3D_CAT2(a, b)
#define D3D_HOOK(va, fn, expect)                    \
    static const int D3D_CAT(d3d_hook_, __LINE__) = \
        ::d3d::register_hook(va, reinterpret_cast<void*>(&(fn)), #fn, expect)
#define D3D_INIT(fn) static const int D3D_CAT(d3d_init_, __LINE__) = ::d3d::register_init(&(fn))
