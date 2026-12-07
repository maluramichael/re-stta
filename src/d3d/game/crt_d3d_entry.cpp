// Startcode, DllMain, Innenseiten der Exporte und Import-Thunks der D3D.dll, nachgebaut aus der Disassembly, Beleg
// ghidra/dump.py <adresse> --modul D3D. Ablauf beim Laden: entry 0x100185c3 ruft _CRT_INIT 0x1001850b (Heap,
// Kommandozeile, Umgebung, Handles, Initialisierer) und danach DllMain 0x10003ed0; beim Entladen umgekehrt.
// Im Image-Betrieb ruft src/d3d/hook.cpp entry selbst (nach den Hooks), im Weg über D3D_orig.dll läuft der
// Original-Startcode noch im LoadLibraryA, die Nachbauten hier dann nur beim Entladen.
// Nicht nachgebaut: 0x1001c1ce und 0x1001c378 (x87-Fragmente, nur aus Code ohne Ghidra-Funktion bei 0x1001c08e und
// 0x1001c0c1 erreicht; 0x1001c1ce springt nach 0x1001c180 vor den eigenen Anfang und arbeitet im Rahmen des Aufrufers).
#include "../hook.h"

#include <cstdint>

namespace {

// Startcode der CRT (Zählung der Anmeldungen, Versionsangaben, Kommandozeile, Umgebung)
int& g_attach_count_100cab10() {
    return d3d::global<int>(0x100cab10);
}
uint32_t& g_osver_100cab70() {
    return d3d::global<uint32_t>(0x100cab70);
}
uint32_t& g_winver_100cab74() {
    return d3d::global<uint32_t>(0x100cab74);
}
uint32_t& g_winmajor_100cab78() {
    return d3d::global<uint32_t>(0x100cab78);
}
uint32_t& g_winminor_100cab7c() {
    return d3d::global<uint32_t>(0x100cab7c);
}
char*& g_cmdline_100d37a8() {
    return d3d::global<char*>(0x100d37a8);
}
void*& g_env_block_100cab14() {
    return d3d::global<void*>(0x100cab14);
}
int& g_exit_flag_100caba8() {
    return d3d::global<int>(0x100caba8);
}
// Optionale Vorschaltfunktion vor _CRT_INIT (wie DllMain aufgerufen), in dieser DLL nie gesetzt (0).
using RawDllMain = int(__stdcall*)(void*, int, void*);
RawDllMain& g_raw_dllmain_100d37ac() {
    return d3d::global<RawDllMain>(0x100d37ac);
}
uint32_t& g_hinstance_10037ee8() {
    return d3d::global<uint32_t>(0x10037ee8);
}

auto crt_heap_init_10019998() {
    return d3d::orig<int __cdecl(int)>(0x10019998);
}
auto crt_env_strings_1001d596() {
    return d3d::orig<void* __cdecl()>(0x1001d596);
}
auto crt_init_handles_1001a9ac() {
    return d3d::orig<void __cdecl()>(0x1001a9ac);
}
auto crt_setup_argv_1001d349() {
    return d3d::orig<void __cdecl()>(0x1001d349);
}
auto crt_setup_environ_1001d290() {
    return d3d::orig<void __cdecl()>(0x1001d290);
}
auto crt_run_initializers_1001bf65() {
    return d3d::orig<void __cdecl()>(0x1001bf65);
}
auto crt_run_terminators_1001bfa3() {
    return d3d::orig<void __cdecl()>(0x1001bfa3);
}
auto crt_close_handles_1001ab57() {
    return d3d::orig<void __cdecl()>(0x1001ab57);
}
auto crt_heap_term_100199f5() {
    return d3d::orig<void __cdecl()>(0x100199f5);
}
auto get_data_10037ce4_10002af0() {
    return d3d::orig<void* __cdecl()>(0x10002af0);
}

}  // namespace

// DllMain der DLL: merkt hInstance bei DLL_PROCESS_ATTACH und DLL_THREAD_ATTACH, immer 1.
// FUNCTION: D3D 0x10003ed0
int __stdcall dll_main_10003ed0(void* hinst, int reason, void*) {
    if (reason == 1 || reason == 2) g_hinstance_10037ee8() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(hinst));
    return 1;
}
D3D_HOOK(0x10003ed0, dll_main_10003ed0, "8b 44 24 08 48 74 14 48 75 1b");

// _CRT_INIT: Anmelden (reason 1) legt Heap an (Fehlschlag: 0), zerlegt GetVersion, holt Kommandozeile und Umgebung,
// richtet Handles, argv, environ ein und ruft die Initialisierer. Abmelden (reason 0) nur bei Zähler > 0 (sonst 0):
// Terminatoren (wenn noch kein exit lief), Handles schließen, Heap freigeben. Andere Gründe: 1.
// FUNCTION: D3D 0x1001850b
int __stdcall crt_init_1001850b(void*, int reason, void*) {
    if (reason == 1) {
#pragma warning(suppress : 4996)  // GetVersion wie im Original
        g_osver_100cab70() = GetVersion();
        if (crt_heap_init_10019998()(0) == 0) return 0;
        const uint32_t ver = g_osver_100cab70();
        const uint32_t major = ver & 0xff;
        const uint32_t minor = (ver >> 8) & 0xff;
        g_osver_100cab70() = ver >> 16;
        g_winmajor_100cab78() = major;
        g_winminor_100cab7c() = minor;
        g_winver_100cab74() = (major << 8) + minor;
        g_cmdline_100d37a8() = GetCommandLineA();
        g_env_block_100cab14() = crt_env_strings_1001d596()();
        crt_init_handles_1001a9ac()();
        crt_setup_argv_1001d349()();
        crt_setup_environ_1001d290()();
        crt_run_initializers_1001bf65()();
        ++g_attach_count_100cab10();
        return 1;
    }
    if (reason != 0) return 1;
    if (g_attach_count_100cab10() <= 0) return 0;
    --g_attach_count_100cab10();
    if (g_exit_flag_100caba8() == 0) crt_run_terminators_1001bfa3()();
    crt_close_handles_1001ab57()();
    crt_heap_term_100199f5()();
    return 1;
}
D3D_HOOK(0x1001850b, crt_init_1001850b, "83 7c 24 08 01 75 7e");

