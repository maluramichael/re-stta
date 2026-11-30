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
int __cdecl crt_except_handler3_10020f00(EXCEPTION_RECORD*, void*, CONTEXT*, void*);
int __cdecl crt_unwind_handler_10020e28(EXCEPTION_RECORD*, void*, CONTEXT*, void**);
void __cdecl crt_cropzeros_10018bbd(char*);
int __cdecl crt_positive_10018c0b(const double*);

namespace {

// Originalfunktionen außerhalb dieser Datei (Namen wie in src/d3d).
auto crt_malloc_10018991() { return d3d::orig<void* __cdecl(uint32_t)>(0x10018991); }
auto fn_10018a43() { return d3d::orig<int __cdecl(void*)>(0x10018a43); }  // free der DLL-CRT
auto crt_memmove_1001ca40() { return d3d::orig<void* __cdecl(void*, const void*, uint32_t)>(0x1001ca40); }

int& g_codepage_is_system_100cab60() { return d3d::global<int>(0x100cab60); }
int& g_codepage_100cad40() { return d3d::global<int>(0x100cad40); }
int& g_env_strings_mode_100cacb4() { return d3d::global<int>(0x100cacb4); }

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
        case 0x3a4: return 0x411;
        case 0x3a8: return 0x804;
        case 0x3b5: return 0x412;
        case 0x3b6: return 0x404;
        default: return 0;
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

// ---- Naked Rümpfe 1:1 aus der Disassembly (erzeugt, Befehl für Befehl gegen die DLL geprüft).
// Absolute Adressen X der Original-DLL gehen über die Zellen va_X (X + delta) bzw. iat_X (Inhalt der IAT):
// Speicheroperanden als push r / mov r, va_X / Befehl mit [r] / pop r, Laden eines 32-Bit-Registers als
// mov r, va_X / mov r, [r], Aufrufe als call [va_X], Direktwerte als push va_X bzw. mov r, va_X, Vergleich mit
// einem Direktwert X als push r / mov r, va_X / cmp reg, r / pop r. PUSH [X] als push eax / mov eax, va_X /
// mov eax, [eax] / xchg eax, [esp]. MOV [X], Y (beide absolut) über ECX/EDX in push/pop. Endsprung nach X als
// jmp [va_X], Aufruf über den Zeiger X als mov eax, va_X / call [eax] (nur wo EAX tot ist).
// Alle übrigen Befehle sind bytegleich mit dem Original (Sprünge ggf. mit anderer Länge).

namespace {

uint32_t va_10017428;
uint32_t va_100175e0;
uint32_t va_10018660;
uint32_t va_10018991;
uint32_t va_10018a43;
uint32_t va_10018aea;
uint32_t va_10018afc;
uint32_t va_10018b3a;
uint32_t va_10018b63;
uint32_t va_10018bbd;
uint32_t va_10018c0b;
uint32_t va_10018c23;
uint32_t va_10018f28;
uint32_t va_100197b0;
uint32_t va_1001b900;
uint32_t va_1001ba94;
uint32_t va_1001bc2d;
uint32_t va_1001bc77;
uint32_t va_1001bcaa;
uint32_t va_1001bcd3;
uint32_t va_1001be58;
uint32_t va_1001bf92;
uint32_t va_1001bfb2;
uint32_t va_1001c04b;
uint32_t va_1001d1a0;
uint32_t va_1001d3e2;
uint32_t va_1001d6c8;
uint32_t va_1001d701;
uint32_t va_1001d854;
uint32_t va_1001db1c;
uint32_t va_1001ed0d;
uint32_t va_1001ef5c;
uint32_t va_10020f00;
uint32_t va_100231e0;
uint32_t va_10023368;
uint32_t va_10023370;
uint32_t va_10023378;
uint32_t va_10023394;
uint32_t va_10023784;
uint32_t va_10023788;
uint32_t va_100237a8;
uint32_t va_10025000;
uint32_t va_10025004;
uint32_t va_10025008;
uint32_t va_10025018;
uint32_t va_1002501c;
uint32_t va_10025024;
uint32_t va_10025028;
uint32_t va_10025030;
uint32_t va_10028910;
uint32_t va_1002892c;
uint32_t va_10028950;
uint32_t va_10028954;
uint32_t va_10028958;
uint32_t va_1002895c;
uint32_t va_10028960;
uint32_t va_10028964;
uint32_t va_10028978;
uint32_t va_1002ac40;
uint32_t va_1002ac48;
uint32_t va_1002ac4c;
uint32_t va_1002ac58;
uint32_t va_1002ad38;
uint32_t va_100cab0c;
uint32_t va_100cab14;
uint32_t va_100cab1c;
uint32_t va_100cab20;
uint32_t va_100cab60;
uint32_t va_100cab80;
uint32_t va_100cab84;
uint32_t va_100cab8c;
uint32_t va_100cab9c;
uint32_t va_100caba4;
uint32_t va_100caba8;
uint32_t va_100cabac;
uint32_t va_100cabb0;
uint32_t va_100cad30;
uint32_t va_100cad40;
uint32_t va_100cad4c;
uint32_t va_100d2404;
uint32_t va_100d2408;
uint32_t va_100d240c;
uint32_t va_100d2410;
uint32_t va_100d2414;
uint32_t va_100d2420;
uint32_t va_100d242c;
uint32_t va_100d2440;
uint32_t va_100d2540;
uint32_t va_100d2541;
uint32_t va_100d2644;
uint32_t va_100d3680;
uint32_t va_100d3684;
uint32_t va_100d3780;
uint32_t va_100d3794;
uint32_t va_100d3798;
uint32_t va_100d37a0;
uint32_t va_100d37a4;
uint32_t va_100d37a8;
uint32_t iat_10023070;  // MultiByteToWideChar
uint32_t iat_10023084;  // GetProcAddress
uint32_t iat_100230a0;  // GetCPInfo
uint32_t iat_100230b0;  // GetModuleFileNameA
uint32_t iat_100230d8;  // HeapFree
uint32_t iat_100230dc;  // GetModuleHandleA
uint32_t iat_100230e4;  // HeapDestroy
uint32_t iat_100230ec;  // VirtualFree
uint32_t iat_100230fc;  // SetHandleCount
uint32_t iat_10023100;  // GetStdHandle
uint32_t iat_10023104;  // GetFileType
uint32_t iat_10023108;  // GetStartupInfoA
uint32_t iat_10023110;  // GetStringTypeA
uint32_t iat_10023114;  // ExitProcess
uint32_t iat_10023118;  // TerminateProcess
uint32_t iat_1002311c;  // GetCurrentProcess
uint32_t iat_10023140;  // GetStringTypeW

void fill_cells_d3d5() {
    const intptr_t d = d3d::delta();
    va_10017428 = static_cast<uint32_t>(0x10017428 + d);
    va_100175e0 = static_cast<uint32_t>(0x100175e0 + d);
    va_10018660 = static_cast<uint32_t>(0x10018660 + d);
    va_10018991 = static_cast<uint32_t>(0x10018991 + d);
    va_10018a43 = static_cast<uint32_t>(0x10018a43 + d);
    va_10018aea = static_cast<uint32_t>(0x10018aea + d);
    va_10018afc = static_cast<uint32_t>(0x10018afc + d);
    va_10018b3a = static_cast<uint32_t>(0x10018b3a + d);
    va_10018b63 = static_cast<uint32_t>(0x10018b63 + d);
    va_10018bbd = reinterpret_cast<uint32_t>(&crt_cropzeros_10018bbd);  // eigener Nachbau (#3175)
    va_10018c0b = reinterpret_cast<uint32_t>(&crt_positive_10018c0b);  // eigener Nachbau (#3175)
    va_10018c23 = static_cast<uint32_t>(0x10018c23 + d);
    va_10018f28 = static_cast<uint32_t>(0x10018f28 + d);
    va_100197b0 = static_cast<uint32_t>(0x100197b0 + d);
    va_1001b900 = static_cast<uint32_t>(0x1001b900 + d);
    va_1001ba94 = static_cast<uint32_t>(0x1001ba94 + d);
    va_1001bc2d = static_cast<uint32_t>(0x1001bc2d + d);
    va_1001bc77 = static_cast<uint32_t>(0x1001bc77 + d);
    va_1001bcaa = static_cast<uint32_t>(0x1001bcaa + d);
    va_1001bcd3 = static_cast<uint32_t>(0x1001bcd3 + d);
    va_1001be58 = static_cast<uint32_t>(0x1001be58 + d);
    va_1001bf92 = static_cast<uint32_t>(0x1001bf92 + d);
    va_1001bfb2 = static_cast<uint32_t>(0x1001bfb2 + d);
    va_1001c04b = static_cast<uint32_t>(0x1001c04b + d);
    va_1001d1a0 = static_cast<uint32_t>(0x1001d1a0 + d);
    va_1001d3e2 = static_cast<uint32_t>(0x1001d3e2 + d);
    va_1001d6c8 = static_cast<uint32_t>(0x1001d6c8 + d);
    va_1001d701 = static_cast<uint32_t>(0x1001d701 + d);
    va_1001d854 = static_cast<uint32_t>(0x1001d854 + d);
    va_1001db1c = static_cast<uint32_t>(0x1001db1c + d);
    va_1001ed0d = static_cast<uint32_t>(0x1001ed0d + d);
    va_1001ef5c = static_cast<uint32_t>(0x1001ef5c + d);
    va_10020f00 = reinterpret_cast<uint32_t>(&crt_except_handler3_10020f00);  // eigener Handler (#3175)
    va_100231e0 = static_cast<uint32_t>(0x100231e0 + d);
    va_10023368 = static_cast<uint32_t>(0x10023368 + d);
    va_10023370 = static_cast<uint32_t>(0x10023370 + d);
    va_10023378 = static_cast<uint32_t>(0x10023378 + d);
    va_10023394 = static_cast<uint32_t>(0x10023394 + d);
    va_10023784 = static_cast<uint32_t>(0x10023784 + d);
    va_10023788 = static_cast<uint32_t>(0x10023788 + d);
    va_100237a8 = reinterpret_cast<uint32_t>(g_scope_1001ef5c);  // eigene Scope-Tabelle (#3175)
    va_10025000 = static_cast<uint32_t>(0x10025000 + d);
    va_10025004 = static_cast<uint32_t>(0x10025004 + d);
    va_10025008 = static_cast<uint32_t>(0x10025008 + d);
    va_10025018 = static_cast<uint32_t>(0x10025018 + d);
    va_1002501c = static_cast<uint32_t>(0x1002501c + d);
    va_10025024 = static_cast<uint32_t>(0x10025024 + d);
    va_10025028 = static_cast<uint32_t>(0x10025028 + d);
    va_10025030 = static_cast<uint32_t>(0x10025030 + d);
    va_10028910 = static_cast<uint32_t>(0x10028910 + d);
    va_1002892c = static_cast<uint32_t>(0x1002892c + d);
    va_10028950 = static_cast<uint32_t>(0x10028950 + d);
    va_10028954 = static_cast<uint32_t>(0x10028954 + d);
    va_10028958 = static_cast<uint32_t>(0x10028958 + d);
    va_1002895c = static_cast<uint32_t>(0x1002895c + d);
    va_10028960 = static_cast<uint32_t>(0x10028960 + d);
    va_10028964 = static_cast<uint32_t>(0x10028964 + d);
    va_10028978 = static_cast<uint32_t>(0x10028978 + d);
    va_1002ac40 = static_cast<uint32_t>(0x1002ac40 + d);
    va_1002ac48 = static_cast<uint32_t>(0x1002ac48 + d);
    va_1002ac4c = static_cast<uint32_t>(0x1002ac4c + d);
    va_1002ac58 = static_cast<uint32_t>(0x1002ac58 + d);
    va_1002ad38 = static_cast<uint32_t>(0x1002ad38 + d);
    va_100cab0c = static_cast<uint32_t>(0x100cab0c + d);
    va_100cab14 = static_cast<uint32_t>(0x100cab14 + d);
    va_100cab1c = static_cast<uint32_t>(0x100cab1c + d);
    va_100cab20 = static_cast<uint32_t>(0x100cab20 + d);
    va_100cab60 = static_cast<uint32_t>(0x100cab60 + d);
    va_100cab80 = static_cast<uint32_t>(0x100cab80 + d);
    va_100cab84 = static_cast<uint32_t>(0x100cab84 + d);
    va_100cab8c = static_cast<uint32_t>(0x100cab8c + d);
    va_100cab9c = static_cast<uint32_t>(0x100cab9c + d);
    va_100caba4 = static_cast<uint32_t>(0x100caba4 + d);
    va_100caba8 = static_cast<uint32_t>(0x100caba8 + d);
    va_100cabac = static_cast<uint32_t>(0x100cabac + d);
    va_100cabb0 = static_cast<uint32_t>(0x100cabb0 + d);
    va_100cad30 = static_cast<uint32_t>(0x100cad30 + d);
    va_100cad40 = static_cast<uint32_t>(0x100cad40 + d);
    va_100cad4c = static_cast<uint32_t>(0x100cad4c + d);
    va_100d2404 = static_cast<uint32_t>(0x100d2404 + d);
    va_100d2408 = static_cast<uint32_t>(0x100d2408 + d);
    va_100d240c = static_cast<uint32_t>(0x100d240c + d);
    va_100d2410 = static_cast<uint32_t>(0x100d2410 + d);
    va_100d2414 = static_cast<uint32_t>(0x100d2414 + d);
    va_100d2420 = static_cast<uint32_t>(0x100d2420 + d);
    va_100d242c = static_cast<uint32_t>(0x100d242c + d);
    va_100d2440 = static_cast<uint32_t>(0x100d2440 + d);
    va_100d2540 = static_cast<uint32_t>(0x100d2540 + d);
    va_100d2541 = static_cast<uint32_t>(0x100d2541 + d);
    va_100d2644 = static_cast<uint32_t>(0x100d2644 + d);
    va_100d3680 = static_cast<uint32_t>(0x100d3680 + d);
    va_100d3684 = static_cast<uint32_t>(0x100d3684 + d);
    va_100d3780 = static_cast<uint32_t>(0x100d3780 + d);
    va_100d3794 = static_cast<uint32_t>(0x100d3794 + d);
    va_100d3798 = static_cast<uint32_t>(0x100d3798 + d);
    va_100d37a0 = static_cast<uint32_t>(0x100d37a0 + d);
    va_100d37a4 = static_cast<uint32_t>(0x100d37a4 + d);
    va_100d37a8 = static_cast<uint32_t>(0x100d37a8 + d);
    iat_10023070 = *reinterpret_cast<const uint32_t*>(0x10023070 + d);
    iat_10023084 = *reinterpret_cast<const uint32_t*>(0x10023084 + d);
    iat_100230a0 = *reinterpret_cast<const uint32_t*>(0x100230a0 + d);
    iat_100230b0 = *reinterpret_cast<const uint32_t*>(0x100230b0 + d);
    iat_100230d8 = *reinterpret_cast<const uint32_t*>(0x100230d8 + d);
    iat_100230dc = *reinterpret_cast<const uint32_t*>(0x100230dc + d);
    iat_100230e4 = *reinterpret_cast<const uint32_t*>(0x100230e4 + d);
    iat_100230ec = *reinterpret_cast<const uint32_t*>(0x100230ec + d);
    iat_100230fc = *reinterpret_cast<const uint32_t*>(0x100230fc + d);
    iat_10023100 = *reinterpret_cast<const uint32_t*>(0x10023100 + d);
    iat_10023104 = *reinterpret_cast<const uint32_t*>(0x10023104 + d);
    iat_10023108 = *reinterpret_cast<const uint32_t*>(0x10023108 + d);
    iat_10023110 = *reinterpret_cast<const uint32_t*>(0x10023110 + d);
    iat_10023114 = *reinterpret_cast<const uint32_t*>(0x10023114 + d);
    iat_10023118 = *reinterpret_cast<const uint32_t*>(0x10023118 + d);
    iat_1002311c = *reinterpret_cast<const uint32_t*>(0x1002311c + d);
    iat_10023140 = *reinterpret_cast<const uint32_t*>(0x10023140 + d);
}
D3D_INIT(fill_cells_d3d5);

}  // namespace

// Gleitkomma-Start (über den Zeiger 0x10028910 aus 0x1001bf65 gerufen): Konvertierungszeiger setzen (0x10017428),
// Ergebnis der Prozessorfehler-Prüfung 0x10018b3a nach 0x100cab0c, Steuerwort 0x10000 mit Maske 0x30000 (0x10018aea),
// danach FNCLEX.
// FUNCTION: D3D 0x10017410
__declspec(naked) void __cdecl crt_fp_init_10017410() {
    __asm {
        call dword ptr [va_10017428]
        call dword ptr [va_10018b3a]
        push ecx
        mov ecx, va_100cab0c
        mov dword ptr [ecx], eax
        pop ecx
        call dword ptr [va_10018aea]
        fnclex
        ret
    }
}
D3D_HOOK(0x10017410, crt_fp_init_10017410, "e8 13 00 00 00 e8 20 17 00 00");

// Füllt die Zeigertabelle 0x10028950 bis 0x10028964 mit Gleitkomma-Routinen der DLL (0x10018f28 zweimal, 0x10018bbd,
// 0x10018c23, 0x10018b63, 0x10018c0b), relativ zur Ladeadresse wie im Original. EAX beim RET: 0x10018f28 + delta.
// FUNCTION: D3D 0x10017428
__declspec(naked) void __cdecl crt_set_fp_handlers_10017428() {
    __asm {
        mov eax, va_10018f28
        push ecx
        push edx
        mov ecx, va_10028954
        mov edx, va_10018bbd
        mov dword ptr [ecx], edx
        pop edx
        pop ecx
        push ecx
        mov ecx, va_10028950
        mov dword ptr [ecx], eax
        pop ecx
        push ecx
        push edx
        mov ecx, va_10028958
        mov edx, va_10018c23
        mov dword ptr [ecx], edx
        pop edx
        pop ecx
        push ecx
        push edx
        mov ecx, va_1002895c
        mov edx, va_10018b63
        mov dword ptr [ecx], edx
        pop edx
        pop ecx
        push ecx
        push edx
        mov ecx, va_10028960
        mov edx, va_10018c0b
        mov dword ptr [ecx], edx
        pop edx
        pop ecx
        push ecx
        mov ecx, va_10028964
        mov dword ptr [ecx], eax
        pop ecx
        ret
    }
}
D3D_HOOK(0x10017428, crt_set_fp_handlers_10017428, "b8 28 8f 01 10");

// abort: Meldung 0x1001d701(10), Signal 0x1001d854(22), dann _exit(3) über 0x1001bf92. Kein RET.
// FUNCTION: D3D 0x1001883b
__declspec(naked) void __cdecl fn_1001883b() {
    __asm {
        push 0xa
        call dword ptr [va_1001d701]
        push 0x16
        call dword ptr [va_1001d854]
        pop ecx
        pop ecx
        push 0x3
        call dword ptr [va_1001bf92]
    }
}
D3D_HOOK(0x1001883b, fn_1001883b, "6a 0a e8 bf 4e 00 00");

// Laufzeitfehler melden und beenden: bei 0x100cab1c == 1 oder (0x100cab1c == 0 und 0x100cab20 == 1) erst 0x1001d6c8,
// Meldung 0x1001d701(code), dann _exit(255) über den Zeiger 0x1002892c (Aufruf über EAX, das dort tot ist). Kein RET.
// FUNCTION: D3D 0x10018660
__declspec(naked) void __cdecl crt_amsg_exit_10018660(int) {
    __asm {
        mov eax, va_100cab1c
        mov eax, dword ptr [eax]
        cmp eax, 0x1
        jz L_10018677
        test eax, eax
        jnz L_1001867c
        push eax
        mov eax, va_100cab20
        cmp dword ptr [eax], 0x1
        pop eax
        jnz L_1001867c
    L_10018677:
        call dword ptr [va_1001d6c8]
    L_1001867c:
        push dword ptr [esp + 0x4]
        call dword ptr [va_1001d701]
        push 0xff
        mov eax, va_1002892c
        call dword ptr [eax]
    }
}
D3D_HOOK(0x10018660, crt_amsg_exit_10018660, "a1 1c ab 0c 10 83 f8 01");

// Initialisierung beim Laden: Zeiger 0x10028910 (Gleitkomma-Start 0x10017410) aufrufen, wenn gesetzt, dann die
// Funktionstabellen 0x10025008 bis 0x10025018 und 0x10025000 bis 0x10025004 über 0x1001c04b.
// FUNCTION: D3D 0x1001bf65
__declspec(naked) void __cdecl crt_run_initializers_1001bf65() {
    __asm {
        mov eax, va_10028910
        mov eax, dword ptr [eax]
        test eax, eax
        jz L_1001bf70
        call eax
    L_1001bf70:
        push va_10025018
        push va_10025008
        call dword ptr [va_1001c04b]
        push va_10025004
        push va_10025000
        call dword ptr [va_1001c04b]
        add esp, 0x10
        ret
    }
}
D3D_HOOK(0x1001bf65, crt_run_initializers_1001bf65, "a1 10 89 02 10 85 c0");

// _exit(code): 0x1001bfb2(code, 1, 0), nur die letzte Abschlusstabelle, dann ExitProcess.
// FUNCTION: D3D 0x1001bf92
__declspec(naked) void __cdecl crt_exit_1001bf92(int) {
    __asm {
        push 0x0
        push 0x1
        push dword ptr [esp + 0xc]
        call dword ptr [va_1001bfb2]
        add esp, 0xc
        ret
    }
}
D3D_HOOK(0x1001bf92, crt_exit_1001bf92, "6a 00 6a 01 ff 74 24 0c");

// Abschluss beim Entladen: 0x1001bfb2(0, 0, 1), atexit-Liste und beide Abschlusstabellen, dann Rückkehr.
// FUNCTION: D3D 0x1001bfa3
__declspec(naked) void __cdecl crt_run_terminators_1001bfa3() {
    __asm {
        push 0x1
        push 0x0
        push 0x0
        call dword ptr [va_1001bfb2]
        add esp, 0xc
        ret
    }
}
D3D_HOOK(0x1001bfa3, crt_run_terminators_1001bfa3, "6a 01 6a 00 6a 00");

// Gemeinsamer Exit-Pfad (code, quick, keep): läuft er schon (0x100cabac == 1), TerminateProcess(GetCurrentProcess(),
// code). Setzt 0x100caba8 = 1, Byte 0x100caba4 = keep. Ohne quick: atexit-Liste 0x100d2410 bis 0x100d240c rückwärts,
// Tabelle 0x1002501c bis 0x10025024; immer Tabelle 0x10025028 bis 0x10025030. Ohne keep: 0x100cabac = 1 und
// ExitProcess(code), sonst Rückkehr.
// FUNCTION: D3D 0x1001bfb2
__declspec(naked) void __cdecl crt_do_exit_1001bfb2(int, int, int) {
    __asm {
        push edi
        push 0x1
        pop edi
        push eax
        mov eax, va_100cabac
        cmp dword ptr [eax], edi
        pop eax
        jnz L_1001bfcf
        push dword ptr [esp + 0x8]
        call dword ptr [iat_1002311c]
        push eax
        call dword ptr [iat_10023118]
    L_1001bfcf:
        cmp dword ptr [esp + 0xc], 0x0
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push eax
        mov eax, va_100caba8
        mov dword ptr [eax], edi
        pop eax
        push eax
        mov eax, va_100caba4
        mov byte ptr [eax], bl
        pop eax
        jnz L_1001c023
        mov eax, va_100d2410
        mov eax, dword ptr [eax]
        test eax, eax
        jz L_1001c012
        mov ecx, va_100d240c
        mov ecx, dword ptr [ecx]
        push esi
        lea esi, dword ptr [ecx - 0x4]
        cmp esi, eax
        jc L_1001c011
    L_1001bffe:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_1001c006
        call eax
    L_1001c006:
        sub esi, 0x4
        push eax
        mov eax, va_100d2410
        cmp esi, dword ptr [eax]
        pop eax
        jnc L_1001bffe
    L_1001c011:
        pop esi
    L_1001c012:
        push va_10025024
        push va_1002501c
        call dword ptr [va_1001c04b]
        pop ecx
        pop ecx
    L_1001c023:
        push va_10025030
        push va_10025028
        call dword ptr [va_1001c04b]
        pop ecx
        pop ecx
        test ebx, ebx
        pop ebx
        jnz L_1001c049
        push dword ptr [esp + 0x8]
        push eax
        mov eax, va_100cabac
        mov dword ptr [eax], edi
        pop eax
        call dword ptr [iat_10023114]
    L_1001c049:
        pop edi
        ret
    }
}
D3D_HOOK(0x1001bfb2, crt_do_exit_1001bfb2, "57 6a 01 5f 39 3d ac ab 0c 10");

// Ruft jeden Funktionszeiger ungleich 0 im Bereich [begin, end) der Reihe nach auf.
// FUNCTION: D3D 0x1001c04b
__declspec(naked) void __cdecl crt_call_table_1001c04b(void**, void**) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
    L_1001c050:
        cmp esi, dword ptr [esp + 0xc]
        jnc L_1001c063
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_1001c05e
        call eax
    L_1001c05e:
        add esi, 0x4
        jmp L_1001c050
    L_1001c063:
        pop esi
        ret
    }
}
D3D_HOOK(0x1001c04b, crt_call_table_1001c04b, "56 8b 74 24 08 3b 74 24 0c");

