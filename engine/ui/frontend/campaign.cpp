// Weg vom Hauptmenü zur Missionsauswahl: 0x24, 0x25, 0x27, 0x28 (mit den Seiten 0x29 bis 0x2e), 0x36. Belege in
// campaign.h.
#include "ui/frontend/campaign.h"

#include "core/files.h"
#include "core/log.h"

#include <string>

namespace restta::ui::frontend {

namespace {

RectF bitmap_rect(const assets::B2dBitmap* b) {
    if (!b) return {};
    return RectF::xywh(static_cast<float>(b->x), static_cast<float>(b->y), static_cast<float>(b->w),
                       static_cast<float>(b->h));
}

std::optional<game_data::MissionText> load_text(FrontEndContext& ctx) {
    const mission::LevelEntry* e = ctx.level_entry();
    const std::string_view name = e ? e->name : std::string_view(ctx.campaign.level);
    if (name.empty()) return std::nullopt;
    auto t = game_data::load_mission_text(ctx.host.files(), name, ctx.host.language());
    if (!t) {
        // Original: leere Texte (mission_text_load_51e130 liest fünf leere Abschnitte).
        log::warn("Front End: Missionstext von %s fehlt: %s", std::string(name).c_str(), t.error().c_str());
        return std::nullopt;
    }
    return t.take();
}

}  // namespace

// ================================================================ 0x24 neuer Zug

NewPlatoonScreen::NewPlatoonScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void NewPlatoonScreen::on_open() {
    frame_ = add_frame(kFrameNewPlatoon, Anchor::Center);
    if (!frame_) return;
    // Lage aus den Bildern 3 und 4 des Rahmens (child_node_add_47a1d0 mit x, y, w, h des Bildes).
    platoon_ = &frame_.root->emplace<EditBox>(bitmap_rect(ctx_.bitmap(kFrameNewPlatoon, 3)), kPlatoonBoxId,
                                              kPlatoonLimit);
    lieutenant_ = &frame_.root->emplace<EditBox>(bitmap_rect(ctx_.bitmap(kFrameNewPlatoon, 4)), kLieutenantBoxId,
                                                 kLieutenantLimit);
    update_ok();
}

void NewPlatoonScreen::update_ok() {
    const bool ok = platoon_ && lieutenant_ && !platoon_->text().empty() && !lieutenant_->text().empty();
    set_enabled(frame_, kNpOk, ok);
}

void NewPlatoonScreen::tick(const input::InputFrame& in, float tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    update_ok();  // Art 8: beide Felder lesen, NP_OK nur mit zwei Namen
}

void NewPlatoonScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    TextStyle style;
    style.colour = 0xffcfe1ff;
    for (const EditBox* box : {platoon_, lieutenant_}) {
        if (!box || box->text().empty()) continue;
        const RectF r = box->screen_rect();
        ctx_.host.text().draw(canvas, box->text(), r.x0, r.y0, style);
    }
}

void NewPlatoonScreen::on_click(int id) {
    switch (id) {
    case kNpPlatoonLeft:
        --value_98_;
        break;
    case kNpPlatoonRight:
        ++value_98_;
        break;
    case kNpNameLeft:
        if (--value_9c_ == 1) value_9c_ = 0x13;
        break;
    case kNpNameRight:
        if (++value_9c_ == 0x14) value_9c_ = 2;
        break;
    case kNpOk:
        if (!platoon_ || !lieutenant_ || platoon_->text().empty() || lieutenant_->text().empty()) break;
        ctx_.campaign.lieutenant = lieutenant_->text();
        ctx_.campaign.platoon_name = platoon_->text();
        ctx_.campaign.template_80 = value_98_;
        ctx_.campaign.template_84 = value_9c_;
        leave(1);
        break;
    case kNpCancel:
        leave(0);
        break;
    default:
        break;
    }
}

// ================================================================ 0x25 Laden und Speichern

LoadSaveScreen::LoadSaveScreen(FrontEndContext& ctx, bool save) : FrontEndScreen(kKind, ctx), save_(save) {}

void LoadSaveScreen::on_open() {
    frame_ = add_frame(kFrameLoadSave, Anchor::TopLeft);
    for (int id : {kLoadOk, kLoadCancel, kSaveOk, kSaveCancel})
        if (Button* b = frame_.button(id)) b->set_visible(false);
    const int shown[2] = {save_ ? kSaveOk : kLoadOk, save_ ? kSaveCancel : kLoadCancel};
    for (int id : shown)
        if (Button* b = frame_.button(id)) b->set_visible(true);
    for (int slot = 0; slot < game_data::kSaveSlotCount; ++slot) {
        auto p = game_data::load_platoon(ctx_.host.files(), slot);
        if (p) slots_[static_cast<size_t>(slot)] = p.take();
    }
    set_enabled(frame_, kLoadOk, false);
    set_enabled(frame_, kSaveOk, false);  // ABWEICHUNG (vorläufig): kein Schreiben über FrontEndHost
}

