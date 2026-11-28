// Eingabe BTINPUT: Geräte über DirectInput 7 anlegen und pro Frame abfragen. Beleg: ghidra/dump.py 0x533180
// 0x5332f0 0x533660 0x5337a0 0x5337f0, Mausfelder aus stta-community-patch/docs/testaufbau.md, Beschreibung in
// docs/eingabe.md.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "cursor.h"

namespace {

using Com = void**;  // COM-Objekt: erster Eintrag zeigt auf die vtable

// Aufruf einer COM-Methode über ihren Offset in der vtable (__stdcall, this zuerst).
template <class R, class... A>
R vcall(void* obj, int offset, A... args) {
    auto vtbl = *static_cast<uint8_t**>(obj);
    return (*reinterpret_cast<R(__stdcall**)(void*, A...)>(vtbl + offset))(obj, args...);
}
constexpr int kRelease = 0x08, kGetCapabilities = 0x0c, kSetDataFormat = 0x2c, kSetCooperativeLevel = 0x34,
              kGetDeviceInfo = 0x3c, kCreateDeviceEx = 0x24;

void*& g_dinput = re::global<void*>(0x5bc1dc);                // IDirectInput7
void* (&g_devices)[3] = re::global<void* [3]>(0x5bc1e0);      // BTINPUT-Geräte (Maus, Tastatur, ...)
int& g_device_count = re::global<int>(0x5bc1ec);
void*& g_main_heap = re::global<void*>(0x869d3c);
int& g_input_exclusive = re::global<int>(0x5ac65c);
uint8_t& g_input_listeners = re::global<uint8_t>(0x5bc1f0);    // Liste der Empfänger von Eingabeereignissen

auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const app_is_active = re::orig<int __cdecl()>(0x533b10);
auto* const dierr_string = re::orig<const char* __cdecl(HRESULT)>(0x54ce20);
auto* const input_register_device = re::orig<void __cdecl(void* device)>(0x533800);
auto* const input_read_devices = re::orig<void __cdecl()>(0x532e30);  // liest alle Geräte (Maus 0x532e30)
auto* const list_first = re::orig<uint8_t* __cdecl(void* list)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void* list, void* node)>(0x53bf90);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);

// GUIDs und Datenformate liegen in der Exe (.rdata): GUID_SysMouse/Keyboard, IID_IDirectInputDevice7A,
// c_dfDIMouse/c_dfDIKeyboard.
const void* const kGuidSysMouse = reinterpret_cast<const void*>(0x55d090);
const void* const kGuidSysKeyboard = reinterpret_cast<const void*>(0x55d080);
const void* const kIidDevice7 = reinterpret_cast<const void*>(0x55d0e0);
const void* const kFormatMouse = reinterpret_cast<const void*>(0x55d050);
const void* const kFormatKeyboard = reinterpret_cast<const void*>(0x55d068);

constexpr DWORD kNonExclusive = 0x2, kForeground = 0x4, kBackground = 0x8, kNoWinKey = 0x10;

// Felder der BTINPUT-Gerätestruktur (int-Indizes bzw. Byte-Offsets)
constexpr int kType = 0;              // 1 Maus, 2 Tastatur (zugleich Bitmaske für Empfänger)
constexpr int kOffCaps = 0x24c;       // DIDEVCAPS, dwSize 0x2c
constexpr int kOffDevice = 0x278;     // IDirectInputDevice7*
constexpr int kOffKeyIndex = 0x27c;   // Tastatur: welcher Puffer aktuell ist
constexpr int kOffKeyCur = 0x280, kOffKeyPrev = 0x284, kOffKeyBuf = 0x288;  // 2 x 256 Byte
constexpr int kMouseX = 0xa3, kMouseY = 0xa4, kMouseMinX = 0xab, kMouseMinY = 0xac, kMouseW = 0xad, kMouseH = 0xae;

template <class T>
T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}

