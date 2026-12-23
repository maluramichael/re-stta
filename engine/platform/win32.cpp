// Win32-Backend (ab Windows XP): Fenster, WGL-Kontext, Eingabe-Ereignisse, Rohbewegung (Raw Input), Cursormodus,
// Fenstermodi (Fenster, randlos, exklusiv), Alt+Enter, Mausfang, Bildschirmmodi, Einstieg WinMain. Regeln für Anzeige
// und Hintergrundmodus: re-playbook Handbuch 4, 7, 8 und 18 (Entscheidungen 13.44, 13.45).
// Hintergrundfenster (WindowConfig::activate = false): ohne Aktivierung hinter allen anderen, nie Vollbild, kein
// DisplayToggle. Unsichtbare Fenster (visible = false) bleiben in jedem Modus unsichtbar und stellen den Bildschirm
// nie um (exklusiv wird nur mit CDS_TEST geprüft).
// Nur Funktionen, die es unter XP SP3 gibt (tools/xp_check.py prüft die Importe gegen die Exporte von XP SP3).
#include "platform/platform.h"

#include "core/log.h"
#include "platform/gl.h"
#include "re/background.h"

#include <mmsystem.h>
#include <windowsx.h>

#include <algorithm>
#include <cstdlib>
#include <deque>
#include <tuple>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "winmm.lib")

namespace restta::platform {

struct Window::Impl {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    HGLRC hglrc = nullptr;
    bool quit = false;
    bool timer_period = false;
    std::deque<Event> events;
    InputState input;
    WindowConfig config;
    int width = 0, height = 0;
    int wheel_rest = 0;
    wchar_t high_surrogate = 0;
    // Fenstermodus
    WindowMode mode = WindowMode::Windowed;
    bool mode_changed = false;        // exklusiver Moduswechsel gerade aktiv
    DEVMODEA exclusive_mode = {};     // gewählter Modus für die Rückkehr nach Alt+Tab
    char device[CCHDEVICENAME] = {};  // Bildschirm des exklusiven Modus
    WINDOWPLACEMENT placement = {};   // Lage im Fenster vor randlos oder exklusiv
    // Alt+Enter: dessen Enter kommt nicht an, auch nicht beim Loslassen
    Key swallowed_enter = Key::Unknown;
    // Mausfang (set_mouse_clip)
    bool clip_requested = false;
    RECT clip_area = {};  // Fensterpixel
    bool in_size_move = false;
    // Rohbewegung und Cursormodus
    bool raw_input = false;    // Maus für WM_INPUT registriert
    bool has_focus = false;    // Tastaturfokus (WM_SETFOCUS/WM_KILLFOCUS)
    bool away = false;         // Hintergrundmodus: Fenster außerhalb aller Bildschirme, bis jemand es holt (#3753)
    bool clipped = false;      // ClipCursor von uns gesetzt
    bool abs_valid = false;    // abs_x/abs_y gültig (Geräte mit absoluten Koordinaten)
    int abs_x = 0, abs_y = 0;  // letzte absolute Position in Bildschirmpixeln
    CursorMode cursor_mode = CursorMode::Normal;

    void push(const Event& e) {
        apply_event(input, e);
        events.push_back(e);
    }