// Steuerwort setzen: 0x1001db1c(0x10000, Maske 0x30000).
// FUNCTION: D3D 0x10018aea
__declspec(naked) void __cdecl crt_set_default_fpcw_10018aea() {
    __asm {
        push 0x30000
        push 0x10000
        call dword ptr [va_1001db1c]
        pop ecx
        pop ecx
        ret
    }
}
D3D_HOOK(0x10018aea, crt_set_default_fpcw_10018aea, "68 00 00 03 00 68 00 00 01 00");

// Rechenprobe x - (x / y) * y mit x = 4195835.0 (0x10023368) und y = 3145727.0 (0x10023370): größer als 1.0
// (0x100231e0) ergibt 1 (fehlerhafte Division), sonst 0.
// FUNCTION: D3D 0x10018afc
__declspec(naked) int __cdecl crt_fdiv_bug_check_10018afc() {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x18
        push eax
        mov eax, va_10023370
        fld qword ptr [eax]
        pop eax
        fstp qword ptr [ebp - 0x8]
        push eax
        mov eax, va_10023368
        fld qword ptr [eax]
        pop eax
        fstp qword ptr [ebp - 0x10]
        fld qword ptr [ebp - 0x10]
        fdiv qword ptr [ebp - 0x8]
        fmul qword ptr [ebp - 0x8]
        fsubr qword ptr [ebp - 0x10]
        fstp qword ptr [ebp - 0x18]
        fld qword ptr [ebp - 0x18]
        push eax
        mov eax, va_100231e0
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jbe L_10018b36
        push 0x1
        pop eax
        leave
        ret
    L_10018b36:
        xor eax, eax
        leave
        ret
    }
}
D3D_HOOK(0x10018afc, crt_fdiv_bug_check_10018afc, "55 8b ec 83 ec 18");

