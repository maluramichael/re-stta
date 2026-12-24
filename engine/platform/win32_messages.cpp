// Fensterprozedur des Win32-Backends: Nachrichten des Systems werden Ereignisse (Tasten, Text, Maus, Rohbewegung,
// Fokus) oder steuern Mausfang, Fenstermodus und Hintergrundfenster. Regeln für Anzeige und Hintergrundmodus stehen
// am Kopf von win32.cpp.
#include "platform/win32_window.h"

#include <windowsx.h>

#include <optional>

namespace restta::platform {
namespace {

constexpr LONG kMaxWindowSide = 16384;  // Fenster größer als der Bildschirm für große Aufnahmen (Handbuch 4)

// Ergebnis einer Nachricht; leer: weiter an DefWindowProcW.
using Handled = std::optional<LRESULT>;

struct Message {
    HWND hwnd = nullptr;
    UINT msg = 0;
    WPARAM wparam = 0;
    LPARAM lparam = 0;
};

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

void push_type(Window::Impl& w, EventType type) {
    Event e;
    e.type = type;
    w.push(e);
}

Handled on_close(Window::Impl& w) {
    if (hide_again(w)) return 0;  // geholtes Hintergrundfenster: wieder wegschicken, der Lauf geht weiter
    push_type(w, EventType::Quit);
    w.quit = true;
    return 0;
}

Handled on_key_down(Window::Impl& w, const Message& m) {
    if (m.msg == WM_SYSKEYDOWN && m.wparam == VK_F4) return std::nullopt;  // Alt+F4: DefWindowProc schickt WM_CLOSE
    Event e;
    e.type = EventType::KeyDown;
    e.key = key_from_lparam(m.wparam, m.lparam);
    e.repeat = (m.lparam >> 30) & 1;
    // Alt+Enter (Bit 29 = Alt): einmal je Druck umschalten, das Enter kommt im Spiel nicht an (Handbuch 7). Im
    // Hintergrundmodus ohne Wirkung.
    if (m.msg == WM_SYSKEYDOWN && m.wparam == VK_RETURN && ((m.lparam >> 29) & 1)) {
        if (!e.repeat && w.config.activate) push_type(w, EventType::DisplayToggle);
        w.swallowed_enter = e.key;
        return 0;
    }
    if (e.key == w.swallowed_enter) {
        if (e.repeat) return 0;  // Alt vor Enter losgelassen
        w.swallowed_enter = Key::Unknown;
    }
    w.push(e);
    return 0;
}

Handled on_key_up(Window::Impl& w, const Message& m) {
    Event e;
    e.type = EventType::KeyUp;
    e.key = key_from_lparam(m.wparam, m.lparam);
    if (e.key != Key::Unknown && e.key == w.swallowed_enter) {
        w.swallowed_enter = Key::Unknown;
        return 0;
    }
    w.push(e);
    return 0;
}

Handled on_sys_char(WPARAM wparam) {
    if (wparam == VK_RETURN) return 0;  // sonst Warnton
    return std::nullopt;
}

Handled on_char(Window::Impl& w, const Message& m) {
    const auto unit = static_cast<wchar_t>(m.wparam);
    uint32_t cp = unit;
    if (unit >= 0xD800 && unit < 0xDC00) {
        w.high_surrogate = unit;
        return 0;
    }
    if (unit >= 0xDC00 && unit < 0xE000) {
        if (!w.high_surrogate) return 0;
        cp = 0x10000 + ((static_cast<uint32_t>(w.high_surrogate) - 0xD800) << 10) + (unit - 0xDC00);
    }
    w.high_surrogate = 0;
    if (cp < 0x20 || cp == 0x7F) return 0;  // Steuerzeichen kommen als KeyDown
    Event e;
    e.type = EventType::Text;
    e.codepoint = cp;
    e.repeat = (m.lparam >> 30) & 1;  // gehaltene Taste (Tempotasten des Schaufensters zählen nur den Druck)
    w.push(e);
    return 0;
}

Handled on_button_down(Window::Impl& w, const Message& m) {
    const uint8_t b = m.msg == WM_LBUTTONDOWN ? MouseLeft : m.msg == WM_RBUTTONDOWN ? MouseRight : MouseMiddle;
    SetCapture(m.hwnd);
    w.push(mouse_event(EventType::MouseDown, m.lparam, b));
    return 0;
}

Handled on_button_up(Window::Impl& w, const Message& m) {
    const uint8_t b = m.msg == WM_LBUTTONUP ? MouseLeft : m.msg == WM_RBUTTONUP ? MouseRight : MouseMiddle;
    w.push(mouse_event(EventType::MouseUp, m.lparam, b));
    if (!w.input.buttons) ReleaseCapture();
    return 0;
}

Handled on_wheel(Window::Impl& w, WPARAM wparam) {
    w.wheel_rest += GET_WHEEL_DELTA_WPARAM(wparam);
    const int steps = w.wheel_rest / WHEEL_DELTA;
    if (steps) {
        w.wheel_rest -= steps * WHEEL_DELTA;
        Event e;
        e.type = EventType::MouseWheel;
        e.wheel = steps;
        e.x = w.input.mouse_x;
        e.y = w.input.mouse_y;
        w.push(e);
    }
    return 0;
}

Handled on_raw_input(Window::Impl& w, LPARAM lparam) {
    RAWINPUT ri;
    UINT size = sizeof ri;
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam), RID_INPUT, &ri, &size, sizeof(RAWINPUTHEADER)) !=
            static_cast<UINT>(-1) &&
        ri.header.dwType == RIM_TYPEMOUSE) {
        handle_raw_mouse(w, ri.data.mouse);
    }
    return std::nullopt;  // DefWindowProc gibt die Rohdaten frei (Vorgabe der Win32-Doku zu WM_INPUT)
}