// Gemeinsamer Ablauf beider Geräte; liefert die Struktur oder nullptr (Gerät dann freigegeben).
void* create_device(const void* guid, int type, int size, const void* format, DWORD coop, const char* err_create,
                    const char* err_format, const char* err_coop, bool keyboard_buffers) {
    void* dev = nullptr;
    if (vcall<HRESULT>(g_dinput, kCreateDeviceEx, guid, kIidDevice7, &dev, static_cast<void*>(nullptr)) != 0) {
        bt_log(err_create);
        return nullptr;
    }
    void* d = heap_alloc_zero(g_main_heap, size);
    if (!d) {
        bt_log("BTINPUT: (ERROR) Couldn't allocate memory for device!\n");
        vcall<ULONG>(dev, kRelease);
        return nullptr;
    }
    at<int>(d, kType) = type;
    vcall<HRESULT>(dev, kGetDeviceInfo, static_cast<uint8_t*>(d) + 8);
    at<DWORD>(d, kOffCaps) = 0x2c;
    at<void*>(d, kOffDevice) = dev;
    vcall<HRESULT>(dev, kGetCapabilities, static_cast<uint8_t*>(d) + kOffCaps);
    if (keyboard_buffers) {
        int k = at<int>(d, kOffKeyIndex);
        at<uint8_t*>(d, kOffKeyCur) = static_cast<uint8_t*>(d) + kOffKeyBuf + k * 256;
        at<uint8_t*>(d, kOffKeyPrev) = static_cast<uint8_t*>(d) + kOffKeyBuf + 0x100 - k * 256;
    }
    if (vcall<HRESULT>(dev, kSetDataFormat, format) != 0) {
        bt_log(err_format);
        heap_free(d);
        vcall<ULONG>(dev, kRelease);
        return nullptr;
    }
    if (HRESULT hr = vcall<HRESULT>(dev, kSetCooperativeLevel, get_main_window(), coop); hr != 0) {
        bt_log(err_coop, dierr_string(hr));
        heap_free(d);
        vcall<ULONG>(dev, kRelease);
        return nullptr;
    }
    return d;
}

// Testschalter STTA_RE_CLICK="x,y,frame": Spielcursor fest auf x,y (relativ zum Cursorbereich), im Frame
// "frame" linke Taste drücken, im nächsten loslassen. Für automatische Tests ohne echte Maus (tools/run.ps1).
// Felder: 0x9f gedrückte Tasten, 0xa0 neu gedrückt, 0xa1 losgelassen (Bit 0 = links).
void apply_test_click() {
    static int tx = -1, ty = -1, at_frame = -1, frame = 0;
    static bool parsed = false;
    if (!parsed) {
        parsed = true;
        char v[64] = {};
        size_t n = 0;
        getenv_s(&n, v, sizeof v, "STTA_RE_CLICK");
        if (sscanf_s(v, "%d,%d,%d", &tx, &ty, &at_frame) != 3) tx = -1;
        if (tx >= 0) re::log("Testklick: Cursor %d,%d, Klick in Frame %d\n", tx, ty, at_frame);
    }
    if (tx < 0) return;
    ++frame;
    for (int i = 0; i < g_device_count; ++i) {
        auto* dev = static_cast<int*>(g_devices[i]);
        if (!dev || dev[kType] != 1) continue;
        dev[kMouseX] = dev[kMouseMinX] + tx;
        dev[kMouseY] = dev[kMouseMinY] + ty;
        if (frame == at_frame) {
            dev[0x9f] |= 1;
            dev[0xa0] |= 1;
            re::log("Testklick: gedrückt bei %d,%d\n", dev[kMouseX], dev[kMouseY]);
        } else if (frame == at_frame + 1) {
            dev[0x9f] &= ~1;
            dev[0xa1] |= 1;
        }
    }
}

}  // namespace

// FUNCTION: STTA 0x5337f0
int __cdecl input_device_count() {
    return g_device_count;
}
RE_HOOK(0x5337f0, input_device_count, "a1 ec c1 5b 00 c3");

// FUNCTION: STTA 0x5337a0
void* __cdecl input_device_at(int index) {
    return g_devices[index];
}
RE_HOOK(0x5337a0, input_device_at, "8b 44 24 04 8b 04 85 e0 c1 5b 00 c3");