// IsProcessorFeaturePresent(0) aus KERNEL32 (Namen 0x10023394, 0x10023378), wenn vorhanden, sonst Endsprung auf die
// Rechenprobe 0x10018afc (über die Zelle).
// FUNCTION: D3D 0x10018b3a
__declspec(naked) int __cdecl crt_fp_errata_check_10018b3a() {
    __asm {
        push va_10023394
        call dword ptr [iat_100230dc]
        test eax, eax
        jz L_10018b5e
        push va_10023378
        push eax
        call dword ptr [iat_10023084]
        test eax, eax
        jz L_10018b5e
        push 0x0
        call eax
        ret
    L_10018b5e:
        jmp dword ptr [va_10018afc]
    }
}
D3D_HOOK(0x10018b3a, crt_fp_errata_check_10018b3a, "68 94 33 02 10 ff 15 dc 30 02 10");

// Linker-Version des Hauptmoduls: *out = 0, dann aus dem PE-Kopf von GetModuleHandleA(NULL) die Bytes +0x1a/+0x1b
// nach out[0]/out[1], wenn die MZ-Kennung stimmt und e_lfanew ungleich 0 ist.
// FUNCTION: D3D 0x10019823
__declspec(naked) void __cdecl crt_linker_version_10019823(void*) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        push 0x0
        and dword ptr [esi], 0x0
        call dword ptr [iat_100230dc]
        cmp word ptr [eax], 0x5a4d
        jnz L_1001984e
        mov ecx, dword ptr [eax + 0x3c]
        test ecx, ecx
        jz L_1001984e
        add eax, ecx
        mov cl, byte ptr [eax + 0x1a]
        mov byte ptr [esi], cl
        mov al, byte ptr [eax + 0x1b]
        mov byte ptr [esi + 0x1], al
    L_1001984e:
        pop esi
        ret
    }
}
D3D_HOOK(0x10019823, crt_linker_version_10019823, "56 8b 74 24 08 6a 00");