// Original: main_wndproc 0x4021b0 versteckt den Systemzeiger mit SetCursor(nullptr) bei WM_ACTIVATE,
// create_main_window 0x401fe0 registriert die Klasse ohne Zeiger. Hier nur über dem Inhalt, damit Rahmen und
// Titelleiste im Fenster bedienbar bleiben.
Handled on_set_cursor(const Window::Impl& w, const Message& m) {
    if (w.cursor_mode != CursorMode::Normal && reinterpret_cast<HWND>(m.wparam) == m.hwnd &&
        LOWORD(m.lparam) == HTCLIENT) {
        SetCursor(nullptr);
        return TRUE;
    }
    return std::nullopt;
}

Handled on_focus(Window::Impl& w, UINT msg) {
    w.has_focus = msg == WM_SETFOCUS;
    w.abs_valid = false;
    w.swallowed_enter = Key::Unknown;
    // Captured: beim Fokusverlust lösen, beim Fokusgewinn wieder setzen. Der Mausfang wird beim Verlust vergessen.
    if (msg == WM_KILLFOCUS)
        release_mouse_clip(w);
    else
        update_clip(w);
    push_type(w, msg == WM_SETFOCUS ? EventType::FocusGained : EventType::FocusLost);
    return 0;
}

Handled on_activate(Window::Impl& w, WPARAM wparam) {
    if (LOWORD(wparam) == WA_INACTIVE)
        release_mouse_clip(w);
    else
        reveal(w);        // Klick auf das Symbol in der Taskleiste
    return std::nullopt;  // DefWindowProc setzt beim Aktivieren den Fokus
}

// Fenster ziehen oder Größe ändern: Fang lösen und über FocusLost entschärfen (platform.h).
Handled on_enter_size_move(Window::Impl& w) {
    w.in_size_move = true;
    release_mouse_clip(w);
    push_type(w, EventType::FocusLost);
    return std::nullopt;
}

Handled on_exit_size_move(Window::Impl& w) {
    w.in_size_move = false;
    update_clip(w);
    if (w.has_focus) push_type(w, EventType::FocusGained);
    return std::nullopt;
}

