// Fenster, randlos, Alt+Enter und Mausfang als testbare Bausteine (#3311, #3314, #3321, #3361; re-playbook HANDBUCH.md
// Abschnitte 7, 8, 22). Gemeinsam für unsere D3D.dll (window_first_setup in src/d3d/game/d3d_04.cpp), die
// Fensterprozedur (src/re/game/window.cpp), die Eingabe (src/re/game/input.cpp) und tests/tests.cpp, damit die Tests
// genau den Code prüfen, der im Spiel läuft. Nur Windows-API, kein Zustand des Spiels.
#pragma once
#include <windows.h>

namespace re::display {

constexpr UINT kQuiet = SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE;  // nie aktivieren, Z-Reihenfolge lassen

// Fenster mit Rahmen, Client w x h (passt es nicht in work, mit gleichem Seitenverhältnis kleiner), mittig in work.
// Liefert die gesetzte Client-Größe.
inline SIZE set_windowed(HWND h, int w, int h_px, const RECT& work) {
    const LONG visible = GetWindowLongA(h, GWL_STYLE) & WS_VISIBLE;
    const DWORD style = WS_OVERLAPPEDWINDOW | visible;
    SetWindowLongA(h, GWL_STYLE, static_cast<LONG>(style));
    RECT frame{0, 0, 0, 0};
    AdjustWindowRect(&frame, style, FALSE);  // Rahmenmaße (links/oben negativ)
    const int fw = frame.right - frame.left, fh = frame.bottom - frame.top;
    const int aw = work.right - work.left - fw, ah = work.bottom - work.top - fh;  // größter Client in work
    int cw = w, ch = h_px;
    if (aw > 0 && ah > 0 && (cw > aw || ch > ah)) {
        if (static_cast<long long>(aw) * h_px >= static_cast<long long>(ah) * w) {
            ch = ah;
            cw = static_cast<int>(static_cast<long long>(ah) * w / h_px);
        } else {
            cw = aw;
            ch = static_cast<int>(static_cast<long long>(aw) * h_px / w);
        }
    }
    const int x = work.left + (work.right - work.left - cw - fw) / 2,
              y = work.top + (work.bottom - work.top - ch - fh) / 2;
    SetWindowPos(h, nullptr, x, y, cw + fw, ch + fh, kQuiet);
    return {cw, ch};
}

// Randlos: WS_POPUP über den ganzen Monitor.
inline void set_borderless(HWND h, const RECT& monitor) {
    SetWindowLongA(h, GWL_STYLE, WS_POPUP | (GetWindowLongA(h, GWL_STYLE) & WS_VISIBLE));
    SetWindowPos(h, nullptr, monitor.left, monitor.top, monitor.right - monitor.left, monitor.bottom - monitor.top,
                 kQuiet);
}

inline MONITORINFO monitor_of(HWND h) {
    MONITORINFO mi{};
    mi.cbSize = sizeof mi;
    GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi);
    return mi;
}

// Alt+Enter: Fenster und randlos tauschen. Zurück ins Fenster mit der gemerkten Lage, ohne gemerkte Lage (randlos
// gestartet) über drei Viertel der Arbeitsfläche. Liefert den neuen Modus: 0 Fenster, 1 randlos.
inline DWORD toggle_borderless(HWND h, WINDOWPLACEMENT& saved) {
    const MONITORINFO mi = monitor_of(h);
    if (GetWindowLongA(h, GWL_STYLE) & WS_CAPTION) {
        saved.length = sizeof saved;
        GetWindowPlacement(h, &saved);
        set_borderless(h, mi.rcMonitor);
        return 1;
    }
    SetWindowLongA(h, GWL_STYLE, WS_OVERLAPPEDWINDOW | (GetWindowLongA(h, GWL_STYLE) & WS_VISIBLE));
    if (saved.length) {
        // Nie aktivieren und ein unsichtbares Fenster (Tests) nicht zeigen; maximiert bleibt maximiert.
        if (!IsWindowVisible(h))
            saved.showCmd = SW_HIDE;
        else if (saved.showCmd != SW_SHOWMAXIMIZED)
            saved.showCmd = SW_SHOWNOACTIVATE;
        SetWindowPlacement(h, &saved);
        SetWindowPos(h, nullptr, 0, 0, 0, 0, kQuiet | SWP_NOMOVE | SWP_NOSIZE);
    } else {
        const RECT& a = mi.rcWork;
        const int cw = (a.right - a.left) * 3 / 4, ch = (a.bottom - a.top) * 3 / 4;
        SetWindowPos(h, nullptr, a.left + (a.right - a.left - cw) / 2, a.top + (a.bottom - a.top - ch) / 2, cw, ch,
                     kQuiet);
    }
    return 0;
}

// WM_SYSKEYDOWN mit VK_RETURN, Alt (Bit 29), ohne Wiederholung (Bit 30): einmal umschalten.
inline bool is_alt_enter(UINT msg, WPARAM wp, LPARAM lp) {
    return msg == WM_SYSKEYDOWN && wp == VK_RETURN && (lp & (LPARAM(1) << 29)) && !(lp & (LPARAM(1) << 30));
}
// WM_SYSCHAR mit Enter verschlucken, sonst Warnton.
inline bool swallow_syschar(UINT msg, WPARAM wp) {
    return msg == WM_SYSCHAR && wp == VK_RETURN;
}

// Mausfang scharf schalten (+1, Klick in den Client) oder freigeben (-1: Alt+Tab, Fokus weg, Ziehen, Minimieren).
inline int capture_arm_change(UINT msg, WPARAM wp) {
    switch (msg) {
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
            return 1;
        case WM_KILLFOCUS:
        case WM_ENTERSIZEMOVE:
            return -1;
        case WM_ACTIVATE:
            return LOWORD(wp) == WA_INACTIVE ? -1 : 0;
        case WM_SIZE:
            return wp == SIZE_MINIMIZED ? -1 : 0;
        default:
            return 0;
    }
}

// Mausfang als Entscheidung: Rechteck in Bildschirmkoordinaten oder frei (false).
struct CaptureState {
    bool enabled = true;      // Einstellung MouseCapture
    bool armed = false;       // nach Klick in den Client
    bool background = false;  // Hintergrundmodus der Testläufe: nie
    bool active = false;      // Fenster aktiv
    bool in_mission = false;  // nur im Einsatz, nicht im Front End
    bool has_view = false;    // Fenstermodus der D3D.dll mit eingepasstem Bild
    RECT view{};              // Bildrechteck im Client
    RECT client{};            // Client (0, 0, Breite, Höhe)
    POINT origin{};           // Client-Ursprung in Bildschirmkoordinaten
};
inline bool capture_target(const CaptureState& s, RECT* out) {
    if (!s.enabled || !s.armed || s.background || !s.active || !s.in_mission || !s.has_view) return false;
    RECT r;
    if (!IntersectRect(&r, &s.view, &s.client)) return false;
    OffsetRect(&r, s.origin.x, s.origin.y);
    *out = r;
    return true;
}

// Hintergrundmodus: Fenster zeigen, ohne es zu aktivieren, und hinter alle anderen legen.
inline void show_in_background(HWND h) {
    ShowWindow(h, SW_SHOWNOACTIVATE);
    SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

}  // namespace re::display
