// Eingabefeld GUI_EDITBOX (editbox.h).
#include "ui/editbox.h"

namespace restta::ui {

EditBox::EditBox(const RectF& rect, int id, int limit) : Widget(rect, id), edit_(limit) {}

void EditBox::reset(int limit) {
    // Neues TextEdit mit der Grenze; die Zeichenquelle bleibt.
    edit_ = input::TextEdit(limit);
    edit_.set_char_source(source_);
    submitted_ = cancelled_ = false;
}

void EditBox::set_text(std::string_view cp1252) {
    edit_.set_text(cp1252);
}

void EditBox::on_hover_enter(UiRoot&) {
    if (visible()) hovered_ = true;  // 0x816: Bit 0 gesperrt -> nichts, sonst +4 Bit 1 statt Bit 0
}

void EditBox::on_hover_leave(UiRoot&) {
    if (visible()) hovered_ = false;  // 0x817 (0x407328)
}

bool EditBox::on_pointer(UiRoot& root, const PointerEvent& e) {
    // 0x815 (0x407208): Art 3 -> Tasten, 5 -> 0, 6 -> 0x406a10, sonst 0x82e, wenn der Treffer der Fokus ist.
    switch (e.kind) {
        case PointerKind::Keys: {
            if (root.focus() != this || !e.frame) return false;
            const input::TextEditResult r = edit_.update(*e.frame, root.layout());
            if (r == input::TextEditResult::Confirm) {
                submitted_ = true;
                root.notify(*this, UiEvent::Submit);
                root.release_focus(true);
            } else if (r == input::TextEditResult::Cancel) {
                edit_.set_text(saved_);
                cancelled_ = true;
                root.notify(*this, UiEvent::Cancel);
                root.release_focus(true);
            }
            return true;  // text_field_keys_406ac0 liefert 1
        }
        case PointerKind::LeftUp:
            return false;
        case PointerKind::LeftDown:
            // message_82b_815_406a10: Treffer, der nicht Fokus ist, wird Fokus (Ergebnis nicht geprüft) und bekommt das
            // Ereignis ein zweites Mal (als a4); sonst 0.
            if (!e.hit || e.hit == root.focus()) return false;
            {
                Widget* target = e.hit;
                root.set_focus(target);
                target->on_pointer(root, e);
            }
            return true;
        default:
            if (e.hit && e.hit == root.focus()) root.notify(*this, UiEvent::Pointer, e.kind);
            return false;
    }
}

void EditBox::on_focus_gained(UiRoot& root) {
    saved_ = edit_.text();
    root.notify(*this, UiEvent::FocusGained);
}

bool EditBox::on_focus_lost(UiRoot& root, bool) {
    root.notify(*this, UiEvent::FocusLost);
    return true;
}

void EditBox::tick(UiRoot&, const input::InputFrame& in) {
    blink_time_ += in.dt();
}

}  // namespace restta::ui
