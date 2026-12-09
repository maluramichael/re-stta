// Maßstab der Oberfläche im Einsatz (Paket w10-hud; Handbuch 4 und 5, Entscheidungen 13.44 und 13.71).
//
// Das Original kennt Auflösungen bis 1024x768 und zeichnet das HUD dort Punkt für Punkt, die Tafeln an den Rändern
// (rects_update_screen_4ad1f0). Die Engine zeichnet die Welt in jeder Auflösung; die Oberfläche rechnet in einer
// eigenen HUD-Fläche, die um einen Faktor gestreckt und weiter an den Rändern verankert wird. Faktor: re::fit der
// logischen Fläche gegen 1024x768 (ganzzahlig mit 10-%-Regel und 25-%-Grenze), nie unter 1. Weil die HUD-Fläche gleich
// Schirm durch Faktor ist, wird auch beim Aufrunden nichts abgeschnitten.
#pragma once

#include "ui/canvas.h"

namespace restta::ui::ingame {

inline constexpr int kHudBaseWidth = 1024;
inline constexpr int kHudBaseHeight = 768;

// Abbildung HUD-Fläche <-> logische Pixel des Spielbilds; Zeichnen, Treffer der Maus und Gesten nutzen dieselbe.
struct HudScale {
    float factor = 1.0f;  // logische Pixel je Punkt der HUD-Fläche
    float width = 0.0f;   // HUD-Fläche
    float height = 0.0f;

    RectF to_screen(const RectF& r) const { return {r.x0 * factor, r.y0 * factor, r.x1 * factor, r.y1 * factor}; }
    RectF to_hud(const RectF& r) const { return {r.x0 / factor, r.y0 / factor, r.x1 / factor, r.y1 / factor}; }
};

// Maßstab für eine logische Fläche screen_w x screen_h; integer_scale und max_scale wie restta.ini [Display]
// IntegerScale und MaxScale (0 ohne Grenze).
HudScale hud_scale(int screen_w, int screen_h, bool integer_scale = true, float max_scale = 0.0f);

// Zeichnet in HUD-Koordinaten auf target in logischen Pixeln.
class ScaledCanvas final : public Canvas {
public:
    ScaledCanvas(Canvas& target, const HudScale& scale) : target_(target), scale_(scale) {}

    void quad(TextureId texture, const RectF& dst, const RectF& uv, Argb colour) override {
        target_.quad(texture, scale_.to_screen(dst), uv, colour);
    }
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle Canvas
    void quad_rotated(TextureId texture, const RectF& dst, const RectF& uv, Argb colour, float angle, float pivot_x,
                      float pivot_y) override {
        target_.quad_rotated(texture, scale_.to_screen(dst), uv, colour, angle, pivot_x * scale_.factor,
                             pivot_y * scale_.factor);
    }
    void push_clip(const RectF& r) override { target_.push_clip(scale_.to_screen(r)); }
    void pop_clip() override { target_.pop_clip(); }
    void set_layer(int sort_key) override { target_.set_layer(sort_key); }

private:
    Canvas& target_;
    HudScale scale_;
};

}  // namespace restta::ui::ingame
