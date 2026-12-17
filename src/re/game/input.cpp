// Eingabe BTINPUT: Geräte über DirectInput 7 anlegen und pro Frame abfragen. Beleg: ghidra/dump.py 0x533180
// 0x5332f0 0x533660 0x5337a0 0x5337f0, Mausfelder aus stta-community-patch/docs/testaufbau.md, Beschreibung in
// docs/eingabe.md.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "cursor.h"
#include "display_window.h"
#include "keys.h"
#include "mouse_scale.h"

namespace {

using Com = void**;  // COM-Objekt: erster Eintrag zeigt auf die vtable

// Aufruf einer COM-Methode über ihren Offset in der vtable (__stdcall, this zuerst).
template <class R, class... A>
R vcall(void* obj, int offset, A... args) {
    auto vtbl = *static_cast<uint8_t**>(obj);
    return (*reinterpret_cast<R(__stdcall**)(void*, A...)>(vtbl + offset))(obj, args...);
}
constexpr int kRelease = 0x08, kGetCapabilities = 0x0c, kSetDataFormat = 0x2c, kSetCooperativeLevel = 0x34,
              kGetDeviceInfo = 0x3c, kCreateDeviceEx = 0x24, kAcquire = 0x1c, kGetDeviceState = 0x24, kPoll = 0x64;

void*& g_dinput = re::global<void*>(0x5bc1dc);            // IDirectInput7
void* (&g_devices)[3] = re::global<void* [3]>(0x5bc1e0);  // BTINPUT-Geräte (Maus, Tastatur, ...)
int& g_device_count = re::global<int>(0x5bc1ec);
void*& g_main_heap = re::global<void*>(0x869d3c);
int& g_input_exclusive = re::global<int>(0x5ac65c);
uint8_t& g_input_listeners = re::global<uint8_t>(0x5bc1f0);  // Liste der Empfänger von Eingabeereignissen

auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const app_is_active = re::orig<int __cdecl()>(0x533b10);
auto* const dierr_string = re::orig<const char* __cdecl(HRESULT)>(0x54ce20);
auto* const input_register_device = re::orig<void __cdecl(void* device)>(0x533800);
int& g_mouse_accel = re::global<int>(0x5bc1d8);  // 1: Windows-Zeigerbeschleunigung und -geschwindigkeit anwenden
auto* const frame_start_seconds = re::orig<float __cdecl()>(0x533ec0);
auto* const list_first = re::orig<uint8_t* __cdecl(void* list)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void* list, void* node)>(0x53bf90);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);

// GUIDs liegen in der Exe (.rdata): GUID_SysMouse/Keyboard, IID_IDirectInputDevice7A.
const void* const kGuidSysMouse = reinterpret_cast<const void*>(0x55d090);
const void* const kGuidSysKeyboard = reinterpret_cast<const void*>(0x55d080);
const void* const kIidDevice7 = reinterpret_cast<const void*>(0x55d0e0);