    // Rohbewegung als MouseDelta. Folgen direkt hintereinander werden zusammengefasst (Mäuse mit 1000 Hz schicken
    // sonst bis zu 33 Ereignisse je Takt); die Summe bleibt gleich.
    void push_delta(int dx, int dy) {
        if (!dx && !dy) return;
        if (!events.empty() && events.back().type == EventType::MouseDelta) {
            events.back().dx += dx;
            events.back().dy += dy;
            return;
        }
        Event e;
        e.type = EventType::MouseDelta;
        e.dx = dx;
        e.dy = dy;
        push(e);
    }
};

namespace {

constexpr DWORD kWindowedStyle = WS_OVERLAPPEDWINDOW;
constexpr LONG kMaxWindowSide = 16384;  // Fenster größer als der Bildschirm für große Aufnahmen (Handbuch 4)
constexpr UINT kMsgReenterFullscreen = WM_APP + 1;
const wchar_t kClassName[] = L"restta";

// Scancode aus lParam von WM_KEYDOWN/UP (Bits 16..23, Bit 24 = erweiterte Taste) wie DirectInput DIK_*.
Key key_from_lparam(WPARAM wparam, LPARAM lparam) {
    unsigned scan = (static_cast<unsigned>(lparam) >> 16) & 0xFF;
    const bool extended = (lparam >> 24) & 1;
    // Num und Pause sind bei Windows vertauscht: Num kommt als 0x45 mit Erweiterungsbit, Pause als 0x45 ohne.
    if (wparam == VK_NUMLOCK) return Key::NumLock;
    if (wparam == VK_PAUSE) return Key::Pause;
    if (scan == 0) {
        // Ohne Scancode (z.B. von Programmen erzeugt): aus dem virtuellen Code nachschlagen.
        scan = MapVirtualKeyA(static_cast<UINT>(wparam), 0 /* MAPVK_VK_TO_VSC */);
    }
    return static_cast<Key>(scan | (extended ? 0x80 : 0));
}

Event mouse_event(EventType type, LPARAM lparam, uint8_t button) {
    Event e;
    e.type = type;
    e.x = GET_X_LPARAM(lparam);
    e.y = GET_Y_LPARAM(lparam);
    e.button = button;
    return e;
}

// Sonst zieht Windows bei 125 oder 150 % das Fenster unscharf hoch und meldet falsche Größen (Handbuch 4). Gibt es
// erst ab Vista, darum über GetProcAddress.
void set_dpi_aware() {
    using Fn = BOOL(WINAPI*)();
    if (auto fn = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware"))) fn();
}

// Das Fenster eines Spielers, das samt Rahmen nicht auf die Arbeitsfläche passt, mit gleichem Seitenverhältnis
// verkleinern (sonst liegt die Titelleiste außerhalb). Testfenster behalten ihre Größe.
void shrink_to_work_area(int& width, int& height) {
    RECT work = {};
    if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0) || width <= 0 || height <= 0) return;
    RECT frame = {0, 0, 0, 0};
    AdjustWindowRect(&frame, kWindowedStyle, FALSE);
    const int room_w = (work.right - work.left) - (frame.right - frame.left);
    const int room_h = (work.bottom - work.top) - (frame.bottom - frame.top);
    if (room_w <= 0 || room_h <= 0 || (width <= room_w && height <= room_h)) return;
    const bool by_width = static_cast<long long>(width) * room_h >= static_cast<long long>(height) * room_w;
    const int w = by_width ? room_w : MulDiv(width, room_h, height);
    const int h = by_width ? MulDiv(height, room_w, width) : room_h;
    log::info("Fenster %dx%d passt nicht auf die Arbeitsfläche, %dx%d", width, height, w, h);
    width = w;
    height = h;
}

MONITORINFOEXA monitor_of(HWND hwnd) {
    MONITORINFOEXA mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    return mi;
}

// Nächster Modus mit 32 Bit nach Größe, bei Gleichstand die höchste Bildwiederholrate (Handbuch 7).
bool closest_mode(const char* device, int width, int height, DEVMODEA& best) {
    long best_distance = -1;
    for (DWORD i = 0;; ++i) {
        DEVMODEA dm = {};
        dm.dmSize = sizeof dm;
        if (!EnumDisplaySettingsA(device, i, &dm)) break;
        if (dm.dmBitsPerPel != 32) continue;
        const long distance = std::labs(static_cast<long>(dm.dmPelsWidth) - width) +
                              std::labs(static_cast<long>(dm.dmPelsHeight) - height);
        if (best_distance < 0 || distance < best_distance ||
            (distance == best_distance && dm.dmDisplayFrequency > best.dmDisplayFrequency)) {
            best = dm;
            best_distance = distance;
        }
    }
    return best_distance >= 0;
}

bool apply_exclusive(Window::Impl& w, DWORD flags) {
    return ChangeDisplaySettingsExA(w.device, &w.exclusive_mode, nullptr, flags, nullptr) == DISP_CHANGE_SUCCESSFUL;
}

bool enter_exclusive(Window::Impl& w) {
    const MONITORINFOEXA mi = monitor_of(w.hwnd);
    DEVMODEA dm = {};
    if (!closest_mode(mi.szDevice, w.config.width, w.config.height, dm)) return false;
    dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY;
    w.exclusive_mode = dm;
    lstrcpynA(w.device, mi.szDevice, CCHDEVICENAME);
    // Ein unsichtbares Fenster prüft den Modus nur, es stellt den Bildschirm nie um (Handbuch 22).
    if (!apply_exclusive(w, w.config.visible ? CDS_FULLSCREEN : CDS_TEST)) return false;
    w.mode_changed = w.config.visible;
    log::info("Vollbild: Modus %lux%lu, %lu Hz%s", dm.dmPelsWidth, dm.dmPelsHeight, dm.dmDisplayFrequency,
              w.config.visible ? "" : " (nur geprüft, Fenster unsichtbar)");
    return true;
}

void restore_desktop(Window::Impl& w) {
    if (!w.mode_changed) return;
    ChangeDisplaySettingsExA(w.device, nullptr, nullptr, 0, nullptr);
    w.mode_changed = false;
}

// Randlos über den Bildschirm, auf dem das Fenster steht. Ein unsichtbares Fenster bleibt unsichtbar.
void cover_monitor(Window::Impl& w) {
    const MONITORINFOEXA mi = monitor_of(w.hwnd);
    const RECT& r = mi.rcMonitor;
    SetWindowLongW(w.hwnd, GWL_STYLE, static_cast<LONG>(WS_POPUP | (w.config.visible ? WS_VISIBLE : 0)));
    SetWindowPos(w.hwnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top,
                 SWP_FRAMECHANGED | (w.config.visible ? SWP_SHOWWINDOW : SWP_NOACTIVATE));
}

// Raw Input der Maus (HID-Seite 1 "Generic Desktop", Gebrauch 2 "Mouse"). Ohne RIDEV_INPUTSINK: WM_INPUT kommt nur,
// solange das Fenster im Vordergrund ist, wie die Maus des Originals im Modus "Vordergrund" (docs/engine/eingabe.md
// 3.1, SetCooperativeLevel 5). RIDEV_NOLEGACY bleibt aus, WM_MOUSEMOVE und die Tasten kommen weiter.
bool register_raw_mouse(HWND hwnd) {
    RAWINPUTDEVICE rid = {};
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02;
    rid.dwFlags = 0;
    rid.hwndTarget = hwnd;
    if (!RegisterRawInputDevices(&rid, 1, sizeof rid)) {
        log::warn("Rohbewegung: RegisterRawInputDevices Fehler %lu, kein MouseDelta", GetLastError());
        return false;
    }
    log::info("Rohbewegung: bereit, Raw Input registriert (Maus, WM_INPUT)");
    return true;
}

void unregister_raw_mouse() {
    RAWINPUTDEVICE rid = {};
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02;
    rid.dwFlags = RIDEV_REMOVE;
    rid.hwndTarget = nullptr;  // bei RIDEV_REMOVE Pflicht
    RegisterRawInputDevices(&rid, 1, sizeof rid);
}

// Ein WM_INPUT der Maus auswerten. Relativ (normale Maus): lLastX/lLastY sind Zählimpulse ohne Beschleunigung und
// laufen auch am Bildrand und unter ClipCursor weiter. Absolut (Tablett, Fernwartung, manche VMs): 0..65535 über den
// (virtuellen) Bildschirm; daraus wird eine Differenz in Bildschirmpixeln.
void handle_raw_mouse(Window::Impl& w, const RAWMOUSE& m) {
    if (m.usFlags & MOUSE_MOVE_ABSOLUTE) {
        const bool virt = (m.usFlags & MOUSE_VIRTUAL_DESKTOP) != 0;
        const int sw = GetSystemMetrics(virt ? SM_CXVIRTUALSCREEN : SM_CXSCREEN);
        const int sh = GetSystemMetrics(virt ? SM_CYVIRTUALSCREEN : SM_CYSCREEN);
        const int x = MulDiv(m.lLastX, sw, 65535);
        const int y = MulDiv(m.lLastY, sh, 65535);
        if (w.abs_valid) w.push_delta(x - w.abs_x, y - w.abs_y);
        w.abs_valid = true;
        w.abs_x = x;
        w.abs_y = y;
        return;
    }
    w.abs_valid = false;
    w.push_delta(static_cast<int>(m.lLastX), static_cast<int>(m.lLastY));
}

// Inhalt des Fensters in Bildschirmkoordinaten.
RECT client_rect_on_screen(HWND hwnd) {
    RECT rc = {};
    GetClientRect(hwnd, &rc);
    MapWindowPoints(hwnd, nullptr, reinterpret_cast<POINT*>(&rc), 2);
    return rc;
}

// ClipCursor passend zu set_mouse_clip bzw. zum Modus Captured: nur für das Fenster im Vordergrund mit Fokus, nicht
// minimiert und nicht beim Ziehen; sonst lösen (nur wenn wir selbst beschränkt hatten, damit eine fremde Beschränkung
// nicht verloren geht). ClipCursor gilt systemweit, darum auch aus der Fensterprozedur gerufen (Handbuch 8).
void update_clip(Window::Impl& w) {
    bool want = w.hwnd && (w.clip_requested || w.cursor_mode == CursorMode::Captured) && w.has_focus &&
                !w.in_size_move && !IsIconic(w.hwnd) && GetForegroundWindow() == w.hwnd;
    RECT rc = {};
    if (want) {
        rc = client_rect_on_screen(w.hwnd);
        if (w.clip_requested) {
            RECT area = w.clip_area;
            OffsetRect(&area, rc.left, rc.top);
            const RECT client = rc;
            want = IntersectRect(&rc, &client, &area) != 0;
        }
    }
    if (want) {
        RECT cur = {};
        // Andere Programme und Windows selbst (z.B. Strg+Alt+Entf) setzen die Beschränkung zurück: dann neu setzen.
        if (!w.clipped || !GetClipCursor(&cur) || !EqualRect(&cur, &rc)) {
            ClipCursor(&rc);
            w.clipped = true;
        }
    } else if (w.clipped) {
        ClipCursor(nullptr);
        w.clipped = false;
    }
}

// Zeiger sofort anpassen, wenn er gerade über dem Inhalt steht (sonst erst bei der nächsten Mausbewegung über
// WM_SETCURSOR).
void update_cursor_now(const Window::Impl& w) {
    if (!w.hwnd) return;
    POINT p;
    if (!GetCursorPos(&p) || WindowFromPoint(p) != w.hwnd) return;
    ScreenToClient(w.hwnd, &p);
    RECT rc = {};
    GetClientRect(w.hwnd, &rc);
    if (!PtInRect(&rc, p)) return;
    SetCursor(w.cursor_mode == CursorMode::Normal ? LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */)
                                                  : nullptr);
}

