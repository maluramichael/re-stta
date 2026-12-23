// Knopf GUI_PUSHBUTTON (button.h).
#include "ui/button.h"

namespace restta::ui {

Argb dimmed_colour(Argb colour) {
    // 0x406713: je Kanal fild, fmul 0.3f, __ftol (abschneiden). Byte mal float ist in double exakt, wie im x87.
    auto scale = [](uint32_t c) {
        return static_cast<uint32_t>(static_cast<double>(c) * static_cast<double>(Button::kInactiveFactor)) & 0xffu;
    };
    const uint32_t a = colour >> 24;
    const uint32_t r = scale((colour >> 16) & 0xffu);
    const uint32_t g = scale((colour >> 8) & 0xffu);
    const uint32_t b = scale(colour & 0xffu);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

Button::Button(const RectF& rect, int id, ButtonMode mode)
    : Widget(rect, id), mode_(mode), delay_(mode == ButtonMode::ClickAfterDelay ? kDelayedClickTicks : 0) {}

int Button::slot(ButtonState state) {
    switch (state) {
        case ButtonState::Normal:
            return 0;
        case ButtonState::Hover:
            return 1;
        case ButtonState::Pressed:
            return 2;
    }
    return 0;
}

void Button::set_image(ButtonState state, const ButtonImage& image) {
    images_[slot(state)] = image;
}
void Button::clear_image(ButtonState state) {
    images_[slot(state)].reset();
}
const std::optional<ButtonImage>& Button::image(ButtonState state) const {
    return images_[slot(state)];
}

void Button::set_click_delay(int ticks) {
    delay_ = ticks < 0 ? 0 : ticks;
}

void Button::set_state(UiRoot& root, ButtonState state) {
    if (state_ == state) return;  // jeder Fall prüft zuerst sein eigenes Bit
    switch (state) {
        case ButtonState::Pressed:
            // 0x4060fc: 0x81f an den Bildschirm, dann 0x81a(1) und 0x818(1) an sich selbst.
            root.notify(*this, UiEvent::PressBegin);
            if (state_ == ButtonState::Hover) root.notify(*this, UiEvent::HoverEnd);
            break;
        case ButtonState::Hover:
            // 0x40626b: 0x821 an den Bildschirm, dann 0x819(1) und 0x818(1).
            root.notify(*this, UiEvent::HoverBegin);
            if (state_ == ButtonState::Pressed) root.notify(*this, UiEvent::PressEnd);
            break;
        case ButtonState::Normal:
            // 0x406094: 0x819(1), dann 0x81a(1).
            if (state_ == ButtonState::Pressed) root.notify(*this, UiEvent::PressEnd);
            if (state_ == ButtonState::Hover) root.notify(*this, UiEvent::HoverEnd);
            break;
    }
    state_ = state;
}

void Button::on_hover_enter(UiRoot& root) {
    // 0x816: gesperrt (Bit 0) -> nichts; im Normalzustand -> Hover. (Fokus beim Darüberfahren, Flag 0x1000, haben
    // B2D-Knöpfe nicht.)
    if (!visible()) return;
    if (state_ == ButtonState::Normal) set_state(root, ButtonState::Hover);
}

void Button::on_hover_leave(UiRoot& root) {
    // 0x817 (0x406001): Hover -> Normal. Ein gedrückter Knopf bleibt gedrückt und behält den Fokus; das Loslassen
    // beim Verlassen (Flag 0x400) haben B2D-Knöpfe nicht.
    if (!visible()) return;
    if (state_ == ButtonState::Hover) set_state(root, ButtonState::Normal);
}

bool Button::on_pointer(UiRoot& root, const PointerEvent& e) {
    // 0x815 (0x405f53): Art 5 -> 0x405a80, Art 6 -> 0x405890, sonst 0x82e an den Bildschirm.
    switch (e.kind) {
        case PointerKind::LeftDown:
            return press(root, e);
        case PointerKind::LeftUp:
            return release(root, e);
        default:
            root.notify(*this, UiEvent::Pointer, e.kind);
            return false;
    }
}

bool Button::press(UiRoot& root, const PointerEvent& e) {
    // message_82b_819_dispatch_405890 0x405890 mit a3 = dieser Knopf, a4 = Treffer.
    // ABWEICHUNG: Ist der Treffer ein anderes Widget, wertet das Original dessen Flags aus und schaltet dessen Zustand
    // (0x82b liefert bei einem Eingabefeld Bits mit anderer Bedeutung). Hier wertet der Knopf nur sich selbst aus; der
    // Treffer bekommt das Ereignis danach selbst (UiRoot::dispatch).
    if (e.hit != this) return false;
    if (root.focus() == this) return mode_ == ButtonMode::ClickOnRelease;  // Flag 0x10 -> 1, sonst Bit 6 (nie) -> 0
    if (mode_ == ButtonMode::ClickOnRelease) {
        set_state(root, ButtonState::Pressed);  // 0x819
        root.set_focus(this);                   // 0x813 (message_813_if_changed_404360)
        return true;
    }
    // Flag 8: 0x819 nur ohne Bit 2 (schon gedrückt), dann 0x845: Ziel = jetzt + Verzögerung; ein laufender Zeitgeber
    // bleibt, nur das Ziel wird neu gesetzt (0x40651a).
    if (state_ != ButtonState::Pressed) set_state(root, ButtonState::Pressed);
    deadline_ = root.ticks() + static_cast<uint32_t>(delay_);
    pending_ = true;
    return true;
}

bool Button::release(UiRoot& root, const PointerEvent& e) {
    // message_82b_81a_dispatch_405a80 0x405a80 mit a3 = dieser Knopf, a4 = Treffer. Ohne Flag 0x10 liefern alle Zweige
    // 0 (Bit 6 ist nie gesetzt).
    if (mode_ != ButtonMode::ClickOnRelease) return false;
    Widget* focus = root.focus();
    if (e.hit == this && focus == this) {
        // Losgelassen über dem gefangenen Knopf: 0x81a, Fokus mit Zwang abgeben, 0x823 an den Bildschirm.
        set_state(root, ButtonState::Hover);
        root.release_focus(true);
        root.notify(*this, UiEvent::Click);
        return true;
    }
    if (!focus) return false;
    // Ein Fokus besteht (dieser Knopf woanders losgelassen oder ein anderes Widget hält ihn): ohne Flag 0x400 und mit
    // a4 == a3 Click, dann 0x81a bzw. 0x818, Fokus mit Zwang abgeben.
    if (e.hit == this) root.notify(*this, UiEvent::Click);
    set_state(root, e.hit == this ? ButtonState::Hover : ButtonState::Normal);
    root.release_focus(true);
    return true;
}

void Button::on_focus_gained(UiRoot& root) {
    // 0x813 (0x405eb1): Bit 0x800 setzen, 0x831 an den Bildschirm.
    root.notify(*this, UiEvent::FocusGained);
}

bool Button::on_focus_lost(UiRoot& root, bool forced) {
    // ORIGINAL: 0x814 (0x405fe6) antwortet mit dem Ergebnis von message_on_2_release_notify_538140, also 0: Ohne
    // Zwang behält der Knopf den Fokus (ein gedrückter Knopf lässt sich den Zeiger nicht nehmen).
    // ABWEICHUNG: Das Original meldet 0x832 auch bei der Ablehnung; hier nur, wenn der Fokus wirklich geht.
    if (!forced) return false;
    root.notify(*this, UiEvent::FocusLost);
    return true;
}

void Button::on_hidden(UiRoot& root) {
    // 0x830 (0x406399): nach dem Abgeben des Fokus 0x818 an sich selbst.
    set_state(root, ButtonState::Normal);
}

void Button::tick(UiRoot& root, const input::InputFrame& in) {
    // ABWEICHUNG: Geht der Fensterfokus verloren, fehlt die Loslass-Kante (InputFrame::focus_lost). Das Original ließ
    // den Knopf dann gedrückt und gefangen, bis die Taste wieder gedrückt wurde; hier gibt er den Fokus ab.
    if (in.focus_lost() && mode_ == ButtonMode::ClickOnRelease && root.focus() == this) {
        set_state(root, ButtonState::Normal);
        root.release_focus(true);
    }
    // Nachricht 8 (Anfang von 0x405c90): Ziel erreicht -> 0x823 an den Bildschirm, dann 0x81a, wenn der Zeiger noch
    // über dem Knopf ist (hit_test_node_404540), sonst 0x818.
    // ABWEICHUNG: Das Original vergleicht mit time_now, dem Bildzähler 0x5bc82c, den frame_stats_update jede Sekunde
    // auf 0 setzt (docs/frame.md); über einen Sekundenwechsel löste der Klick früher oder gar nicht aus. Hier zählen
    // die Takte der Wurzel fortlaufend.
    if (pending_ && root.ticks() >= deadline_) {
        pending_ = false;
        root.notify(*this, UiEvent::Click);
        const bool over = root.hit_test(root.pointer_x(), root.pointer_y()) == this;
        set_state(root, over ? ButtonState::Hover : ButtonState::Normal);
    }
}

void Button::draw(Canvas& canvas, const RectF& screen) const {
    // 0x833 (0x40668c). Unsichtbar (Bit 0) zeichnet UiRoot gar nicht erst.
    const std::optional<ButtonImage>* img = &images_[slot(ButtonState::Normal)];
    Argb colour = tint_;
    switch (state_) {
        case ButtonState::Normal:
            break;
        case ButtonState::Pressed:
            if (images_[slot(ButtonState::Pressed)]) {
                img = &images_[slot(ButtonState::Pressed)];
            } else {
                colour = pressed_fallback_;
            }
            break;
        case ButtonState::Hover:
            if (images_[slot(ButtonState::Hover)]) {
                img = &images_[slot(ButtonState::Hover)];
            } else {
                colour = hover_fallback_;
            }
            break;
    }
    if (!enabled) {
        // Inaktiv: Normalbild, die bis hier bestimmte Farbe gedämpft.
        img = &images_[slot(ButtonState::Normal)];
        colour = dimmed_colour(colour);
    }
    if (!*img) return;  // Box fehlt (+8 der Kopie 0): nichts zeichnen
    const ButtonImage& b = **img;
    canvas.quad(b.texture, RectF::xywh(screen.x0, screen.y0, b.width, b.height), b.uv, colour);
}

}  // namespace restta::ui