// Umgebung aufbauen: Multibyte-Tabellen einmalig (0x1001be58, wenn 0x100d2408 == 0), Einträge im Block 0x100cab14
// zählen (ohne die mit '=' am Anfang), Zeigerfeld (0x10018991) nach 0x100cab8c, jeden Eintrag einzeln anlegen und
// kopieren (0x1001d1a0), Block freigeben (0x10018a43), 0x100cab14 = 0, Feld mit 0 abschließen, 0x100d2404 = 1.
// Ohne Speicher Abbruch über 0x10018660 (9).
// FUNCTION: D3D 0x1001d290
__declspec(naked) void __cdecl crt_setup_environ_1001d290() {
    __asm {
        push ebx
        xor ebx, ebx
        push eax
        mov eax, va_100d2408
        cmp dword ptr [eax], ebx
        pop eax
        push esi
        push edi
        jnz L_1001d2a2
        call dword ptr [va_1001be58]
    L_1001d2a2:
        mov esi, va_100cab14
        mov esi, dword ptr [esi]
        xor edi, edi
    L_1001d2aa:
        mov al, byte ptr [esi]
        cmp al, bl
        jz L_1001d2c2
        cmp al, 0x3d
        jz L_1001d2b5
        inc edi
    L_1001d2b5:
        push esi
        call dword ptr [va_1001b900]
        pop ecx
        lea esi, dword ptr [esi + eax*1 + 0x1]
        jmp L_1001d2aa
    L_1001d2c2:
        lea eax, dword ptr [edi*4 + 0x4]
        push eax
        call dword ptr [va_10018991]
        mov esi, eax
        pop ecx
        cmp esi, ebx
        push eax
        mov eax, va_100cab8c
        mov dword ptr [eax], esi
        pop eax
        jnz L_1001d2e4
        push 0x9
        call dword ptr [va_10018660]
        pop ecx
    L_1001d2e4:
        mov edi, va_100cab14
        mov edi, dword ptr [edi]
        cmp byte ptr [edi], bl
        jz L_1001d327
        push ebp
    L_1001d2ef:
        push edi
        call dword ptr [va_1001b900]
        mov ebp, eax
        pop ecx
        inc ebp
        cmp byte ptr [edi], 0x3d
        jz L_1001d320
        push ebp
        call dword ptr [va_10018991]
        cmp eax, ebx
        pop ecx
        mov dword ptr [esi], eax
        jnz L_1001d313
        push 0x9
        call dword ptr [va_10018660]
        pop ecx
    L_1001d313:
        push edi
        push dword ptr [esi]
        call dword ptr [va_1001d1a0]
        pop ecx
        add esi, 0x4
        pop ecx
    L_1001d320:
        add edi, ebp
        cmp byte ptr [edi], bl
        jnz L_1001d2ef
        pop ebp
    L_1001d327:
        push eax
        mov eax, va_100cab14
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call dword ptr [va_10018a43]
        pop ecx
        push eax
        mov eax, va_100cab14
        mov dword ptr [eax], ebx
        pop eax
        mov dword ptr [esi], ebx
        pop edi
        pop esi
        push eax
        mov eax, va_100d2404
        mov dword ptr [eax], 0x1
        pop eax
        pop ebx
        ret
    }
}
D3D_HOOK(0x1001d290, crt_setup_environ_1001d290, "53 33 db 39 1d 08 24 0d 10");

// argv aufbauen: Multibyte-Tabellen einmalig, Modulname (GetModuleFileNameA(NULL)) nach 0x100cabb0, Zeiger darauf nach
// 0x100cab9c; Kommandozeile 0x100d37a8 (leer: Modulname) über 0x1001d3e2 zweimal zerlegen (zählen, dann in einen Block
// aus 0x10018991 schreiben). argv nach 0x100cab84, argc nach 0x100cab80 (auch EAX beim RET). Ohne Speicher Abbruch
// über 0x10018660 (8).
// FUNCTION: D3D 0x1001d349
__declspec(naked) int __cdecl crt_setup_argv_1001d349() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        push ebx
        xor ebx, ebx
        push eax
        mov eax, va_100d2408
        cmp dword ptr [eax], ebx
        pop eax
        push esi
        push edi
        jnz L_1001d360
        call dword ptr [va_1001be58]
    L_1001d360:
        mov esi, va_100cabb0
        push 0x104
        push esi
        push ebx
        call dword ptr [iat_100230b0]
        mov eax, va_100d37a8
        mov eax, dword ptr [eax]
        push eax
        mov eax, va_100cab9c
        mov dword ptr [eax], esi
        pop eax
        mov edi, esi
        cmp byte ptr [eax], bl
        jz L_1001d385
        mov edi, eax
    L_1001d385:
        lea eax, dword ptr [ebp - 0x8]
        push eax
        lea eax, dword ptr [ebp - 0x4]
        push eax
        push ebx
        push ebx
        push edi
        call dword ptr [va_1001d3e2]
        mov eax, dword ptr [ebp - 0x8]
        mov ecx, dword ptr [ebp - 0x4]
        lea eax, dword ptr [eax + ecx*4]
        push eax
        call dword ptr [va_10018991]
        mov esi, eax
        add esp, 0x18
        cmp esi, ebx
        jnz L_1001d3b5
        push 0x8
        call dword ptr [va_10018660]
        pop ecx
    L_1001d3b5:
        lea eax, dword ptr [ebp - 0x8]
        push eax
        lea eax, dword ptr [ebp - 0x4]
        push eax
        mov eax, dword ptr [ebp - 0x4]
        lea eax, dword ptr [esi + eax*4]
        push eax
        push esi
        push edi
        call dword ptr [va_1001d3e2]
        mov eax, dword ptr [ebp - 0x4]
        add esp, 0x14
        dec eax
        push eax
        mov eax, va_100cab84
        mov dword ptr [eax], esi
        pop eax
        pop edi
        pop esi
        push ecx
        mov ecx, va_100cab80
        mov dword ptr [ecx], eax
        pop ecx
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001d349, crt_setup_argv_1001d349, "55 8b ec 51 51 53");

