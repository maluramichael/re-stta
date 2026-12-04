// Adapter der Oberfläche auf den Renderer: ui::Canvas über Renderer::submit_screen_polygon (architektur.md 10;
// docs/engine/oberflaeche.md 3.6, 3.7, Arbeitspaket U5; renderer.md 3.6 SPPD_RenderFVFPolygonPhysical).
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-canvas (render/canvas_renderer.cpp). Einzige
// Stelle, an der render ein ui-Header einbindet (ui/canvas.h, nur die abstrakte Zeichenschnittstelle über
// render/types.h; Ausnahme in der Modulkarte, architektur.md 2). Kein OpenGL hier: der Adapter ruft nur den Renderer.
//
// Vorbild: quad_submit_53a900 und quad_submit_rect_53aeb0 (vier Eckpunkte gleicher Farbe an Renderertabelle +0xec),
// quad_rotated_draw_53aa40, sprite_quad_clipped_in_rect_53b120 (Beschneiden rechnet UV anteilig mit), Ebenen aus der
// Tabelle 0x560990 (Wort 4 Sortierschlüssel).
#pragma once

#include "render/renderer.h"
#include "ui/canvas.h"

#include <memory>

namespace restta::render {

class CanvasRenderer final : public ui::Canvas {
public:
    // renderer muss länger leben als der Adapter. Koordinaten sind logische Pixel der Spielfläche
    // (Renderer::display()).
    explicit CanvasRenderer(Renderer& renderer);
    ~CanvasRenderer() override;
    CanvasRenderer(const CanvasRenderer&) = delete;
    CanvasRenderer& operator=(const CanvasRenderer&) = delete;

    // Beginn eines Bildes (nach Renderer::begin_frame): Clip-Stapel leer, Ebene 0.
    void begin_frame();

    void quad(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour) override;
    void quad_rotated(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour, float angle,
                      float pivot_x, float pivot_y) override;
    void push_clip(const ui::RectF& r) override;
    void pop_clip() override;
    void set_layer(int sort_key) override;

    int clip_depth() const;
    int layer() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::render
