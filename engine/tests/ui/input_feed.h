// Gemeinsame Eingabe der UI-Tests: liefert Plattform-Ereignisse an einen echten InputSampler und schließt je Takt ein
// InputFrame ab. Zeigertasten und Tastatur haben je eine Funktion für Drücken und Loslassen.
#pragma once

#include <cstdint>

#include "input/input_frame.h"
#include "platform/platform.h"

namespace restta::test_ui {

struct InputFeed {
    input::InputSampler sampler;
    int x = 0, y = 0;

    void move(int nx, int ny) {
        x = nx;
        y = ny;
        platform::Event e;
        e.type = platform::EventType::MouseMove;
        e.x = x;
        e.y = y;
        sampler.on_event(e);
    }
    // Bewegung mit relativem Anteil (MouseDelta vor MouseMove), wie beim Ziehen mit gefangenem Zeiger.
    void move_with_delta(int nx, int ny) {
        platform::Event d;
        d.type = platform::EventType::MouseDelta;
        d.dx = nx - x;
        d.dy = ny - y;
        sampler.on_event(d);
        move(nx, ny);
    }
    void press(uint8_t button) { mouse_event(platform::EventType::MouseDown, button); }
    void release(uint8_t button) { mouse_event(platform::EventType::MouseUp, button); }
    // Linke Taste an der letzten Position.
    void left(bool down) {
        mouse_event(down ? platform::EventType::MouseDown : platform::EventType::MouseUp, platform::MouseLeft);
    }
    void key_down(platform::Key k) { key_event(platform::EventType::KeyDown, k); }
    void key_up(platform::Key k) { key_event(platform::EventType::KeyUp, k); }
    void text(uint32_t codepoint) {
        platform::Event e;
        e.type = platform::EventType::Text;
        e.codepoint = codepoint;
        sampler.on_event(e);
    }
    void window_focus_lost() {
        platform::Event e;
        e.type = platform::EventType::FocusLost;
        sampler.on_event(e);
    }
    input::InputFrame frame() { return sampler.end_tick(1.0 / 30.0); }

private:
    void mouse_event(platform::EventType type, uint8_t button) {
        platform::Event e;
        e.type = type;
        e.x = x;
        e.y = y;
        e.button = button;
        sampler.on_event(e);
    }
    void key_event(platform::EventType type, platform::Key k) {
        platform::Event e;
        e.type = type;
        e.key = k;
        sampler.on_event(e);
    }
};

}  // namespace restta::test_ui
