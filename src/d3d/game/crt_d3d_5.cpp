// CRT-Funktionen der D3D.dll (Start- und Exit-Code), nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>
// --modul D3D. Enthalten: Gleitkomma-Start (Konvertierungszeiger, FDIV-Probe, Steuerwort), _exit/abort/amsg_exit und
// der gemeinsame Exit-Pfad, Funktionstabellen, Umgebung und Kommandozeile (environ, argv), Dateihandle-Tabelle,
// Multibyte-Codepage mit ihren Tabellen, GetStringType-Hülle, Heap-Abbau. Vorlagen sind die Nachbauten derselben
// MSVC-6-CRT in der Exe (src/re/game/crt_rest_0.cpp, crt_rest_1.cpp, crt_55a.cpp, crt_55b.cpp), maßgeblich ist die
// Disassembly der DLL. Ganzzahllogik mit C++-Vorlage als C++, alles andere als naked asm 1:1 (Zellen für absolute
// Adressen, Init über D3D_INIT, siehe unten). Fast alles läuft in _CRT_INIT 0x1001850b beim Laden und Entladen.
#include "../hook.h"

#include <cstddef>
#include <cstdint>

// C4733 (FS:0 im Inline-asm, nur 0x1001ef5c): Der Rahmen registriert den DLL-Handler 0x10020f00 (_except_handler3 der
// Original-DLL) wie das Original, kein Handler dieser DLL.
#pragma warning(disable : 4733)

// Eigene SEH-Teile (crt_d3d_seh.cpp), #3175.
struct ScopeEntry;
extern const ScopeEntry g_scope_1001ed0d[2];
extern const ScopeEntry g_scope_1001ef5c[1];
extern const ScopeEntry g_scope_10022d7c[2];
void __cdecl crt_cropzeros_10018bbd(char*);
int __cdecl crt_positive_10018c0b(const double*);

namespace {

// Originalfunktionen außerhalb dieser Datei (Namen wie in src/d3d).
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}
auto fn_10018a43() {
    return d3d::orig<int __cdecl(void*)>(0x10018a43);
}  // free der DLL-CRT
auto crt_memmove_1001ca40() {
    return d3d::orig<void* __cdecl(void*, const void*, uint32_t)>(0x1001ca40);
}

int& g_codepage_is_system_100cab60() {
    return d3d::global<int>(0x100cab60);
}
int& g_codepage_100cad40() {
    return d3d::global<int>(0x100cad40);
}
int& g_env_strings_mode_100cacb4() {
    return d3d::global<int>(0x100cacb4);
}

// API über die IAT der Original-DLL (wie das Original).
template <class F>
F* iat_fn(uint32_t slot) {
    return d3d::global<F*>(slot);
}
using GetCpFn = UINT WINAPI();
using GetEnvWFn = wchar_t* WINAPI();
using GetEnvAFn = char* WINAPI();
using FreeEnvWFn = BOOL WINAPI(wchar_t*);
using FreeEnvAFn = BOOL WINAPI(char*);
using WideToMbFn = int WINAPI(UINT, DWORD, const wchar_t*, int, char*, int, const char*, BOOL*);
constexpr uint32_t kIatWideCharToMultiByte = 0x10023028;
constexpr uint32_t kIatGetACP = 0x100230a8;
constexpr uint32_t kIatGetOEMCP = 0x100230ac;
constexpr uint32_t kIatFreeEnvironmentStringsA = 0x10023120;
constexpr uint32_t kIatFreeEnvironmentStringsW = 0x10023124;
constexpr uint32_t kIatGetEnvironmentStrings = 0x10023128;
constexpr uint32_t kIatGetEnvironmentStringsW = 0x1002312c;

}  // namespace

// ---- C++-Nachbauten

// Codepage-Auswahl: -2 OEM (GetOEMCP), -3 ANSI (GetACP), -4 aktuelle Vorgabe aus 0x100cad40, sonst der Wert selbst.
// 0x100cab60 = 1, wenn die Codepage aus dem System oder der Vorgabe kommt, sonst 0.
// FUNCTION: D3D 0x1001bc2d
int __cdecl crt_resolve_codepage_1001bc2d(int codepage) {
    g_codepage_is_system_100cab60() = 0;
    if (codepage == -2) {
        g_codepage_is_system_100cab60() = 1;
        return static_cast<int>(iat_fn<GetCpFn>(kIatGetOEMCP)());
    }
    if (codepage == -3) {
        g_codepage_is_system_100cab60() = 1;
        return static_cast<int>(iat_fn<GetCpFn>(kIatGetACP)());
    }
    if (codepage == -4) {
        codepage = g_codepage_100cad40();
        g_codepage_is_system_100cab60() = 1;
    }
    return codepage;
}
D3D_HOOK(0x1001bc2d, crt_resolve_codepage_1001bc2d, "8b 44 24 04 83 25 60 ab 0c 10 00");

