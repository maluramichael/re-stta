// Weg vom Hauptmenü zur Kampagne ohne den Kampagnenbildschirm selbst: neuer Zug 0x24, Laden und Speichern 0x25,
// Übersicht 0x27, Optionen 0x36. Belege in campaign.h.
#include "core/log.h"
#include "ui/button.h"
#include "ui/frame_widget.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"

#include <string>

namespace restta::ui::frontend {

using parts::bitmap_rect;
using parts::frame_widget;
using parts::load_text;

// 0x24 neuer Zug

NewPlatoonScreen::NewPlatoonScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

NewPlatoonScreen::~NewPlatoonScreen() {
    ctx().set_page_info(nullptr);
}

void NewPlatoonScreen::on_open() {
    // panel_draw_strings_526d40: FederalNetwork bei (0, 0), darüber NewPlatoon in der Mitte.
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, Buttons::Without);
    frame_ = add_frame(kFrameNewPlatoon, Anchor::Center);
    insignia_icons_ = add_frame_from({kCommonB2d, kInsigniaIcons}, Anchor::TopLeft, nullptr, Buttons::Without);
    if (insignia_icons_) insignia_icons_.root->set_visible(false);
    if (!frame_) return;
    // Lage aus den Bildern 3 und 4 des Rahmens (child_node_add_47a1d0 mit x, y, w, h des Bildes).
    platoon_ =
        &frame_.root->emplace<EditBox>(bitmap_rect(ctx().bitmap(kFrameNewPlatoon, 3)), kPlatoonBoxId, kPlatoonLimit);
    lieutenant_ = &frame_.root->emplace<EditBox>(bitmap_rect(ctx().bitmap(kFrameNewPlatoon, 4)), kLieutenantBoxId,
                                                 kLieutenantLimit);
    set_insignia(0);  // cycle_text_send_8a5_527010 am Ende von Art 1
    update_ok();
    ctx().set_page_info([this](debug::Output& out) {
        out.print("abzeichen: %d", insignia_);
        out.print("gesicht: %s", ctx().face_info(Portrait{.face = face_, .lit = false}).c_str());
    });
}

void NewPlatoonScreen::set_insignia(int value) {
    // cycle_text_send_8a5_527010: 0..8 im Kreis; das Zugnamenfeld bekommt Locale 0x1bc + Abzeichen.
    insignia_ = value > 8 ? 0 : value < 0 ? 8 : value;
    if (platoon_) {
        const std::string_view name = ctx().host().locale().line(kLinePlatoonNameBase, insignia_);
        platoon_->set_text(name.substr(0, static_cast<size_t>(kPlatoonLimit)));
    }
}

void NewPlatoonScreen::update_ok() {
    const bool ok = platoon_ && lieutenant_ && !platoon_->text().empty() && !lieutenant_->text().empty();
    set_enabled(frame_, kNpOk, ok);
}

void NewPlatoonScreen::tick(const input::InputFrame& in, double tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    update_ok();  // Art 8: beide Felder lesen, NP_OK nur mit zwei Namen
}

void NewPlatoonScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    if (frame_) {
        const RectF o = frame_rect(frame_);
        // Zeile 0x3ef mit dem Namen des Leutnants mittig über Bild 1 von FederalNetwork.
        if (lieutenant_)
            draw_centered(canvas, format_line(ctx().line(kLineNewPlatoonGreeting), lieutenant_->text()),
                          {ctx().bitmap(kFrameFederalNetwork, 1)});
        // Gesicht des Leutnants an Bild 2, Abzeichen an Bild 1 von NewPlatoon.
        if (const assets::B2dBitmap* b = ctx().bitmap(kFrameNewPlatoon, 2))
            draw_face(canvas, Portrait{.face = face_, .lit = false},
                      {o.x0 + static_cast<float>(b->x), o.y0 + static_cast<float>(b->y)});
        const FrameWidget* icons = frame_widget(insignia_icons_);
        const FrameBox* box = icons ? icons->find_box(insignia_ + 1) : nullptr;
        const assets::B2dBitmap* at = ctx().bitmap(kFrameNewPlatoon, 1);
        if (box && box->drawn() && at)
            canvas.quad(box->texture,
                        box->rect.offset(o.x0 + static_cast<float>(at->x), o.y0 + static_cast<float>(at->y)), box->uv,
                        0xffffffff);
        // Überschriften 0x42f bis 0x432 an den Bildern 100, 101, 200, 201 (Schrift 2, 0xffa1c3ff).
        const int ids[4] = {100, 101, 200, 201};
        for (int i = 0; i < 4; ++i)
            if (const assets::B2dBitmap* b = ctx().bitmap(kFrameNewPlatoon, ids[i]))
                draw_text(canvas, ctx().line(kLineNewPlatoonHeadings + i),
                          {o.x0 + static_cast<float>(b->x), o.y0 + static_cast<float>(b->y)},
                          {.font = FontId::BigItalic, .colour = 0xffa1c3ff});
    }
    TextStyle style;
    style.colour = 0xffcfe1ff;
    for (const EditBox* box : {platoon_, lieutenant_}) {
        if (!box || box->text().empty()) continue;
        const RectF r = box->screen_rect();
        ctx().host().text().draw(canvas, box->text(), r.x0, r.y0, style);
    }
}

void NewPlatoonScreen::on_click(int id) {
    switch (id) {
        case kNpPlatoonLeft:
            set_insignia(insignia_ - 1);
            break;
        case kNpPlatoonRight:
            set_insignia(insignia_ + 1);
            break;
        case kNpNameLeft:
            if (--face_ == 1) face_ = 0x13;
            break;
        case kNpNameRight:
            if (++face_ == 0x14) face_ = 2;
            break;
        case kNpOk:
            if (!platoon_ || !lieutenant_ || platoon_->text().empty() || lieutenant_->text().empty()) break;
            ctx().campaign().lieutenant = lieutenant_->text();
            ctx().campaign().platoon_name = platoon_->text();
            ctx().campaign().insignia = insignia_;
            ctx().campaign().profile = face_;
            leave(1);
            break;
        case kNpCancel:
            leave(0);
            break;
        default:
            break;
    }
}

// 0x25 Laden und Speichern

LoadSaveScreen::LoadSaveScreen(FrontEndContext& ctx, bool save) : FrontEndScreen(kKind, ctx), save_(save) {}

std::string LoadSaveScreen::slot_file_name(int slot) {
    const std::string_view path = game_data::platoon_path(slot);  // "platoons/sg<n>.plt" (0x58b66c)
    const size_t p = path.find_last_of('/');
    return std::string(p == std::string_view::npos ? path : path.substr(p + 1));
}

void LoadSaveScreen::on_open() {
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr,
              Buttons::Without);  // widget_draw_5263a0 zeichnet es zuerst
    frame_ = add_frame(kFrameLoadSave, Anchor::TopLeft);
    for (const int id : {kLoadOk, kLoadCancel, kSaveOk, kSaveCancel})
        if (Button* b = frame_.button(id)) b->set_visible(false);
    const int shown[2] = {save_ ? kSaveOk : kLoadOk, save_ ? kSaveCancel : kLoadCancel};
    for (const int id : shown)
        if (Button* b = frame_.button(id)) b->set_visible(true);
    if (frame_) {
        // child_node_add_47a1d0 an Bild 2 des Rahmens, Grenze 0x40; beim Laden versteckt (0x525f05).
        name_ = &frame_.root->emplace<EditBox>(bitmap_rect(ctx().bitmap(kFrameLoadSave, 2)), kNameBoxId, kNameLimit);
        name_->set_visible(save_);
    }
    read_list();
    disable(frame_, kLoadOk);
    disable(frame_, kSaveOk);
}