// Kommandozeile zerlegen (cmd, argv, args, numargs, numchars): Programmname in Anführungszeichen oder bis
// Leerzeichen/Tab, dann die Argumente mit den Regeln für Backslashes und Anführungszeichen; Doppelbyte-Zeichen (Bit 4
// in 0x100d2541) bleiben zusammen. argv und args dürfen NULL sein (nur zählen). numargs zählt den Abschlusseintrag mit.
// FUNCTION: D3D 0x1001d3e2
__declspec(naked) void __cdecl crt_parse_cmdline_1001d3e2(const char*, char**, char*, int*, int*) {
    __asm {
        push ebp
        mov ebp, esp
        mov ecx, dword ptr [ebp + 0x18]
        mov eax, dword ptr [ebp + 0x14]
        push ebx
        push esi
        and dword ptr [ecx], 0x0
        mov esi, dword ptr [ebp + 0x10]
        push edi
        mov edi, dword ptr [ebp + 0xc]
        mov dword ptr [eax], 0x1
        mov eax, dword ptr [ebp + 0x8]
        test edi, edi
        jz L_1001d40c
        mov dword ptr [edi], esi
        add edi, 0x4
        mov dword ptr [ebp + 0xc], edi
    L_1001d40c:
        cmp byte ptr [eax], 0x22
        jnz L_1001d455
    L_1001d411:
        mov dl, byte ptr [eax + 0x1]
        inc eax
        cmp dl, 0x22
        jz L_1001d443
        test dl, dl
        jz L_1001d443
        movzx edx, dl
        push eax
        mov eax, va_100d2541
        test byte ptr [eax + edx], 0x4
        pop eax
        jz L_1001d436
        inc dword ptr [ecx]
        test esi, esi
        jz L_1001d436
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
        inc eax
    L_1001d436:
        inc dword ptr [ecx]
        test esi, esi
        jz L_1001d411
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
        jmp L_1001d411
    L_1001d443:
        inc dword ptr [ecx]
        test esi, esi
        jz L_1001d44d
        and byte ptr [esi], 0x0
        inc esi
    L_1001d44d:
        cmp byte ptr [eax], 0x22
        jnz L_1001d498
        inc eax
        jmp L_1001d498
    L_1001d455:
        inc dword ptr [ecx]
        test esi, esi
        jz L_1001d460
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
    L_1001d460:
        mov dl, byte ptr [eax]
        inc eax
        movzx ebx, dl
        push eax
        mov eax, va_100d2541
        test byte ptr [eax + ebx], 0x4
        pop eax
        jz L_1001d47b
        inc dword ptr [ecx]
        test esi, esi
        jz L_1001d47a
        mov bl, byte ptr [eax]
        mov byte ptr [esi], bl
        inc esi
    L_1001d47a:
        inc eax
    L_1001d47b:
        cmp dl, 0x20
        jz L_1001d489
        test dl, dl
        jz L_1001d48d
        cmp dl, 0x9
        jnz L_1001d455
    L_1001d489:
        test dl, dl
        jnz L_1001d490
    L_1001d48d:
        dec eax
        jmp L_1001d498
    L_1001d490:
        test esi, esi
        jz L_1001d498
        and byte ptr [esi - 0x1], 0x0
    L_1001d498:
        and dword ptr [ebp + 0x18], 0x0
    L_1001d49c:
        cmp byte ptr [eax], 0x0
        jz L_1001d585
    L_1001d4a5:
        mov dl, byte ptr [eax]
        cmp dl, 0x20
        jz L_1001d4b1
        cmp dl, 0x9
        jnz L_1001d4b4
    L_1001d4b1:
        inc eax
        jmp L_1001d4a5
    L_1001d4b4:
        cmp byte ptr [eax], 0x0
        jz L_1001d585
        test edi, edi
        jz L_1001d4c9
        mov dword ptr [edi], esi
        add edi, 0x4
        mov dword ptr [ebp + 0xc], edi
    L_1001d4c9:
        mov edx, dword ptr [ebp + 0x14]
        inc dword ptr [edx]
    L_1001d4ce:
        mov dword ptr [ebp + 0x8], 0x1
        xor ebx, ebx
    L_1001d4d7:
        cmp byte ptr [eax], 0x5c
        jnz L_1001d4e0
        inc eax
        inc ebx
        jmp L_1001d4d7
    L_1001d4e0:
        cmp byte ptr [eax], 0x22
        jnz L_1001d511
        test bl, 0x1
        jnz L_1001d50f
        xor edi, edi
        cmp dword ptr [ebp + 0x18], edi
        jz L_1001d4fe
        cmp byte ptr [eax + 0x1], 0x22
        lea edx, dword ptr [eax + 0x1]
        jnz L_1001d4fe
        mov eax, edx
        jmp L_1001d501
    L_1001d4fe:
        mov dword ptr [ebp + 0x8], edi
    L_1001d501:
        mov edi, dword ptr [ebp + 0xc]
        xor edx, edx
        cmp dword ptr [ebp + 0x18], edx
        setz dl
        mov dword ptr [ebp + 0x18], edx
    L_1001d50f:
        shr ebx, 0x1
    L_1001d511:
        mov edx, ebx
        dec ebx
        test edx, edx
        jz L_1001d526
        inc ebx
    L_1001d519:
        test esi, esi
        jz L_1001d521
        mov byte ptr [esi], 0x5c
        inc esi
    L_1001d521:
        inc dword ptr [ecx]
        dec ebx
        jnz L_1001d519
    L_1001d526:
        mov dl, byte ptr [eax]
        test dl, dl
        jz L_1001d576
        cmp dword ptr [ebp + 0x18], 0x0
        jnz L_1001d53c
        cmp dl, 0x20
        jz L_1001d576
        cmp dl, 0x9
        jz L_1001d576
    L_1001d53c:
        cmp dword ptr [ebp + 0x8], 0x0
        jz L_1001d570
        test esi, esi
        jz L_1001d55f
        movzx ebx, dl
        push eax
        mov eax, va_100d2541
        test byte ptr [eax + ebx], 0x4
        pop eax
        jz L_1001d558
        mov byte ptr [esi], dl
        inc esi
        inc eax
        inc dword ptr [ecx]
    L_1001d558:
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
        jmp L_1001d56e
    L_1001d55f:
        movzx edx, dl
        push eax
        mov eax, va_100d2541
        test byte ptr [eax + edx], 0x4
        pop eax
        jz L_1001d56e
        inc eax
        inc dword ptr [ecx]
    L_1001d56e:
        inc dword ptr [ecx]
    L_1001d570:
        inc eax
        jmp L_1001d4ce
    L_1001d576:
        test esi, esi
        jz L_1001d57e
        and byte ptr [esi], 0x0
        inc esi
    L_1001d57e:
        inc dword ptr [ecx]
        jmp L_1001d49c
    L_1001d585:
        test edi, edi
        jz L_1001d58c
        and dword ptr [edi], 0x0
    L_1001d58c:
        mov eax, dword ptr [ebp + 0x14]
        pop edi
        pop esi
        pop ebx
        inc dword ptr [eax]
        pop ebp
        ret
    }
}
D3D_HOOK(0x1001d3e2, crt_parse_cmdline_1001d3e2, "55 8b ec 8b 4d 18");