// Datenformate c_dfDIMouse (0x55d050) und c_dfDIKeyboard (0x55d068) als eigene Kopie (#3175): Ihre Objektlisten
// liegen im Original in .text (0x559970, 0x5599e0, aus dinput.lib) und fehlen im Image mit gelöschtem .text
// (STTA_WIPE_TEXT=exe: SetDataFormat ohne Fehler, aber keine Maustasten). Werte 1:1 aus der Exe, die GUID-Zeiger
// zeigen weiter auf .rdata: X 0x55d0d0, Y 0x55d0c0, Z 0x55d0b0, Key 0x55d0a0.
struct ObjFormat {
    const void* guid;
    DWORD ofs, type, flags;
};
struct DataFormat {
    DWORD size, obj_size, flags, data_size, count;
    const ObjFormat* objs;
};
const void* guid_at(uint32_t a) {
    return reinterpret_cast<const void*>(static_cast<uintptr_t>(a));
}
const ObjFormat kMouseObjs[7] = {
    {guid_at(0x55d0d0), 0x0, 0x00ffff03, 0}, {guid_at(0x55d0c0), 0x4, 0x00ffff03, 0},
    {guid_at(0x55d0b0), 0x8, 0x80ffff03, 0}, {nullptr, 0xc, 0x00ffff0c, 0},
    {nullptr, 0xd, 0x00ffff0c, 0},           {nullptr, 0xe, 0x80ffff0c, 0},
    {nullptr, 0xf, 0x80ffff0c, 0},
};
const ObjFormat* keyboard_objs() {
    static ObjFormat objs[256];
    for (DWORD i = 0; i < 256; ++i) objs[i] = {guid_at(0x55d0a0), i, 0x8000000c | (i << 8), 0};
    return objs;
}
const DataFormat kMouseFormat = {0x18, 0x10, 0x2, 0x10, 7, kMouseObjs};
const DataFormat kKeyboardFormat = {0x18, 0x10, 0x2, 0x100, 0x100, keyboard_objs()};
const void* const kFormatMouse = &kMouseFormat;
const void* const kFormatKeyboard = &kKeyboardFormat;

constexpr DWORD kNonExclusive = 0x2, kForeground = 0x4, kBackground = 0x8, kNoWinKey = 0x10;

// Felder der BTINPUT-Gerätestruktur (int-Indizes bzw. Byte-Offsets)
constexpr int kType = 0;             // 1 Maus, 2 Tastatur (zugleich Bitmaske für Empfänger)
constexpr int kOffCaps = 0x24c;      // DIDEVCAPS, dwSize 0x2c
constexpr int kOffDevice = 0x278;    // IDirectInputDevice7*
constexpr int kOffKeyIndex = 0x27c;  // Tastatur: welcher Puffer aktuell ist
constexpr int kOffKeyCur = 0x280, kOffKeyPrev = 0x284, kOffKeyBuf = 0x288;  // 2 x 256 Byte
constexpr int kMouseX = 0xa3, kMouseY = 0xa4, kMouseMinX = 0xab, kMouseMinY = 0xac, kMouseW = 0xad, kMouseH = 0xae;

template <class T>
T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}