// Fang aufheben und vergessen: Erst ein neues set_mouse_clip fängt wieder.
void release_mouse_clip(Window::Impl& w) {
    w.clip_requested = false;
    update_clip(w);
}

void push_type(Window::Impl& w, EventType type) {
    Event e;
    e.type = type;
    w.push(e);
}

// Zentrieren (Window::center) und Holen eines Hintergrundfensters (reveal) teilen sich diese Rechnung.
bool center_window(Window::Impl& w) {
    if (!w.hwnd || w.mode != WindowMode::Windowed || w.config.placed) return false;  // Kachel bleibt, wo sie ist
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoA(MonitorFromWindow(w.hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
        log::warn("Fenster zentrieren: GetMonitorInfoA Fehler %lu", GetLastError());
        return false;
    }
    RECT win = {};
    GetWindowRect(w.hwnd, &win);
    const RECT& area = mi.rcWork;
    // Ein Fenster größer als der Arbeitsbereich beginnt oben links, damit die Titelleiste erreichbar bleibt.
    const int x = area.left + std::max(0, static_cast<int>((area.right - area.left) - (win.right - win.left))) / 2;
    const int y = area.top + std::max(0, static_cast<int>((area.bottom - area.top) - (win.bottom - win.top))) / 2;
    if (!SetWindowPos(w.hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE)) {
        log::warn("Fenster zentrieren: SetWindowPos Fehler %lu", GetLastError());
        return false;
    }
    log::info("Fenster zentriert: %d,%d (%ldx%ld) im Arbeitsbereich %ld,%ld bis %ld,%ld", x, y, win.right - win.left,
              win.bottom - win.top, area.left, area.top, area.right, area.bottom);
    return true;
}

// Hintergrundmodus (Handbuch 18, #3753): Das Fenster liegt außerhalb aller Bildschirme, die Taskleiste zeigt es aber.
// Ein Klick darauf (WM_ACTIVATE, SC_RESTORE, SC_MINIMIZE) holt es auf den Hauptbildschirm, ohne den Fokus zu nehmen.
// Von selbst kommt es nie hervor.
void reveal(Window::Impl& w) {
    if (!w.away) return;
    w.away = false;
    if (!center_window(w)) w.away = true;
}

// WM_CLOSE auf ein geholtes Hintergrundfenster schickt es wieder weg, der Lauf geht weiter.
bool hide_again(Window::Impl& w) {
    if (w.away || w.config.activate || w.config.placed || !w.config.visible || !w.hwnd) return false;
    SetWindowPos(w.hwnd, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    w.away = true;
    return true;
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (msg == WM_GETMINMAXINFO) {  // kommt schon vor WM_NCCREATE
        auto* mm = reinterpret_cast<MINMAXINFO*>(lparam);
        mm->ptMaxTrackSize.x = mm->ptMaxTrackSize.y = kMaxWindowSide;
        return 0;
    }
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* w = reinterpret_cast<Window::Impl*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!w) return DefWindowProcW(hwnd, msg, wparam, lparam);

    switch (msg) {
        case WM_CLOSE: {
            if (hide_again(*w)) return 0;  // geholtes Hintergrundfenster: wieder wegschicken, der Lauf geht weiter
            Event e;
            e.type = EventType::Quit;
            w->push(e);
            w->quit = true;
            return 0;
        }
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            if (msg == WM_SYSKEYDOWN && wparam == VK_F4) break;  // Alt+F4: DefWindowProc schickt WM_CLOSE
            Event e;
            e.type = EventType::KeyDown;
            e.key = key_from_lparam(wparam, lparam);
            e.repeat = (lparam >> 30) & 1;
            // Alt+Enter (Bit 29 = Alt): einmal je Druck umschalten, das Enter kommt im Spiel nicht an (Handbuch 7). Im
            // Hintergrundmodus ohne Wirkung.
            if (msg == WM_SYSKEYDOWN && wparam == VK_RETURN && ((lparam >> 29) & 1)) {
                if (!e.repeat && w->config.activate) push_type(*w, EventType::DisplayToggle);
                w->swallowed_enter = e.key;
                return 0;
            }
            if (e.key == w->swallowed_enter) {
                if (e.repeat) return 0;  // Alt vor Enter losgelassen
                w->swallowed_enter = Key::Unknown;
            }
            w->push(e);
            return 0;
        }
        case WM_KEYUP:
        case WM_SYSKEYUP: {
            Event e;
            e.type = EventType::KeyUp;
            e.key = key_from_lparam(wparam, lparam);
            if (e.key != Key::Unknown && e.key == w->swallowed_enter) {
                w->swallowed_enter = Key::Unknown;
                return 0;
            }
            w->push(e);
            return 0;
        }
        case WM_SYSCHAR:
            if (wparam == VK_RETURN) return 0;  // sonst Warnton
            break;
        case WM_CHAR: {
            const auto unit = static_cast<wchar_t>(wparam);
            uint32_t cp = unit;
            if (unit >= 0xD800 && unit < 0xDC00) {
                w->high_surrogate = unit;
                return 0;
            }
            if (unit >= 0xDC00 && unit < 0xE000) {
                if (!w->high_surrogate) return 0;
                cp = 0x10000 + ((static_cast<uint32_t>(w->high_surrogate) - 0xD800) << 10) + (unit - 0xDC00);
            }
            w->high_surrogate = 0;
            if (cp < 0x20 || cp == 0x7F) return 0;  // Steuerzeichen kommen als KeyDown
            Event e;
            e.type = EventType::Text;
            e.codepoint = cp;
            e.repeat = (lparam >> 30) & 1;  // gehaltene Taste (Tempotasten des Schaufensters zählen nur den Druck)
            w->push(e);
            return 0;
        }
        case WM_MOUSEMOVE:
            w->push(mouse_event(EventType::MouseMove, lparam, 0));
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN: {
            const uint8_t b = msg == WM_LBUTTONDOWN ? MouseLeft : msg == WM_RBUTTONDOWN ? MouseRight : MouseMiddle;
            SetCapture(hwnd);
            w->push(mouse_event(EventType::MouseDown, lparam, b));
            return 0;
        }
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP: {
            const uint8_t b = msg == WM_LBUTTONUP ? MouseLeft : msg == WM_RBUTTONUP ? MouseRight : MouseMiddle;
            w->push(mouse_event(EventType::MouseUp, lparam, b));
            if (!w->input.buttons) ReleaseCapture();
            return 0;
        }
        case WM_MOUSEWHEEL: {
            w->wheel_rest += GET_WHEEL_DELTA_WPARAM(wparam);
            const int steps = w->wheel_rest / WHEEL_DELTA;
            if (steps) {
                w->wheel_rest -= steps * WHEEL_DELTA;
                Event e;
                e.type = EventType::MouseWheel;
                e.wheel = steps;
                e.x = w->input.mouse_x;
                e.y = w->input.mouse_y;
                w->push(e);
            }
            return 0;
        }
        case WM_INPUT: {
            RAWINPUT ri;
            UINT size = sizeof ri;
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam), RID_INPUT, &ri, &size, sizeof(RAWINPUTHEADER)) !=
                    static_cast<UINT>(-1) &&
                ri.header.dwType == RIM_TYPEMOUSE) {
                handle_raw_mouse(*w, ri.data.mouse);
            }
            break;  // DefWindowProc gibt die Rohdaten frei (Vorgabe der Win32-Doku zu WM_INPUT)
        }
        case WM_SETCURSOR:
            // Original: main_wndproc 0x4021b0 versteckt den Systemzeiger mit SetCursor(nullptr) bei WM_ACTIVATE,
            // create_main_window 0x401fe0 registriert die Klasse ohne Zeiger. Hier nur über dem Inhalt, damit Rahmen
            // und Titelleiste im Fenster bedienbar bleiben.
            if (w->cursor_mode != CursorMode::Normal && reinterpret_cast<HWND>(wparam) == hwnd &&
                LOWORD(lparam) == HTCLIENT) {
                SetCursor(nullptr);
                return TRUE;
            }
            break;
        case WM_SETFOCUS:
        case WM_KILLFOCUS: {
            w->has_focus = msg == WM_SETFOCUS;
            w->abs_valid = false;
            w->swallowed_enter = Key::Unknown;
            // Captured: beim Fokusverlust lösen, beim Fokusgewinn wieder setzen. Der Mausfang wird beim Verlust
            // vergessen.
            if (msg == WM_KILLFOCUS)
                release_mouse_clip(*w);
            else
                update_clip(*w);
            push_type(*w, msg == WM_SETFOCUS ? EventType::FocusGained : EventType::FocusLost);
            return 0;
        }
        case WM_ACTIVATE:
            if (LOWORD(wparam) == WA_INACTIVE)
                release_mouse_clip(*w);
            else
                reveal(*w);  // Klick auf das Symbol in der Taskleiste
            break;           // DefWindowProc setzt beim Aktivieren den Fokus
        case WM_ENTERSIZEMOVE:
            // Fenster ziehen oder Größe ändern: Fang lösen und über FocusLost entschärfen (platform.h).
            w->in_size_move = true;
            release_mouse_clip(*w);
            push_type(*w, EventType::FocusLost);
            break;
        case WM_EXITSIZEMOVE:
            w->in_size_move = false;
            update_clip(*w);
            if (w->has_focus) push_type(*w, EventType::FocusGained);
            break;
        case WM_MOVE:
            update_clip(*w);
            return 0;
        case WM_ACTIVATEAPP:
            if (!wparam) release_mouse_clip(*w);
            // Exklusiv: beim Wegschalten Desktop-Modus zurück und minimieren, beim Zurückkommen über eine nachgereichte
            // Nachricht wieder umstellen, nicht verschachtelt im Aktivierungsaufruf (Handbuch 7).
            if (w->mode == WindowMode::Fullscreen && w->config.visible) {
                if (!wparam && w->mode_changed) {
                    restore_desktop(*w);
                    ShowWindow(hwnd, SW_MINIMIZE);
                } else if (wparam && !w->mode_changed) {
                    PostMessageW(hwnd, kMsgReenterFullscreen, 0, 0);
                }
            }
            break;
        case kMsgReenterFullscreen:
            if (w->mode == WindowMode::Fullscreen && !w->mode_changed) {
                w->mode_changed = apply_exclusive(*w, CDS_FULLSCREEN);
                ShowWindow(hwnd, SW_RESTORE);
                cover_monitor(*w);
            }
            return 0;
        case WM_SIZE:
            if (wparam != SIZE_MINIMIZED) {
                w->width = LOWORD(lparam);
                w->height = HIWORD(lparam);
                Event e;
                e.type = EventType::Resized;
                e.x = w->width;
                e.y = w->height;
                w->push(e);
                update_clip(*w);
            } else {
                release_mouse_clip(*w);
                push_type(*w, EventType::FocusLost);  // minimiert (platform.h)
            }
            return 0;
        case WM_SYSCOMMAND:
            if ((wparam & 0xFFF0) == SC_KEYMENU) return 0;  // Alt öffnet kein Menü (sonst hält das Spiel an)
            if ((wparam & 0xFFF0) == SC_RESTORE || (wparam & 0xFFF0) == SC_MINIMIZE) reveal(*w);
            if (w->mode != WindowMode::Windowed &&
                ((wparam & 0xFFF0) == SC_SCREENSAVE || (wparam & 0xFFF0) == SC_MONITORPOWER))
                return 0;
            break;
        case WM_ERASEBKGND:
            return 1;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