void LoadSaveScreen::read_list() {
    // platoon_files_list_5264f0: alle elf Plätze lesen, Texte und Tooltips setzen, ungültige beim Laden aus.
    selection_ = -1;
    for (int slot = 0; slot < game_data::kSaveSlotCount; ++slot) {
        const size_t i = static_cast<size_t>(slot);
        slots_[i].reset();
        auto p = game_data::load_platoon(ctx().host().files(), slot);
        Button* b = frame_.button(kLoadSlot0 + slot);
        if (p) {
            const auto& file = slots_[i].emplace(p.take());
            texts_[i] = file.save_name;
            // Locale 0x42e mit Leutnant, Zug und dem Titel des Levels (+0x08 steht nicht im Repo: Locale-Zeile des
            // Titels, wo es eine gibt).
            const mission::LevelEntry* e = mission::level_by_name(ctx().host().levels(), file.current_level);
            const std::string title =
                e && e->title_line >= 0 ? std::string(ctx().line(e->title_line)) : file.current_level;
            infos_[i] = format_line(
                format_line(format_line(ctx().line(kLineSaveListEntry), file.lieutenant), file.platoon_name), title);
            if (b) b->set_visible(true);
        } else if (!save_) {
            texts_[i].clear();
            infos_[i].clear();
            if (b) b->set_visible(false);  // obj_set_flag4_4056e0(Zeile, 0)
        } else {
            texts_[i] = std::string(ctx().line(kLineSaveEmpty));
            infos_[i] = std::string(ctx().line(kLineSaveEmptyInfo));
            if (b) b->set_visible(true);
        }
    }
}

void LoadSaveScreen::tick(const input::InputFrame& in, double tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    // Art 8 (0x525f5e): beide OK aus, mit Auswahl und nicht leerem Eingabefeld an.
    const bool ok = selection_ >= 0 && name_ && !name_->text().empty();
    set_enabled(frame_, kLoadOk, ok && !save_);
    set_enabled(frame_, kSaveOk, ok && save_);
}

void LoadSaveScreen::on_widget(const WidgetEvent& e) {
    const int id = e.widget ? e.widget->id : -1;
    if (e.type == UiEvent::Pointer && id >= kLoadSlot0 && id <= kLoadSlot10) {
        ctx().host().set_tooltip(infos_[static_cast<size_t>(id - kLoadSlot0)]);  // 0x5262b3
        return;
    }
    if (e.type == UiEvent::Pointer && e.widget == name_) return;  // das Eingabefeld hat keinen Tooltip
    FrontEndScreen::on_widget(e);
}

