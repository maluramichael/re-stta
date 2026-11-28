// Eingabe BTINPUT: Auf- und Abbau. Beleg: ghidra/dump.py 0x533590 0x5335e0 0x532d90 0x532dd0 0x533800 0x533780
// 0x533b10, Beschreibung in docs/eingabe.md.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
void*& g_dinput = re::global<void*>(0x5bc1dc);
void* (&g_devices)[3] = re::global<void* [3]>(0x5bc1e0);
int& g_device_count = re::global<int>(0x5bc1ec);
uint8_t& g_input_listeners = re::global<uint8_t>(0x5bc1f0);
int& unk_5bc1f8 = re::global<int>(0x5bc1f8);
int& g_app_active = re::global<int>(0x5ac968);

auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const get_instance = re::orig<HINSTANCE __cdecl()>(0x533ad0);
auto* const input_create_mouse = re::orig<int __cdecl()>(0x533180);
auto* const input_create_keyboard = re::orig<int __cdecl()>(0x5332f0);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_first = re::orig<uint8_t* __cdecl(void* list)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
// Import-Thunk der Exe auf DINPUT.dll!DirectInputCreateEx (die einzige Funktion, die sie dort importiert)
auto* const dinput_create_ex =
    re::orig<HRESULT __stdcall(HINSTANCE, DWORD version, const void* iid, void** out, void* outer)>(0x559966);
const void* const kIidDirectInput7 = reinterpret_cast<const void*>(0x55d0f0);

void com_release(void* obj) {
    auto vtbl = *static_cast<uint8_t**>(obj);
    (*reinterpret_cast<ULONG(__stdcall**)(void*)>(vtbl + 0x8))(obj);
}
}  // namespace

// FUNCTION: STTA 0x533b10
int __cdecl app_is_active() {
    return g_app_active;
}
RE_HOOK(0x533b10, app_is_active, "a1 68 c9 5a 00 c3");

// FUNCTION: STTA 0x533800
void __cdecl input_register_device(void* device) {
    g_devices[g_device_count++] = device;
}
RE_HOOK(0x533800, input_register_device, "a1 ec c1 5b 00 8b 4c 24 04 89 0c 85 e0 c1 5b 00");

// FUNCTION: STTA 0x533780
void __cdecl input_listener_free(void* listener) {
    list_remove(listener);
    heap_free(listener);
}
RE_HOOK(0x533780, input_listener_free, "56 8b 74 24 08 56");

// DirectInput 7 anlegen, dann Maus und Tastatur. 1 auch dann, wenn ein Gerät fehlt.
// FUNCTION: STTA 0x532d90
int __cdecl input_create_all() {
    if (dinput_create_ex(get_instance(), 0x700, kIidDirectInput7, &g_dinput, nullptr) != 0) return 0;
    input_create_mouse();
    input_create_keyboard();
    return 1;
}
RE_HOOK(0x532d90, input_create_all, "6a 00 68 dc c1 5b 00 68 f0 d0 55 00");

// FUNCTION: STTA 0x532dd0
void __cdecl input_release_devices() {
    for (int i = 0; i < g_device_count; ++i) {
        auto* d = static_cast<uint8_t*>(g_devices[i]);
        if (!d) continue;
        void*& dev = *reinterpret_cast<void**>(d + 0x278);
        if (dev) {
            com_release(dev);
            dev = nullptr;
        }
    }
    if (g_dinput) {
        com_release(g_dinput);
        g_dinput = nullptr;
    }
}
RE_HOOK(0x532dd0, input_release_devices, "57 33 ff e8 18 0a 00 00");

// FUNCTION: STTA 0x533590
int __cdecl input_init() {
    bt_log("BTINPUT: Initialising....\n");
    g_devices[0] = g_devices[1] = g_devices[2] = nullptr;
    g_device_count = 0;
    list_init(&g_input_listeners);
    unk_5bc1f8 = 1;
    return input_create_all() != 0;
}
RE_HOOK(0x533590, input_init, "68 2c c9 5a 00 e8 66 e8 ff ff 33 c0");

// Gibt Geräte und Empfänger frei. Die Geräteanzahl bleibt stehen (wie im Original), input_init setzt sie zurück.
// FUNCTION: STTA 0x5335e0
void __cdecl input_shutdown() {
    bt_log("BTINPUT: Deinitialising....\n");
    input_release_devices();
    for (int i = 0; i < g_device_count; ++i) {
        if (g_devices[i]) {
            heap_free(g_devices[i]);
            g_devices[i] = nullptr;
        }
    }
    for (uint8_t* l = list_first(&g_input_listeners); l;) {
        uint8_t* next = list_next(&g_input_listeners, l);
        input_listener_free(l);
        l = next;
    }
}
RE_HOOK(0x5335e0, input_shutdown, "56 57 68 48 c9 5a 00");