// ABWEICHUNG (#3316): Faktor der Rohbewegung für x und y aus HKCU\Software\re-stta\MouseSpeed (Prozent, 1 bis 1000,
// sonst mouse_scale.h), einmal gelesen und ins Log. Auch von input_create_mouse gerufen, damit die Zeile im
// Hintergrund-Modus (dort liest die Maus nie) im Log steht.
re::mouse::Scaler* mouse_scalers() {
    static re::mouse::Scaler s[2];
    static const bool init = [] {
        DWORD percent = re::mouse::kDefaultSpeedPercent, v = 0, size = sizeof v;
        HKEY k;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\re-stta", 0, KEY_READ, &k) == ERROR_SUCCESS) {
            if (RegQueryValueExA(k, "MouseSpeed", nullptr, nullptr, reinterpret_cast<BYTE*>(&v), &size) ==
                    ERROR_SUCCESS &&
                v >= 1 && v <= 1000)
                percent = v;
            RegCloseKey(k);
        }
        s[0].factor = s[1].factor = static_cast<float>(percent) / 100.0f;
        re::log("Maus: Rohbewegung mal %lu %% (HKCU\\Software\\re-stta\\MouseSpeed)\n", percent);
        return true;
    }();
    (void)init;
    return s;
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
// STTA_RE_CLICK=x,y,frame[;x,y,frame...]: Der Cursor steht auf dem nächsten noch ausstehenden Klick (nach dem
// letzten bleibt er dort), Drücken im Frame, Loslassen im Frame danach. Optionales viertes Feld: Tastenmaske wie in
// 0x9f (1 links, Standard; 2 rechts; 4 Mitte), z. B. 300,200,3000,2 für einen Rechtsklick.
void apply_test_click() {
    struct Click {
        int x, y, frame, mask = 1;
    };
    static std::vector<Click> clicks;
    static int frame = 0;
    static bool parsed = false;
    if (!parsed) {
        parsed = true;
        char v[1024] = {};
        size_t n = 0;
        getenv_s(&n, v, sizeof v, "STTA_RE_CLICK");
        for (char *ctx = nullptr, *part = strtok_s(v, ";", &ctx); part; part = strtok_s(nullptr, ";", &ctx)) {
            Click c;
            if (sscanf_s(part, "%d,%d,%d,%d", &c.x, &c.y, &c.frame, &c.mask) >= 3) {
                clicks.push_back(c);
                re::log("Testklick: Cursor %d,%d, Klick in Frame %d, Tasten %d\n", c.x, c.y, c.frame, c.mask);
            }
        }
    }
    if (clicks.empty()) return;
    ++frame;
    const Click* cur = &clicks.back();
    for (const Click& c : clicks) {
        if (c.frame + 1 >= frame) {
            cur = &c;
            break;
        }
    }
    const int tx = cur->x, ty = cur->y, at_frame = cur->frame, mask = cur->mask;
    // "Neu gedrückt" und "losgelassen" gelten ein Bild. Im Hintergrund liest niemand die Maus (Acquire scheitert),
    // darum löscht sie der Testschalter selbst, sonst löst jeder Knopf unter dem Cursor in jedem Bild aus.
    static int edges = 0;
    const int stale = edges;
    edges = frame == at_frame || frame == at_frame + 1 ? mask : 0;
    for (int i = 0; i < g_device_count; ++i) {
        auto* dev = static_cast<int*>(g_devices[i]);
        if (!dev || dev[kType] != 1) continue;
        dev[0xa0] &= ~stale;
        dev[0xa1] &= ~stale;
        dev[kMouseX] = dev[kMouseMinX] + tx;
        dev[kMouseY] = dev[kMouseMinY] + ty;
        if (frame == at_frame) {
            dev[0x9f] |= mask;
            dev[0xa0] |= mask;
            FILETIME created, unused, k, u;
            GetProcessTimes(GetCurrentProcess(), &created, &unused, &k, &u);
            FILETIME now;
            GetSystemTimeAsFileTime(&now);
            const auto ms = static_cast<long long>((reinterpret_cast<ULARGE_INTEGER&>(now).QuadPart -
                                                    reinterpret_cast<ULARGE_INTEGER&>(created).QuadPart) /
                                                   10000);
            re::log("Testklick: gedrückt bei %d,%d, %lld ms nach Prozessstart\n", dev[kMouseX], dev[kMouseY], ms);
        } else if (frame == at_frame + 1) {
            dev[0x9f] &= ~mask;
            dev[0xa1] |= mask;
        }
    }
}

}  // namespace

namespace re {
// ABWEICHUNG (#4022): erste Maus lesen (Lage relativ zum Cursorbereich, linke Taste neu gedrückt, Bereichsgröße).
bool input_mouse_state(int* x, int* y, bool* pressed, int* area_w, int* area_h) {
    for (int i = 0; i < g_device_count; ++i) {
        auto* dev = static_cast<int*>(g_devices[i]);
        if (!dev || dev[kType] != 1) continue;
        *x = dev[kMouseX] - dev[kMouseMinX];
        *y = dev[kMouseY] - dev[kMouseMinY];
        *pressed = (dev[0xa0] & 1) != 0;
        *area_w = dev[kMouseW];
        *area_h = dev[kMouseH];
        return true;
    }
    return false;
}
// Cursorbereich der Maus auf die neue Spielmodusgröße setzen (nach einem Moduswechsel im Einsatz).
void input_set_mouse_area(int w, int h) {
    for (int i = 0; i < g_device_count; ++i) {
        auto* dev = static_cast<int*>(g_devices[i]);
        if (!dev || dev[kType] != 1) continue;
        dev[kMouseW] = w;
        dev[kMouseH] = h;
    }
}
}  // namespace re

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
    mouse_scalers();  // ABWEICHUNG (#3316): Faktor ins Log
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

