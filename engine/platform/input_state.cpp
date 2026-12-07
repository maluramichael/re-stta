// Gemeinsamer Teil der Eingabe: InputState aus Ereignissen pflegen (für alle Backends gleich).
#include "platform/platform.h"

namespace restta::platform {

void apply_event(InputState& s, const Event& e) {
    switch (e.type) {
        case EventType::KeyDown:
            s.keys[static_cast<uint8_t>(e.key)] = true;
            break;
        case EventType::KeyUp:
            s.keys[static_cast<uint8_t>(e.key)] = false;
            break;
        case EventType::MouseMove:
            s.mouse_x = e.x;
            s.mouse_y = e.y;
            break;
        case EventType::MouseDown:
            s.mouse_x = e.x;
            s.mouse_y = e.y;
            s.buttons = static_cast<uint8_t>(s.buttons | e.button);
            break;
        case EventType::MouseUp:
            s.mouse_x = e.x;
            s.mouse_y = e.y;
            s.buttons = static_cast<uint8_t>(s.buttons & ~e.button);
            break;
        case EventType::FocusGained:
            s.focused = true;
            break;
        case EventType::FocusLost:
            // Ohne Fokus kommen keine KeyUp mehr: alles loslassen, sonst bleiben Tasten hängen.
            s.focused = false;
            s.keys.fill(false);
            s.buttons = 0;
            break;
        default:
            break;
    }
}

}  // namespace restta::platform
