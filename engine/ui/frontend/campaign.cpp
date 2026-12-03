// Weg vom Hauptmenü zur Missionsauswahl: 0x24, 0x25, 0x27, 0x28 (mit den Seiten 0x29 bis 0x2e), 0x36. Belege in
// campaign.h.
#include "ui/frontend/campaign.h"

#include "core/files.h"
#include "core/log.h"
#include "ui/button.h"
#include "ui/frame_widget.h"

#include <cmath>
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
    set_enabled(frame_, kSaveOk, false);  // ABWEICHUNG (vorläufig): Speichern noch nicht nachgebaut (Kopf)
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
            // text_draw_until_width_538c40 mit global_5b1910_get (Schrift 1 "text blocks", fn_5298f0). Mit Schrift 0
            // erschienen Kommas als Apostroph: deren Box ',' (Fonts_eng [F0] B4) zeigt den Punkt oben, die Box von
            // Schrift 1 ([F1] B83) unten (Test in tests/ui/test_text.cpp).
            TextStyle style;
            style.font = FontId::TextBlocks;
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

namespace {

// Rahmen-Widget eines gebauten Rahmens (ScreenManager liefert FrameWidget; Attrappen können Gruppen liefern).
const FrameWidget* frame_widget(const FrameRefs& refs) { return dynamic_cast<const FrameWidget*>(refs.root); }

// Box zu einem Bild des B2D-Rahmens: FrameWidget hält die Boxen umgekehrt zur Datei (wie die Liste des Originals).
const FrameBox* box_of(const FrameWidget* w, const assets::B2dFrame& f, size_t file_index) {
    if (!w || w->boxes().size() != f.bitmaps.size() || file_index >= f.bitmaps.size()) return nullptr;
    return &w->boxes()[f.bitmaps.size() - 1 - file_index];
}

// Letzter gültiger der drei Grundtypen (last_not_minus1_of3_4aea70 über u+0x48..+0x50).
std::string_view last_base_type(const game_data::SavedUnit& u) {
    for (int i = 2; i >= 0; --i) {
        const std::string& t = u.type_names[static_cast<size_t>(i)];
        if (!t.empty() && t != game_data::kNoTypeName) return t;
    }
    return {};
}

}  // namespace

CampaignScreen::CampaignScreen(FrontEndContext& ctx, int page, int64_t b)
    : FrontEndScreen(kKind, ctx), first_page_(page), b_(b) {
    extra_press_effect_ = kEffectCampaignPress;
}

CampaignScreen::~CampaignScreen() { ctx_.page_info = nullptr; }

void CampaignScreen::debug_lines(debug::Output& out) const {
    static constexpr const char* kPageNames[] = {"keine", "Besprechung", "Nachbesprechung", "Platoon Setup",
                                                 "Ausrüstung"};
    out.print("seite: %d (%s)", page_, page_ >= 0 && page_ <= kPageEquip ? kPageNames[page_] : "?");
    out.print("rollen: %d/%d", scroll_, scroll_max_);
    out.print("kartenmodus: %d", map_mode_);
    if (map_rect_.empty()) {
        out.line("karte: keine");
    } else {
        out.print("karte: %s %g,%g %gx%g", format_line(kTacMapFormat, ctx_.campaign.level).c_str(), map_rect_.x0,
                  map_rect_.y0, map_rect_.width(), map_rect_.height());
    }
    out.print("marken: %zu", markers_.size());
    out.print("strike: %d/%d", strike_count(), strike_limit());
    out.print("symbolart: %d", icon_mode_);
    for (int i = 0; i < kStrikeSlots; ++i) {
        const StrikeSlot& s = slots_[static_cast<size_t>(i)];
        if (s.used)
            out.print("platz %d: %s, Rang %d", kStrikeFirstSlot + i, s.icon.empty() ? "-" : s.icon.c_str(), s.rank);
    }
}

bool CampaignScreen::restricted_level(std::string_view level) {
    return files::iequals(level, "c1m3") || files::iequals(level, "c1m1a") || files::iequals(level, "c1m1b") ||
           files::iequals(level, "c1m1d");
}

