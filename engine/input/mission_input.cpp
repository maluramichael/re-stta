// Eingabe im Einsatz (Belege: entry_d1_message_480d40 0x480d40, input_update_47ed40 0x47ed40,
// input_flags_dispatch_47ec40 0x47ec40, send_626_by_sign_47ece0 0x47ece0, st_user_input_47ca70 0x47ca70; Nvidia-Stand).
#include "input/mission_input.h"

namespace restta::input {

BindingContext UserInputState::binding_context() const {
    BindingContext c;
    c.command = command;
    c.special_mode = special_mode;
    c.esc_only = (flags & UserEscOnly) != 0;
    // Anfang von st_user_input_47ca70: "/" wirkt, wenn table_58cd38_get4 1 liefert oder st[0] Bit 0x40 aus ist.
    c.debug_toggle_allowed = debug_table || (flags & UserFlag40) == 0;
    c.debug_object = debug_object;
    c.debug_camera = (flags & UserDebugCamera) != 0;
    return c;
}

bool on_screen_edge(int x, int y, int logical_w, int logical_h) {
    // Reihenfolge wie im Original: y gegen 0 und Höhe - 1, dann x gegen 0 und Breite - 1 ("test ah, 0x41": kleiner
    // oder gleich). Die Zahlen sind ganz, der float-Vergleich des Originals ist hier exakt.
    const double fx = x, fy = y;
    if (fy <= 0.0) return true;
    if (static_cast<double>(logical_h) - 1.0 <= fy) return true;
    if (fx <= 0.0) return true;
    return static_cast<double>(logical_w) - 1.0 <= fx;
}

void MissionInput::set_edge_pan(bool on) {
    if (on)
        state_.flags |= UserEdgePan;
    else
        state_.flags &= ~static_cast<uint32_t>(UserEdgePan);
}

void MissionInput::tick(const InputFrame& in, double dt, int logical_w, int logical_h, CameraControl& camera,
                        CameraWorld& world, const ActionSink& sink) {
    // Geräteliste: Maus (Gerät 0) vor Tastatur (Gerät 1), input_poll 0x533660. drag_rotate sieht darum den
    // Umschalt-Zustand (CameraLook) des vorigen Ticks, wie im Original 0x627 vor 0x630 im selben Bild.
    tick_mouse(in, dt, logical_w, logical_h, camera);
    tick_keys(in, camera, world, sink);
    // Kamera fortschreiben (Nachricht 8 der Verwaltung und 0x615 an die Kamera, eigene Zeitgeber im Original).
    camera.tick(dt, world);
}

void MissionInput::tick_mouse(const InputFrame& in, double dt, int logical_w, int logical_h, CameraControl& camera) {
    const MouseFrame& m = in.mouse();
    // 0x480d40 L_480f0a: Cursor nach st+0x48/+0x4c, dann input_update_47ed40.
    state_.cursor_x = m.x;
    state_.cursor_y = m.y;

    // a. Sondermodi (state_input_messages_47dfe0 liefert 1): Ende, auch ohne Rad.
    if (state_.special_mode == 0xf || state_.special_mode == 0x10) return;

    // c. Maustasten (input_flags_dispatch_47ec40, Bits +0x27c: 1 links, 2 rechts).
    const uint8_t buttons = m.buttons;
    const bool left = (buttons & platform::MouseLeft) != 0;
    const bool right = (buttons & platform::MouseRight) != 0;
    if (left && right) {
        // Umschalt über die Tasten 0x2a und 0x36 direkt (table280_bit7_533480), gleich wie InputFrame::shift().
        if (!in.shift() && (state_.mouse_flags & 0x1) == 0) camera.drag_zoom(m.dy);  // 0x626(&dy)
    } else if (right) {
        camera.drag_rotate(m.dx, m.dy);  // 0x627(&dx, &dy)
    }
    // Nur links: Auswahlrahmen nachführen (size_state_47f010), gehört der Auswahl (später).

    // d. Bildrand: st[0] Bit 0, weder links noch rechts gehalten ("test byte [edi+0x27c], 3"; die Mitte zählt nicht),
    // Cursor auf dem Rand. Richtung ist die Rohbewegung (0x62a(&dx, &dy) mit +0x294/+0x298), nicht die Seite des
    // Rands. ORIGINAL: Auch ohne Bewegung geht 0x62a an die Kamera; der Cursor auf dem Rand schaltet so den freien
    // Modus ein (Abstand 0, Ziel auf den Augpunkt), ohne zu schwenken.
    if ((state_.flags & UserEdgePan) != 0 && (buttons & (platform::MouseLeft | platform::MouseRight)) == 0 &&
        on_screen_edge(m.x, m.y, logical_w, logical_h)) {
        camera.edge_pan(m.dx, m.dy, dt);
    }

    // e. Rad (send_626_by_sign_47ece0): nur das Vorzeichen.
    camera.wheel(m.wheel);
}

void MissionInput::tick_keys(const InputFrame& in, CameraControl& camera, CameraWorld& world, const ActionSink& sink) {
    if (in.focus_lost()) {
        // ABWEICHUNG: Nach Fokusverlust kommt keine Loslass-Kante (input_frame.h); die Gehalten-Bits des Ziffernblocks
        // würden sonst stehen bleiben. Im Original liest DirectInput ohne Fokus gar nicht (app_is_active 0x533b10).
        state_.flags &= ~static_cast<uint32_t>(UserKeypadMinus | UserKeypadPlus);
    }
    const BindingContext ctx = state_.binding_context();
    bindings_.evaluate(in, ctx, default_mission_bindings(),
                       [&](const ActionEvent& e) { apply(e, camera, world, sink); });
}

// Eine ausgelöste Aktion: Kamera-Aktionen an CameraControl (Ziel 0x5b7ecc), Zustand von st_UserInput nachführen, alles
// außer der Kamera an den Sink.
void MissionInput::apply(const ActionEvent& e, CameraControl& camera, CameraWorld& world, const ActionSink& sink) {
    switch (e.action) {
        case Action::CameraCenterGroup:
            camera.center_next_group(world);
            return;  // 0x62c
        case Action::CameraDynamicDistance:
            camera.dynamic_distance();
            return;  // 0x62d
        case Action::CameraZoomOut:
            camera.zoom_out();
            return;  // 0x62e
        case Action::CameraZoomIn:
            camera.zoom_in();
            return;  // 0x62f
        case Action::CameraShift:
            camera.set_shift(e.a != 0);
            return;  // 0x630
        case Action::CameraPreset:
            camera.preset(e.a, world);
            return;                    // 0x631
        case Action::KeypadMinusHeld:  // L_47cbec, L_47cc01
            if (e.a != 0)
                state_.flags |= UserKeypadMinus;
            else
                state_.flags &= ~static_cast<uint32_t>(UserKeypadMinus);
            break;
        case Action::KeypadPlusHeld:  // L_47cc16, L_47cc2c
            if (e.a != 0)
                state_.flags |= UserKeypadPlus;
            else
                state_.flags &= ~static_cast<uint32_t>(UserKeypadPlus);
            break;
        case Action::DebugCameraToggle:  // Anfang bis L_47cb15: st[0] ^= 0x2
            state_.flags ^= UserDebugCamera;
            break;
        case Action::CancelCommand:
            // state_reset_47ca20 0x47ca20: Zustand (+0x50) und Kommando (+0x68) auf 0 (dazu +0x70, hier nicht geführt).
            // Was dort sonst geschieht (Sondermodus 0xf verlassen 0x47df50, 0x256 bei 0x10, set_flag40_slots_480d10,
            // obj_5b7f08_clear1d14 am HUD), macht der Empfänger des Sinks.
            state_.command = 0;
            state_.special_mode = 0;
            break;
        default:
            break;
    }
    if (sink) sink(e);
}

}  // namespace restta::input
