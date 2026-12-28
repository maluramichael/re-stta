// Kampagnenbildschirm 0x28, Nachbesprechung Zustand 2: die Seite Upgrades. Rules in game/research.h. The frame has the
// 14 rows of the original; entries of mods stand on further pages, turned with the pager below the rows, the mouse
// wheel or PageUp and PageDown (the engine's own, without a mod there is one page).
#include "core/log.h"
#include "core/text.h"
#include "game/units/loadout_table.h"
#include "platform/input_events.h"
#include "ui/button.h"
#include "ui/frontend/campaign.h"

#include <algorithm>
#include <string>

namespace restta::ui::frontend {

namespace {

constexpr int kRows = game::units::kUpgradeCount;
// Below the last row (bitmap 54 ends at 234) and above the points (bitmap 102 at 256), in the frame.
constexpr RectF kPager{202, 240, 266, 252};
constexpr float kRowLeft = 46, kRowRight = 266, kRowHeight = 12;  // from the buttons UG<n> to the cost column

int name_bitmap(int i) {
    return i < 11 ? 10 + 2 * i : 50 + 2 * (i - 11);
}

// -1, 0 or 1 from the pager (at: the mouse in the frame), the wheel and PageUp and PageDown.
int page_step(const input::InputFrame& in, PointF at) {
    if (in.pressed(input::Key::PageDown)) return 1;
    if (in.pressed(input::Key::PageUp)) return -1;
    if (in.mouse().wheel != 0) return in.mouse().wheel > 0 ? -1 : 1;
    if (!(in.mouse().pressed & platform::MouseLeft) || !kPager.contains(at.x, at.y)) return 0;
    return at.x < (kPager.x0 + kPager.x1) / 2 ? -1 : 1;
}

}  // namespace

const game::Research& CampaignScreen::research() const {
    const game::Research* r = ctx().host().research();
    return r ? *r : game::base_research();
}

int CampaignScreen::research_pages() const {
    return (static_cast<int>(research().entries.size()) + kRows - 1) / kRows;
}

std::string CampaignScreen::research_name(int row) const {
    const game::ResearchEntry& e = research().entries[static_cast<size_t>(row)];
    int32_t line = 0;
    if (e.name.starts_with("@line") && text::parse_int(std::string_view(e.name).substr(5), line))
        return std::string(ctx().line(line));
    if (!e.name.empty() || row >= kRows) return e.name;
    return std::string(ctx().host().locale().line(0, game::units::upgrade_table()[static_cast<size_t>(row)].base));
}

void CampaignScreen::show_upgrades() {
    // obj_mode_init_51fd40: ExitDebrief (0x11) zeigen, die Knöpfe der Upgrades (+0x24) aus, wenn +0x300 == 0;
    // 0x51ecc0 zeichnet im Zustand 2 Upgrades statt MissionResults.
    upgrades_shown_ = true;
    if (results_frame_) results_frame_.root->set_visible(false);
    if (upgrades_frame_) upgrades_frame_.root->set_visible(true);
    if (Button* b = debrief_panel_.button(kExitDebrief)) b->set_visible(true);
    enable(debrief_panel_, kExitDebrief);
    update_upgrade_buttons();
    log::info("Front End: Nachbesprechung: Zählung fertig, ExitDebrief frei");
}

void CampaignScreen::update_upgrade_buttons() {
    // rows_14_draw_51fdd0: je Zeile den Knopf erst aus, bei "gekauft" und "bezahlbar" an.
    if (!debrief_) return;
    const game::CampaignTables t = ctx().campaign_tables();
    for (int i = 0; i < kRows; ++i) {
        const game::UpgradeRow r = game::upgrade_row({debrief_->before, debrief_->after, tally_.upgrades()},
                                                     upgrade_page_ * kRows + i, t.types, {research()});
        if (Button* b = upgrades_frame_.button(kUpgrade0 + i))
            b->set_visible(r == game::UpgradeRow::Bought || r == game::UpgradeRow::Affordable);
    }
}

void CampaignScreen::upgrade_click(int id) {
    toggle_research(upgrade_page_ * kRows + (id - kUpgrade0));
}

void CampaignScreen::toggle_research(int row) {
    // 0x51eb9a: UG0 bis UG13 kaufen bzw. geben zurück, nur im Zustand 2.
    if (page_ != kPageDebriefing || !debrief_ || tally_.state() != game::DebriefTally::kUpgrades) return;
    const game::CampaignTables t = ctx().campaign_tables();
    if (game::toggle_upgrade(debrief_->after, row, t.types, {research()})) {
        tally_.set_points_target(debrief_->after.upgrade_points);
        log::info("Front End: Nachbesprechung: Aufrüstung %d, UP %d", row, debrief_->after.upgrade_points);
    }
    update_upgrade_buttons();
}

void CampaignScreen::turn_research_page(int step) {
    const int pages = research_pages();
    upgrade_page_ = ((upgrade_page_ + step) % pages + pages) % pages;
    update_upgrade_buttons();
}

// Pages and the hint of a row that waits for another research.
void CampaignScreen::tick_research(const input::InputFrame& in) {
    if (!debrief_ || !upgrades_frame_) return;
    const RectF o = frame_rect(upgrades_frame_);
    const float x = static_cast<float>(in.mouse().x) - o.x0, y = static_cast<float>(in.mouse().y) - o.y0;
    if (const int step = research_pages() > 1 ? page_step(in, {x, y}) : 0; step != 0) turn_research_page(step);
    int hovered = -1;
    for (int i = 0; i < kRows && x >= kRowLeft && x < kRowRight; ++i) {
        const assets::B2dBitmap* bm = ctx().bitmap(kFrameUpgrades, name_bitmap(i));
        if (bm && y >= static_cast<float>(bm->y) && y < static_cast<float>(bm->y) + kRowHeight)
            hovered = upgrade_page_ * kRows + i;
    }
    std::string hint;
    if (hovered >= 0 && hovered < static_cast<int>(research().entries.size()))
        for (const int need : game::missing_needs(research(), hovered, debrief_->after, ctx().campaign_tables().types))
            hint += (hint.empty() ? "Requires: " : ", ") + research_name(need);
    if (hint == research_hint_) return;
    research_hint_ = hint;
    // A visible row button under the mouse has set its own tooltip in this tick (on_widget): leave that one.
    if (hint.empty() && x < kRowLeft + kRowHeight) return;
    ctx().host().set_tooltip(hint);
}

void CampaignScreen::draw_upgrades(Canvas& canvas) const {
    if (!upgrades_frame_) return;
    const RectF u = frame_rect(upgrades_frame_);
    draw_centered(canvas, ctx().line(kLineUpgradesTitle), {ctx().bitmap(kFrameUpgrades, 1000), {u.x0, u.y0}},
                  kTitleStyle);
    if (!debrief_) return;
    auto text = [&](int id, std::string_view s, const LineStyle& style) {
        text_at(canvas, s, {ctx().bitmap(kFrameUpgrades, id), {u.x0, u.y0}}, style);
    };
    const LineStyle left{.colour = kTextColour};
    const LineStyle right{.align = TextAlign::Right, .colour = kTextColour};
    // rows_14_draw_51fdd0: Kopf mit Zugname (+0x90) mittig über Bild 1, über den Waffen und der Technik ihre Zeile an
    // Bild 100 und 101.
    draw_centered(canvas, format_line(ctx().line(kLineUpgradesHead), debrief_->after.platoon_name),
                  {ctx().bitmap(kFrameUpgrades, 1), {u.x0, u.y0}});
    if (upgrade_page_ == 0) {  // the pages of the mods have no such groups
        text(100, ctx().line(kLineUpgradesWeapons), left);
        text(101, ctx().line(kLineUpgradesTech), left);
    }
    // Zeilen: Name (Locale-Zeile des Grundtyps) an 10, 12, ... 30, 50, 52, 54, Kosten rechtsbündig daneben.
    const game::CampaignTables t = ctx().campaign_tables();
    const int count = static_cast<int>(research().entries.size());
    for (int i = 0; i < kRows && upgrade_page_ * kRows + i < count; ++i) {
        const int row = upgrade_page_ * kRows + i;
        const game::UpgradeRow r =
            game::upgrade_row({debrief_->before, debrief_->after, tally_.upgrades()}, row, t.types, {research()});
        const Argb colour = game::kUpgradeRowColours[static_cast<int>(r)];
        text(name_bitmap(i), research_name(row), {.colour = colour});
        text(name_bitmap(i) + 1, std::to_string(research().entries[static_cast<size_t>(row)].cost),
             {.align = TextAlign::Right, .colour = colour});
    }
    // Bild 102: 0x1ea, nach Neustarts 0x3ee (die Engine zählt keine Neustarts); Bild 103: UP (+0x2fc) rechtsbündig.
    text(102, ctx().line(kLineUpgradesPoints), left);
    text(103, std::to_string(static_cast<int>(tally_.points_shown())), right);
    if (research_pages() > 1) {
        const std::string pager =
            "<  " + std::to_string(upgrade_page_ + 1) + "/" + std::to_string(research_pages()) + "  >";
        draw_text(canvas, pager, {u.x0 + (kPager.x0 + kPager.x1) / 2, u.y0 + kPager.y0},
                  {.align = TextAlign::Center, .colour = kTextColour});
    }
}

}  // namespace restta::ui::frontend
