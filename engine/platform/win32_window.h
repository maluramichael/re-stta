// Zustand des Win32-Fensters (Window::Impl) und was win32.cpp (Fenster, Modi, Mausfang) und win32_messages.cpp
// (Fensterprozedur) voneinander brauchen. Nur für diese beiden Dateien.
#pragma once

#include "platform/gl.h"  // windows.h
#include "platform/platform.h"
#include "platform/window_backend.h"

namespace restta::platform {

struct Window::Impl : EventQueue {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    HGLRC hglrc = nullptr;
    bool quit = false;
    bool timer_period = false;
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

// Nachgereicht nach WM_ACTIVATEAPP: exklusiven Modus wieder einstellen (Handbuch 7).
constexpr UINT kMsgReenterFullscreen = WM_APP + 1;

// win32_messages.cpp
LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

// win32.cpp
bool apply_exclusive(Window::Impl& w, DWORD flags);
void restore_desktop(Window::Impl& w);
// Randlos über den Bildschirm, auf dem das Fenster steht. Ein unsichtbares Fenster bleibt unsichtbar.
void cover_monitor(Window::Impl& w);
// ClipCursor passend zu set_mouse_clip bzw. zum Modus Captured (Handbuch 8).
void update_clip(Window::Impl& w);
// Fang aufheben und vergessen: Erst ein neues set_mouse_clip fängt wieder.
void release_mouse_clip(Window::Impl& w);
// Hintergrundfenster auf den Hauptbildschirm holen, ohne den Fokus zu nehmen (Handbuch 18, #3753).
void reveal(Window::Impl& w);
// WM_CLOSE auf ein geholtes Hintergrundfenster schickt es wieder weg; true, wenn das geschah.
bool hide_again(Window::Impl& w);

}  // namespace restta::platform