namespace {
// Faktor der Windows-Zeigerbeschleunigung (SPI_GETMOUSE: Schwelle 1, Schwelle 2, Stufe) für einen Rohschritt.
int accel_factor(int d, const int mouse[3]) {
    const int a = d < 0 ? -d : d;
    int m = 1;
    if (a > mouse[0] && mouse[2] != 0) m = 2;
    if (a > mouse[1] && mouse[2] == 2) m *= 2;
    return m;
}

struct MouseState {  // DIMOUSESTATE
    LONG x, y, z;
    BYTE buttons[4];
};

// Testschalter STTA_RE_MOUSE=dx,dy,frame,frames[,tasten] (tools/run.ps1 -Mouse, #3316): ab dem frame-ten Lesen der Maus
// frames Lesevorgänge lang dx/dy Zählimpulse Rohbewegung dazu und die Tasten (Maske wie 0x27c, 2 = rechts) gehalten.
// Wie STTA_RE_KEYS auch im Hintergrund-Modus, wo Acquire scheitert (dann ohne Gerät nur der Testzustand). Am Ende
// steht im Log, wie viel Rohbewegung eingespeist wurde und wie viel davon beim Spiel ankam (nach mouse_scale.h).
struct TestMouse {
    int dx = 0, dy = 0, frame = 0, frames = 0, buttons = 2;
    int seen = 0, raw = 0, sent = 0;
    bool on = false;
};
TestMouse& test_mouse() {
    static TestMouse t;
    static bool parsed = false;
    if (!parsed) {
        parsed = true;
        char v[128] = {};
        size_t n = 0;
        getenv_s(&n, v, sizeof v, "STTA_RE_MOUSE");
        if (sscanf_s(v, "%d,%d,%d,%d,%d", &t.dx, &t.dy, &t.frame, &t.frames, &t.buttons) >= 4) {
            t.on = true;
            re::log("Testmaus: %d,%d je Lesen ab Frame %d für %d Frames, Tasten %d\n", t.dx, t.dy, t.frame, t.frames,
                    t.buttons);
        }
    }
    return t;
}

void read_mouse(uint8_t* dev, void* di) {
    MouseState s{};
    if (di) {
        if (HRESULT hr = vcall<HRESULT>(di, kGetDeviceState, DWORD{sizeof s}, &s)) {
            bt_log("BTINPUT: (ERROR) failed to read mouse! - [%s]\n", dierr_string(hr));
            return;
        }
    }
    TestMouse& tm = test_mouse();
    bool test_frame = false;
    if (tm.on) {
        ++tm.seen;
        test_frame = tm.seen >= tm.frame && tm.seen < tm.frame + tm.frames;
        if (test_frame) {
            s.x += tm.dx;
            s.y += tm.dy;
            if (tm.buttons & 1) s.buttons[0] = 0x80;
            if (tm.buttons & 2) s.buttons[1] = 0x80;
            if (tm.buttons & 4) s.buttons[2] = 0x80;
            tm.raw += tm.dx;
        }
    }
    // Tasten: Bit 0 links, Bit 1 rechts, Bit 2 Mitte
    at<uint32_t>(dev, 0x288) = at<uint32_t>(dev, 0x27c);
    uint32_t now = (s.buttons[0] & 0x80) ? 1 : 0;
    if (s.buttons[2] & 0x80) now |= 4;
    if (s.buttons[1] & 0x80) now |= 2;
    at<uint32_t>(dev, 0x27c) = now;
    int dx = s.x, dy = s.y;
    if (g_mouse_accel == 1) {
        int mouse[3], speed;
        SystemParametersInfoA(SPI_GETMOUSE, 0, mouse, 0);
        SystemParametersInfoA(SPI_GETMOUSESPEED, 0, &speed, 0);
        dx *= accel_factor(dx, mouse);
        dy *= accel_factor(dy, mouse);
        // Geschwindigkeit 1..20, 10 = 1:1; float wie die FPU unter D3D7, abgeschnitten (__ftol)
        dx = static_cast<int>(static_cast<float>(dx * speed) * 0.1f);
        dy = static_cast<int>(static_cast<float>(dy * speed) * 0.1f);
    }
    // ABWEICHUNG (#3316): Rohbewegung skalieren (mouse_scale.h).
    re::mouse::Scaler* const scale = mouse_scalers();
    dx = scale[0].apply(dx);
    dy = scale[1].apply(dy);
    if (test_frame) {
        tm.sent += dx;
        if (tm.seen == tm.frame + tm.frames - 1)
            re::log("Testmaus: Rohbewegung x %d eingespeist, %d beim Spiel (Drehen 0.01 rad je Einheit: %.2f rad)\n",
                    tm.raw, tm.sent, tm.sent * 0.01);
    }
    const float t = frame_start_seconds();
    const float per_second = 1.0f / (t - at<float>(dev, 4));
    at<float>(dev, 4) = t;
    const uint32_t prev = at<uint32_t>(dev, 0x288), changed = prev ^ now;
    at<uint32_t>(dev, 0x280) = changed & now;   // gedrückt
    at<uint32_t>(dev, 0x284) = changed & prev;  // losgelassen
    auto* m = reinterpret_cast<int*>(dev);
    int x = m[kMouseX] + dx, y = m[kMouseY] + dy;
    if (x < m[kMouseMinX]) x = m[kMouseMinX];
    if (y < m[kMouseMinY]) y = m[kMouseMinY];
    if (x >= m[kMouseMinX] + m[kMouseW]) x = m[kMouseMinX] + m[kMouseW] - 1;
    if (y >= m[kMouseMinY] + m[kMouseH]) y = m[kMouseMinY] + m[kMouseH] - 1;
    m[kMouseX] = x;
    m[kMouseY] = y;
    at<int>(dev, 0x294) = dx;
    at<int>(dev, 0x298) = dy;
    at<int>(dev, 0x29c) = s.z;
    at<float>(dev, 0x2a0) = static_cast<float>(dx) * per_second;
    at<float>(dev, 0x2a4) = static_cast<float>(dy) * per_second;
    at<float>(dev, 0x2a8) = static_cast<float>(s.z) * per_second;
}

// Testschalter STTA_RE_KEYS=dik,frame[,frames][;...]: Taste dik (hex mit 0x oder dezimal) ab dem frame-ten Lesen der
// Tastatur für frames Lesevorgänge (Standard 3) gedrückt, für Tests im Hintergrund ohne echte Tastatur (tools/run.ps1
// -Keys). Beispiel Alt+Tab: 0x38,4300,12;0x0f,4304,4. Im Hintergrund-Modus liefert GetDeviceState keinen Stand (Gerät
// nur im Vordergrund), dann (read == false) zählt nur der Testzustand. true, wenn Testtasten gesetzt sind.
bool apply_test_keys(uint8_t* cur, bool read) {
    struct Key {
        int dik, frame, frames = 3;
    };
    static std::vector<Key> keys;
    static int frame = 0;
    static bool parsed = false;
    if (!parsed) {
        parsed = true;
        char v[1024] = {};
        size_t n = 0;
        getenv_s(&n, v, sizeof v, "STTA_RE_KEYS");
        for (char *ctx = nullptr, *part = strtok_s(v, ";", &ctx); part; part = strtok_s(nullptr, ";", &ctx)) {
            Key k;
            char* end = nullptr;
            k.dik = static_cast<int>(strtol(part, &end, 0));
            if (end && sscanf_s(end, ",%d,%d", &k.frame, &k.frames) >= 1 && k.dik > 0 && k.dik < 256) {
                keys.push_back(k);
                re::log("Testtaste: 0x%02x ab Frame %d für %d Frames\n", k.dik, k.frame, k.frames);
            }
        }
    }
    if (keys.empty()) return false;
    ++frame;
    if (!read) std::memset(cur, 0, 256);
    for (const Key& k : keys) {
        if (frame >= k.frame && frame < k.frame + k.frames) cur[k.dik] = 0x80;
    }
    return true;
}

// ABWEICHUNG (#4022): Tastendruck von innen einspielen (Esc-Menü nach dem Faktorwechsel schließen und neu öffnen, damit
// es in der neuen Spielmodusgröße aufgebaut wird). Gezählt in Lesevorgängen der Tastatur.
struct Injected {
    int dik, from, count;
};
std::vector<Injected> g_injected;
int g_key_reads = 0;

void apply_injected_keys(uint8_t* cur) {
    ++g_key_reads;
    for (const Injected& k : g_injected)
        if (g_key_reads >= k.from && g_key_reads < k.from + k.count) cur[k.dik] = 0x80;
    std::erase_if(g_injected, [](const Injected& k) { return g_key_reads >= k.from + k.count; });
}

bool g_key_resync = false;  // nächstes Lesen der Tastatur kommt nach einer Pause ohne Fokus (input_read_devices)

// Tastatur: zwei 256-Byte-Puffer im Wechsel, damit Empfänger aktuellen und vorigen Stand vergleichen können.
// ABWEICHUNG (#3315): danach re::keys::sanitize (keys.h), keine Tab-Kante aus Alt+Tab oder der Rückkehr ins Fenster.
void read_keyboard(uint8_t* dev, void* di) {
    const int idx = 1 - at<int>(dev, kOffKeyIndex);
    at<int>(dev, kOffKeyIndex) = idx;
    uint8_t* cur = dev + kOffKeyBuf + idx * 0x100;
    at<uint8_t*>(dev, kOffKeyCur) = cur;
    uint8_t* prev = dev + kOffKeyBuf + 0x100 - idx * 0x100;
    at<uint8_t*>(dev, kOffKeyPrev) = prev;
    const HRESULT hr = di ? vcall<HRESULT>(di, kGetDeviceState, DWORD{0x100}, cur) : E_FAIL;  // ohne di: nur Testtasten
    if (apply_test_keys(cur, hr == 0) || hr == 0) {
        re::keys::sanitize(cur, prev, g_key_resync);
        g_key_resync = false;
    }
    apply_injected_keys(cur);
    if (auto* after = at<void(__cdecl*)(void*)>(dev, 0x488)) after(dev);
    if (hr) {
        if (di) bt_log("BTINPUT: (ERROR) failed to read keyboard! - [%s]\n", dierr_string(hr));
        return;
    }
    at<float>(dev, 4) = frame_start_seconds();
}
}  // namespace

