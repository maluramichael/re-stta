// Engine- und Spielstart. Beleg: ghidra/dump.py 0x533910 0x401e70 0x402480, Beschreibung in docs/start-und-schleife.md.
#include "re.h"

#include <windows.h>
#include <direct.h>
#include <objbase.h>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "winmm.lib")

namespace {

int& g_quit_requested = re::global<int>(0x5bc834);
uint32_t& g_frame_start_ms = re::global<uint32_t>(0x5bc310);     // timeGetTime am Frame-Anfang (frame_stats_update)
void*& unk_5bc314 = re::global<void*>(0x5bc314);                 // System "System" (FSyncs, Anim, PDisplays, DORender)
void*& unk_5bc318 = re::global<void*>(0x5bc318);                 // System "DObject system"
void*& unk_5b18a4 = re::global<void*>(0x5b18a4);                 // Objekt aus sub_5351e0(Fenster), in game_shutdown freigegeben

// Floats als Bitmuster wie im Original: 0x7f7fffff = FLT_MAX, 0x3d088889 = 1/30 (Frame-Schritt?)
void set_engine_timing() {
    re::global<uint32_t>(0x5bc830) = 0;
    re::global<uint32_t>(0x5bc824) = 0x7f7fffff;
    re::global<uint32_t>(0x5bc300) = 0;
    re::global<uint32_t>(0x5bc82c) = 0;
    g_frame_start_ms = timeGetTime();
    re::global<uint32_t>(0x5bc304) = 0x3d088889;
    re::global<uint32_t>(0x5bca48) = 0;
    re::global<uint32_t>(0x5bc308) = 0x3d088889;
    re::global<uint32_t>(0x5bca4c) = 0x3d088889;
    re::global<uint32_t>(0x5bc30c) = 0x3d088889;
    re::global<uint32_t>(0x5bc820) = 0;
}

auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const set_working_directory = re::orig<void __cdecl(const char*)>(0x533b60);
auto* const heap_pools_init = re::orig<void __cdecl(int)>(0x532870);  // SPW-Pools anlegen
// Zufall und Zeit über die CRT der Exe: rand() im Originalcode nutzt deren Zustand.
auto* const crt_time = re::orig<int __cdecl(int*)>(0x54d80d);
auto* const crt_srand = re::orig<void __cdecl(unsigned)>(0x54e0b5);
// Markiert einen Abschnitt in der [BTPROFILE]-Ausgabe ("ROOT: Sound Init", "START", ...)
auto* const profile_checkpoint = re::orig<void __cdecl(const char*)>(0x534c10);

auto* const sub_533b00 = re::orig<void __cdecl(int)>(0x533b00);
auto* const sub_531b90 = re::orig<void __cdecl(int)>(0x531b90);
auto* const sub_533ac0 = re::orig<void __cdecl(HINSTANCE)>(0x533ac0);
auto* const sub_533ae0 = re::orig<void __cdecl(int)>(0x533ae0);
auto* const profile_init = re::orig<int __cdecl()>(0x534800);
auto* const system_create = re::orig<void* __cdecl(int count, const char* name)>(0x5348c0);
auto* const system_set_phase_name = re::orig<void __cdecl(void* system, int index, const char* name)>(0x534bc0);
auto* const sub_533590 = re::orig<int __cdecl()>(0x533590);
auto* const always_true = re::orig<int __cdecl()>(0x5383d0);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);

auto* const sub_401700 = re::orig<void __cdecl()>(0x401700);  // ruft locale_set_language
auto* const sub_401a70 = re::orig<void __cdecl()>(0x401a70);  // ruft locale_set_language (Registry-Sprache?)
auto* const sub_401fe0 = re::orig<int __cdecl()>(0x401fe0);
auto* const sub_401e50 = re::orig<void __cdecl()>(0x401e50);  // Aufräumen bei Fehlschlag
auto* const reinstall_message = re::orig<void __cdecl()>(0x401e30);
auto* const sub_4f3ab0 = re::orig<int __cdecl()>(0x4f3ab0);
auto* const sound_close = re::orig<void __cdecl()>(0x4f4010);
auto* const sub_4013e0 = re::orig<void* __cdecl()>(0x4013e0);
auto* const sub_5351e0 = re::orig<void* __cdecl(HWND, void*)>(0x5351e0);  // zweites Argument: Ergebnis von sub_4013e0
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const sub_4010f0 = re::orig<void __cdecl(void*)>(0x4010f0);
auto* const main_window_center = re::orig<void __cdecl()>(0x403a20);
auto* const profile_clock_reset = re::orig<void __cdecl()>(0x534bf0);
auto* const sub_402580 = re::orig<int __cdecl()>(0x402580);