// ABWEICHUNG (Mausfix): Standard war exklusiv (5); hier nicht exklusiv, nur im Vordergrund (6), damit der
// Windows-Cursor sichtbar bleibt und der Spielcursor ihm folgen kann. Mit "nonexclusive" wie im Original 0xA.
// FUNCTION: STTA 0x533180
int __cdecl input_create_mouse() {
    DWORD coop = g_input_exclusive == 1 ? (kNonExclusive | kForeground) : (kNonExclusive | kBackground);
    void* d = create_device(kGuidSysMouse, 1, 700, kFormatMouse, coop,
                            "[INPUT] Unable to create a mouse device based on the system mouse!\n",
                            "BTINPUT: (ERROR) Failed to set device format for mouse!\n",
                            "BTINPUT: (ERROR) Failed to set co-operative level for mouse! - [%s]\n", false);
    if (!d) return 0;
    input_register_device(d);
    bt_log("[BTINPUT] Successfully added the system mouse!\n");
    return 1;
}
RE_HOOK(0x533180, input_create_mouse, "51 a1 dc c1 5b 00 56 8d 54 24 04");

// ABWEICHUNG: Standard war exklusiv ohne Windows-Taste (0x15); hier nicht exklusiv, Vordergrund, ohne
// Windows-Taste (0x16). Mit "nonexclusive" wie im Original 0xA.
// FUNCTION: STTA 0x5332f0
int __cdecl input_create_keyboard() {
    DWORD coop = g_input_exclusive == 1 ? (kNonExclusive | kForeground | kNoWinKey) : (kNonExclusive | kBackground);
    void* d = create_device(kGuidSysKeyboard, 2, 0x48c, kFormatKeyboard, coop,
                            "[INPUT] Unable to create a keybaord device based on the system keyboard!\n",
                            "BTINPUT: (ERROR) Failed to set device format for keyboard!\n",
                            "BTINPUT: (ERROR) Failed to set co-operative level for keyboard! - [%s]\n", true);
    if (!d) return 0;
    input_register_device(d);
    bt_log("[BTINPUT] Successfully added the system keyboard!\n");
    return 1;
}
RE_HOOK(0x5332f0, input_create_keyboard, "51 a1 dc c1 5b 00 56 8d 54 24 04");

// Pro Frame: Geräte lesen, Ereignisse an die Empfänger verteilen.
// ABWEICHUNG (Mausfix): Nach dem Lesen folgt der Spielcursor dem Windows-Cursor im Fenster (das Original rechnet
// rohe DirectInput-Deltas, mit Zeigerbeschleunigung x2/x4, auf heutigen Mäusen unbedienbar), und der
// Windows-Cursor wird nicht mehr in die Fenstermitte gesetzt.
// FUNCTION: STTA 0x533660
void __cdecl input_poll() {
    input_read_devices();
    HWND window = get_main_window();
    POINT pt;
    RECT rc;
    for (int i = 0; i < input_device_count(); ++i) {
        auto* dev = static_cast<int*>(input_device_at(i));
        if (!dev || dev[kType] != 1 || !window) continue;
        if (!GetCursorPos(&pt) || !ScreenToClient(window, &pt) || !GetClientRect(window, &rc)) continue;
        auto p = re::cursor_to_game(pt.x, pt.y, rc.right - rc.left, rc.bottom - rc.top, dev[kMouseMinX],
                                    dev[kMouseMinY], dev[kMouseW], dev[kMouseH]);
        dev[kMouseX] = p.x;
        dev[kMouseY] = p.y;
        static const bool trace = [] {
            char v[64] = {};
            size_t n = 0;
            getenv_s(&n, v, sizeof v, "STTA_RE_TRACE");
            return std::strstr(v, "mouse") != nullptr;
        }();
        static int frame = 0;
        if (trace && ++frame % 60 == 0) {
            re::log("mouse: client %ld,%ld von %ldx%ld -> Spiel %d,%d (Bereich %d,%d %dx%d)\n", pt.x, pt.y,
                    rc.right - rc.left, rc.bottom - rc.top, p.x, p.y, dev[kMouseMinX], dev[kMouseMinY], dev[kMouseW],
                    dev[kMouseH]);
        }
    }
    apply_test_click();
    for (uint8_t* l = list_first(&g_input_listeners); l; l = list_next(&g_input_listeners, l)) {
        for (int i = 0; i < input_device_count(); ++i) {
            auto* dev = static_cast<uint32_t*>(input_device_at(i));
            if (dev && (*dev & at<uint32_t>(l, 0xc))) input_dispatch(at<int>(l, 0x10), 7, l, dev);
        }
    }
    if (app_is_active() == 1 && get_main_window()) SetCursor(nullptr);
}
RE_HOOK(0x533660, input_poll, "83 ec 10 56 e8 c7 f7 ff ff");
