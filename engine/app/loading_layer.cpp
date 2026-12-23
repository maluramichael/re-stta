// Ladebildschirm des Übergangs und gestreckter Canvas (app/loading_layer.h).
#include "app/loading_layer.h"

#include "ui/screen_manager.h"

#include <utility>

namespace restta::app {

LoadingLayer::LoadingLayer(const files::FileSystem& fs, ui::TextureLookup textures)
    : fs_(fs), textures_(std::move(textures)) {}

LoadingLayer::~LoadingLayer() {
    clear();
}

void LoadingLayer::clear() {
    screen_ = nullptr;
    if (manager_) manager_->clear();
    manager_.reset();
    transition_ = {};
}

bool LoadingLayer::update(const game::TransitionState* state, TaskId transition, const ui::TextRenderer* text) {
    if (!state) {
        if (manager_) clear();
        return false;
    }
    if (!screen_ || !(transition == transition_)) {
        // Neuer Übergang (0x52c400 Nachricht 1 legt die Rahmen jedes Mal neu an, names_lists_create_403610).
        clear();
        manager_ = std::make_unique<ui::ScreenManager>(fs_, textures_);
        ui::Screen& s = manager_->set_root(std::make_unique<ui::LoadingScreen>(text));
        screen_ = static_cast<ui::LoadingScreen*>(&s);
        transition_ = transition;
    }
    screen_->apply(*state);
    return true;
}

void LoadingLayer::draw(ui::Canvas& canvas, int logical_width, int logical_height) const {
    if (!screen_) return;
    // Fläche des Bildschirms 640x480 (ui::LoadingScreen), auf die Anzeige gestreckt. Belegt für den Hintergrund
    // (list58_call_53ad60_scaled_53b090) und den Balken (quad_submit_scaled_53abe0); für den Text
    // (string_draw_minus_scaled_width_shadow_5387f0) vermutet.
    const float sx = static_cast<float>(logical_width) / 640.0f;
    const float sy = static_cast<float>(logical_height) / 480.0f;
    if (sx == 1.0f && sy == 1.0f) {
        screen_->draw(canvas);
        return;
    }
    ScaledCanvas scaled(canvas, sx, sy);
    screen_->draw(scaled);
}

// ScaledCanvas

void ScaledCanvas::quad(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour) {
    target_.quad(texture, scaled(dst), uv, colour);
}

void ScaledCanvas::quad_rotated(const ui::RotatedQuad& q) {
    target_.quad_rotated({q.texture, scaled(q.dst), q.uv, q.colour, q.angle, q.pivot_x * sx_, q.pivot_y * sy_});
}

void ScaledCanvas::push_clip(const ui::RectF& r) {
    target_.push_clip(scaled(r));
}
void ScaledCanvas::pop_clip() {
    target_.pop_clip();
}
void ScaledCanvas::set_layer(int sort_key) {
    target_.set_layer(sort_key);
}

}  // namespace restta::app