struct Size {
    int width, height;
};
// Funktionstabelle des Renderers (aus D3D.dll, siehe docs/renderer.md); +0x1c: Treiber neu einrichten.
using DriverReinit = int __cdecl(void* handle, Size* size, HWND window, int flags);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);

}  // namespace

// FUNCTION: STTA 0x533910
int __cdecl engine_init(HINSTANCE instance) {
    if (FAILED(CoInitialize(nullptr))) return 0;
    int now = 0;
    crt_time(&now);
    crt_srand(static_cast<unsigned>(now));
    g_quit_requested = 0;
    sub_533b00(1);
    sub_531b90(0);
    heap_pools_init(0);
    sub_533ac0(instance);
    sub_533ae0(0);
    char cwd[MAX_PATH];
    set_working_directory(_getcwd(cwd, MAX_PATH));
    if (!profile_init()) return 0;
    void* system = system_create(4, "System");
    unk_5bc314 = system;
    if (!system) return 0;
    system_set_phase_name(system, 0, "FSyncs");
    system_set_phase_name(system, 1, "Anim");
    system_set_phase_name(system, 2, "PDisplays");
    system_set_phase_name(system, 3, "DORender");
    unk_5bc318 = system_create(1, "DObject system");
    if (!unk_5bc318 || !sub_533590() || !always_true()) return 0;
    set_engine_timing();
    frame_stats_warmup();
    return 1;
}
RE_HOOK(0x533910, engine_init, "81 ec 0c 01 00 00 6a 00 ff 15 dc c2 55 00");

// Rest des Vorladens: nur noch zwei Log-Zeilen um eine leere Zeitmessung (Dauer in Sekunden, float * 0.001f wie
// unter der 24-Bit-FPU). Immer 1.
// FUNCTION: STTA 0x402480
int __cdecl precache_non_terrain() {
    bt_log(">> Begin non-terrain precaching...\n");
    const DWORD start = timeGetTime();
    const DWORD took = timeGetTime() - start;
    bt_log("<< End non-terrain precaching  [Took %.2f seconds]......\n",
           static_cast<double>(static_cast<float>(static_cast<double>(took) * 0.001f)));
    return 1;
}
RE_HOOK(0x402480, precache_non_terrain, "83 ec 08 56 57 68 c8 06 56 00");

// FUNCTION: STTA 0x401e70
int __cdecl game_init() {
    bt_log("STMAIN: Initialising game...\n");
    sub_401700();
    sub_401a70();
    always_true();
    if (sub_401fe0() != 1) {
        sub_401e50();
        return 0;
    }
    if (!sub_4f3ab0()) return 0;
    sound_close();
    profile_checkpoint("ROOT: Sound Init");
    void* p = sub_4013e0();
    if (!p) {
        sub_401e50();
        return 0;
    }
    unk_5b18a4 = sub_5351e0(get_main_window(), p);
    if (!unk_5b18a4) {
        sub_401e50();
        return 0;
    }
    sub_4010f0(sub_402450());
    bt_log("Changing to default resolution of %dx%d for the front end.", 640, 480);
    Size size{640, 480};
    auto* reinit = *reinterpret_cast<DriverReinit**>(renderer_table() + 0x1c);
    if (reinit(sub_402450(), &size, get_main_window(), 0x83) != 1) {
        bt_fatal("Unable to reinitialise the driver!\n");
        sub_401e50();
        return 0;
    }
    main_window_center();
    profile_clock_reset();
    profile_checkpoint("START");
    precache_non_terrain();
    profile_checkpoint("PRECACHE");
    main_window_center();
    ShowWindow(get_main_window(), re::background_mode() ? SW_SHOWNOACTIVATE : SW_SHOWDEFAULT);
    // ABWEICHUNG nur im Testmodus: hinter alle anderen Fenster, damit nebenher gearbeitet werden kann
    if (re::background_mode())
        SetWindowPos(get_main_window(), HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (sub_402580() != 1) {
        reinstall_message();
        return 0;
    }
    profile_checkpoint("CREATEGAME");
    bt_log("STMAIN: Game initialisation successfull.\n");
    return 1;
}
RE_HOOK(0x401e70, game_init, "83 ec 14 68 20 06 56 00 e8 83 ff 12 00");