// Dateihandle-Tabelle anlegen: erster Block mit 32 Einträgen (8 Byte, Handle -1, Flags 0, 0x0a) nach 0x100d3680,
// weitere Blöcke für geerbte Handles aus STARTUPINFO.lpReserved2 (höchstens 0x800), Standardhandles 0 bis 2 über
// GetStdHandle und GetFileType einordnen, SetHandleCount(0x100d3780). Ohne Speicher Abbruch über 0x10018660 (0x1b).
// FUNCTION: D3D 0x1001a9ac
__declspec(naked) void __cdecl crt_init_handles_1001a9ac() {
    __asm {
        sub esp, 0x44
        push ebx
        push ebp
        push esi
        push edi
        push 0x100
        call dword ptr [va_10018991]
        mov esi, eax
        pop ecx
        test esi, esi
        jnz L_1001a9cc
        push 0x1b
        call dword ptr [va_10018660]
        pop ecx
    L_1001a9cc:
        push eax
        mov eax, va_100d3680
        mov dword ptr [eax], esi
        pop eax
        push eax
        mov eax, va_100d3780
        mov dword ptr [eax], 0x20
        pop eax
        lea eax, dword ptr [esi + 0x100]
    L_1001a9e2:
        cmp esi, eax
        jnc L_1001aa00
        and byte ptr [esi + 0x4], 0x0
        or dword ptr [esi], 0xffffffff
        mov byte ptr [esi + 0x5], 0xa
        mov eax, va_100d3680
        mov eax, dword ptr [eax]
        add esi, 0x8
        add eax, 0x100
        jmp L_1001a9e2
    L_1001aa00:
        lea eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [iat_10023108]
        cmp word ptr [esp + 0x42], 0x0
        jz L_1001aadc
        mov eax, dword ptr [esp + 0x44]
        test eax, eax
        jz L_1001aadc
        mov esi, dword ptr [eax]
        lea ebp, dword ptr [eax + 0x4]
        mov eax, 0x800
        cmp esi, eax
        lea ebx, dword ptr [esi + ebp*1]
        jl L_1001aa36
        mov esi, eax
    L_1001aa36:
        push eax
        mov eax, va_100d3780
        cmp dword ptr [eax], esi
        pop eax
        jge L_1001aa90
        mov edi, va_100d3684
    L_1001aa43:
        push 0x100
        call dword ptr [va_10018991]
        test eax, eax
        pop ecx
        jz L_1001aa8a
        push eax
        mov eax, va_100d3780
        add dword ptr [eax], 0x20
        pop eax
        mov dword ptr [edi], eax
        lea ecx, dword ptr [eax + 0x100]
    L_1001aa61:
        cmp eax, ecx
        jnc L_1001aa7d
        and byte ptr [eax + 0x4], 0x0
        or dword ptr [eax], 0xffffffff
        mov byte ptr [eax + 0x5], 0xa
        mov ecx, dword ptr [edi]
        add eax, 0x8
        add ecx, 0x100
        jmp L_1001aa61
    L_1001aa7d:
        add edi, 0x4
        push eax
        mov eax, va_100d3780
        cmp dword ptr [eax], esi
        pop eax
        jl L_1001aa43
        jmp L_1001aa90
    L_1001aa8a:
        mov esi, va_100d3780
        mov esi, dword ptr [esi]
    L_1001aa90:
        xor edi, edi
        test esi, esi
        jle L_1001aadc
    L_1001aa96:
        mov eax, dword ptr [ebx]
        cmp eax, -0x1
        jz L_1001aad3
        mov cl, byte ptr [ebp]
        test cl, 0x1
        jz L_1001aad3
        test cl, 0x8
        jnz L_1001aab5
        push eax
        call dword ptr [iat_10023104]
        test eax, eax
        jz L_1001aad3
    L_1001aab5:
        mov eax, edi
        mov ecx, edi
        sar eax, 0x5
        and ecx, 0x1f
        push ecx
        mov ecx, va_100d3680
        mov eax, dword ptr [ecx + eax*4]
        pop ecx
        lea eax, dword ptr [eax + ecx*8]
        mov ecx, dword ptr [ebx]
        mov dword ptr [eax], ecx
        mov cl, byte ptr [ebp]
        mov byte ptr [eax + 0x4], cl
    L_1001aad3:
        inc edi
        inc ebp
        add ebx, 0x4
        cmp edi, esi
        jl L_1001aa96
    L_1001aadc:
        xor ebx, ebx
    L_1001aade:
        mov eax, va_100d3680
        mov eax, dword ptr [eax]
        cmp dword ptr [eax + ebx*8], -0x1
        lea esi, dword ptr [eax + ebx*8]
        jnz L_1001ab39
        test ebx, ebx
        mov byte ptr [esi + 0x4], 0x81
        jnz L_1001aaf9
        push -0xa
        pop eax
        jmp L_1001ab03
    L_1001aaf9:
        mov eax, ebx
        dec eax
        neg eax
        sbb eax, eax
        add eax, -0xb
    L_1001ab03:
        push eax
        call dword ptr [iat_10023100]
        mov edi, eax
        cmp edi, -0x1
        jz L_1001ab28
        push edi
        call dword ptr [iat_10023104]
        test eax, eax
        jz L_1001ab28
        and eax, 0xff
        mov dword ptr [esi], edi
        cmp eax, 0x2
        jnz L_1001ab2e
    L_1001ab28:
        or byte ptr [esi + 0x4], 0x40
        jmp L_1001ab3d
    L_1001ab2e:
        cmp eax, 0x3
        jnz L_1001ab3d
        or byte ptr [esi + 0x4], 0x8
        jmp L_1001ab3d
    L_1001ab39:
        or byte ptr [esi + 0x4], 0x80
    L_1001ab3d:
        inc ebx
        cmp ebx, 0x3
        jl L_1001aade
        push eax
        mov eax, va_100d3780
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call dword ptr [iat_100230fc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    }
}
D3D_HOOK(0x1001a9ac, crt_init_handles_1001a9ac, "83 ec 44 53 55 56");

// Multibyte-Codepage setzen: Argument über 0x1001bc2d auflösen, gleich der aktuellen (0x100d2414): 0. Codepage aus der
// Tabelle 0x1002ac48 (je 0x30 Byte bis 0x1002ad38): deren Lead-Byte-Bereiche mit den Bits aus 0x1002ac40 in 0x100d2541,
// sonst über GetCPInfo (Lead-Bytes Bit 4, bei MaxCharSize > 1 alle Bytes 1 bis 0xfe Bit 8). Danach LCID 0x100d2644
// (0x1001bc77), 0x100d2420 bis 0x100d2428 und 0x1001bcd3. Codepage 0, oder GetCPInfo scheitert bei 0x100cab60 != 0:
// 0x1001bcaa und 0x1001bcd3, Rückgabe 0; scheitert GetCPInfo bei 0x100cab60 == 0: -1.
// FUNCTION: D3D 0x1001ba94
__declspec(naked) int __cdecl crt_setmbcp_1001ba94(int) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x18
        push ebx
        push esi
        push edi
        push dword ptr [ebp + 0x8]
        call dword ptr [va_1001bc2d]
        mov esi, eax
        pop ecx
        push eax
        mov eax, va_100d2414
        cmp esi, dword ptr [eax]
        pop eax
        mov dword ptr [ebp + 0x8], esi
        jz L_1001bc21
        xor ebx, ebx
        cmp esi, ebx
        jz L_1001bc17
        xor edx, edx
        mov eax, va_1002ac48
    L_1001bac8:
        cmp dword ptr [eax], esi
        jz L_1001bb3e
        add eax, 0x30
        inc edx
        push ecx
        mov ecx, va_1002ad38
        cmp eax, ecx
        pop ecx
        jc L_1001bac8
        lea eax, dword ptr [ebp - 0x18]
        push eax
        push esi
        call dword ptr [iat_100230a0]
        cmp eax, 0x1
        jnz L_1001bc0f
        push 0x40
        xor eax, eax
        pop ecx
        mov edi, va_100d2540
        cmp dword ptr [ebp - 0x18], 0x1
        push eax
        mov eax, va_100d2414
        mov dword ptr [eax], esi
        pop eax
        rep stosd
        stosb
        push eax
        mov eax, va_100d2644
        mov dword ptr [eax], ebx
        pop eax
        jbe L_1001bbfd
        cmp byte ptr [ebp - 0x12], 0x0
        jz L_1001bbd3
        lea ecx, dword ptr [ebp - 0x11]
    L_1001bb1b:
        mov dl, byte ptr [ecx]
        test dl, dl
        jz L_1001bbd3
        movzx eax, byte ptr [ecx - 0x1]
        movzx edx, dl
    L_1001bb2c:
        cmp eax, edx
        ja L_1001bbc7
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], 0x4
        pop ecx
        inc eax
        jmp L_1001bb2c
    L_1001bb3e:
        push 0x40
        xor eax, eax
        pop ecx
        mov edi, va_100d2540
        rep stosd
        lea esi, dword ptr [edx + edx*2]
        mov dword ptr [ebp - 0x4], ebx
        shl esi, 0x4
        stosb
        push eax
        mov eax, va_1002ac58
        lea ebx, dword ptr [eax + esi]
        pop eax
    L_1001bb5a:
        cmp byte ptr [ebx], 0x0
        mov ecx, ebx
        jz L_1001bb8d
    L_1001bb61:
        mov dl, byte ptr [ecx + 0x1]
        test dl, dl
        jz L_1001bb8d
        movzx eax, byte ptr [ecx]
        movzx edi, dl
        cmp eax, edi
        ja L_1001bb86
        mov edx, dword ptr [ebp - 0x4]
        push eax
        mov eax, va_1002ac40
        mov dl, byte ptr [eax + edx]
        pop eax
    L_1001bb7b:
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], dl
        pop ecx
        inc eax
        cmp eax, edi
        jbe L_1001bb7b
    L_1001bb86:
        inc ecx
        inc ecx
        cmp byte ptr [ecx], 0x0
        jnz L_1001bb61
    L_1001bb8d:
        inc dword ptr [ebp - 0x4]
        add ebx, 0x8
        cmp dword ptr [ebp - 0x4], 0x4
        jc L_1001bb5a
        mov eax, dword ptr [ebp + 0x8]
        push eax
        mov eax, va_100d242c
        mov dword ptr [eax], 0x1
        pop eax
        push eax
        push ecx
        mov ecx, va_100d2414
        mov dword ptr [ecx], eax
        pop ecx
        call dword ptr [va_1001bc77]
        push eax
        mov eax, va_1002ac4c
        lea esi, dword ptr [eax + esi]
        pop eax
        mov edi, va_100d2420
        movsd
        movsd
        pop ecx
        push ecx
        mov ecx, va_100d2644
        mov dword ptr [ecx], eax
        pop ecx
        movsd
        jmp L_1001bc1c
    L_1001bbc7:
        inc ecx
        inc ecx
        cmp byte ptr [ecx - 0x1], 0x0
        jnz L_1001bb1b
    L_1001bbd3:
        push 0x1
        pop eax
    L_1001bbd6:
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], 0x8
        pop ecx
        inc eax
        cmp eax, 0xff
        jc L_1001bbd6
        push esi
        call dword ptr [va_1001bc77]
        pop ecx
        push ecx
        mov ecx, va_100d2644
        mov dword ptr [ecx], eax
        pop ecx
        push eax
        mov eax, va_100d242c
        mov dword ptr [eax], 0x1
        pop eax
        jmp L_1001bc03
    L_1001bbfd:
        push eax
        mov eax, va_100d242c
        mov dword ptr [eax], ebx
        pop eax
    L_1001bc03:
        xor eax, eax
        mov edi, va_100d2420
        stosd
        stosd
        stosd
        jmp L_1001bc1c
    L_1001bc0f:
        push eax
        mov eax, va_100cab60
        cmp dword ptr [eax], ebx
        pop eax
        jz L_1001bc25
    L_1001bc17:
        call dword ptr [va_1001bcaa]
    L_1001bc1c:
        call dword ptr [va_1001bcd3]
    L_1001bc21:
        xor eax, eax
        jmp L_1001bc28
    L_1001bc25:
        or eax, 0xffffffff
    L_1001bc28:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001ba94, crt_setmbcp_1001ba94, "55 8b ec 83 ec 18");

