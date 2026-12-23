// Eingabefeld GUI_EDITBOX (Klasse 0xc4, entry_c4_message_407060 0x407060; docs/engine/oberflaeche.md 3.5, 4.3,
// Arbeitspaket U3; architektur.md 12: die Bearbeitung macht input::TextEdit nach text_field_keys_406ac0 0x406ac0).
//
// Ablauf im Original:
//   Anlegen (Nachricht 1, 0x407102): Tastenkanten löschen (table280_284_clear_533500 für alle 256 Codes),
//     Zeitgeber je Bild, 0x8a3 mit 0x100 an sich selbst (Fall 0x4073ce: Text, Cursor, Anker und die Merker +0x330,
//     +0x334 löschen, Grenze +0x32c = 0x100).
//   Drücken links (Art 6, message_82b_815_406a10 0x406a10): ist der Treffer nicht der Fokus, wird er Fokus und bekommt
//     das Ereignis noch einmal. Ein Klick auf das Feld gibt ihm den Fokus.
//   Fokus erhalten (0x813, Fall 0x407192): Text nach +0x214 sichern, 0x831 an den Bildschirm.
//   Fokus abgeben (0x814, Fall 0x4072e6): 0x832 an den Bildschirm, Antwort 1 (gibt immer ab).
//   Tastatur (Art 3, nur als Fokus, Fall 0x4072c1): text_field_keys_406ac0. Enter: +0x330 = 1, 0x8ab an den
//     Bildschirm, Fokus mit Zwang abgeben. Esc: 0x8a5 mit dem gesicherten Text an sich selbst (Fall 0x40748e: Text
//     setzen, Cursor und Anker ans Ende über 0x8a7), +0x334 = 1, 0x8ac an den Bildschirm, Fokus mit Zwang abgeben.
//   Loslassen links (Art 5): nichts (return_zero_53f4f0). Andere Arten: ist der Treffer der Fokus, 0x82e an den
//     Bildschirm.
//   Nachricht 8 (je Bild): +0xc += Bildzeit (Blinkzeit des Cursors, vermutet).
//
// Für die Integration: Beim Anlegen löscht das Original die Tastenkanten; der Besitzer ruft dazu
// input::InputSampler::clear_keys() (die Wurzel kennt den Abtaster nicht).
// Gezeichnet wird noch nichts: Text, Markierung und Cursor brauchen die Schrift (ui/text.h, Welle 4).
#pragma once

#include <string>
#include <string_view>

#include "input/text_edit.h"
#include "ui/widget.h"

namespace restta::ui {

class EditBox : public Widget {
public:
    static constexpr int kDefaultLimit = 0x100;  // 0x8a3 mit 0x100 beim Anlegen (0x407102)

    explicit EditBox(const RectF& rect, int id = -1, int limit = kDefaultLimit);

    // Wie 0x8a3: Text, Cursor, Anker und die Merker submitted/cancelled löschen, neue Grenze.
    void reset(int limit = kDefaultLimit);
    // Wie 0x8a5: Text setzen (auf die Grenze gekürzt), Cursor und Anker ans Ende.
    void set_text(std::string_view cp1252);

    const std::string& text() const { return edit_.text(); }
    int cursor() const { return edit_.cursor(); }
    int anchor() const { return edit_.anchor(); }
    int limit() const { return edit_.limit(); }
    // Text beim letzten Fokuserhalt (+0x214), Ziel von Esc.
    const std::string& saved_text() const { return saved_; }
    bool submitted() const { return submitted_; }      // +0x330
    bool cancelled() const { return cancelled_; }      // +0x334
    bool hovered() const { return hovered_; }          // Bits von +4 (0x816/0x817)
    double blink_time() const { return blink_time_; }  // +0xc

    // Zeichenquelle (input/text_edit.h). Vorgabe wie das Original: Tastaturlage der Wurzel (UiRoot::layout).
    void set_char_source(input::CharSource source) {
        source_ = source;
        edit_.set_char_source(source);
    }
    input::TextEdit& edit() { return edit_; }
    const input::TextEdit& edit() const { return edit_; }

    void on_hover_enter(UiRoot& root) override;
    void on_hover_leave(UiRoot& root) override;
    bool on_pointer(UiRoot& root, const PointerEvent& e) override;
    void on_focus_gained(UiRoot& root) override;
    bool on_focus_lost(UiRoot& root, bool forced) override;
    void tick(UiRoot& root, const input::InputFrame& in) override;

private:
    input::TextEdit edit_;
    input::CharSource source_ = input::CharSource::Layout;
    std::string saved_;
    bool submitted_ = false, cancelled_ = false, hovered_ = false;
    double blink_time_ = 0;
};

}  // namespace restta::ui
