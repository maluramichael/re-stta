// Win32-Teil der Plattformschicht (ab Windows XP): Fenster, WGL-Kontext, Zeit, Log.
#include "platform.h"

#include <windows.h>
#include <GL/gl.h>

#include <cstdarg>
#include <cstdio>

#pragma comment(lib, "opengl32.lib")

namespace restta::platform {
namespace {

bool g_quit = false;

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_CLOSE:
        g_quit = true;
        return 0;
    case WM_KEYDOWN:
        if (wparam == VK_ESCAPE) g_quit = true;
        return 0;
    default:
        return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

std::FILE* log_file() {
    static std::FILE* f = std::fopen((exe_dir() + "restta.log").c_str(), "w");
    return f;
}

const char* gl_string(GLenum name) {
    const auto* s = reinterpret_cast<const char*>(glGetString(name));
    return s ? s : "";
}

}  // namespace

bool Window::open(const WindowConfig& config) {
    HINSTANCE instance = GetModuleHandleA(nullptr);
    WNDCLASSA wc = {};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.lpszClassName = "restta";
    if (!RegisterClassA(&wc)) {
        log("RegisterClassA: Fehler %lu", GetLastError());
        return false;
    }
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = {0, 0, config.width, config.height};
    AdjustWindowRect(&rc, style, FALSE);
    HWND hwnd = CreateWindowA("restta", config.title, style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                              rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        log("CreateWindowA: Fehler %lu", GetLastError());
        return false;
    }
    HDC hdc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    const int format = ChoosePixelFormat(hdc, &pfd);
    if (!format || !SetPixelFormat(hdc, format, &pfd)) {
        log("Pixelformat: Fehler %lu", GetLastError());
        return false;
    }
    HGLRC hglrc = wglCreateContext(hdc);
    if (!hglrc || !wglMakeCurrent(hdc, hglrc)) {
        log("wglCreateContext: Fehler %lu", GetLastError());
        return false;
    }
    hwnd_ = hwnd;
    hdc_ = hdc;
    hglrc_ = hglrc;
    return true;
}

void Window::close() {
    if (hglrc_) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(static_cast<HGLRC>(hglrc_));
    }
    if (hdc_) ReleaseDC(static_cast<HWND>(hwnd_), static_cast<HDC>(hdc_));
    if (hwnd_) DestroyWindow(static_cast<HWND>(hwnd_));
    hwnd_ = hdc_ = hglrc_ = nullptr;
}

bool Window::pump() {
    MSG msg;
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return !g_quit;
}

void Window::swap() { SwapBuffers(static_cast<HDC>(hdc_)); }

GlInfo Window::gl_info() const { return {gl_string(GL_VENDOR), gl_string(GL_RENDERER), gl_string(GL_VERSION)}; }

double now_seconds() {
    static const double freq = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / freq;
}

void sleep_ms(int ms) { Sleep(static_cast<DWORD>(ms)); }

std::string exe_dir() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string dir(path);
    return dir.substr(0, dir.find_last_of("\\/") + 1);
}

bool file_exists(const std::string& path) { return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

void log(const char* fmt, ...) {
    std::FILE* f = log_file();
    if (!f) return;
    va_list args;
    va_start(args, fmt);
    std::vfprintf(f, fmt, args);
    va_end(args);
    std::fputc('\n', f);
    std::fflush(f);
}

}  // namespace restta::platform
