// Hauptfenster und WndProc. Beleg: ghidra/dump.py 0x401fe0 0x4021b0 0x533ac0 0x533ad0 0x533ae0 0x533af0 0x533b00,
// 0x401e30 0x402190 0x403a20,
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

bool view_rect(RECT* r);  // input.cpp: true, solange die D3D.dll im Fenstermodus einpasst
void mouse_capture_arm(bool armed);  // input.cpp: Maus im Einsatz einfangen (#3321)

namespace {
// ABWEICHUNG (#3314, re-playbook Abschnitt 7): Alt+Enter wechselt zwischen Fenster und randlosem Fenster über den
// ganzen Monitor, zurück mit der letzten Fensterlage. Nur im Fenstermodus der D3D.dll (das Bild passt sich dort in
// jeden Client ein, ohne neues Gerät); im echten Vollbild bleibt es bei dgVoodoo. Der Modus wird gespeichert
// (HKCU\Software\re-stta DisplayMode, liest auch der Launcher).
void toggle_borderless(HWND w) {
    static WINDOWPLACEMENT saved{};
    const LONG style = GetWindowLongA(w, GWL_STYLE);
    const LONG visible = style & WS_VISIBLE;
    MONITORINFO mi{};
    mi.cbSize = sizeof mi;
    GetMonitorInfoA(MonitorFromWindow(w, MONITOR_DEFAULTTOPRIMARY), &mi);
    const UINT flags = SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE;
    DWORD mode;
    if (style & WS_CAPTION) {
        saved.length = sizeof saved;
        GetWindowPlacement(w, &saved);
        SetWindowLongA(w, GWL_STYLE, WS_POPUP | visible);
        const RECT& m = mi.rcMonitor;
        SetWindowPos(w, nullptr, m.left, m.top, m.right - m.left, m.bottom - m.top, flags);
        mode = 1;
    } else {
        SetWindowLongA(w, GWL_STYLE, WS_OVERLAPPEDWINDOW | visible);
        if (saved.length) {
            SetWindowPlacement(w, &saved);
            SetWindowPos(w, nullptr, 0, 0, 0, 0, flags | SWP_NOMOVE | SWP_NOSIZE);
        } else {  // randlos gestartet: Fenster über drei Viertel der Arbeitsfläche, mittig
            const RECT& a = mi.rcWork;
            const int cw = (a.right - a.left) * 3 / 4, ch = (a.bottom - a.top) * 3 / 4;
            SetWindowPos(w, nullptr, a.left + (a.right - a.left - cw) / 2, a.top + (a.bottom - a.top - ch) / 2, cw, ch,
                         flags);
        }
        mode = 0;
    }
    HKEY k;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\re-stta", 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) ==
        ERROR_SUCCESS) {
        RegSetValueExA(k, "DisplayMode", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&mode), sizeof mode);
        RegCloseKey(k);
    }
    re::log("Alt+Enter: %s\n", mode ? "randlos" : "Fenster");
}
}  // namespace

