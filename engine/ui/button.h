// Knopf GUI_PUSHBUTTON (Klasse 0xc3, entry_c3_message_405c90 0x405c90; docs/engine/oberflaeche.md 3.4, 4.3,
// Arbeitspaket U3).
//
// Zustände (Bits 0..2 von +8 der Knopfdaten, genau eins gesetzt):
//   Normal  Bit 0, Nachricht 0x818 (Fall 0x406094)
//   Hover   Bit 1, Nachricht 0x81a (Fall 0x40626b): Zeiger darüber, auch nach dem Loslassen über dem Knopf
//   Pressed Bit 2, Nachricht 0x819 (Fall 0x4060fc): beim Drücken der linken Taste (message_82b_819_dispatch_405890)
// Wer einen Zustand betritt, verlässt die beiden anderen (Nachrichten mit Argument 1); dabei meldet der Knopf dem
// Bildschirm PressBegin/PressEnd (0x81f/0x820) und HoverBegin/HoverEnd (0x821/0x822).
//
// Zustandsbilder (Nachricht 0x844, Fall 0x406557): child_nodes_create_405230 0x405230 schickt Box 100 mit Zustand 4,
// Box 101 mit 2 und Box 102 mit 1; der Knopf legt sie nach +0x2c, +0x60, +0x94 ab. Gezeichnet wird (0x40668c):
//   Normal  -> +0x2c, also Box 100
//   Pressed -> +0x60, also Box 101; fehlt es, Box 100 in Farbe +0x24
//   Hover   -> +0x94, also Box 102; fehlt es, Box 100 in Farbe +0x20
//   inaktiv (Knotenbit 2 gelöscht) -> Box 100, Farbe mit 0.3 (0x55c320) je Farbkanal, Alpha unverändert
// Damit ist 100 normal, 101 gedrückt, 102 Zeiger darüber (oberflaeche.md 3.4 vermutete 101/102 vertauscht).
// Das Bild liegt an der linken oberen Ecke des Knopfs in der Größe der Box: 0x844 kopiert die Box (0x34 Byte) und setzt
// danach ihre Lage +0xc/+0x10 auf 0, quad_submit_rect_53aeb0 0x53aeb0 addiert sie zur Ecke.
//
// Klick: Alle Knöpfe aus B2D-Dateien entstehen mit Anlegeflag 0x10 (child_nodes_create_405230 gibt 0x10 an
// child_node_create_404a30, Nachricht 1 übernimmt es, Fall 0x405dc3). Sie fangen den Zeiger beim Drücken (Fokus) und
// lösen beim Loslassen über sich selbst sofort aus (message_82b_81a_dispatch_405a80 0x405a80: 0x81a, Fokus mit Zwang
// abgeben, 0x823 an den Bildschirm); eine Verzögerung haben sie nicht (ButtonMode::ClickOnRelease).
// Klickverzögerung (oberflaeche.md 7 Frage 6): nur Knöpfe mit Anlegeflag 8. Nachricht 1 schickt ihnen 0x846 mit Wert 1
// (0x405e44), 0x846 setzt die Verzögerung +0xc auf Wert + 1 (Code 0x40654a), also 2. Drücken schickt 0x845 (0x405890),
// 0x845 setzt das Ziel +0x10 = time_now + 2 (0x40651a); Nachricht 8 löst bei time_now >= Ziel aus (Fall 8 am Anfang
// von 0x405c90): 0x823 an
// den Bildschirm, dann 0x81a, wenn der Zeiger noch über dem Knopf ist (hit_test_node_404540), sonst 0x818. Im
// Nvidia-Stand entsteht kein Knopf mit Flag 8: child_node_create_404a30 hat zwei Aufrufer, 0x405230 (Knöpfe, 0x10) und
// child_node_add_47a1d0 (Eingabefelder 0xc4). ButtonMode::ClickAfterDelay bildet den Weg trotzdem nach.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "ui/widget.h"