bool register_class() {
    static bool done = false;
    if (done) return true;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */);
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(1));
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        log::error("RegisterClassExW: Fehler %lu", GetLastError());
        return false;
    }
    done = true;
    return true;
}

const char* gl_string(GLenum name) {
    const auto* s = reinterpret_cast<const char*>(glGetString(name));
    return s ? s : "";
}

}  // namespace

Window::Window() : impl_(std::make_unique<Impl>()) {}
Window::~Window() {
    close();
}

bool Window::open(const WindowConfig& config) {
    close();
    Impl& w = *impl_;
    const CursorMode mode = w.cursor_mode;  // ein vor open gesetzter Modus gilt weiter
    w = Impl{};
    w.config = config;
    w.cursor_mode = mode;
    set_dpi_aware();
    if (!register_class()) return false;

    wchar_t title[256] = {};
    MultiByteToWideChar(CP_ACP, 0, config.title ? config.title : "", -1, title, 255);
    int width = config.width, height = config.height;
    if (config.visible && config.activate && !config.placed) shrink_to_work_area(width, height);
    RECT rc = {0, 0, width, height};
    AdjustWindowRect(&rc, kWindowedStyle, FALSE);
    // Schaufenster: das Außenmaß ist vorgegeben, Rahmen eingerechnet (Handbuch 31).
    int pos_x = CW_USEDEFAULT, pos_y = CW_USEDEFAULT, outer_w = rc.right - rc.left, outer_h = rc.bottom - rc.top;
    if (config.placed) {
        pos_x = config.x;
        pos_y = config.y;
        outer_w = config.outer_width;
        outer_h = config.outer_height;
    }
    HWND hwnd = CreateWindowExW(0, kClassName, title, kWindowedStyle, pos_x, pos_y, outer_w, outer_h, nullptr, nullptr,
                                GetModuleHandleW(nullptr), &w);
    if (!hwnd) {
        log::error("CreateWindowExW: Fehler %lu", GetLastError());
        return false;
    }
    w.hwnd = hwnd;
    w.hdc = GetDC(hwnd);

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof pfd;
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    const int format = ChoosePixelFormat(w.hdc, &pfd);
    if (!format || !SetPixelFormat(w.hdc, format, &pfd)) {
        log::error("Pixelformat: Fehler %lu", GetLastError());
        close();
        return false;
    }
    w.hglrc = wglCreateContext(w.hdc);
    if (!w.hglrc || !wglMakeCurrent(w.hdc, w.hglrc)) {
        log::error("wglCreateContext: Fehler %lu", GetLastError());
        close();
        return false;
    }
    w.timer_period = timeBeginPeriod(1) == TIMERR_NOERROR;  // Sleep(1) wirklich etwa 1 ms

    RECT client;
    GetClientRect(hwnd, &client);
    w.width = client.right;
    w.height = client.bottom;
    // config.visible = false (kopflos): nie zeigen. Hintergrund: ohne Aktivierung ganz nach hinten. Über SetWindowPos,
    // weil Windows das erste ShowWindow eines Prozesses durch die Angabe des Aufrufers ersetzt (Handbuch 18).
    if (config.visible) {
        if (config.placed)  // Kachel: vorn, aber ohne den Fokus zu nehmen, nicht dauerhaft oben
            SetWindowPos(hwnd, HWND_TOP, pos_x, pos_y, outer_w, outer_h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        else if (config.activate)
            ShowWindow(hwnd, SW_SHOW);
        else {
            // Außerhalb aller Bildschirme: "hinten" allein lässt das Fenster auf freiem Desktop oder zweitem Monitor
            // voll sichtbar (Handbuch 18). Die Taskleiste zeigt es weiter, ein Klick darauf holt es (reveal).
            SetWindowPos(hwnd, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, 0, 0,
                         SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            w.away = true;
        }
    }
    w.has_focus = GetFocus() == hwnd;
    w.raw_input = register_raw_mouse(hwnd);  // ohne Raw Input läuft alles andere weiter, nur MouseDelta fehlt
    if (config.fullscreen) set_fullscreen(true);
    update_clip(w);
    update_cursor_now(w);
    return true;
}

void Window::close() {
    Impl& w = *impl_;
    if (w.clipped) ClipCursor(nullptr);
    w.clipped = false;
    if (w.raw_input) unregister_raw_mouse();
    w.raw_input = false;
    restore_desktop(w);
    w.mode = WindowMode::Windowed;
    w.clip_requested = false;
    if (w.hglrc) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(w.hglrc);
    }
    if (w.hdc) ReleaseDC(w.hwnd, w.hdc);
    if (w.hwnd) {
        SetWindowLongPtrW(w.hwnd, GWLP_USERDATA, 0);
        DestroyWindow(w.hwnd);
    }
    if (w.timer_period) timeEndPeriod(1);
    w.hwnd = nullptr;
    w.hdc = nullptr;
    w.hglrc = nullptr;
    w.timer_period = false;
}

bool Window::is_open() const {
    return impl_->hwnd != nullptr;
}

bool Window::pump() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            Event e;
            e.type = EventType::Quit;
            impl_->push(e);
            impl_->quit = true;
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (impl_->clipped) update_clip(*impl_);  // fremd zurückgesetzte Beschränkung wiederherstellen
    return !impl_->quit;
}

