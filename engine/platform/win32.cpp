// Win32-Backend (ab Windows XP): Fenster, WGL-Kontext, Eingabe-Ereignisse, Vollbild, Einstieg WinMain.
// Nur Funktionen, die es unter XP SP3 gibt (tools/check_xp.py prüft die Importe gegen die DLLs vom XP-Testrechner).
#include "platform/platform.h"

#include "core/log.h"
#include "platform/gl.h"

#include <mmsystem.h>
#include <windowsx.h>

#include <cstdlib>
#include <deque>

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
    // Vollbild
    bool fullscreen = false;
    bool mode_changed = false;
    DWORD windowed_style = 0;
    RECT windowed_rect = {};

    void push(const Event& e) {
        apply_event(input, e);
        events.push_back(e);
    }
};

namespace {

constexpr DWORD kWindowedStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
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

bool apply_display_mode(int width, int height) {
    DEVMODEA dm = {};
    dm.dmSize = sizeof dm;
    dm.dmPelsWidth = static_cast<DWORD>(width);
    dm.dmPelsHeight = static_cast<DWORD>(height);
    dm.dmBitsPerPel = 32;
    dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL;
    if (ChangeDisplaySettingsA(&dm, CDS_FULLSCREEN) == DISP_CHANGE_SUCCESSFUL) return true;
    dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
    return ChangeDisplaySettingsA(&dm, CDS_FULLSCREEN) == DISP_CHANGE_SUCCESSFUL;
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* w = reinterpret_cast<Window::Impl*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!w) return DefWindowProcW(hwnd, msg, wparam, lparam);

    switch (msg) {
    case WM_CLOSE: {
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
        w->push(e);
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: {
        Event e;
        e.type = EventType::KeyUp;
        e.key = key_from_lparam(wparam, lparam);
        w->push(e);
        return 0;
    }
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
        w->push(e);
        return 0;
    }
    case WM_MOUSEMOVE: w->push(mouse_event(EventType::MouseMove, lparam, 0)); return 0;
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
    case WM_SETFOCUS:
    case WM_KILLFOCUS: {
        Event e;
        e.type = msg == WM_SETFOCUS ? EventType::FocusGained : EventType::FocusLost;
        w->push(e);
        return 0;
    }
    case WM_ACTIVATEAPP:
        // Im Vollbild mit Moduswechsel: beim Wegschalten Desktop-Modus zurück und minimieren, beim Zurückkommen wieder.
        if (w->fullscreen && w->mode_changed) {
            if (wparam) {
                apply_display_mode(w->config.width, w->config.height);
                ShowWindow(hwnd, SW_RESTORE);
                SetWindowPos(hwnd, HWND_TOP, 0, 0, w->config.width, w->config.height, SWP_NOACTIVATE);
            } else {
                ChangeDisplaySettingsA(nullptr, 0);
                ShowWindow(hwnd, SW_MINIMIZE);
            }
        }
        break;
    case WM_SIZE:
        if (wparam != SIZE_MINIMIZED) {
            w->width = LOWORD(lparam);
            w->height = HIWORD(lparam);
            Event e;
            e.type = EventType::Resized;
            e.x = w->width;
            e.y = w->height;
            w->push(e);
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wparam & 0xFFF0) == SC_KEYMENU) return 0;  // Alt öffnet kein Menü (sonst hält das Spiel an)
        if (w->fullscreen && ((wparam & 0xFFF0) == SC_SCREENSAVE || (wparam & 0xFFF0) == SC_MONITORPOWER)) return 0;
        break;
    case WM_ERASEBKGND: return 1;
    default: break;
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
Window::~Window() { close(); }

bool Window::open(const WindowConfig& config) {
    close();
    Impl& w = *impl_;
    w = Impl{};
    w.config = config;
    if (!register_class()) return false;

    wchar_t title[256] = {};
    MultiByteToWideChar(CP_ACP, 0, config.title ? config.title : "", -1, title, 255);
    RECT rc = {0, 0, config.width, config.height};
    AdjustWindowRect(&rc, kWindowedStyle, FALSE);
    HWND hwnd = CreateWindowExW(0, kClassName, title, kWindowedStyle, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left,
                                rc.bottom - rc.top, nullptr, nullptr, GetModuleHandleW(nullptr), &w);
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
    ShowWindow(hwnd, config.activate ? SW_SHOW : SW_SHOWNOACTIVATE);
    if (config.fullscreen) set_fullscreen(true);
    return true;
}

void Window::close() {
    Impl& w = *impl_;
    if (w.fullscreen) set_fullscreen(false);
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

bool Window::is_open() const { return impl_->hwnd != nullptr; }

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
    return !impl_->quit;
}

bool Window::poll_event(Event& out) {
    if (impl_->events.empty()) return false;
    out = impl_->events.front();
    impl_->events.pop_front();
    return true;
}

const InputState& Window::input() const { return impl_->input; }

void Window::swap() { SwapBuffers(impl_->hdc); }

void Window::set_vsync(bool on) {
    using SwapInterval = BOOL(WINAPI*)(int);
    if (auto fn = reinterpret_cast<SwapInterval>(gl_proc("wglSwapIntervalEXT"))) fn(on ? 1 : 0);
}

bool Window::set_fullscreen(bool on) {
    Impl& w = *impl_;
    if (!w.hwnd || on == w.fullscreen) return on == w.fullscreen;
    if (on) {
        w.windowed_style = static_cast<DWORD>(GetWindowLongW(w.hwnd, GWL_STYLE));
        GetWindowRect(w.hwnd, &w.windowed_rect);
        int x = 0, y = 0, cx = w.config.width, cy = w.config.height;
        w.mode_changed = apply_display_mode(cx, cy);
        if (!w.mode_changed) {
            // Ersatz: randloses Fenster über den ganzen Bildschirm, ohne Moduswechsel.
            MONITORINFO mi = {};
            mi.cbSize = sizeof mi;
            GetMonitorInfoA(MonitorFromWindow(w.hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
            x = mi.rcMonitor.left;
            y = mi.rcMonitor.top;
            cx = mi.rcMonitor.right - mi.rcMonitor.left;
            cy = mi.rcMonitor.bottom - mi.rcMonitor.top;
            log::warn("Vollbild: Modus %dx%d nicht verfügbar, randloses Fenster %dx%d", w.config.width,
                      w.config.height, cx, cy);
        }
        SetWindowLongW(w.hwnd, GWL_STYLE, static_cast<LONG>(WS_POPUP | WS_VISIBLE));
        SetWindowPos(w.hwnd, HWND_TOP, x, y, cx, cy, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        w.fullscreen = true;
    } else {
        if (w.mode_changed) ChangeDisplaySettingsA(nullptr, 0);
        w.mode_changed = false;
        SetWindowLongW(w.hwnd, GWL_STYLE, static_cast<LONG>(w.windowed_style));
        const RECT& r = w.windowed_rect;
        SetWindowPos(w.hwnd, HWND_NOTOPMOST, r.left, r.top, r.right - r.left, r.bottom - r.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        w.fullscreen = false;
    }
    return true;
}

bool Window::fullscreen() const { return impl_->fullscreen; }

void Window::size(int& width, int& height) const {
    width = impl_->width;
    height = impl_->height;
}

GlInfo Window::gl_info() const { return {gl_string(GL_VENDOR), gl_string(GL_RENDERER), gl_string(GL_VERSION)}; }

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
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) { return restta_main(__argc, __argv); }
