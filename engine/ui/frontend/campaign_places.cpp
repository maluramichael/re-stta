// Scrolling through the places of a mod platoon (ui/frontend/place_view.h) on the frames StrikeTeam and PlatoonSetup:
// two arrows in the free right border of each, the mouse wheel over it, and the squad numbers of the rows. Not in the
// original, and nothing of it shows without such a mod.
#include "ui/button.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/frontend_table.h"

#include <array>
#include <string>

namespace restta::ui::frontend {

namespace {

constexpr float kArrowW = 14.0f, kArrowH = 16.0f;

struct Arrow {
    int id;
    float x, y;  // in the frame
    const char* name;
};
// StrikeTeam (366 x 179) and PlatoonSetup (313 x 301): the ribbed border right of the last column of places.
constexpr std::array<Arrow, 2> kStrikeArrows{
    {{kSquadsUp, 347.0f, 49.0f, "squadup"}, {kSquadsDown, 347.0f, 144.0f, "squaddown"}}};
constexpr std::array<Arrow, 2> kReserveArrows{
    {{kReserveUp, 287.0f, 24.0f, "reserveup"}, {kReserveDown, 287.0f, 239.0f, "reservedown"}}};
constexpr Argb kArrowColour = 0xffb4d8ff;
constexpr Argb kArrowOff = 0xff3a4a6a;

// The digits 1 to 3 painted left of the rows of StrikeTeam: their boxes, in the frame.
constexpr float kDigitX = 44.0f, kDigitY = 57.0f, kDigitW = 10.0f, kDigitH = 14.0f, kRowPitch = 40.0f;
constexpr Argb kDigitGround = 0xff0a0e1c;
constexpr Argb kDigitColour = 0xffb4d8ff;

}  // namespace

int CampaignScreen::slot_of_button(int id) const {
    if (id >= kStrikeSlot1 && id <= kStrikeSlot21) return places_.strike_slot(id - kStrikeSlot1);
    if (id >= kRosterSlot1 && id <= kRosterSlot36) return places_.roster_slot(id - kRosterSlot1);
    return -1;
}

void CampaignScreen::add_scroll_arrows(FrameRefs& refs, Places places) {
    const bool reserve = places == Places::Reserve;
    if (!refs || (reserve ? places_.reserve_steps() : places_.strike_steps()) == 0) return;
    for (const Arrow& a : reserve ? kReserveArrows : kStrikeArrows) {
        Button& b = refs.root->emplace<Button>(RectF::xywh(a.x, a.y, kArrowW, kArrowH), a.id);
        b.set_control_name(a.name);
        refs.buttons.push_back(&b);
    }
    update_scroll_arrows();
}

// The arrow buttons have no picture: a triangle in rows of one point, grey where there is nowhere to scroll.
void CampaignScreen::draw_scroll_arrows(Canvas& canvas, const FrameRefs& refs, int up_id) {
    for (const int id : {up_id, up_id + 1}) {
        const Button* b = refs.button(id);
        if (!b) continue;
        const RectF r = b->screen_rect();
        canvas.quad(kNoTexture, r, RectF{}, kDigitGround);
        for (int row = 0; row < 6; ++row) {
            const float half = static_cast<float>(id == up_id ? row + 1 : 6 - row);
            canvas.quad(
                kNoTexture,
                RectF::xywh(r.x0 + kArrowW * 0.5f - half, r.y0 + 5.0f + static_cast<float>(row), half * 2.0f, 1.0f),
                RectF{}, b->enabled ? kArrowColour : kArrowOff);
        }
    }
}

void CampaignScreen::update_scroll_arrows() {
    set_enabled(strike_team_, kSquadsUp, places_.strike_step() > 0);
    set_enabled(strike_team_, kSquadsDown, places_.strike_step() < places_.strike_steps());
    set_enabled(roster_, kReserveUp, places_.reserve_step() > 0);
    set_enabled(roster_, kReserveDown, places_.reserve_step() < places_.reserve_steps());
}

void CampaignScreen::scroll_places(int strike_by, int reserve_by) {
    places_.scroll_strike(strike_by);
    places_.scroll_reserve(reserve_by);
    apply_strike_team();
    apply_roster();
    update_scroll_arrows();
}

// The wheel also works while a soldier is dragged: that is how one gets to a place out of view.
void CampaignScreen::wheel_places(int notches) {
    if (notches == 0) return;
    const auto over = [this](const FrameRefs& refs) {
        return refs && refs.root->visible() && frame_rect(refs).contains(ui().pointer_x(), ui().pointer_y());
    };
    const int by = notches > 0 ? -1 : 1;
    if (over(strike_team_)) scroll_places(by, 0);
    if (over(roster_)) scroll_places(0, by);
}

void CampaignScreen::draw_squad_numbers(Canvas& canvas) const {
    if (places_.first_squad() == 0) return;
    const RectF o = frame_rect(strike_team_);
    for (int row = 0; row < PlaceView::kSquadRows; ++row) {
        const float x = o.x0 + kDigitX, y = o.y0 + kDigitY + static_cast<float>(row) * kRowPitch;
        canvas.quad(kNoTexture, RectF::xywh(x, y, kDigitW, kDigitH), RectF{}, kDigitGround);
        draw_text(canvas, std::to_string(places_.first_squad() + row + 1), {x + kDigitW * 0.5f, y},
                  {.align = TextAlign::Center, .colour = kDigitColour});
    }
}

}  // namespace restta::ui::frontend