bool Window::poll_event(Event& out) {
    if (impl_->events.empty()) return false;
    out = impl_->events.front();
    impl_->events.pop_front();
    return true;
}

const InputState& Window::input() const {
    return impl_->input;
}

void Window::swap() {
    SwapBuffers(impl_->hdc);
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): the SDL2 build uses impl_
void Window::set_vsync(bool on) {
    using SwapInterval = BOOL(WINAPI*)(int);
    if (auto fn = reinterpret_cast<SwapInterval>(gl_proc("wglSwapIntervalEXT"))) fn(on ? 1 : 0);
}

bool Window::set_fullscreen(bool on) {
    set_window_mode(on ? WindowMode::Fullscreen : WindowMode::Windowed);
    return on == fullscreen();
}

// Randlos und exklusiv gelten beide als Vollbild.
bool Window::fullscreen() const {
    return impl_->mode != WindowMode::Windowed;
}

bool Window::set_window_mode(WindowMode mode) {
    Impl& w = *impl_;
    if (!w.hwnd || mode == w.mode) return false;
    if (mode != WindowMode::Windowed && !w.config.activate) {
        log::info("Vollbild: im Hintergrundmodus nie");
        return false;
    }
    if (w.mode == WindowMode::Windowed) {
        w.placement.length = sizeof w.placement;
        GetWindowPlacement(w.hwnd, &w.placement);
    }
    restore_desktop(w);
    if (mode == WindowMode::Windowed) {
        SetWindowLongW(w.hwnd, GWL_STYLE, static_cast<LONG>(kWindowedStyle | (w.config.visible ? WS_VISIBLE : 0)));
        SetWindowPos(w.hwnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED | (w.config.visible ? 0 : SWP_NOACTIVATE));
        // Zurück mit der letzten Lage und Größe.
        WINDOWPLACEMENT p = w.placement;
        if (!w.config.visible)
            p.showCmd = SW_HIDE;
        else if (p.showCmd == SW_SHOWMINIMIZED)
            p.showCmd = SW_SHOWNORMAL;
        SetWindowPlacement(w.hwnd, &p);
        w.mode = mode;
    } else {
        if (mode == WindowMode::Fullscreen && !enter_exclusive(w)) {
            log::warn("Vollbild: Modus um %dx%d nicht verfügbar, randlos", w.config.width, w.config.height);
            mode = WindowMode::Borderless;
        }
        cover_monitor(w);
        w.mode = mode;
    }
    update_clip(w);
    return true;
}

