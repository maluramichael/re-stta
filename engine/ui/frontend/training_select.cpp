// Trainingsauswahl 0x31 (Belege in training_select.h).
#include "ui/frontend/training_select.h"

namespace restta::ui::frontend {

TrainingSelectScreen::TrainingSelectScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void TrainingSelectScreen::on_open() {
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, Buttons::Without);
    select_ = add_frame(kFrameTrainingSelect, Anchor::Center);
    // Die Bildtafel zeichnet draw() selbst, je Symbol beschnitten; der Baum zeichnet sie nicht.
    icons_ = add_frame(kFrameTrainingSelectIcons, Anchor::TopLeft, nullptr, Buttons::Without);
    if (icons_) icons_.root->set_visible(false);
    selection_ = -1;
}

void TrainingSelectScreen::on_hover(int id) {
    if (id >= kTraining1 && id <= kTraining4) selection_ = id - kTraining1;
}

void TrainingSelectScreen::on_hover_end(int id) {
    (void)id;
    selection_ = -1;  // 0x822 setzt +0x18 = -1 ohne Prüfung der Kennung
}

void TrainingSelectScreen::on_click(int id) {
    if (id >= kTrainingCancel && id <= kTraining4) leave(id);
}

RectF TrainingSelectScreen::icon_slot(int k) const {
    const assets::B2dFrame* sheet = ctx().interface_frame(kFrameTrainingSelectIcons);
    const assets::B2dBitmap* icon = sheet ? sheet->find_id(k + 1) : nullptr;
    const assets::B2dBitmap* slot = ctx().bitmap(kFrameTrainingSelect, 2 * k + 1);
    if (!icon || !slot) return {};
    const RectF o = frame_rect(select_);
    return RectF::xywh(o.x0 + static_cast<float>(slot->x), o.y0 + static_cast<float>(slot->y),
                       static_cast<float>(icon->w), static_cast<float>(icon->h));
}

void TrainingSelectScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    draw_centered(canvas, ctx().line(kLineTrainingTitle), {ctx().bitmap(kFrameFederalNetwork, 1)},
                  {.shadow = Shadow::On});
    const RectF o = frame_rect(select_);
    draw_centered(canvas, ctx().line(kLineTrainingHeading), {ctx().bitmap(kFrameTrainingSelect, 9), {o.x0, o.y0}});
    const assets::B2dFrame* sheet = ctx().interface_frame(kFrameTrainingSelectIcons);
    for (int k = 0; k < mission::kTrainingLevelCount; ++k) {
        // Symbol k + 1 der Tafel an der Lage von Bild 2k + 1 (quad_submit_53a900): die Tafel so verschoben zeichnen,
        // dass das Symbol auf dem Platz liegt, und auf den Platz beschneiden.
        const RectF slot = icon_slot(k);
        const assets::B2dBitmap* icon = sheet ? sheet->find_id(k + 1) : nullptr;
        if (icons_ && icon && !slot.empty()) {
            canvas.push_clip(slot);
            const RectF at = RectF::xywh(slot.x0 - static_cast<float>(icon->x), slot.y0 - static_cast<float>(icon->y),
                                         icons_.root->rect.width(), icons_.root->rect.height());
            icons_.root->draw(canvas, at);
            canvas.pop_clip();
        }
        draw_centered(canvas, ctx().line(kLineTrainingLabel1 + k),
                      {ctx().bitmap(kFrameTrainingSelect, 2 * k + 2), {o.x0, o.y0}});
    }
}

}  // namespace restta::ui::frontend