int CampaignScreen::briefing_scroll_max(const TextRenderer& text, std::string_view briefing, float width,
                                        float height) {
    // repeat_538a30_until_done_538d30 und text_lines_while_below_538d70, beide mit font_get_402d70(0).
    const int total = static_cast<int>(text.wrap(FontId::FrontEnd, briefing, width).size());
    const float lh = static_cast<float>(text.line_height(FontId::FrontEnd));
    int fit = 0;
    float acc = 0;
    while (fit < total && acc < height) {
        ++fit;
        acc += lh;
    }
    // ORIGINAL: passen alle Zeilen, bleibt +0x20 die Zahl aller Zeilen.
    return total > fit ? total - fit : total;
}

std::string_view CampaignScreen::skip_lines(const TextRenderer& text, FontId font, std::string_view s, float width,
                                            int first) {
    if (first <= 0) return s;
    const auto lines = text.wrap(font, s, width);
    if (static_cast<size_t>(first) >= lines.size()) return {};
    const std::string_view line = lines[static_cast<size_t>(first)];
    // Die Zeilen zeigen in s; ein Rest ohne Zeiger in s (Attrappen) beginnt bei der Zeile selbst.
    if (line.data() >= s.data() && line.data() <= s.data() + s.size())
        return s.substr(static_cast<size_t>(line.data() - s.data()));
    return line;
}

FrameRefs CampaignScreen::hidden_frame(std::string_view b2d, std::string_view frame, Widget* parent) {
    FrameRefs refs = add_frame_from(b2d, frame, Anchor::TopLeft, parent, false);
    if (refs) refs.root->set_visible(false);
    return refs;
}

void CampaignScreen::on_open() {
    // Hintergrund vermutet (Zeichner der Seiten 0x29 bis 0x2e zeichnen ihn nicht selbst).
    add_frame(kFrameCampaignGame, Anchor::TopLeft, nullptr, false);
    // Ebene der Seiten vor dem Strike Team: Seiten zeichnen ihre Rahmen mit z 2.0 (0x51d370, 0x51d900), das Strike
    // Team mit 1.5 (list_set_obj_48_405670 in 0x520b60), es liegt also davor (Überlappung bei MissionBrief).
    pages_layer_ = &ui().emplace<Group>(RectF::xywh(0, 0, 640, 480));
    strike_team_ = add_frame(kFrameStrikeTeam, Anchor::BottomRight);  // 0x2b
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
    // Symbole des Strike Teams aus common/common.b2d (icon_tables_load_4ae7e0), versteckt.
    unit_icons_ = hidden_frame(kCommonB2d, kUnitTypeIcons, nullptr);
    rank_icons_ = hidden_frame(kCommonB2d, kRankIcons, nullptr);
    misc_icons_ = hidden_frame(kCommonB2d, kMiscIcons, nullptr);
    apply_strike_team();
    set_page(first_page_);
    ctx_.page_info = [this](debug::Output& out) { debug_lines(out); };
}

int CampaignScreen::strike_count() const {
    int n = 0;
    for (const StrikeSlot& s : slots_) n += s.used ? 1 : 0;
    return n;
}

int CampaignScreen::strike_limit() const {
    const LevelTeamLimit* l = level_team_limit(ctx_.campaign.level);
    return l ? l->max_units : 0;
}