WindowMode Window::window_mode() const {
    return impl_->mode;
}

void Window::set_mouse_clip(const int* rect) {
    Impl& w = *impl_;
    w.clip_requested = rect != nullptr;
    if (rect) w.clip_area = {rect[0], rect[1], rect[0] + rect[2], rect[1] + rect[3]};
    update_clip(w);
}

void Window::size(int& width, int& height) const {
    width = impl_->width;
    height = impl_->height;
}

// main_window_center 0x403a20: GetWindowRect(GetDesktopWindow()) und des Fensters, SetWindowPos(desk.right / 2 -
// Breite / 2, desk.bottom / 2 - Höhe / 2) mit 0x305 (SWP_NOSIZE | SWP_NOZORDER | SWP_NOCOPYBITS |
// SWP_NOOWNERZORDER).
// ABWEICHUNG: Mitte des Arbeitsbereichs (rcWork, ohne Taskleiste) des Bildschirms, auf dem das Fenster liegt, statt
// der Mitte des Hauptbildschirms; sonst ragt das Fenster bei kleinen Bildschirmen unter die Taskleiste und landet
// bei mehreren Bildschirmen immer auf dem ersten. Dazu SWP_NOACTIVATE: Zentrieren holt nie den Fokus (Testläufe mit
// --background). Nur XP-Funktionen (MonitorFromWindow, GetMonitorInfoA, SetWindowPos).
bool Window::center() {
    Impl& w = *impl_;
    if (w.away) return false;  // Hintergrundfenster bleibt außerhalb, bis es per Taskleiste geholt wird
    return center_window(w);
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): the SDL2 build uses impl_
GlInfo Window::gl_info() const {
    return {gl_string(GL_VENDOR), gl_string(GL_RENDERER), gl_string(GL_VERSION)};
}

