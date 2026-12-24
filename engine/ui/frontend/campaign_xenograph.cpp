// Xenograph of the briefing page 0x29: the bugs the mission's interface.txt lists under [bugs], one at a time with
// picture, name and description (fn_51cc70 0x51cc70, crossfade_texts_draw_51dc70).
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"

#include "game_data/locale.h"

#include <string>

namespace restta::ui::frontend {

using parts::bitmap_rect;
using parts::type_icon_box;

namespace {

constexpr int kLineXenographTitle = 0x435;
constexpr Argb kBugNameColour = 0xffff0000;
constexpr float kFadeSpeed = 3.0f;  // +0xb38 = -3.0: a third of a second

Argb with_alpha(Argb colour, float share) {
    const auto alpha = static_cast<uint32_t>(static_cast<int>(share * 255.0f)) & 0xffu;
    return (colour & 0x00ffffffu) | (alpha << 24);
}

}  // namespace

int CampaignScreen::next_bug(int from, int step) const {
    // entry1c_next_state1_52b520 and its counterpart 0x52b550: type index order, -1 past either end.
    if (!interface_) return -1;
    for (int i = from + step; i >= 0 && i < static_cast<int>(interface_->size()); i += step)
        if ((*interface_)[static_cast<size_t>(i)].bug) return i;
    return -1;
}

void CampaignScreen::step_bug(int step) {
    // From the bug on screen, so a second click during the fade aims at the same neighbour again.
    const int to = next_bug(xeno_type_, step);
    if (to < 0) return;
    xeno_next_ = to;
}

void CampaignScreen::tick_xenograph(double tick_seconds) {
    if (map_mode_ != 1 || xeno_next_ < 0) return;
    xeno_old_ -= kFadeSpeed * static_cast<float>(tick_seconds);
    if (xeno_old_ >= 0.0f) return;
    xeno_type_ = xeno_next_;
    xeno_next_ = -1;
    xeno_old_ = 1.0f;
}

void CampaignScreen::draw_bug(Canvas& canvas, int type, float share) const {
    if (type < 0) return;
    const RectF o = frame_rect(xeno_frame_);
    const std::string_view name = ctx().campaign_tables().types.name_of(type);
    const assets::B2dBitmap* picture = ctx().bitmap(kFrameXenograph, 1);
    if (const FrameBox* box = type_icon_box(bug_icons_, ctx().interface_doc(), name, kBugIconFrame); box && picture)
        canvas.quad(box->texture,
                    RectF::xywh(o.x0 + static_cast<float>(picture->x), o.y0 + static_cast<float>(picture->y),
                                box->rect.width(), box->rect.height()),
                    box->uv, with_alpha(0xffffffff, share));
    // locale_split_colon_51e040: "Name: description" in the line of the type.
    const game_data::ColonSplit text = ctx().host().locale().split_colon(type + 1);
    if (const assets::B2dBitmap* b = ctx().bitmap(kFrameXenograph, 2))
        draw_text(canvas, text.name, {o.x0 + static_cast<float>(b->x), o.y0 + static_cast<float>(b->y)},
                  {.font = FontId::TextBlocks, .colour = with_alpha(kBugNameColour, share)});
    if (const assets::B2dBitmap* b = ctx().bitmap(kFrameXenograph, 3)) {
        TextStyle style;
        style.font = FontId::TextBlocks;
        style.colour = with_alpha(kTextColour, share);
        ctx().host().text().draw_block(canvas, text.description, bitmap_rect(b).offset(o.x0, o.y0), style);
    }
}

void CampaignScreen::draw_xenograph(Canvas& canvas) const {
    if (!xeno_frame_ || map_mode_ != 1) return;
    const RectF o = frame_rect(xeno_frame_);
    draw_centered(canvas, ctx().line(kLineXenographTitle), {ctx().bitmap(kFrameXenograph, 1000), {o.x0, o.y0}},
                  kTitleStyle);
    draw_bug(canvas, xeno_type_, xeno_old_);
    if (xeno_next_ >= 0) draw_bug(canvas, xeno_next_, 1.0f - xeno_old_);
}

void CampaignScreen::debug_xeno_lines(debug::Output& out) const {
    int count = 0, at = 0;
    for (int i = next_bug(-1, 1); i >= 0; i = next_bug(i, 1)) {
        ++count;
        if (i == xeno_type_) at = count;
    }
    if (xeno_type_ < 0) {
        out.print("xenograph: none (%d bugs)", count);
        return;
    }
    const std::string type(ctx().campaign_tables().types.name_of(xeno_type_));
    const std::string name(ctx().host().locale().split_colon(xeno_type_ + 1).name);
    const bool picture = type_icon_box(bug_icons_, ctx().interface_doc(), type, kBugIconFrame) != nullptr;
    out.print("xenograph: %d/%d %s \"%s\", %s", at, count, type.c_str(), name.c_str(),
              picture ? "picture" : "no picture");
}

}  // namespace restta::ui::frontend