// Multibyte-Tabellen leeren: 0x100d2540 (0x101 Byte), Codepage 0x100d2414, 0x100d242c, LCID 0x100d2644 und 0x100d2420
// bis 0x100d2428 auf 0.
// FUNCTION: D3D 0x1001bcaa
__declspec(naked) void __cdecl crt_mbctype_clear_1001bcaa() {
    __asm {
        push edi
        push 0x40
        pop ecx
        xor eax, eax
        mov edi, va_100d2540
        rep stosd
        stosb
        xor eax, eax
        mov edi, va_100d2420
        push ecx
        mov ecx, va_100d2414
        mov dword ptr [ecx], eax
        pop ecx
        push ecx
        mov ecx, va_100d242c
        mov dword ptr [ecx], eax
        pop ecx
        push ecx
        mov ecx, va_100d2644
        mov dword ptr [ecx], eax
        pop ecx
        stosd
        stosd
        stosd
        pop edi
        ret
    }
}
D3D_HOOK(0x1001bcaa, crt_mbctype_clear_1001bcaa, "57 6a 40 59 33 c0");

// Groß-/Kleinschreibung der Codepage 0x100d2414: mit GetCPInfo je Byte die Zeichenart über 0x1001ef5c und das
// Gegenstück über 0x1001ed0d (LCMapString 0x100/0x200, LCID 0x100d2644), Bit 0x10 bzw. 0x20 in 0x100d2541 und das
// Gegenstück nach 0x100d2440; Lead-Bytes und 0 zählen als Leerzeichen. Ohne GetCPInfo nur A-Z und a-z.
// FUNCTION: D3D 0x1001bcd3
__declspec(naked) void __cdecl crt_mbctype_case_tables_1001bcd3() {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x514
        lea eax, dword ptr [ebp - 0x14]
        push esi
        push eax
        push eax
        mov eax, va_100d2414
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call dword ptr [iat_100230a0]
        cmp eax, 0x1
        jnz L_1001be0c
        xor eax, eax
        mov esi, 0x100
    L_1001bcfd:
        mov byte ptr [ebp + eax*1 - 0x114], al
        inc eax
        cmp eax, esi
        jc L_1001bcfd
        mov al, byte ptr [ebp - 0xe]
        mov byte ptr [ebp - 0x114], 0x20
        test al, al
        jz L_1001bd4e
        push ebx
        push edi
        lea edx, dword ptr [ebp - 0xd]
    L_1001bd1c:
        movzx ecx, byte ptr [edx]
        movzx eax, al
        cmp eax, ecx
        ja L_1001bd43
        sub ecx, eax
        lea edi, dword ptr [ebp + eax*1 - 0x114]
        inc ecx
        mov eax, 0x20202020
        mov ebx, ecx
        shr ecx, 0x2
        rep stosd
        mov ecx, ebx
        and ecx, 0x3
        rep stosb
    L_1001bd43:
        inc edx
        inc edx
        mov al, byte ptr [edx - 0x1]
        test al, al
        jnz L_1001bd1c
        pop edi
        pop ebx
    L_1001bd4e:
        push 0x0
        lea eax, dword ptr [ebp - 0x514]
        push eax
        mov eax, va_100d2644
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        push eax
        mov eax, va_100d2414
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        push eax
        lea eax, dword ptr [ebp - 0x114]
        push esi
        push eax
        push 0x1
        call dword ptr [va_1001ef5c]
        push 0x0
        lea eax, dword ptr [ebp - 0x214]
        push eax
        mov eax, va_100d2414
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        push esi
        push eax
        lea eax, dword ptr [ebp - 0x114]
        push esi
        push eax
        push esi
        push eax
        mov eax, va_100d2644
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call dword ptr [va_1001ed0d]
        push 0x0
        lea eax, dword ptr [ebp - 0x314]
        push eax
        mov eax, va_100d2414
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        push esi
        push eax
        lea eax, dword ptr [ebp - 0x114]
        push esi
        push eax
        push 0x200
        push eax
        mov eax, va_100d2644
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call dword ptr [va_1001ed0d]
        add esp, 0x5c
        xor eax, eax
        lea ecx, dword ptr [ebp - 0x514]
    L_1001bdc9:
        mov dx, word ptr [ecx]
        test dl, 0x1
        jz L_1001bde7
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], 0x10
        pop ecx
        mov dl, byte ptr [ebp + eax*1 - 0x214]
    L_1001bddf:
        push ecx
        mov ecx, va_100d2440
        mov byte ptr [ecx + eax], dl
        pop ecx
        jmp L_1001be03
    L_1001bde7:
        test dl, 0x2
        jz L_1001bdfc
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], 0x20
        pop ecx
        mov dl, byte ptr [ebp + eax*1 - 0x314]
        jmp L_1001bddf
    L_1001bdfc:
        push ecx
        mov ecx, va_100d2440
        and byte ptr [ecx + eax], 0x0
        pop ecx
    L_1001be03:
        inc eax
        inc ecx
        inc ecx
        cmp eax, esi
        jc L_1001bdc9
        jmp L_1001be55
    L_1001be0c:
        xor eax, eax
        mov esi, 0x100
    L_1001be13:
        cmp eax, 0x41
        jc L_1001be31
        cmp eax, 0x5a
        ja L_1001be31
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], 0x10
        pop ecx
        mov cl, al
        add cl, 0x20
    L_1001be29:
        push edx
        mov edx, va_100d2440
        mov byte ptr [edx + eax], cl
        pop edx
        jmp L_1001be50
    L_1001be31:
        cmp eax, 0x61
        jc L_1001be49
        cmp eax, 0x7a
        ja L_1001be49
        push ecx
        mov ecx, va_100d2541
        or byte ptr [ecx + eax], 0x20
        pop ecx
        mov cl, al
        sub cl, 0x20
        jmp L_1001be29
    L_1001be49:
        push ecx
        mov ecx, va_100d2440
        and byte ptr [ecx + eax], 0x0
        pop ecx
    L_1001be50:
        inc eax
        cmp eax, esi
        jc L_1001be13
    L_1001be55:
        pop esi
        leave
        ret
    }
}
D3D_HOOK(0x1001bcd3, crt_mbctype_case_tables_1001bcd3, "55 8b ec 81 ec 14 05 00 00");