// Hidden und Captured verstecken den Zeiger über WM_SETCURSOR, Captured beschränkt ihn zusätzlich per ClipCursor
// auf den Inhalt, solange das Fenster den Fokus hat. Vorbild Captured: die Maus des Originals läuft exklusiv im
// Vordergrund (SetCooperativeLevel 5 in input_create_mouse 0x533180, docs/engine/eingabe.md 3.1), DirectInput
// versteckt und hält den Zeiger dann selbst.
void Window::set_cursor_mode(CursorMode mode) {
    Impl& w = *impl_;
    if (mode == w.cursor_mode) return;
    w.cursor_mode = mode;
    update_clip(w);
    update_cursor_now(w);
}

CursorMode Window::cursor_mode() const {
    return impl_->cursor_mode;
}

// Alle Modi des Hauptbildschirms über EnumDisplaySettingsA (gibt es seit Windows 95). Windows listet viele Modi
// mehrfach (Ausrichtung, Skalierung, Ausgabeart); doppelte fallen weg. Sortiert nach Breite, Höhe, Farbtiefe, Hz wie
// in platform.h festgelegt. Das Original sortiert seine Liste für den Auswahldialog anders: Tiefe, Breite, Höhe
// (display_mode_compare_10006670 in der D3D.dll); wer diese Reihenfolge braucht, sortiert selbst um.
int fitting_scale(int, int) {
    return 1;  // Startfenster wie eingestellt (platform.h)
}

