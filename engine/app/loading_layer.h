// Ladebildschirm des Übergangs 0x3b (LoadingLayer) und der Canvas, der Bildschirme mit fester Fläche 640x480 auf die
// Anzeige streckt (ScaledCanvas). Die Engine hängt LoadingLayer als Zeichenebene ein (app/mission_host.h, DrawLayers).
#pragma once

#include "core/files.h"
#include "core/tasks.h"
#include "game/transition.h"
#include "ui/canvas.h"
#include "ui/loading_screen.h"
#include "ui/text.h"

#include <memory>

namespace restta::ui {
class ScreenManager;
}

namespace restta::app {

class LoadingLayer {
public:
    // fs: Spieldateien (Interface/Interface.b2d); textures: Texturkennung je Spielpfad. Beide müssen länger leben.
    LoadingLayer(const files::FileSystem& fs, ui::TextureLookup textures);
    ~LoadingLayer();
    LoadingLayer(const LoadingLayer&) = delete;
    LoadingLayer& operator=(const LoadingLayer&) = delete;
    LoadingLayer(LoadingLayer&&) = delete;
    LoadingLayer& operator=(LoadingLayer&&) = delete;

    // Je Bild: Zustand des Übergangs (game::transition_state) und seine Id. Ein neuer Übergang baut den Bildschirm
    // neu (Rahmen und Texturen nach GraphicsReload frisch), nullptr gibt ihn frei. text: Schrift für die Zeilen
    // (nullptr ohne Schrift). Rückgabe: ob ein Ladebildschirm zu zeichnen ist.
    bool update(const game::TransitionState* state, TaskId transition, const ui::TextRenderer* text);
    // Zeichnet ihn auf canvas, gestreckt auf die logische Fläche w x h (0x52c760 rechnet mit Anzeige / 640 und / 480,
    // 0x55c6f0 und 0x55c968; im Front End also 1). Ohne aktiven Bildschirm nichts.
    void draw(ui::Canvas& canvas, int logical_width, int logical_height) const;

    bool active() const { return screen_ != nullptr; }
    const ui::LoadingScreen* screen() const { return screen_; }
    void clear();  // Bildschirm und Verwaltung freigeben (Herunterfahren, vor dem Freigeben der Texturen)

private:
    const files::FileSystem& fs_;
    ui::TextureLookup textures_;
    std::unique_ptr<ui::ScreenManager> manager_;
    ui::LoadingScreen* screen_ = nullptr;  // gehört manager_
    TaskId transition_;
};

// Canvas, der alle Lagen (Ziel, Beschneiden, Drehpunkt) um sx, sy streckt und an target weitergibt; UV, Farbe und
// Ebene bleiben. Für Bildschirme mit fester Fläche 640x480 auf einer größeren Anzeige (LoadingLayer::draw).
class ScaledCanvas final : public ui::Canvas {
public:
    ScaledCanvas(ui::Canvas& target, float sx, float sy) : target_(target), sx_(sx), sy_(sy) {}
    void quad(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour) override;
    void quad_rotated(const ui::RotatedQuad& q) override;
    void push_clip(const ui::RectF& r) override;
    void pop_clip() override;
    void set_layer(int sort_key) override;

private:
    ui::RectF scaled(const ui::RectF& r) const { return {r.x0 * sx_, r.y0 * sy_, r.x1 * sx_, r.y1 * sy_}; }
    ui::Canvas& target_;
    float sx_, sy_;
};

}  // namespace restta::app
