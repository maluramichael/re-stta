// Plattformschicht der Engine: Fenster mit OpenGL-Kontext, Ereignisse, Zeit, Log. Nur engine/platform/ kennt Win32.
#pragma once

#include <cstdint>
#include <string>

namespace restta::platform {

struct WindowConfig {
    int width = 640;
    int height = 480;
    const char* title = "Starship Troopers (restta)";
};

struct GlInfo {
    std::string vendor;
    std::string renderer;
    std::string version;
};

class Window {
public:
    // Legt Fenster und OpenGL-Kontext an (WGL, ohne Erweiterungen, geht ab Windows XP). false bei Fehler, Grund im Log.
    bool open(const WindowConfig& config);
    void close();
    // Nachrichten abarbeiten; false, sobald das Fenster geschlossen werden soll (WM_CLOSE, Esc).
    bool pump();
    void swap();
    GlInfo gl_info() const;
    ~Window() { close(); }

private:
    void* hwnd_ = nullptr;
    void* hdc_ = nullptr;
    void* hglrc_ = nullptr;
};

// Monotone Zeit in Sekunden.
double now_seconds();
void sleep_ms(int ms);

// Ordner der laufenden Exe (mit abschließendem Trenner).
std::string exe_dir();
bool file_exists(const std::string& path);

// Log nach restta.log im Ordner der Exe, jede Zeile sofort geschrieben.
void log(const char* fmt, ...);

}  // namespace restta::platform