// Alle Geräte lesen, solange das Fenster aktiv ist: Acquire, Poll, dann Zustand je nach Art.
// FUNCTION: STTA 0x532e30
void __cdecl input_read_devices() {
    if (!app_is_active()) {
        g_key_resync = true;  // ABWEICHUNG (#3315), siehe read_keyboard
        return;
    }
    for (int i = 0; i < input_device_count(); ++i) {
        auto* dev = static_cast<uint8_t*>(input_device_at(i));
        if (!dev) continue;
        void* di = at<void*>(dev, kOffDevice);
        if (HRESULT hr = vcall<HRESULT>(di, kAcquire); FAILED(hr)) {
            bt_log("BTINPUT: (ERROR) failed to acquire [%s:%s]! - [%s]\n", dev + 0x30, dev + 0x134, dierr_string(hr));
            // Testtasten (STTA_RE_KEYS) auch im Hintergrund-Modus, wo das Gerät nur im Vordergrund liest
            if (at<int>(dev, kType) == 2 && GetEnvironmentVariableA("STTA_RE_KEYS", nullptr, 0) > 1)
                read_keyboard(dev, nullptr);
            if (at<int>(dev, kType) == 1 && test_mouse().on) read_mouse(dev, nullptr);  // Testmaus (STTA_RE_MOUSE)
            continue;
        }
        vcall<HRESULT>(di, kPoll);
        if (at<int>(dev, kType) == 1)
            read_mouse(dev, di);
        else if (at<int>(dev, kType) == 2)
            read_keyboard(dev, di);
    }
}
RE_HOOK(0x532e30, input_read_devices, "83 ec 28 53 e8 d7 0c 00 00");