// Multibyte-Tabellen einmalig anlegen: 0x1001ba94(-3) (ANSI-Codepage), danach 0x100d2408 = 1.
// FUNCTION: D3D 0x1001be58
__declspec(naked) void __cdecl crt_mbctype_init_once_1001be58() {
    __asm {
        push eax
        mov eax, va_100d2408
        cmp dword ptr [eax], 0x0
        pop eax
        jnz L_1001be73
        push -0x3
        call dword ptr [va_1001ba94]
        pop ecx
        push eax
        mov eax, va_100d2408
        mov dword ptr [eax], 0x1
        pop eax
    L_1001be73:
        ret
    }
}
D3D_HOOK(0x1001be58, crt_mbctype_init_once_1001be58, "83 3d 08 24 0d 10 00");

// Zeichenarten über das Gebietsschema (Art, Text, Länge, Ziel, Codepage, lcid, Fehlerflag): beim ersten Aufruf
// feststellen, ob GetStringTypeW geht (0x100cad4c = 1) oder nur GetStringTypeA (= 2), sonst 0 zurück. A-Fall mit lcid
// (0: 0x100cad30). W-Fall: Text per MultiByteToWideChar (Codepage, 0: 0x100cad40; Fehlerflag setzt
// MB_ERR_INVALID_CHARS) in einen Stapelpuffer (_chkstk 0x100175e0, mit 0x100197b0 genullt), dann GetStringTypeW.
// SEH-Rahmen mit Handler 0x10020f00 und Scope-Tabelle 0x100237a8 (Direktwerte über Zellen). Seit #3175 zeigen die
// Zellen auf die eigenen Gegenstücke in crt_d3d_seh.cpp (Handler, Tabelle mit Filter und __except-Block 0x1001f059,
// der den Rest der Funktion als Kopie enthält).
// FUNCTION: D3D 0x1001ef5c
__declspec(naked) int __cdecl crt_getstringtype_1001ef5c(int, const uint8_t*, int, uint16_t*, int, int, int) {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push va_100237a8
        push va_10020f00
        mov eax, dword ptr fs:[0]
        push eax
        mov dword ptr fs:[0], esp
        sub esp, 0x18
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        mov eax, va_100cad4c
        mov eax, dword ptr [eax]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_1001efcb
        lea eax, dword ptr [ebp - 0x1c]
        push eax
        push 0x1
        pop esi
        push esi
        push va_10023788
        push esi
        call dword ptr [iat_10023140]
        test eax, eax
        jz L_1001efa9
        mov eax, esi
        jmp L_1001efc6
    L_1001efa9:
        lea eax, dword ptr [ebp - 0x1c]
        push eax
        push esi
        push va_10023784
        push esi
        push ebx
        call dword ptr [iat_10023110]
        test eax, eax
        jz L_1001f091
        push 0x2
        pop eax
    L_1001efc6:
        push ecx
        mov ecx, va_100cad4c
        mov dword ptr [ecx], eax
        pop ecx
    L_1001efcb:
        cmp eax, 0x2
        jnz L_1001eff4
        mov eax, dword ptr [ebp + 0x1c]
        cmp eax, ebx
        jnz L_1001efdc
        mov eax, va_100cad30
        mov eax, dword ptr [eax]
    L_1001efdc:
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        push eax
        call dword ptr [iat_10023110]
        jmp L_1001f093
    L_1001eff4:
        cmp eax, 0x1
        jnz L_1001f091
        cmp dword ptr [ebp + 0x18], ebx
        jnz L_1001f00a
        mov eax, va_100cad40
        mov eax, dword ptr [eax]
        mov dword ptr [ebp + 0x18], eax
    L_1001f00a:
        push ebx
        push ebx
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x20]
        neg eax
        sbb eax, eax
        and eax, 0x8
        inc eax
        push eax
        push dword ptr [ebp + 0x18]
        call dword ptr [iat_10023070]
        mov dword ptr [ebp - 0x20], eax
        cmp eax, ebx
        jz L_1001f091
        mov dword ptr [ebp - 0x4], ebx
        lea edi, dword ptr [eax + eax*1]
        mov eax, edi
        add eax, 0x3
        and al, 0xfc
        call dword ptr [va_100175e0]
        mov dword ptr [ebp - 0x18], esp
        mov esi, esp
        mov dword ptr [ebp - 0x24], esi
        push edi
        push ebx
        push esi
        call dword ptr [va_100197b0]
        add esp, 0xc
        jmp L_1001f060
    L_1001f060:
        or dword ptr [ebp - 0x4], 0xffffffff
        cmp esi, ebx
        jz L_1001f091
        push dword ptr [ebp - 0x20]
        push esi
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push 0x1
        push dword ptr [ebp + 0x18]
        call dword ptr [iat_10023070]
        cmp eax, ebx
        jz L_1001f091
        push dword ptr [ebp + 0x14]
        push eax
        push esi
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_10023140]
        jmp L_1001f093
    L_1001f091:
        xor eax, eax
    L_1001f093:
        lea esp, dword ptr [ebp - 0x34]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001ef5c, crt_getstringtype_1001ef5c, "55 8b ec 6a ff 68 a8 37 02 10");

// Handle-Tabelle freigeben: jeden Blockzeiger von 0x100d3680 bis vor 0x100d3780 ungleich 0 über 0x10018a43 freigeben
// und auf 0 setzen.
// FUNCTION: D3D 0x1001ab57
__declspec(naked) void __cdecl crt_close_handles_1001ab57() {
    __asm {
        push esi
        mov esi, va_100d3680
    L_1001ab5d:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_1001ab6d
        push eax
        call dword ptr [va_10018a43]
        and dword ptr [esi], 0x0
        pop ecx
    L_1001ab6d:
        add esi, 0x4
        push eax
        mov eax, va_100d3780
        cmp esi, eax
        pop eax
        jl L_1001ab5d
        pop esi
        ret
    }
}
D3D_HOOK(0x1001ab57, crt_close_handles_1001ab57, "56 be 80 36 0d 10");

// Heap abbauen: Modus 0x100d37a4 == 3: je Region (0x100d3794 Stück, Feld 0x100d3798, 0x14 Byte je Eintrag) den
// Speicher +0xc mit VirtualFree (erst MEM_DECOMMIT 1 MB, dann MEM_RELEASE) und den Block +0x10 per HeapFree,
// danach das Feld selbst. Modus 2: Ring ab 0x10028978, Speicher +0x10 jedes Knotens mit VirtualFree(MEM_RELEASE).
// Am Ende HeapDestroy(0x100d37a0), dessen Ergebnis in EAX bleibt.
// FUNCTION: D3D 0x100199f5
__declspec(naked) int __cdecl crt_heap_term_100199f5() {
    __asm {
        mov eax, va_100d37a4
        mov eax, dword ptr [eax]
        push esi
        cmp eax, 0x3
        push edi
        jnz L_10019a67
        push ebx
        xor ebx, ebx
        push eax
        mov eax, va_100d3794
        cmp dword ptr [eax], ebx
        pop eax
        push ebp
        mov ebp, iat_100230d8
        jle L_10019a53
        mov eax, va_100d3798
        mov eax, dword ptr [eax]
        mov edi, iat_100230ec
        lea esi, dword ptr [eax + 0xc]
    L_10019a21:
        push 0x4000
        push 0x100000
        push dword ptr [esi]
        call edi
        push 0x8000
        push 0x0
        push dword ptr [esi]
        call edi
        push dword ptr [esi + 0x4]
        push 0x0
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call ebp
        add esi, 0x14
        inc ebx
        push eax
        mov eax, va_100d3794
        cmp ebx, dword ptr [eax]
        pop eax
        jl L_10019a21
    L_10019a53:
        push eax
        mov eax, va_100d3798
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        push 0x0
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call ebp
        pop ebp
        pop ebx
        jmp L_10019a8e
    L_10019a67:
        cmp eax, 0x2
        jnz L_10019a8e
        mov edi, va_10028978
        mov esi, edi
    L_10019a73:
        mov eax, dword ptr [esi + 0x10]
        test eax, eax
        jz L_10019a88
        push 0x8000
        push 0x0
        push eax
        call dword ptr [iat_100230ec]
    L_10019a88:
        mov esi, dword ptr [esi]
        cmp esi, edi
        jnz L_10019a73
    L_10019a8e:
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        xchg eax, dword ptr [esp]
        call dword ptr [iat_100230e4]
        pop edi
        pop esi
        ret
    }
}
D3D_HOOK(0x100199f5, crt_heap_term_100199f5, "a1 a4 37 0d 10 56");