namespace restta::ui {

enum class ButtonState : uint8_t { Normal = 1, Hover = 2, Pressed = 4 };

enum class ButtonMode : uint8_t {
    ClickOnRelease,   // Anlegeflag 0x10: Fokus beim Drücken, Click beim Loslassen über dem Knopf (alle B2D-Knöpfe)
    ClickAfterDelay,  // Anlegeflag 8: Click click_delay() Takte nach dem Drücken, ohne Fokus
};

// Ausschnitt einer Textur für einen Zustand (B2D-Box: u, v, u + du, v + dv; Breite und Höhe der Box in Pixeln).
struct ButtonImage {
    TextureId texture = kNoTexture;  // kNoTexture: Box ohne Textur, nur Farbe
    RectF uv;
    float width = 0, height = 0;
    bool operator==(const ButtonImage&) const = default;
};

// Farbe eines inaktiven Knopfs: Rot, Grün, Blau je mal 0.3f (0x55c320) und abgeschnitten (__ftol), Alpha bleibt
// (Code 0x406713).
Argb dimmed_colour(Argb colour);

class Button : public Widget {
public:
    // Verzögerung der Knöpfe mit Anlegeflag 8: Wert 1 aus Nachricht 1 (0x405e44) plus 1 (0x40654a). Einheit im
    // Original Bilder (time_now 0x533ef0 liest den Bildzähler 0x5bc82c), hier Logiktakte.
    static constexpr int kDelayedClickTicks = 2;
    static constexpr float kInactiveFactor = 0.3f;  // 0x55c320

    explicit Button(const RectF& rect, int id = -1, ButtonMode mode = ButtonMode::ClickOnRelease);

    ButtonMode mode() const { return mode_; }
    ButtonState state() const { return state_; }

    // Zustandsbild setzen bzw. entfernen (0x844 mit Box bzw. ohne). Ein Knopf ohne Bilder ist eine unsichtbare
    // Trefferfläche (B2D-Knopf mit Rahmenname " ": Optionszeilen, Spielstände).
    void set_image(ButtonState state, const ButtonImage& image);
    void clear_image(ButtonState state);
    const std::optional<ButtonImage>& image(ButtonState state) const;

    // Takte zwischen Drücken und Click im Modus ClickAfterDelay (0x846 mit Wert n - 1). Unter 0 gilt 0.
    void set_click_delay(int ticks);
    int click_delay() const { return delay_; }
    bool click_pending() const { return pending_; }

    // Steuername der PB-Zeile (B2D, z.B. "Training"), leer bei Knöpfen ohne B2D. Nur zur Anzeige (Debug-Schnittstelle,
    // Befehle ui und click, seit 3.12.); das Original hält nur die Kennung (+0x10).
    const std::string& control_name() const { return control_name_; }
    void set_control_name(std::string name) { control_name_ = std::move(name); }

    // Farbe des Zeichenaufrufs (0x833, Argument 5).
    Argb tint() const { return tint_; }
    void set_tint(Argb colour) { tint_ = colour; }
    // Farbe für Hover bzw. Pressed ohne eigenes Zustandsbild (+0x20 bzw. +0x24, beim Anlegen -1, 0x405dc3).
    Argb hover_fallback() const { return hover_fallback_; }
    void set_hover_fallback(Argb colour) { hover_fallback_ = colour; }
    Argb pressed_fallback() const { return pressed_fallback_; }
    void set_pressed_fallback(Argb colour) { pressed_fallback_ = colour; }

    void on_hover_enter(UiRoot& root) override;
    void on_hover_leave(UiRoot& root) override;
    bool on_pointer(UiRoot& root, const PointerEvent& e) override;
    void on_focus_gained(UiRoot& root) override;
    bool on_focus_lost(UiRoot& root, bool forced) override;
    void on_hidden(UiRoot& root) override;
    void tick(UiRoot& root, const input::InputFrame& in) override;
    void draw(Canvas& canvas, const RectF& screen) const override;

private:
    void set_state(UiRoot& root, ButtonState state);
    bool press(UiRoot& root, const PointerEvent& e);
    bool release(UiRoot& root, const PointerEvent& e);
    static int slot(ButtonState state);

    ButtonMode mode_;
    ButtonState state_ = ButtonState::Normal;
    std::array<std::optional<ButtonImage>, 3> images_;
    int delay_ = 0;
    bool pending_ = false;
    uint32_t deadline_ = 0;
    std::string control_name_;
    Argb tint_ = 0xffffffff;
    Argb hover_fallback_ = 0xffffffff;
    Argb pressed_fallback_ = 0xffffffff;
};

}  // namespace restta::ui