void LoadSaveScreen::on_click(int id) {
    if (id >= kLoadSlot0 && id <= kLoadSlot10) {
        selection_ = id - kLoadSlot0;  // 0x52617e
        if (name_) {
            name_->set_text(texts_[static_cast<size_t>(selection_)]);
            if (save_) ui().set_focus(name_);  // 0x404360
        }
        return;
    }
    switch (id) {
        case kLoadOk: {  // 0x5261cd
            if (selection_ < 0 || !slots_[static_cast<size_t>(selection_)]) break;
            const game_data::PlatoonFile p = *slots_[static_cast<size_t>(selection_)];
            // 0x5bb1a8 ist nach dem Hauptmenü inplay.plt (0x5bb1a4 = 0): fn_4afa00 schreibt ihn als laufenden Zug.
            ctx().campaign() = CampaignState{};
            ctx().campaign().platoon = p;
            ctx().campaign().level = p.current_level;
            ctx().write_platoon(p);
            leave(id);
            break;
        }
        case kSaveOk: {  // 0x526247
            if (selection_ < 0 || !name_ || name_->text().empty() || !ctx().campaign().platoon) break;
            game_data::PlatoonFile p = *ctx().campaign().platoon;
            p.save_name = name_->text();  // +0x10 aus dem Eingabefeld (0x8a4, 0x40 Byte)
            if (p.save_name.size() > static_cast<size_t>(kNameLimit - 1)) p.save_name.resize(kNameLimit - 1);
            // Nur die Kopie trägt den Namen: Das Original gibt sie nach dem Schreiben frei (0x525b70, Fall 0xa6).
            ctx().write_platoon_as(slot_file_name(selection_), p);
            leave(id);
            break;
        }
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
    // widget_draw_5263a0: Überschrift 0x3eb (Laden) bzw. 0x3ec (Speichern) mittig über Bild 1 von FederalNetwork,
    // die Platznummern 0 bis 10 mittig über den Bildern 10 bis 20 des Rahmens.
    constexpr LineStyle kShadowed{.shadow = Shadow::On};
    draw_centered(canvas, ctx().line(save_ ? kLineSaveTitle : kLineLoadTitle), {ctx().bitmap(kFrameFederalNetwork, 1)},
                  kShadowed);
    for (int slot = 0; slot < game_data::kSaveSlotCount; ++slot)
        draw_centered(canvas, std::to_string(slot), {ctx().bitmap(kFrameLoadSave, 10 + slot)}, kShadowed);
    // Texte der Zeilen (input_dispatch_843_4069c0: Text, Schrift 1, Farbe) links in ihrer Zeile; die Auswahl in
    // 0xffcf7d9b mit dem Text des Eingabefelds (0x52605e). Lage links oben vermutet.
    for (int slot = 0; slot < game_data::kSaveSlotCount; ++slot) {
        const Button* b = frame_.button(kLoadSlot0 + slot);
        if (!b || !b->visible()) continue;
        const size_t i = static_cast<size_t>(slot);
        const bool sel = slot == selection_;
        const std::string& text = sel && name_ ? name_->text() : texts_[i];
        const Argb colour = sel || !slots_[i] ? kEmptyColour : kTextColour;
        const RectF r = b->screen_rect();
        draw_text(canvas, text, {r.x0, r.y0}, {.colour = colour});
    }
    // Eingabefeld beim Speichern (Farbe 0x8aa beim Anlegen).
    if (save_ && name_ && !name_->text().empty()) {
        const RectF r = name_->screen_rect();
        draw_text(canvas, name_->text(), {r.x0, r.y0}, {.colour = kTextColour});
    }
}

// 0x27 Übersicht

OverviewScreen::OverviewScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void OverviewScreen::on_open() {
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, Buttons::Without);
    add_frame(kFrameCampaignGame, Anchor::TopLeft, nullptr, Buttons::Without);
    const mission::LevelEntry* level = ctx().level_entry();
    if (level) {
        planet_ = add_frame_from({kPlanetsB2d, level->world}, Anchor::TopLeft, nullptr, Buttons::Without);
        if (const assets::B2dDocument* doc = ctx().planets_doc())
            if (const assets::B2dFrame* f = doc->find_frame(level->world)) story_box_ = f->find_id(1);
    } else {
        // ABWEICHUNG: Das Original liest ohne Eintrag hinter einem Nullzeiger (table_596478_entry_by_name_4f03e0).
        log::error("Front End: Level %s fehlt in der Leveltabelle", ctx().campaign().level.c_str());
    }
    panel_ = add_frame(kFrameTerranSpacePanel, Anchor::BottomRight);
    if (ctx().campaign().training) disable(panel_, kOverviewSave);
    text_ = load_text(ctx());
    if (level && level->campaign >= 0 && level->campaign <= 2) ctx().play_music(kMusicCampaignFirst + level->campaign);
    ctx().campaign_info().page = "Übersicht";
    ctx().campaign_info().next_click = "c5";
}

void OverviewScreen::on_click(int id) {
    if (id >= kOverviewSave && id <= kOverviewBack) leave(id);
}

void OverviewScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    if (text_) {
        draw_centered(canvas, text_->time, {ctx().bitmap(kFrameFederalNetwork, 1)});
        if (story_box_) {
            // text_draw_until_width_538c40 mit global_5b1910_get (Schrift 1 "text blocks", fn_5298f0). Mit Schrift 0
            // erschienen Kommas als Apostroph: deren Box ',' (Fonts_eng [F0] B4) zeigt den Punkt oben, die Box von
            // Schrift 1 ([F1] B83) unten (Test in tests/ui/test_text.cpp).
            TextStyle style;
            style.font = FontId::TextBlocks;
            style.colour = 0xffcfe1ff;
            const RectF p = frame_rect(planet_);
            ctx().host().text().draw_block(canvas, text_->story, bitmap_rect(story_box_).offset(p.x0, p.y0), style);
        }
    }
    const int index = ctx().level_index();
    if (index >= 0) {
        const RectF o = frame_rect(panel_);
        draw_centered(canvas, ctx().host().locale().line(kLineLevelTitleBase, index),
                      {ctx().bitmap(kFrameTerranSpacePanel, 1), {o.x0, o.y0}});
    }
}

}  // namespace restta::ui::frontend
