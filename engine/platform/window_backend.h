// Gemeinsames der Fenster-Backends win32.cpp und sdl2.cpp: Ereignispuffer, Zurücksetzen vor open, Liste der
// Bildschirmmodi. Nur für diese Backends, der Rest der Engine sieht platform/platform.h.
#pragma once

#include "platform/platform.h"

#include <algorithm>
#include <deque>
#include <tuple>
#include <vector>

namespace restta::platform {

// Gepufferte Ereignisse eines Fensters und der Zustand nach ihnen (Window::Impl erbt davon).
struct EventQueue {
    std::deque<Event> events;
    InputState input;

    void push(const Event& e) {
        apply_event(input, e);
        events.push_back(e);
    }

    // Window::poll_event: das älteste Ereignis; false, wenn keins mehr da ist.
    bool pop(Event& out) {
        if (events.empty()) return false;
        out = events.front();
        events.pop_front();
        return true;
    }
};

// Vor Window::open: alles zurück auf Anfang, nur ein vor open gesetzter Cursormodus gilt weiter.
template <typename Impl>
void reset_for_open(Impl& w, const WindowConfig& config) {
    const CursorMode mode = w.cursor_mode;
    w = Impl{};
    w.config = config;
    w.cursor_mode = mode;
}

// display_modes: ohne doppelte, sortiert nach Breite, Höhe, Farbtiefe, Hz (platform.h).
inline void sort_display_modes(std::vector<DisplayMode>& out) {
    auto key = [](const DisplayMode& m) { return std::make_tuple(m.width, m.height, m.bits, m.hz); };
    std::sort(out.begin(), out.end(), [&](const DisplayMode& a, const DisplayMode& b) { return key(a) < key(b); });
    out.erase(std::unique(out.begin(), out.end(),
                          [&](const DisplayMode& a, const DisplayMode& b) { return key(a) == key(b); }),
              out.end());
}

}  // namespace restta::platform
