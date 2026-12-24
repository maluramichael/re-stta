// Win32-Backend (ab Windows XP): Fenster, WGL-Kontext, Eingabe-Ereignisse, Rohbewegung (Raw Input), Cursormodus,
// Fenstermodi (Fenster, randlos, exklusiv), Alt+Enter, Mausfang, Bildschirmmodi, Einstieg WinMain. Regeln für Anzeige
// und Hintergrundmodus: re-playbook Handbuch 4, 7, 8 und 18 (Entscheidungen 13.44, 13.45).
// Hintergrundfenster (WindowConfig::activate = false): ohne Aktivierung hinter allen anderen, nie Vollbild, kein
// DisplayToggle. Unsichtbare Fenster (visible = false) bleiben in jedem Modus unsichtbar und stellen den Bildschirm
// nie um (exklusiv wird nur mit CDS_TEST geprüft).
// Nur Funktionen, die es unter XP SP3 gibt (tools/xp_check.py prüft die Importe gegen die Exporte von XP SP3).
#include "platform/win32_window.h"

#include "core/log.h"
#include "re/background.h"

#include <mmsystem.h>

#include <algorithm>
#include <cstdlib>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "winmm.lib")

namespace restta::platform {

namespace {

constexpr DWORD kWindowedStyle = WS_OVERLAPPEDWINDOW;
constexpr wchar_t kClassName[] = L"restta";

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

// Inhalt des Fensters in Bildschirmkoordinaten.
RECT client_rect_on_screen(HWND hwnd) {
    RECT rc = {};
    GetClientRect(hwnd, &rc);
    MapWindowPoints(hwnd, nullptr, reinterpret_cast<POINT*>(&rc), 2);
    return rc;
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

// Außenmaß und Lage eines neuen Fensters samt Rahmen.
struct Frame {
    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;
    int width = 0;
    int height = 0;
};

Frame outer_frame(const WindowConfig& config) {
    int width = config.width, height = config.height;
    if (config.visible && config.activate && !config.placed) shrink_to_work_area(width, height);
    RECT rc = {0, 0, width, height};
    AdjustWindowRect(&rc, kWindowedStyle, FALSE);
    // Schaufenster: das Außenmaß ist vorgegeben, Rahmen eingerechnet (Handbuch 31).
    if (config.placed) return {config.x, config.y, config.outer_width, config.outer_height};
    return {CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top};
}

// Pixelformat und WGL-Kontext auf w.hdc. false bei Fehler, Grund im Log.
bool make_gl_context(Window::Impl& w) {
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
        return false;
    }
    w.hglrc = wglCreateContext(w.hdc);
    if (!w.hglrc || !wglMakeCurrent(w.hdc, w.hglrc)) {
        log::error("wglCreateContext: Fehler %lu", GetLastError());
        return false;
    }
    return true;
}

// config.visible = false (kopflos): nie zeigen. Hintergrund: ohne Aktivierung ganz nach hinten. Über SetWindowPos,
// weil Windows das erste ShowWindow eines Prozesses durch die Angabe des Aufrufers ersetzt (Handbuch 18).
void show_window(Window::Impl& w, const Frame& frame) {
    const WindowConfig& config = w.config;
    if (!config.visible) return;
    if (config.placed)  // Kachel: vorn, aber ohne den Fokus zu nehmen, nicht dauerhaft oben
        SetWindowPos(w.hwnd, HWND_TOP, frame.x, frame.y, frame.width, frame.height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    else if (config.activate)
        ShowWindow(w.hwnd, SW_SHOW);
    else {
        // Außerhalb aller Bildschirme: "hinten" allein lässt das Fenster auf freiem Desktop oder zweitem Monitor
        // voll sichtbar (Handbuch 18). Die Taskleiste zeigt es weiter, ein Klick darauf holt es (reveal).
        SetWindowPos(w.hwnd, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, 0, 0,
                     SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        w.away = true;
    }
}

}  // namespace

bool apply_exclusive(Window::Impl& w, DWORD flags) {
    return ChangeDisplaySettingsExA(w.device, &w.exclusive_mode, nullptr, flags, nullptr) == DISP_CHANGE_SUCCESSFUL;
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

// Fang aufheben und vergessen: Erst ein neues set_mouse_clip fängt wieder.
void release_mouse_clip(Window::Impl& w) {
    w.clip_requested = false;
    update_clip(w);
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

// The A function takes what the other A functions give: UTF-8 with the manifest (utf8.manifest), else the code page.
void show_error(const char* title, const char* text) {
    MessageBoxA(nullptr, text, title, MB_OK | MB_ICONERROR);
}

Window::Window() : impl_(std::make_unique<Impl>()) {}
Window::~Window() {
    close();
}

bool Window::open(const WindowConfig& config) {
    close();
    Impl& w = *impl_;
    reset_for_open(w, config);
    set_dpi_aware();
    if (!register_class()) return false;

    wchar_t title[256] = {};
    MultiByteToWideChar(CP_ACP, 0, config.title ? config.title : "", -1, title, 255);
    const Frame frame = outer_frame(config);
    HWND hwnd = CreateWindowExW(0, kClassName, title, kWindowedStyle, frame.x, frame.y, frame.width, frame.height,
                                nullptr, nullptr, GetModuleHandleW(nullptr), &w);
    if (!hwnd) {
        log::error("CreateWindowExW: Fehler %lu", GetLastError());
        return false;
    }
    w.hwnd = hwnd;
    w.hdc = GetDC(hwnd);
    if (!make_gl_context(w)) {
        close();
        return false;
    }
    w.timer_period = timeBeginPeriod(1) == TIMERR_NOERROR;  // Sleep(1) wirklich etwa 1 ms

    RECT client;
    GetClientRect(hwnd, &client);
    w.width = client.right;
    w.height = client.bottom;
    show_window(w, frame);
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
    return impl_->pop(out);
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
    sort_display_modes(out);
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