std::vector<DisplayMode> display_modes() {
    std::vector<DisplayMode> out;
    for (DWORD i = 0;; ++i) {
        DEVMODEA dm = {};
        dm.dmSize = sizeof dm;
        if (!EnumDisplaySettingsA(nullptr, i, &dm)) break;
        DisplayMode m;
        m.width = static_cast<int>(dm.dmPelsWidth);
        m.height = static_cast<int>(dm.dmPelsHeight);
        m.bits = static_cast<int>(dm.dmBitsPerPel);
        m.hz =
            dm.dmDisplayFrequency > 1 ? static_cast<int>(dm.dmDisplayFrequency) : 0;  // 0 und 1: Vorgabe der Hardware
        out.push_back(m);
    }
    auto key = [](const DisplayMode& m) { return std::make_tuple(m.width, m.height, m.bits, m.hz); };
    std::sort(out.begin(), out.end(), [&](const DisplayMode& a, const DisplayMode& b) { return key(a) < key(b); });
    out.erase(std::unique(out.begin(), out.end(),
                          [&](const DisplayMode& a, const DisplayMode& b) { return key(a) == key(b); }),
              out.end());
    return out;
}

void* gl_proc(const char* name) {
    PROC p = wglGetProcAddress(name);
    const auto v = reinterpret_cast<intptr_t>(p);
    if (v == 0 || v == 1 || v == 2 || v == 3 || v == -1) {
        // Funktionen aus OpenGL 1.1 liefert nur opengl32.dll selbst.
        p = GetProcAddress(GetModuleHandleA("opengl32.dll"), name);
    }
    return reinterpret_cast<void*>(p);
}

}  // namespace restta::platform

// Einstieg: die CRT zerlegt die Kommandozeile auch für WinMain-Programme in __argc/__argv.
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return restta_main(__argc, __argv);
}