// Rechteck des Spielbilds, solange unsere D3D.dll das Menü mit Rand zeigt (Export restta_letterbox); sonst false.
static bool letterbox_rect(RECT* r) {
    using Fn = int(__cdecl*)(RECT*);
    static Fn fn = nullptr;
    if (!fn) {
        HMODULE d3d = GetModuleHandleA("d3d.dll");
        if (d3d) fn = reinterpret_cast<Fn>(GetProcAddress(d3d, "restta_letterbox"));
    }
    return fn && fn(r) != 0;
}

// Bildrechteck im Client, solange unsere D3D.dll im Fenster oder randlos einpasst (Export restta_view, #3311).
// Auch von window.cpp (Alt+Enter nur im Fenstermodus der D3D.dll).
bool view_rect(RECT* r) {
    using Fn = int(__cdecl*)(RECT*);
    static Fn fn = nullptr;
    if (!fn) {
        HMODULE d3d = GetModuleHandleA("d3d.dll");
        if (d3d) fn = reinterpret_cast<Fn>(GetProcAddress(d3d, "restta_view"));
    }
    return fn && fn(r) != 0;
}

// ---- ABWEICHUNG (#3321, re-playbook Abschnitt 8): Maus im Einsatz einfangen. ClipCursor auf das Bildrechteck, nur im
// Fenstermodus der D3D.dll (restta_view), nur im Einsatz (Cursorbereich nicht 640x480 wie das Front End), erst nach
// einem Klick in den Client (window.cpp: mouse_capture_arm), frei bei Fokusverlust, Verschieben und Größenänderung,
// nie im Hintergrund-Modus. HKCU\Software\re-stta MouseCapture = 0 schaltet es ab. Je Frame mit GetClipCursor
// geprüft, weil andere Programme den Fang aufheben.
// ponytail: Das Spielmenü im Einsatz (Esc) erkennt das nicht, dort bleibt die Maus eingefangen; Alt+Tab gibt sie frei.
namespace {
bool g_capture_armed = false;
bool g_clipped = false;

void update_mouse_capture(HWND window, int area_w, int area_h) {
    static const bool enabled = [] {
        DWORD v = 1, size = sizeof v;
        HKEY k;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\re-stta", 0, KEY_READ, &k) == ERROR_SUCCESS) {
            if (RegQueryValueExA(k, "MouseCapture", nullptr, nullptr, reinterpret_cast<BYTE*>(&v), &size) !=
                ERROR_SUCCESS)
                v = 1;
            RegCloseKey(k);
        }
        return v != 0;
    }();
    re::display::CaptureState s;
    s.enabled = enabled;
    s.armed = g_capture_armed;
    s.background = re::background_mode();
    s.active = app_is_active() == 1 && window && GetForegroundWindow() == window;  // nur, wenn das Fenster vorn ist
    s.in_mission = !(area_w == 640 && area_h == 480);                              // Front End fest 640x480
    s.has_view = window && view_rect(&s.view);
    RECT want_rect{};
    if (s.has_view) {
        GetClientRect(window, &s.client);
        ClientToScreen(window, &s.origin);
    }
    if (!re::display::capture_target(s, &want_rect)) {
        if (g_clipped) ClipCursor(nullptr);
        g_clipped = false;
        return;
    }
    static RECT logged{};
    if (!EqualRect(&logged, &want_rect)) {
        logged = want_rect;
        re::log("Maus: eingefangen %ld,%ld bis %ld,%ld\n", want_rect.left, want_rect.top, want_rect.right,
                want_rect.bottom);
    }
    RECT now{};
    GetClipCursor(&now);
    if (!EqualRect(&now, &want_rect)) ClipCursor(&want_rect);
    g_clipped = true;
}
}  // namespace

