// Ladebildschirm (ui/loading_screen.h). Belege im Kopf des Headers.
#include "ui/loading_screen.h"

#include "ui/frame_widget.h"

#include <algorithm>

namespace restta::ui {

LoadingScreen::LoadingScreen(const TextRenderer* text, const RectF& bounds)
    : Screen(kLoadingScreenKind, bounds), text_(text) {}

void LoadingScreen::set_style(int64_t style) {
    style_ = (style >= 0 && style <= 2) ? static_cast<LoadingStyle>(style) : LoadingStyle::Normal;
}

void LoadingScreen::set_progress(float progress) {
    // !(p > 0) fängt auch NaN ab.
    progress_ = !(progress > 0.0f) ? 0.0f : std::min(progress, 1.0f);
}

void LoadingScreen::set_progress(int64_t done, int64_t total) {
    // 0x52c760 vor L_52c7ca: fild +0x22c, fidiv +0x228, fstp float; bei +0x228 == 0 der Wert 0.
    if (total == 0) {
        set_progress(0.0f);
        return;
    }
    set_progress(static_cast<float>(static_cast<double>(done) / static_cast<double>(total)));
}

void LoadingScreen::set_texts(std::string_view text1, std::string_view text2, Argb colour) {
    text1_.assign(text1);
    text2_.assign(text2);
    text_colour_ = colour;
}

void LoadingScreen::apply(const game::TransitionState& s) {
    set_style(s.style);
    set_texts(s.text1, s.text2, static_cast<Argb>(static_cast<uint32_t>(s.text_arg)));
    set_progress(s.flag_b, s.flag_a);
}

const FrameWidget* LoadingScreen::frame(int index) const {
    if (index < 0 || index >= kLoadingFrameCount) return nullptr;
    return frames_[static_cast<size_t>(index)];
}

void LoadingScreen::on_open() {
    if (!host()) return;
    for (int i = 0; i < kLoadingFrameCount; ++i) {
        FrameSpec spec;
        spec.b2d_path = kLoadingB2dPath;
        spec.frame = kLoadingFrames[static_cast<size_t>(i)];
        spec.buttons = false;  // 0x403610 ohne Knopfnamen: keine PB-Zeilen
        const FrameRefs refs = host()->build_frame(ui().widgets(), spec);
        FrameWidget* fw = dynamic_cast<FrameWidget*>(refs.root);
        // Die Rahmen zeichnet draw selbst (nur der des Stils, load_bar nur als Balken); im Widget-Baum unsichtbar.
        if (refs.root) refs.root->set_visible(false);
        frames_[static_cast<size_t>(i)] = fw;
    }
}

void LoadingScreen::draw(Canvas& canvas) const {
    // 1. Schwarz über die ganze Fläche (0x404100: Größe der Ansicht, UV 0..1, ohne Textur).
    canvas.quad(kNoTexture, ui().bounds(), RectF{0, 0, 1, 1}, 0xff000000u);

    // 2. Hintergrund nach Stil.
    const FrameWidget* bg = frames_[static_cast<size_t>(style_)];
    if (!bg) return;
    const RectF origin = bg->screen_rect();
    bg->draw(canvas, origin);

    // 3. Balken: Box 0 von load_bar an der Lage der Box 3 des Hintergrunds. 0x53abe0 multipliziert Breite und
    // UV-Breite mit dem Fortschritt (Höhe und UV-Höhe mit 1.0), die Textur wird also abgeschnitten.
    const FrameWidget* bar = frames_[kLoadingBarFrame];
    const FrameBox* slot = bg->find_box(kLoadingBarSlotBox);
    const FrameBox* image = bar ? bar->find_box(kLoadingBarImageBox) : nullptr;
    if (slot && image) {
        const float w = image->rect.width() * progress_;
        const RectF dst = RectF::xywh(origin.x0 + slot->rect.x0, origin.y0 + slot->rect.y0, w, image->rect.height());
        const RectF uv{image->uv.x0, image->uv.y0, image->uv.x0 + image->uv.width() * progress_, image->uv.y1};
        canvas.quad(image->texture, dst, uv, 0xffffffffu);
    }

    // 4. und 5. Texte, mittig über der Box, mit Schatten.
    if (!text_) return;
    TextStyle style;
    style.font = FontId::TextBlocks;
    style.colour = text_colour_;
    style.align = TextAlign::Center;
    style.shadow = true;
    if (const FrameBox* b = bg->find_box(kLoadingTextBox)) {
        text_->draw(canvas, text1_, origin.x0 + b->rect.x0 + b->rect.width() * 0.5f, origin.y0 + b->rect.y0, style);
    }
    // ORIGINAL: 0x52c911 sucht Box 2 mit [esp+0x18], dem Rahmen load_bar (frames[3]), nicht im Hintergrund. load_bar
    // hat nur Box 0, der zweite Text (Missionsname, Box "MissionName" in load_1) erscheint darum nie. Lage wie Text 1
    // relativ zum Hintergrund (0x52c760 rechnet ohne Rahmenursprung).
    if (const FrameBox* b = bar ? bar->find_box(kLoadingText2Box) : nullptr) {
        text_->draw(canvas, text2_, origin.x0 + b->rect.x0 + b->rect.width() * 0.5f, origin.y0 + b->rect.y0, style);
    }
}

}  // namespace restta::ui