// Windows-Codepage (932, 936, 949, 950) auf die Sprachkennung abbilden, sonst 0.
// FUNCTION: D3D 0x1001bc77
int __cdecl crt_codepage_to_langid_1001bc77(int codepage) {
    switch (codepage) {
        case 0x3a4:
            return 0x411;
        case 0x3a8:
            return 0x804;
        case 0x3b5:
            return 0x412;
        case 0x3b6:
            return 0x404;
        default:
            return 0;
    }
}
D3D_HOOK(0x1001bc77, crt_codepage_to_langid_1001bc77, "8b 44 24 04 2d a4 03 00 00");

// Umgebungsblock als ANSI-Kopie im CRT-Heap. Beim ersten Aufruf wird GetEnvironmentStringsW probiert (Modus 1,
// Umwandlung per WideCharToMultiByte), sonst GetEnvironmentStrings (Modus 2, Kopie über 0x1001ca40); der Modus steht
// in 0x100cacb4. Länge jeweils bis hinter die doppelte Null. 0 bei Fehler oder unbekanntem Modus. API über die IAT der
// DLL.
// FUNCTION: D3D 0x1001d596
char* __cdecl crt_env_strings_1001d596() {
    wchar_t* wenv = nullptr;
    char* aenv = nullptr;
    int mode = g_env_strings_mode_100cacb4();
    if (mode == 0) {
        wenv = iat_fn<GetEnvWFn>(kIatGetEnvironmentStringsW)();
        if (wenv != nullptr) {
            g_env_strings_mode_100cacb4() = 1;
            mode = 1;
        } else {
            aenv = iat_fn<GetEnvAFn>(kIatGetEnvironmentStrings)();
            if (aenv == nullptr) return nullptr;
            g_env_strings_mode_100cacb4() = 2;
            mode = 2;
        }
    }
    if (mode == 1) {
        if (wenv == nullptr) {
            wenv = iat_fn<GetEnvWFn>(kIatGetEnvironmentStringsW)();
            if (wenv == nullptr) return nullptr;
        }
        const wchar_t* e = wenv;
        if (*e != 0) {
            for (;;) {
                ++e;
                if (*e != 0) continue;
                ++e;
                if (*e == 0) break;
            }
        }
        const int count = static_cast<int>(e - wenv) + 1;
        auto* const to_mb = iat_fn<WideToMbFn>(kIatWideCharToMultiByte);
        char* result = nullptr;
        const int size = to_mb(0, 0, wenv, count, nullptr, 0, nullptr, nullptr);
        if (size != 0) {
            char* buf = static_cast<char*>(crt_malloc_10018991()(static_cast<uint32_t>(size)));
            if (buf != nullptr) {
                if (to_mb(0, 0, wenv, count, buf, size, nullptr, nullptr) == 0) {
                    fn_10018a43()(buf);
                    buf = nullptr;
                }
                result = buf;
            }
        }
        iat_fn<FreeEnvWFn>(kIatFreeEnvironmentStringsW)(wenv);
        return result;
    }
    if (mode != 2) return nullptr;
    if (aenv == nullptr) {
        aenv = iat_fn<GetEnvAFn>(kIatGetEnvironmentStrings)();
        if (aenv == nullptr) return nullptr;
    }
    const char* e = aenv;
    if (*e != 0) {
        for (;;) {
            ++e;
            if (*e != 0) continue;
            ++e;
            if (*e == 0) break;
        }
    }
    const uint32_t size = static_cast<uint32_t>(e - aenv) + 1;
    char* copy = static_cast<char*>(crt_malloc_10018991()(size));
    if (copy != nullptr) crt_memmove_1001ca40()(copy, aenv, size);
    iat_fn<FreeEnvAFn>(kIatFreeEnvironmentStringsA)(aenv);
    return copy;
}
D3D_HOOK(0x1001d596, crt_env_strings_1001d596, "51 51 a1 b4 ac 0c 10");
