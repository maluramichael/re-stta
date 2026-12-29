// The strike team panel of a mod platoon (tables/limits.ini): more rows of places below the original's three, built
// from the player's own frame art, and a fourth group button. Without a mod nothing here changes anything.
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_detail.h"

#include <algorithm>
#include <string>

namespace restta::ui::ingame {

namespace {

// Rows of the frames, in points of the art: the third row of StrikeTeam (with its digit "3") and the second of the two
// end pieces (a plain bar) are repeated, the rows are 39 apart.
constexpr float kRowPitch = 39.0f;
struct Band {
    float top, end;
    bool has_digit;  // a copy gets the plain patch in place of the digit
};
constexpr Band kPanelBand{91.0f, 130.0f, true}, kEndBand{52.0f, 91.0f, false};
// The digit in the third row, and a plain patch of the same width below it that covers its place in a copy.
constexpr RectF kDigitHole{41.0f, 103.0f, 53.0f, 116.0f};
constexpr float kDigitPatchTop = 116.0f;
// The "4" in the shape, size (8 x 7) and colour of the painted digits, at the place of the "3" in the third row.
constexpr float kDigitX = 43.0f, kDigitY = 106.0f;
constexpr Argb kDigitColour = 0xff2d78cd;
constexpr RectF kDigitFour[] = {{4, 0, 6, 7}, {3, 1, 4, 2}, {2, 2, 3, 3}, {1, 3, 2, 4}, {0, 4, 8, 5}};
constexpr float kAll = 4096.0f;

// The part of the drawn boxes inside area, moved down by dy.
void cut(std::vector<FrameBox>& out, const std::vector<FrameBox>& boxes, const RectF& area, float dy) {
    for (const FrameBox& b : boxes) {
        const RectF r{std::max(b.rect.x0, area.x0), std::max(b.rect.y0, area.y0), std::min(b.rect.x1, area.x1),
                      std::min(b.rect.y1, area.y1)};
        if (!b.drawn() || r.width() <= 0.0f || r.height() <= 0.0f) continue;
        const float du = b.uv.width() / b.rect.width(), dv = b.uv.height() / b.rect.height();
        FrameBox part = b;
        part.uv = RectF{b.uv.x0 + (r.x0 - b.rect.x0) * du, b.uv.y0 + (r.y0 - b.rect.y0) * dv,
                        b.uv.x0 + (r.x1 - b.rect.x0) * du, b.uv.y0 + (r.y1 - b.rect.y0) * dv};
        part.rect = r.offset(0.0f, dy);
        out.push_back(part);
    }
}

// One copy of the band, moved down by dy, without the painted digit.
void cut_row(std::vector<FrameBox>& out, const std::vector<FrameBox>& boxes, const Band& band, float dy) {
    if (!band.has_digit) {
        cut(out, boxes, {0.0f, band.top, kAll, band.end}, dy);
        return;
    }
    cut(out, boxes, {0.0f, band.top, kDigitHole.x0, band.end}, dy);
    cut(out, boxes, {kDigitHole.x1, band.top, kAll, band.end}, dy);
    cut(out, boxes, {kDigitHole.x0, band.top, kDigitHole.x1, kDigitHole.y0}, dy);
    cut(out, boxes, {kDigitHole.x0, kDigitHole.y1, kDigitHole.x1, band.end}, dy);
    cut(out, boxes, {kDigitHole.x0, kDigitPatchTop, kDigitHole.x1, kDigitPatchTop + kDigitHole.height()},
        dy - (kDigitPatchTop - kDigitHole.y0));
}

// `extra` copies of the band after it, the frame that much higher; the boxes without a picture (health bars) stay.
void grow(FrameWidget* frame, const Band& band, int extra) {
    if (!frame) return;
    const float added = kRowPitch * static_cast<float>(extra);
    std::vector<FrameBox> out;
    for (const FrameBox& b : frame->boxes())
        if (!b.drawn()) out.push_back(b);
    cut(out, frame->boxes(), {0.0f, 0.0f, kAll, band.end}, 0.0f);
    for (int k = 1; k <= extra; ++k) cut_row(out, frame->boxes(), band, kRowPitch * static_cast<float>(k));
    cut(out, frame->boxes(), {0.0f, band.end, kAll, kAll}, added);
    frame->set_boxes(std::move(out), frame->frame_width(), frame->frame_height() + added);
    frame->rect.y1 += added;
}

}  // namespace

void Hud::set_layout(const game_data::PlatoonLayout& layout) {
    layout_ = layout;
    strike_slots_ = StrikeSlots{layout_};
}

int Hud::rows() const {
    return std::max({3, (layout_.troopers + kSlotRowSize - 1) / kSlotRowSize, layout_.specialists, layout_.squads});
}

// A button like `like`, one of the strike team panel.
Button& Hud::add_strike_button(const Button& like, const RectF& rect, int id, const std::string& name) {
    Button& b = strike_.frame->emplace<Button>(rect, id);
    b.set_control_name(name);
    for (const ButtonState state : {ButtonState::Normal, ButtonState::Hover, ButtonState::Pressed})
        if (const auto& image = like.image(state)) b.set_image(state, *image);
    buttons_[static_cast<size_t>(id)] = &b;
    return b;
}

void Hud::add_platoon_places() {
    const int extra = rows() - 3;
    platoon_height_ = kRowPitch * static_cast<float>(extra);
    if (extra == 0) return;
    grow(strike_.frame, kPanelBand, extra);
    grow(strike_end_, kEndBand, extra);
    grow(strike_end2_, kEndBand, extra);
    frame_h_[kFrameStrikeTeam] += platoon_height_;
    if (Button* f = buttons_[kFormationIconButton]) f->rect = f->rect.offset(0.0f, platoon_height_);

    const auto row_y = [](const Button& third, int row) {
        return third.rect.y0 + kRowPitch * static_cast<float>(row - 2);
    };
    std::vector<FrameBox> boxes = strike_.frame->boxes();
    const auto add_place = [&](int place, const Button* column, const Button* third, int row) {
        if (place < kSlotCount || !column || !third) return;
        const RectF r = RectF::xywh(column->rect.x0, row_y(*third, row), column->rect.width(), column->rect.height());
        add_strike_button(*column, r, slot_button(place), "slot_" + std::to_string(place + 1));
        // Health bar below the face, where the original's boxes 1000 + i lie.
        boxes.push_back({kHealthBoxFirst + place, RectF::xywh(r.x0 + 1.0f, r.y0 + 33.0f, 30.0f, 2.0f), kNoTexture, {}});
    };
    // The third row's buttons give the height, the first row's the columns.
    for (int k = game_data::kTrooperSlotCount; k < layout_.troopers; ++k)
        add_place(game_data::trooper_place(k), button(k % kSlotRowSize), button(2 * kSlotRowSize), k / kSlotRowSize);
    for (int s = 0; s < layout_.specialists; ++s)
        add_place(kSpecialistPlaceFirst + s, button(kSpecialistPlaceFirst), button(kSpecialistPlaceFirst + 2), s);
    strike_.frame->set_boxes(std::move(boxes), strike_.frame->frame_width(), strike_.frame->frame_height());

    const Button* third = button(group_button(2));
    if (layout_.squads > 3 && third)
        add_strike_button(*third, third->rect.offset(0.0f, kRowPitch), group_button(3), "group_4");
}

// The art has the digits 1 to 3; the fourth squad gets its own.
void Hud::draw_squad_digit(Canvas& canvas) const {
    if (layout_.squads <= 3 || !strike_.frame || !strike_.frame->visible()) return;
    const RectF sr = hud_rect(*strike_.frame);
    for (const RectF& r : kDigitFour)
        canvas.quad(kNoTexture, r.offset(sr.x0 + kDigitX, sr.y0 + kDigitY + kRowPitch), RectF{}, kDigitColour);
}

}  // namespace restta::ui::ingame