// Einsprung der DLL: bei Anmelden zuerst (optionale Vorschaltfunktion und) _CRT_INIT, dann DllMain; scheitert DllMain
// beim Anmelden, meldet _CRT_INIT wieder ab. Beim Abmelden (0) und reason 3 erst DllMain, dann _CRT_INIT; bei 0
// ohne vorherige Anmeldung (Zähler 0) Ergebnis 0.
// FUNCTION: D3D 0x100185c3
int __stdcall dll_entry_100185c3(void* hinst, int reason, void* reserved) {
    if (reason == 0) {
        if (g_attach_count_100cab10() == 0) return 0;
    } else if (reason == 1 || reason == 2) {
        if (g_raw_dllmain_100d37ac() != nullptr && g_raw_dllmain_100d37ac()(hinst, reason, reserved) == 0) return 0;
        if (crt_init_1001850b(hinst, reason, reserved) == 0) return 0;
    }
    int result = dll_main_10003ed0(hinst, reason, reserved);
    if (reason == 1) {
        if (result != 0) return result;
        crt_init_1001850b(hinst, 0, reserved);
    }
    if (reason != 0 && reason != 3) return result;
    if (crt_init_1001850b(hinst, reason, reserved) == 0) result = 0;
    if (result != 0 && g_raw_dllmain_100d37ac() != nullptr) result = g_raw_dllmain_100d37ac()(hinst, reason, reserved);
    return result;
}
D3D_HOOK(0x100185c3, dll_entry_100185c3, "55 8b ec 53 8b 5d 08 56 8b 75 0c");

// Innenseite des Exports SPPD_GetRequirements (unser Export in d3d.cpp): Größe des Anzeige-Objekts, fest 0x3bc.
// FUNCTION: D3D 0x100033a0
int __cdecl sppd_get_requirements_100033a0() {
    return 0x3bc;
}
D3D_HOOK(0x100033a0, sppd_get_requirements_100033a0, "b8 bc 03 00 00 c3");

// Innenseite des Exports SPPD_DriverInfo (gerufen von 0x10001fe0): String-Ressource 1 der DLL nach buf, immer 1.
// FUNCTION: D3D 0x10003ea0
int __cdecl sppd_driver_info_10003ea0(char* buf, int size) {
    LoadStringA(reinterpret_cast<HINSTANCE>(static_cast<uintptr_t>(g_hinstance_10037ee8())), 1, buf, size);
    return 1;
}
D3D_HOOK(0x10003ea0, sppd_driver_info_10003ea0, "8b 44 24 08 8b 4c 24 04 8b 15 e8 7e 03 10");

// Innenseite des Exports SPPD_GetLastErrorString: Sprung nach 0x10002af0 (Zeiger auf den Fehlertext 0x10037ce4).
// FUNCTION: D3D 0x10003ec0
void* __cdecl sppd_get_last_error_string_10003ec0() {
    return get_data_10037ce4_10002af0()();
}
D3D_HOOK(0x10003ec0, sppd_get_last_error_string_10003ec0, "e9 2b ec ff ff");

// ---- Import-Thunks (jmp [IAT]): springen über den Inhalt der IAT, Register und Stapel unberührt.

namespace {

uint32_t iat_1002301c;  // DirectDrawEnumerateExA
uint32_t iat_10023018;  // DirectDrawCreateEx
uint32_t iat_10023144;  // RtlUnwind

void fill_cells_entry() {
    const intptr_t d = d3d::delta();
    iat_1002301c = *reinterpret_cast<const uint32_t*>(0x1002301c + d);
    iat_10023018 = *reinterpret_cast<const uint32_t*>(0x10023018 + d);
    iat_10023144 = *reinterpret_cast<const uint32_t*>(0x10023144 + d);
}
D3D_INIT(fill_cells_entry);

}  // namespace

// Einzeiliges __asm endet am Zeilenende; clang-format zöge die Klammer und die nächste Anweisung in die Zeile.
// clang-format off
// FUNCTION: D3D 0x100159e0
__declspec(naked) void thunk_directdraw_enumerate_ex_a_100159e0() {
    __asm jmp dword ptr [iat_1002301c]
}
D3D_HOOK(0x100159e0, thunk_directdraw_enumerate_ex_a_100159e0, "ff 25 1c 30 02 10");

// FUNCTION: D3D 0x100159e6
__declspec(naked) void thunk_directdraw_create_ex_100159e6() {
    __asm jmp dword ptr [iat_10023018]
}
D3D_HOOK(0x100159e6, thunk_directdraw_create_ex_100159e6, "ff 25 18 30 02 10");

// FUNCTION: D3D 0x10021a50
__declspec(naked) void thunk_rtl_unwind_10021a50() {
    __asm jmp dword ptr [iat_10023144]
}
D3D_HOOK(0x10021a50, thunk_rtl_unwind_10021a50, "ff 25 44 31 02 10");
// clang-format on