void LoadSaveScreen::on_click(int id) {
    if (id >= kLoadSlot0 && id <= kLoadSlot10) {
        selection_ = id - kLoadSlot0;
        set_enabled(frame_, kLoadOk, !save_ && slots_[static_cast<size_t>(selection_)].has_value());
        return;
    }
    switch (id) {
    case kLoadOk:
        if (selection_ < 0 || !slots_[static_cast<size_t>(selection_)]) break;
        ctx_.campaign.platoon = slots_[static_cast<size_t>(selection_)];
        ctx_.campaign.level = ctx_.campaign.platoon->current_level;
        leave(id);
        break;
    case kLoadCancel:
    case kSaveCancel:
        leave(id);
        break;
    default:
        break;
    }
}

void LoadSaveScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    // Namen der Spielstände links in ihrer Zeile (vermutet; das Original zeichnet die Liste in 0x5263a0).
    TextStyle style;
    style.colour = 0xffcfe1ff;
    for (int slot = 0; slot < game_data::kSaveSlotCount; ++slot) {
        const auto& p = slots_[static_cast<size_t>(slot)];
        const Button* b = frame_.button(kLoadSlot0 + slot);
        if (!p || !b) continue;
        const RectF r = b->screen_rect();
        style.colour = slot == selection_ ? 0xffffffff : 0xffcfe1ff;
        ctx_.host.text().draw(canvas, p->save_name, r.x0, r.y0, style);
    }
}

// ================================================================ 0x27 Übersicht

OverviewScreen::OverviewScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void OverviewScreen::on_open() {
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, false);
    add_frame(kFrameCampaignGame, Anchor::TopLeft, nullptr, false);
    const mission::LevelEntry* level = ctx_.level_entry();
    if (level) {
        planet_ = add_frame_from(kPlanetsB2d, level->world, Anchor::TopLeft, nullptr, false);
        if (const assets::B2dDocument* doc = ctx_.planets_doc())
            if (const assets::B2dFrame* f = doc->find_frame(level->world)) story_box_ = f->find_id(1);
    } else {
        // ABWEICHUNG: Das Original liest ohne Eintrag hinter einem Nullzeiger (table_596478_entry_by_name_4f03e0).
        log::error("Front End: Level %s fehlt in der Leveltabelle", ctx_.campaign.level.c_str());
    }
    panel_ = add_frame(kFrameTerranSpacePanel, Anchor::BottomRight);
    if (ctx_.campaign.training) set_enabled(panel_, kOverviewSave, false);
    text_ = load_text(ctx_);
    if (level && level->campaign >= 0 && level->campaign <= 2) ctx_.play_music(kMusicCampaignFirst + level->campaign);
}

void OverviewScreen::on_click(int id) {
    if (id >= kOverviewSave && id <= kOverviewBack) leave(id);
}

void OverviewScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    if (text_) {
        draw_centered(canvas, text_->time, ctx_.bitmap(kFrameFederalNetwork, 1), 0, 0, false);
        if (story_box_) {
            TextStyle style;
            style.colour = 0xffcfe1ff;
            const RectF p = frame_rect(planet_);
            ctx_.host.text().draw_block(canvas, text_->story, bitmap_rect(story_box_).offset(p.x0, p.y0), style);
        }
    }
    const int index = ctx_.level_index();
    if (index >= 0) {
        const RectF o = frame_rect(panel_);
        draw_centered(canvas, ctx_.host.locale().line(kLineLevelTitleBase, index),
                      ctx_.bitmap(kFrameTerranSpacePanel, 1), o.x0, o.y0, false);
    }
}

// ================================================================ 0x28 Kampagne

CampaignScreen::CampaignScreen(FrontEndContext& ctx, int page, int64_t b)
    : FrontEndScreen(kKind, ctx), first_page_(page), b_(b) {
    extra_press_effect_ = kEffectCampaignPress;
}

bool CampaignScreen::restricted_level(std::string_view level) {
    return files::iequals(level, "c1m3") || files::iequals(level, "c1m1a") || files::iequals(level, "c1m1b") ||
           files::iequals(level, "c1m1d");
}

void CampaignScreen::on_open() {
    // Hintergrund vermutet (Zeichner der Seiten 0x29 bis 0x2e nicht gelesen).
    add_frame(kFrameCampaignGame, Anchor::TopLeft, nullptr, false);
    strike_team_ = add_frame(kFrameStrikeTeam, Anchor::BottomRight);  // 0x2b, Inhalt folgt (U11)
    panel_ = add_frame(kFrameControlPanel, Anchor::BottomLeft);
    debrief_panel_ = add_frame(kFrameControlPanelDebrief, Anchor::BottomLeft);
    if (debrief_panel_) debrief_panel_.root->set_visible(false);
    const mission::LevelEntry* e = ctx_.level_entry();
    if (restricted_level(e ? e->name : std::string_view(ctx_.campaign.level))) {
        set_enabled(panel_, kMissionBriefing, false);
        set_enabled(panel_, kUnitDescription, false);
        set_enabled(panel_, kUnitEquip, false);
    }
    text_ = load_text(ctx_);
    set_page(first_page_);
}