void CampaignScreen::apply_strike_team() {
    slots_ = {};
    const auto& platoon = ctx_.campaign.platoon;
    const assets::B2dDocument* common = ctx_.common_doc();
    const assets::B2dFrame* type_frame = common ? common->find_frame(kUnitTypeIcons) : nullptr;
    const assets::B2dFrame* misc_frame = common ? common->find_frame(kMiscIcons) : nullptr;
    for (int i = 0; i < kStrikeSlots; ++i) {
        Button* b = strike_team_.button(kStrikeSlot1 + i);
        if (b) {
            // entry_2b_message_520b60: Ersatzfarben der Knöpfe.
            b->hover_fallback = 0xffc8c8ff;
            b->pressed_fallback = 0xffc8c8c8;
        }
        const int slot = kStrikeFirstSlot + i;
        const std::optional<game_data::SavedUnit>* up = platoon ? &platoon->units[static_cast<size_t>(slot)] : nullptr;
        if (!up || !*up) continue;
        const game_data::SavedUnit* u = &**up;
        StrikeSlot& s = slots_[static_cast<size_t>(i)];
        s.used = true;
        s.rank = u->ints_a[0];
        // entry_by_flags_4aeaf0 bzw. Symbolart 1 bis 4 (nicht für die Führerplätze 54 bis 56).
        const FrameBox* box = nullptr;
        std::string_view type;
        int misc = -1;
        if (icon_mode_ == 0 || slot >= 54) {
            if (!(u->flags & 2u)) {
                type = last_base_type(*u);
            } else {
                misc = (u->flags & 8u) ? 1 : (u->flags & 0x10u) ? 2 : 3;
            }
        } else {
            const std::string& t = u->type_names[static_cast<size_t>(2 + icon_mode_)];
            if (t != game_data::kNoTypeName) type = t;
        }
        if (!type.empty() && type_frame) {
            for (size_t k = 0; k < type_frame->bitmaps.size(); ++k) {
                const assets::B2dBitmap& bm = type_frame->bitmaps[k];
                // unit_type_icons_load_4b08e0: Bild mit dem Typnamen, nur mit Textur (+0x30 != 0).
                // Vergleich ohne Groß-/Kleinschreibung vermutet (child_find_by_name_539f70 nicht gelesen).
                if (!files::iequals(bm.name, type) || !common->find_texture(bm.texture_uid)) continue;
                s.icon = std::string(type);
                box = box_of(frame_widget(unit_icons_), *type_frame, k);
                break;
            }
        } else if (misc >= 0 && misc_frame) {
            s.icon = std::string(kMiscIcons) + ":" + std::to_string(misc);
            if (const FrameWidget* w = frame_widget(misc_icons_)) box = w->find_box(misc);
        }
        if (b) {
            // entries_apply_5215c0: Normalbild = Symbol (ohne Symbol keins), gedrückt und Zeiger darüber leer.
            if (box && box->drawn()) {
                b->set_image(ButtonState::Normal, button_image(*box));
            } else {
                b->clear_image(ButtonState::Normal);
            }
            b->clear_image(ButtonState::Pressed);
            b->clear_image(ButtonState::Hover);
        }
    }
    // Führerplätze 54 bis 56: Pfeile (Kennung Platz - 2 und Platz + 1) aus, bei belegtem Platz an (vermutet).
    for (int k = 0; k < 3; ++k) {
        const bool used = slots_[static_cast<size_t>(18 + k)].used;
        set_enabled(strike_team_, kStrikeUp19 + k, used);
        set_enabled(strike_team_, kStrikeDown19 + k, used);
    }
    // s19 bis s21 an, dann 3 - Level +0x94 mal den höchsten freien Führerplatz aus (Schleife am Ende von 0x5215c0).
    for (int k = 0; k < 3; ++k) set_enabled(strike_team_, kStrikeSlot19 + k, true);
    const LevelTeamLimit* lim = level_team_limit(ctx_.campaign.level);
    int left = 3 - (lim ? lim->leader_94 : 0);
    int s = 3;
    while (left > 0) {
        if (--s != 0) {
            while (slots_[static_cast<size_t>(18 + s)].used) {
                --s;
                if (s == 0) break;
            }
        }
        if (s >= 0) set_enabled(strike_team_, kStrikeSlot19 + s, false);
        --left;
    }
}

void CampaignScreen::set_map_mode(int mode) {
    // set_mode_b30_51e0c0: beide Knopflisten aus, dann die des Modus an. Gezeichnet wird im Modus 0 die Karte
    // (0x51d900), im Modus 1 der Xenograph (0x51dc70).
    map_mode_ = mode;
    if (map_frame_) map_frame_.root->set_visible(mode == 0);
    if (xeno_frame_) xeno_frame_.root->set_visible(mode == 1);
}

