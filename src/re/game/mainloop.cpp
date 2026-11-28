// Frame der Hauptschleife und Herunterfahren. Beleg: ghidra/dump.py 0x402240 0x402100 0x533aa0,
// Beschreibung in docs/start-und-schleife.md.
#include "re.h"

#include <windows.h>
#include <objbase.h>

#pragma comment(lib, "ole32.lib")

namespace {

int& unk_5b18a8 = re::global<int>(0x5b18a8);   // != 0: Phasenblock im Frame wird übersprungen (Bedeutung offen)
void*& unk_5b18a4 = re::global<void*>(0x5b18a4);

auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const app_quit_requested = re::orig<int __cdecl()>(0x533f70);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const locale_free = re::orig<void __cdecl()>(0x401910);
auto* const input_poll = re::orig<void __cdecl()>(0x533660);      // Maus und Tastatur lesen (Maus 0x532e30)
auto* const heap_pools_free = re::orig<void __cdecl()>(0x532b70);  // gibt alle SPW-Pools frei
// Profiler-Klammer: sub_534a80(sub_533fe0(0), n) ... sub_534ab0(sub_533fe0(0), n), vermutlich [BTPROFILE]
auto* const sub_533fe0 = re::orig<void* __cdecl(int)>(0x533fe0);
auto* const sub_534a80 = re::orig<void __cdecl(void*, int)>(0x534a80);
auto* const sub_534ab0 = re::orig<void __cdecl(void*, int)>(0x534ab0);
auto* const sub_537f60 = re::orig<void __cdecl()>(0x537f60);  // nach jeder Phase des Frames
auto* const sub_533d10 = re::orig<void __cdecl()>(0x533d10);
auto* const sub_537790 = re::orig<void __cdecl()>(0x537790);
auto* const sub_5377d0 = re::orig<void __cdecl()>(0x5377d0);
auto* const sub_5376d0 = re::orig<void __cdecl()>(0x5376d0);
auto* const sub_536ad0 = re::orig<void __cdecl()>(0x536ad0);
auto* const sub_537040 = re::orig<void __cdecl()>(0x537040);
auto* const sub_536d20 = re::orig<void __cdecl()>(0x536d20);
auto* const sub_536a50 = re::orig<void __cdecl()>(0x536a50);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const sub_536b70 = re::orig<void __cdecl()>(0x536b70);
auto* const sub_533f30 = re::orig<int __cdecl()>(0x533f30);
auto* const sub_536630 = re::orig<void __cdecl(int)>(0x536630);
auto* const sub_533f80 = re::orig<int __cdecl(int*)>(0x533f80);
auto* const sub_5361e0 = re::orig<void __cdecl()>(0x5361e0);
auto* const sub_533fd0 = re::orig<void __cdecl(int)>(0x533fd0);
auto* const global_5b1b24_release = re::orig<void __cdecl()>(0x402d10);
auto* const sub_534d20 = re::orig<void __cdecl(void*)>(0x534d20);
auto* const sub_4014d0 = re::orig<void __cdecl(int)>(0x4014d0);
auto* const main_window_destroy = re::orig<void __cdecl()>(0x402190);
auto* const sub_534020 = re::orig<void __cdecl(const char*)>(0x534020);
auto* const sub_534060 = re::orig<void __cdecl(const char*)>(0x534060);
auto* const sub_5340a0 = re::orig<void __cdecl(const char*)>(0x5340a0);
auto* const sub_5335e0 = re::orig<void __cdecl()>(0x5335e0);
auto* const sub_531da0 = re::orig<void __cdecl()>(0x531da0);

bool quit() {
    return app_quit_requested() == 1;
}

// Eine Phase, danach sub_537f60; true, wenn danach beendet werden soll.
bool phase(void(__cdecl* f)()) {
    f();
    sub_537f60();
    return quit();
}

}  // namespace

// Ein Frame: feste Folge von Engine-Phasen, nach jeder Phase Abbruch, wenn das Programm beendet wird.
// FUNCTION: STTA 0x402240
void __cdecl game_frame() {
    int handle;  // im Original ebenfalls nicht initialisiert, nur genutzt, wenn sub_533f80 ihn setzt
    sub_533d10();
    if (quit()) return;
    sub_537790();
    sub_5377d0();
    sub_537f60();
    if (quit() || quit()) return;  // das Original fragt hier zweimal
    if (phase(input_poll)) return;
    sub_534a80(sub_533fe0(0), 1);
    sub_5376d0();
    sub_534ab0(sub_533fe0(0), 1);
    sub_537f60();
    if (quit()) return;
    sub_534a80(sub_533fe0(0), 1);
    if (!unk_5b18a8) {
        if (phase(sub_536ad0) || phase(sub_537040) || phase(sub_536d20) || phase(sub_536a50) ||
            phase(engine_noop) || phase(sub_536b70)) {
            return;
        }
        sub_536630(sub_533f30());
    }
    sub_534ab0(sub_533fe0(0), 1);
    int got = sub_533f80(&handle);
    sub_534a80(sub_533fe0(0), 2);
    sub_5361e0();
    sub_534ab0(sub_533fe0(0), 2);
    if (got) sub_533fd0(handle);
    sub_537f60();
    app_quit_requested();
}
RE_HOOK(0x402240, game_frame, "51 e8 ca 1a 13 00 e8 25 1d 13 00 83 f8 01");

// FUNCTION: STTA 0x402100
void __cdecl game_shutdown() {
    bt_log("STMAIN: Deinitialising game...\n");
    global_5b1b24_release();
    if (IsWindow(get_main_window())) ShowWindow(get_main_window(), SW_HIDE);
    if (void* obj = unk_5b18a4) {
        int inner = *reinterpret_cast<int*>(static_cast<uint8_t*>(obj) + 0x70);
        sub_534d20(obj);
        unk_5b18a4 = nullptr;
        if (inner) sub_4014d0(inner);
    }
    main_window_destroy();
    engine_noop();
    locale_free();
    sub_534020(nullptr);
    sub_534060(nullptr);
    sub_5340a0(nullptr);
    bt_log("STMAIN: Game Deinitialisation successfull.\n");
}
RE_HOOK(0x402100, game_shutdown, "68 6c 06 56 00 e8 f6 fc 12 00 83 c4 04");

// FUNCTION: STTA 0x533aa0
void __cdecl engine_shutdown() {
    engine_noop();
    sub_5335e0();
    engine_noop();
    heap_pools_free();
    sub_531da0();
    CoUninitialize();
}
RE_HOOK(0x533aa0, engine_shutdown, "e8 1b bb 00 00 e8 36 fb ff ff e8 11 bb 00 00");