// FUNCTION: STTA 0x4021b0
LRESULT __stdcall main_wndproc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_SYSKEYDOWN: {  // ABWEICHUNG (#3314): Alt+Enter, Bit 29 Alt, Bit 30 Wiederholung
            RECT r;
            if (wparam == VK_RETURN && (lparam & (1 << 29)) && !(lparam & (1 << 30)) && !re::background_mode() &&
                view_rect(&r)) {
                toggle_borderless(window);
                return 0;
            }
            break;
        }
        case WM_SYSCHAR:
            if (wparam == VK_RETURN) return 0;  // ABWEICHUNG (#3314): sonst Warnton
            break;
        case WM_LBUTTONDOWN:  // ABWEICHUNG (#3321): Maus erst nach einem Klick in den Client einfangen
        case WM_RBUTTONDOWN:
            mouse_capture_arm(true);
            break;
        case WM_KILLFOCUS:  // ABWEICHUNG (#3321): freigeben
        case WM_ENTERSIZEMOVE:
            mouse_capture_arm(false);
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wparam)) {
                SetCursor(nullptr);
                app_set_active(1);
            } else {
                app_set_active(0);
                mouse_capture_arm(false);  // ABWEICHUNG (#3321)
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
    LoadStringA(static_cast<HINSTANCE>(re::resource_module()), 1, class_name, sizeof class_name);
    LoadStringA(static_cast<HINSTANCE>(re::resource_module()), 2, title, sizeof title);
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    // Zeigt auf die Originaladresse: der Hook dort leitet auf main_wndproc um (und bleibt bei STTA_RE_OFF original).
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(static_cast<uintptr_t>(0x4021b0));
    wc.hInstance = get_instance();
    wc.hIcon = LoadIconA(static_cast<HINSTANCE>(re::resource_module()), MAKEINTRESOURCEA(0x90));
    wc.hCursor = nullptr;
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = class_name;
    wc.hIconSm = LoadIconA(static_cast<HINSTANCE>(re::resource_module()), MAKEINTRESOURCEA(0x90));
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

// Meldung, wenn das Anlegen des Spiels in game_init scheitert; auch aus 0x401e50 gerufen.
// FUNCTION: STTA 0x401e30
void __cdecl reinstall_message() {
    MessageBoxA(get_main_window(), "Please uninstall and then reinstall Starship Troopers", "Reinstall Required", MB_OK);
}
RE_HOOK(0x401e30, reinstall_message, "6a 00 68 40 05 56 00 68 08 05 56 00");

// game_shutdown: Hauptfenster zerstören, falls es noch existiert.
// FUNCTION: STTA 0x402190
void __cdecl main_window_destroy() {
    if (IsWindow(get_main_window())) DestroyWindow(get_main_window());
}
RE_HOOK(0x402190, main_window_destroy, "e8 5b 19 13 00 50 ff 15 e4 c1 55 00");

// Hauptfenster auf dem Desktop zentrieren. Breite und Höhe werden halbiert übergeben, aber SWP_NOSIZE (0x305 =
// NOSIZE | NOZORDER | NOCOPYBITS | NOOWNERZORDER) ignoriert sie. Die Desktopmitte nimmt right/2 und bottom/2 ohne
// left/top. ABWEICHUNG nur im Testmodus: SWP_NOACTIVATE, siehe re::background_mode.
// FUNCTION: STTA 0x403a20
// ABWEICHUNG (#3311): Ein Fenster mit Rahmen (Fenstermodus der D3D.dll) mittig in der Arbeitsfläche seines Monitors,
// damit die Taskleiste nichts verdeckt; das randlose Fenster in Monitorgröße bleibt, wo es ist.
void __cdecl main_window_center() {
    RECT desk, win;
    GetWindowRect(GetDesktopWindow(), &desk);
    GetWindowRect(get_main_window(), &win);
    const int cx = (win.right - win.left) / 2;
    const int cy = (win.bottom - win.top) / 2;
    const UINT flags = 0x305 | (re::background_mode() ? SWP_NOACTIVATE : 0);
    if (GetWindowLongA(get_main_window(), GWL_STYLE) & WS_CAPTION) {
        MONITORINFO mi{};
        mi.cbSize = sizeof mi;
        GetMonitorInfoA(MonitorFromWindow(get_main_window(), MONITOR_DEFAULTTOPRIMARY), &mi);
        const RECT& a = mi.rcWork;
        SetWindowPos(get_main_window(), nullptr, (a.left + a.right) / 2 - cx, (a.top + a.bottom) / 2 - cy, 0, 0, flags);
        return;
    }
    if (cx * 2 >= desk.right && cy * 2 >= desk.bottom) return;
    SetWindowPos(get_main_window(), nullptr, desk.right / 2 - cx, desk.bottom / 2 - cy, cx, cy, flags);
}
RE_HOOK(0x403a20, main_window_center, "83 ec 20 8d 44 24 10 56 57 50");