// Von main_wndproc (window.cpp): true nach einem Klick in den Client, false bei Fokusverlust und Verschieben.
void mouse_capture_arm(bool armed) {
    g_capture_armed = armed;
    if (!armed && g_clipped) {
        ClipCursor(nullptr);
        g_clipped = false;
    }
}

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
        if (!GetCursorPos(&pt)) continue;
        if (letterbox_rect(&rc)) {
            // Menü mit Rand im Vollbild (src/d3d/game/d3d_04.cpp): Bildschirmkoordinaten relativ zum Spielbild.
            pt.x -= rc.left;
            pt.y -= rc.top;
            OffsetRect(&rc, -rc.left, -rc.top);
        } else if (!ScreenToClient(window, &pt) || !GetClientRect(window, &rc)) {
            continue;
        } else if (view_rect(&rc)) {
            // Fenster oder randlos mit eingepasstem Bild (#3311, src/d3d/game/d3d_04.cpp): relativ zum Bildrechteck.
            pt.x -= rc.left;
            pt.y -= rc.top;
            OffsetRect(&rc, -rc.left, -rc.top);
        } else if (!(GetWindowLongA(window, GWL_STYLE) & WS_CAPTION)) {
            // ABWEICHUNG (#3788): echtes Vollbild (dgVoodoo oder Moduswechsel), kein eigenes Einpassen. Der Spielmodus
            // liegt mit gleichem Seitenverhältnis mittig auf dem Monitor, GetCursorPos bleibt in Bildschirmkoordinaten
            // und GetClientRect des Fensters ist nicht der Bildschirm: Cursor relativ zu diesem Rechteck. Setzt
            // FreeMouse = true in der dgVoodoo.conf voraus, sonst hält dgVoodoo die Maus auf Spielmodusgröße fest.
            MONITORINFO mi{sizeof mi};
            if (GetMonitorInfoA(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &mi)) {
                POINT sp;
                GetCursorPos(&sp);
                const auto box = re::aspect_fit(mi.rcMonitor.right - mi.rcMonitor.left,
                                                mi.rcMonitor.bottom - mi.rcMonitor.top, dev[kMouseW], dev[kMouseH]);
                pt.x = sp.x - mi.rcMonitor.left - box.x;
                pt.y = sp.y - mi.rcMonitor.top - box.y;
                rc = {0, 0, box.w, box.h};
            }
        }
        auto p = re::cursor_to_game(pt.x, pt.y, rc.right - rc.left, rc.bottom - rc.top, dev[kMouseMinX],
                                    dev[kMouseMinY], dev[kMouseW], dev[kMouseH]);
        dev[kMouseX] = p.x;
        dev[kMouseY] = p.y;
        update_mouse_capture(window, dev[kMouseW], dev[kMouseH]);  // ABWEICHUNG (#3321)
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
    re::ui_scale_test_tick();
    for (uint8_t* l = list_first(&g_input_listeners); l; l = list_next(&g_input_listeners, l)) {
        for (int i = 0; i < input_device_count(); ++i) {
            auto* dev = static_cast<uint32_t*>(input_device_at(i));
            if (dev && (*dev & at<uint32_t>(l, 0xc))) input_dispatch(at<int>(l, 0x10), 7, l, dev);
        }
    }
    if (app_is_active() == 1 && get_main_window()) SetCursor(nullptr);
}
RE_HOOK(0x533660, input_poll, "83 ec 10 56 e8 c7 f7 ff ff");

namespace re {
void input_inject_key(int dik, int delay_reads, int count) {
    g_injected.push_back({dik, g_key_reads + delay_reads, count});
}
}  // namespace re