void CampaignScreen::set_page(int page) {
    if (page_root_) {
        ui().destroy(*page_root_);
        page_root_ = nullptr;
    }
    page_frame_ = {};
    page_frame_2_ = {};
    scroll_ = 0;
    if (page_ == kPageDebriefing) {  // L_528c10: Leisten zurücktauschen
        if (debrief_panel_) debrief_panel_.root->set_visible(false);
        if (panel_) panel_.root->set_visible(true);
    }
    page_ = page;
    if (page < kPageBriefing || page > kPageEquip) return;
    page_root_ = &ui().emplace<Group>(RectF::xywh(0, 0, 640, 480));
    switch (page) {
    case kPageBriefing:  // 0x29
        page_frame_2_ = add_frame(kFrameMissionMap, Anchor::TopLeft, page_root_);
        page_frame_ = add_frame(kFrameMissionBrief, Anchor::TopRight, page_root_);
        break;
    case kPageDebriefing:  // 0x2a
        page_frame_ = add_frame(kFrameMissionDebrief, Anchor::TopRight, page_root_);
        if (panel_) panel_.root->set_visible(false);
        if (debrief_panel_) debrief_panel_.root->set_visible(true);
        break;
    case kPagePlatoon:  // 0x2c und 0x2d
        page_frame_ = add_frame(kFramePlatoonSetup, Anchor::TopRight, page_root_);
        break;
    case kPageEquip:  // 0x2c und 0x2e
        page_frame_ = add_frame(kFrameUnitEquip, Anchor::TopRight, page_root_);
        break;
    default:
        break;
    }
    // 0x14: LaunchTeam. Offen: entry_limits_ok_529300 fehlt, darum außer auf Seite 2 immer an.
    if (page != kPageDebriefing) set_enabled(panel_, kLaunchTeam, true);
}

void CampaignScreen::on_click(int id) {
    switch (id) {
    case kMissionBriefing:
        set_page(kPageBriefing);
        break;
    case kUnitDescription:
        set_page(kPagePlatoon);
        break;
    case kUnitEquip:
        set_page(kPageEquip);
        break;
    case kLaunchTeam:
    case kExitCampaign:
    case kExitDebrief:
        leave(id);
        break;
    case kBriefUp:
        if (scroll_ > 0) --scroll_;
        break;
    case kBriefDown:
        ++scroll_;
        break;
    default:
        break;
    }
}

void CampaignScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    if (panel_ && panel_.root->visible()) {
        const RectF o = frame_rect(panel_);
        draw_centered(canvas, ctx_.line(kLineControlPanelTitle), ctx_.bitmap(kFrameControlPanel, 1), o.x0, o.y0, true,
                      0xffe3f5ff);
    }
    // Briefing bzw. Debriefing in Bild 1 der Seite (vermutet), ab Zeile scroll_.
    if (!text_ || !page_frame_) return;
    const std::string* body = nullptr;
    const assets::B2dBitmap* box = nullptr;
    if (page_ == kPageBriefing) {
        body = &text_->briefing;
        box = ctx_.bitmap(kFrameMissionBrief, 1);
    } else if (page_ == kPageDebriefing) {
        body = &text_->debriefing;
        box = ctx_.bitmap(kFrameMissionDebrief, 1);
    }
    if (!body || !box) return;
    const RectF o = frame_rect(page_frame_);
    const RectF r = bitmap_rect(box).offset(o.x0, o.y0);
    const auto lines = ctx_.host.text().wrap(FontId::FrontEnd, *body, r.width());
    TextStyle style;
    style.colour = 0xffcfe1ff;
    const float step = static_cast<float>(ctx_.host.text().line_height(FontId::FrontEnd));
    float y = r.y0;
    for (size_t i = static_cast<size_t>(scroll_); i < lines.size() && y + step <= r.y1; ++i, y += step)
        ctx_.host.text().draw(canvas, lines[i], r.x0, y, style);
    (void)b_;
}

// ================================================================ 0x36 Optionen

OptionsScreen::OptionsScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void OptionsScreen::on_open() { frame_ = add_frame(kFrameOptions, Anchor::TopLeft); }

void OptionsScreen::on_click(int id) {
    if (id == kOptionsOk || id == kOptionsCancel) leave(id);
}

}  // namespace restta::ui::frontend