void CampaignScreen::set_page(int page) {
    if (page_root_) {
        ui().destroy(*page_root_);
        page_root_ = nullptr;
    }
    page_frame_ = {};
    map_frame_ = {};
    xeno_frame_ = {};
    tacmap_ = {};
    tacmap_icons_ = {};
    map_rect_ = {};
    markers_.clear();
    scroll_ = 0;
    scroll_max_ = 0;
    if (page_ == kPageDebriefing) {  // L_528c10: Leisten zurücktauschen
        if (debrief_panel_) debrief_panel_.root->set_visible(false);
        if (panel_) panel_.root->set_visible(true);
    }
    page_ = page;
    if (page < kPageBriefing || page > kPageEquip) return;
    page_root_ = pages_layer_ ? &pages_layer_->emplace<Group>(RectF::xywh(0, 0, 640, 480))
                               : &ui().emplace<Group>(RectF::xywh(0, 0, 640, 480));
    switch (page) {
    case kPageBriefing: {  // 0x29
        page_frame_ = add_frame(kFrameMissionBrief, Anchor::TopLeft, page_root_);
        map_frame_ = add_frame(kFrameMissionMap, Anchor::TopRight, page_root_);
        xeno_frame_ = add_frame(kFrameXenograph, Anchor::TopRight, page_root_);
        set_map_mode(0);
        // +0x20 aus der Besprechung und Bild 2 von MissionBrief (fn_51cc70).
        const assets::B2dBitmap* box2 = ctx_.bitmap(kFrameMissionBrief, 2);
        if (text_ && box2)
            scroll_max_ = briefing_scroll_max(ctx_.host.text(), text_->briefing, static_cast<float>(box2->w),
                                              static_cast<float>(box2->h));
        // Karte (tacmap_load_51d660).
        const std::string name = format_line(kTacMapFormat, ctx_.campaign.level);
        const assets::B2dDocument* doc = ctx_.tacmaps_doc();
        const assets::B2dFrame* tf = doc ? doc->find_frame(name) : nullptr;
        const assets::B2dBitmap* map = tf ? tf->find_id(0) : nullptr;
        const assets::B2dBitmap* slot = ctx_.bitmap(kFrameMissionMap, 1);
        if (map && slot && map_frame_) {
            tacmap_ = hidden_frame(kTacMapsB2d, name, page_root_);
            tacmap_icons_ = hidden_frame(kTacMapsB2d, kTacMapIcons, page_root_);
            // 0x51d900: (Bild-1-Breite - Kartenbreite) * 0.5 + (640 - Rahmenbreite) + Bild-x, ebenso y ohne Versatz.
            const float fx = static_cast<float>(slot->w - map->w) * 0.5f + (640.0f - map_frame_.width) +
                             static_cast<float>(slot->x);
            const float fy = static_cast<float>(slot->h - map->h) * 0.5f + static_cast<float>(slot->y);
            map_rect_ = RectF::xywh(fx, fy, static_cast<float>(map->w), static_cast<float>(map->h));
            // Marken: Bild 1 und 2 je einmal (das letzte der Datei), alle Bilder 3 und 4 in Listenreihenfolge.
            auto centre = [](const assets::B2dBitmap& b) {
                return Marker{0, static_cast<float>(b.w / 2 + b.x), static_cast<float>(b.h / 2 + b.y)};
            };
            for (int id : {1, 2}) {
                if (const assets::B2dBitmap* b = tf->find_id(id)) {
                    Marker m = centre(*b);
                    m.icon = id;
                    if (m.cx >= 0.0f) markers_.push_back(m);  // 0x51d900 zeichnet nur bei x >= 0.0 (0x55c324)
                }
            }
            for (int id : {3, 4}) {
                for (auto it = tf->bitmaps.rbegin(); it != tf->bitmaps.rend(); ++it) {
                    if (it->id != id) continue;
                    Marker m = centre(*it);
                    m.icon = id;
                    markers_.push_back(m);
                }
            }
        } else {
            log::warn("Front End: Karte %s fehlt in %s", name.c_str(), std::string(kTacMapsB2d).c_str());
        }
        break;
    }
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

void CampaignScreen::tick(const input::InputFrame& in, float tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    map_time_ += tick_seconds;  // Art 8 von 0x29: +0x10 += frame_seconds_get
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
    case kBriefUp:  // 0x51d1b9: -1, nicht unter 0
        if (page_ == kPageBriefing && --scroll_ < 0) scroll_ = 0;
        break;
    case kBriefDown:  // 0x51d1d2: +1, nicht über +0x20
        if (page_ == kPageBriefing && ++scroll_ > scroll_max_) scroll_ = scroll_max_;
        break;
    case kMissionMap:
        if (page_ == kPageBriefing) set_map_mode(0);
        break;
    case kXenograph:
        if (page_ == kPageBriefing) set_map_mode(1);
        break;
    case kStToggleIconDisplay:  // 0x520f11: +0x1814 im Kreis 0 bis 4, dann 0x14 (entries_apply_5215c0)
        icon_mode_ = (icon_mode_ + 1) % 5;
        apply_strike_team();
        break;
    default:
        break;
    }
}

void CampaignScreen::draw_briefing(Canvas& canvas) const {
    // draw_list_rects_51d550 (MissionBrief liegt bei (0, 0), Bildlagen sind Bildschirmlagen).
    const RectF o = frame_rect(page_frame_);
    const TextRenderer& text = ctx_.host.text();
    if (const assets::B2dBitmap* info = ctx_.bitmap(kFrameMissionBrief, 400)) {
        const mission::LevelEntry* e = ctx_.level_entry();
        // Level +0x08 steht nicht im Repo; die Locale-Zeile mit demselben Text, wo es eine gibt (mission/level_table.h).
        if (e && e->title_line >= 0)
            draw_text(canvas, ctx_.line(e->title_line), o.x0 + static_cast<float>(info->x),
                      o.y0 + static_cast<float>(info->y), FontId::TextBlocks, TextAlign::Left, kTextColour);
    }
    if (text_) {
        TextStyle style;
        style.font = FontId::TextBlocks;
        style.colour = kTextColour;
        if (const assets::B2dBitmap* b1 = ctx_.bitmap(kFrameMissionBrief, 1))
            text.draw_block(canvas, text_->objectives, bitmap_rect(b1).offset(o.x0, o.y0), style);
        if (const assets::B2dBitmap* b2 = ctx_.bitmap(kFrameMissionBrief, 2)) {
            const std::string_view rest =
                skip_lines(text, FontId::TextBlocks, text_->briefing, static_cast<float>(b2->w), scroll_);
            if (!rest.empty()) text.draw_block(canvas, rest, bitmap_rect(b2).offset(o.x0, o.y0), style);
        }
    }
    if (const assets::B2dBitmap* t = ctx_.bitmap(kFrameMissionBrief, 1000)) {
        // 0x51d3dc: y = Bild-y + h/2 - Breite/2, x = Bild-x, Schrift 2, gedreht um pi/2.
        const std::string_view title = ctx_.line(kLineBriefingTitle);
        const int half_w = text.width(FontId::BigItalic, title) / 2;
        const float y = static_cast<float>(t->h / 2) + static_cast<float>(t->y) - static_cast<float>(half_w);
        draw_text_rotated(text, canvas, title, FontId::BigItalic, o.x0 + static_cast<float>(t->x), o.y0 + y,
                          kTitleAngle, kTitleColour);
    }
}

void CampaignScreen::draw_map(Canvas& canvas) const {
    if (!map_frame_ || map_mode_ != 0) return;
    const RectF o = frame_rect(map_frame_);
    draw_centered(canvas, ctx_.line(kLineMapTitle), ctx_.bitmap(kFrameMissionMap, 1000), o.x0, o.y0, false,
                  kTitleColour, FontId::BigItalic);
    if (map_rect_.empty()) return;
    const FrameWidget* map = frame_widget(tacmap_);
    if (const FrameBox* b = map ? map->find_box(0) : nullptr; b && b->drawn())
        canvas.quad(b->texture, map_rect_, b->uv, 0xffffffff);
    // Puls (sin(2t) + 1) * 0.5 * 255 (0x55c308, 0x55c314), abgeschnitten auf ein Byte als Alpha.
    const float pulse = (std::sin(map_time_ + map_time_) + 1.0f) * 0.5f * 255.0f;
    const Argb colour = (static_cast<Argb>(static_cast<uint8_t>(static_cast<int>(pulse))) << 24) | 0xffffffu;
    const FrameWidget* icons = frame_widget(tacmap_icons_);
    for (const Marker& m : markers_) {
        const FrameBox* ib = icons ? icons->find_box(m.icon) : nullptr;
        if (!ib || !ib->drawn()) continue;
        const int iw = static_cast<int>(ib->rect.width()), ih = static_cast<int>(ib->rect.height());
        const float x = map_rect_.x0 + m.cx - static_cast<float>(iw / 2);
        const float y = map_rect_.y0 + m.cy - static_cast<float>(ih / 2);
        canvas.quad(ib->texture, RectF::xywh(x, y, ib->rect.width(), ib->rect.height()), ib->uv, colour);
    }
}

void CampaignScreen::draw_strike_team(Canvas& canvas) const {
    if (!strike_team_) return;
    const RectF o = frame_rect(strike_team_);
    // Rangsymbole der belegten Plätze (draw_slot_icons_521840, draw_slot_icon).
    if (const FrameWidget* ranks = frame_widget(rank_icons_)) {
        for (int i = 0; i < kStrikeSlots; ++i) {
            const StrikeSlot& s = slots_[static_cast<size_t>(i)];
            const Button* b = strike_team_.button(kStrikeSlot1 + i);
            const FrameBox* r = s.used ? ranks->find_box(s.rank) : nullptr;
            if (!b || !r || !r->drawn()) continue;
            const RectF sr = b->screen_rect();
            canvas.quad(r->texture, RectF::xywh(sr.x1 - r->rect.width() - 2.0f, sr.y0 + 2.0f, r->rect.width(),
                                                r->rect.height()),
                        r->uv, 0xffffffff);
        }
    }
    // 0x5213a0: Texte.
    const assets::B2dFrame* f = ctx_.interface_frame(kFrameStrikeTeam);
    if (!f) return;
    if (const assets::B2dBitmap* b = f->find_id(400))
        draw_text(canvas, ctx_.line(kLineAutoSelect), o.x0 + static_cast<float>(b->x + b->w),
                  o.y0 + static_cast<float>(b->y), FontId::TextBlocks, TextAlign::Right, kTextColour, true);
    draw_centered(canvas, ctx_.line(kLineStrikeTitle), f->find_id(1000), o.x0, o.y0, false, kTitleColour,
                  FontId::BigItalic);
    const int count = strike_count(), limit = strike_limit();
    const std::string counter = std::to_string(count) + "/" + std::to_string(limit);  // "%d/%d" 0x58b2e0
    draw_centered(canvas, counter, f->find_id(2), o.x0, o.y0, true, count <= limit ? kTextColour : 0xffff0000);
}

void CampaignScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    if (panel_ && panel_.root->visible()) {
        const RectF o = frame_rect(panel_);
        draw_centered(canvas, ctx_.line(kLineControlPanelTitle), ctx_.bitmap(kFrameControlPanel, 1), o.x0, o.y0, true,
                      0xffe3f5ff);
    }
    draw_strike_team(canvas);
    if (page_ == kPageBriefing && page_frame_) {
        draw_briefing(canvas);
        draw_map(canvas);
    } else if (page_ == kPageDebriefing && page_frame_ && text_) {
        // Abschnitt DeBriefing in Bild 1 mit Schrift 1 (vermutet, Kopf in campaign.h).
        if (const assets::B2dBitmap* box = ctx_.bitmap(kFrameMissionDebrief, 1)) {
            const RectF o = frame_rect(page_frame_);
            TextStyle style;
            style.font = FontId::TextBlocks;
            style.colour = kTextColour;
            ctx_.host.text().draw_block(canvas, text_->debriefing, bitmap_rect(box).offset(o.x0, o.y0), style);
        }
    }
    (void)b_;
}

// ================================================================ 0x36 Optionen

OptionsScreen::OptionsScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void OptionsScreen::on_open() { frame_ = add_frame(kFrameOptions, Anchor::TopLeft); }

void OptionsScreen::on_click(int id) {
    if (id == kOptionsOk || id == kOptionsCancel) leave(id);
}

}  // namespace restta::ui::frontend