// Exklusiv: beim Wegschalten Desktop-Modus zurück und minimieren, beim Zurückkommen über eine nachgereichte Nachricht
// wieder umstellen, nicht verschachtelt im Aktivierungsaufruf (Handbuch 7).
Handled on_activate_app(Window::Impl& w, const Message& m) {
    if (!m.wparam) release_mouse_clip(w);
    if (w.mode != WindowMode::Fullscreen || !w.config.visible) return std::nullopt;
    if (!m.wparam && w.mode_changed) {
        restore_desktop(w);
        ShowWindow(m.hwnd, SW_MINIMIZE);
    } else if (m.wparam && !w.mode_changed) {
        PostMessageW(m.hwnd, kMsgReenterFullscreen, 0, 0);
    }
    return std::nullopt;
}

Handled on_reenter_fullscreen(Window::Impl& w, HWND hwnd) {
    if (w.mode == WindowMode::Fullscreen && !w.mode_changed) {
        w.mode_changed = apply_exclusive(w, CDS_FULLSCREEN);
        ShowWindow(hwnd, SW_RESTORE);
        cover_monitor(w);
    }
    return 0;
}

Handled on_size(Window::Impl& w, const Message& m) {
    if (m.wparam == SIZE_MINIMIZED) {
        release_mouse_clip(w);
        push_type(w, EventType::FocusLost);  // minimiert (platform.h)
        return 0;
    }
    w.width = LOWORD(m.lparam);
    w.height = HIWORD(m.lparam);
    Event e;
    e.type = EventType::Resized;
    e.x = w.width;
    e.y = w.height;
    w.push(e);
    update_clip(w);
    return 0;
}

Handled on_sys_command(Window::Impl& w, WPARAM wparam) {
    const WPARAM command = wparam & 0xFFF0;
    if (command == SC_KEYMENU) return 0;  // Alt öffnet kein Menü (sonst hält das Spiel an)
    if (command == SC_RESTORE || command == SC_MINIMIZE) reveal(w);
    if (w.mode != WindowMode::Windowed && (command == SC_SCREENSAVE || command == SC_MONITORPOWER)) return 0;
    return std::nullopt;
}

Handled dispatch(Window::Impl& w, const Message& m) {
    switch (m.msg) {
        case WM_CLOSE:
            return on_close(w);
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            return on_key_down(w, m);
        case WM_KEYUP:
        case WM_SYSKEYUP:
            return on_key_up(w, m);
        case WM_SYSCHAR:
            return on_sys_char(m.wparam);
        case WM_CHAR:
            return on_char(w, m);
        case WM_MOUSEMOVE:
            w.push(mouse_event(EventType::MouseMove, m.lparam, 0));
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            return on_button_down(w, m);
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            return on_button_up(w, m);
        case WM_MOUSEWHEEL:
            return on_wheel(w, m.wparam);
        case WM_INPUT:
            return on_raw_input(w, m.lparam);
        case WM_SETCURSOR:
            return on_set_cursor(w, m);
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            return on_focus(w, m.msg);
        case WM_ACTIVATE:
            return on_activate(w, m.wparam);
        case WM_ENTERSIZEMOVE:
            return on_enter_size_move(w);
        case WM_EXITSIZEMOVE:
            return on_exit_size_move(w);
        case WM_MOVE:
            update_clip(w);
            return 0;
        case WM_ACTIVATEAPP:
            return on_activate_app(w, m);
        case kMsgReenterFullscreen:
            return on_reenter_fullscreen(w, m.hwnd);
        case WM_SIZE:
            return on_size(w, m);
        case WM_SYSCOMMAND:
            return on_sys_command(w, m.wparam);
        case WM_ERASEBKGND:
            return 1;
        default:
            return std::nullopt;
    }
}

}  // namespace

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
    if (const Handled result = dispatch(*w, {hwnd, msg, wparam, lparam})) return *result;
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

}  // namespace restta::platform
