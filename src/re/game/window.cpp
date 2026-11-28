// Hauptfenster und WndProc. Beleg: ghidra/dump.py 0x401fe0 0x4021b0 0x533ac0 0x533ad0 0x533ae0 0x533af0 0x533b00,
// Beschreibung in docs/start-und-schleife.md (Abschnitt Fenster).
#include "re.h"

#include <windows.h>

namespace {
HINSTANCE& g_instance = re::global<HINSTANCE>(0x5bc838);
HWND& g_main_window = re::global<HWND>(0x5bc83c);
int& g_app_active = re::global<int>(0x5ac968);  // 1 = Fenster aktiv (WM_ACTIVATE), Startwert laut engine_init 1

auto* const input_shutdown = re::orig<void __cdecl()>(0x5335e0);  // "BTINPUT: Deinitialising...."
auto* const input_init = re::orig<int __cdecl()>(0x533590);       // "BTINPUT: Initialising..."
}  // namespace

// FUNCTION: STTA 0x533ac0
void __cdecl set_instance(HINSTANCE instance) {
    g_instance = instance;
}
RE_HOOK(0x533ac0, set_instance, "8b 44 24 04 a3 38 c8 5b 00 c3");

// FUNCTION: STTA 0x533ad0
HINSTANCE __cdecl get_instance() {
    return g_instance;
}
RE_HOOK(0x533ad0, get_instance, "a1 38 c8 5b 00 c3");

// FUNCTION: STTA 0x533ae0
void __cdecl set_main_window(HWND window) {
    g_main_window = window;
}
RE_HOOK(0x533ae0, set_main_window, "8b 44 24 04 a3 3c c8 5b 00 c3");

// FUNCTION: STTA 0x533af0
HWND __cdecl get_main_window() {
    return g_main_window;
}
RE_HOOK(0x533af0, get_main_window, "a1 3c c8 5b 00 c3");

// Setzt den Aktivzustand, gibt den alten zurück.
// FUNCTION: STTA 0x533b00
int __cdecl app_set_active(int active) {
    int old = g_app_active;
    g_app_active = re::background_mode() ? 1 : active;  // ABWEICHUNG nur im Testmodus, siehe re::background_mode
    return old;
}
RE_HOOK(0x533b00, app_set_active, "8b 4c 24 04 a1 68 c9 5a 00");

// FUNCTION: STTA 0x4021b0
LRESULT __stdcall main_wndproc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wparam)) {
                SetCursor(nullptr);
                app_set_active(1);
            } else {
                app_set_active(0);
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(window, &ps);
            EndPaint(window, &ps);
            return 0;
        }
    }
    return DefWindowProcA(window, msg, wparam, lparam);
}
RE_HOOK(0x4021b0, main_wndproc, "83 ec 40 56 57 8b 7c 24 50");

// Klasse und Fenster anlegen: Klassenname aus String-Ressource 1, Titel aus 2, Icon 0x90, WS_POPUP 640x480.
// Danach Eingabe neu aufsetzen.
// FUNCTION: STTA 0x401fe0
int __cdecl create_main_window() {
    char class_name[256], title[256];
    LoadStringA(get_instance(), 1, class_name, sizeof class_name);
    LoadStringA(get_instance(), 2, title, sizeof title);
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    // Zeigt auf die Originaladresse: der Hook dort leitet auf main_wndproc um (und bleibt bei STTA_RE_OFF original).
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(static_cast<uintptr_t>(0x4021b0));
    wc.hInstance = get_instance();
    wc.hIcon = LoadIconA(get_instance(), MAKEINTRESOURCEA(0x90));
    wc.hCursor = nullptr;
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = class_name;
    wc.hIconSm = LoadIconA(get_instance(), MAKEINTRESOURCEA(0x90));
    RegisterClassExA(&wc);
    SetCursor(nullptr);
    HWND window = CreateWindowExA(0, class_name, title, WS_POPUP, CW_USEDEFAULT, CW_USEDEFAULT, 640, 480, nullptr,
                                  nullptr, get_instance(), nullptr);
    if (!window) return 0;
    set_main_window(window);
    input_shutdown();
    return input_init() != 0;
}
RE_HOOK(0x401fe0, create_main_window, "81 ec 30 02 00 00 56 57 8d 44 24 38");
