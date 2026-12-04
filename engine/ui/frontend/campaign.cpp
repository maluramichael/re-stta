// Weg vom Hauptmenü zur Missionsauswahl: 0x24, 0x25, 0x27, 0x28 (mit den Seiten 0x29 bis 0x2e), 0x36. Belege in
// campaign.h.
#include "ui/frontend/campaign.h"

#include "core/files.h"
#include "core/log.h"
#include "ui/button.h"
#include "ui/frame_widget.h"

#include <algorithm>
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

const char* outcome_name(mission::MissionOutcome o) {
    switch (o) {
    case mission::MissionOutcome::Running: return "läuft";
    case mission::MissionOutcome::Won: return "Sieg";
    case mission::MissionOutcome::Lost: return "Niederlage";
    case mission::MissionOutcome::Aborted: return "Abbruch";
    case mission::MissionOutcome::Restart: return "Neustart";
    case mission::MissionOutcome::LieutenantDead: return "Leutnant tot";
    }
    return "?";
}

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

std::string LoadSaveScreen::slot_file_name(int slot) {
    const std::string_view path = game_data::platoon_path(slot);  // "platoons/sg<n>.plt" (0x58b66c)
    const size_t p = path.find_last_of('/');
    return std::string(p == std::string_view::npos ? path : path.substr(p + 1));
}

void LoadSaveScreen::on_open() {
    frame_ = add_frame(kFrameLoadSave, Anchor::TopLeft);
    for (int id : {kLoadOk, kLoadCancel, kSaveOk, kSaveCancel})
        if (Button* b = frame_.button(id)) b->set_visible(false);
    const int shown[2] = {save_ ? kSaveOk : kLoadOk, save_ ? kSaveCancel : kLoadCancel};
    for (int id : shown)
        if (Button* b = frame_.button(id)) b->set_visible(true);
    if (frame_) {
        // child_node_add_47a1d0 an Bild 2 des Rahmens, Grenze 0x40; beim Laden versteckt (0x525f05).
        name_ = &frame_.root->emplace<EditBox>(bitmap_rect(ctx_.bitmap(kFrameLoadSave, 2)), kNameBoxId, kNameLimit);
        name_->set_visible(save_);
    }
    read_list();
    set_enabled(frame_, kLoadOk, false);
    set_enabled(frame_, kSaveOk, false);
}

void LoadSaveScreen::read_list() {
    // platoon_files_list_5264f0: alle elf Plätze lesen, Texte und Tooltips setzen, ungültige beim Laden aus.
    selection_ = -1;
    for (int slot = 0; slot < game_data::kSaveSlotCount; ++slot) {
        const size_t i = static_cast<size_t>(slot);
        slots_[i].reset();
        auto p = game_data::load_platoon(ctx_.host.files(), slot);
        Button* b = frame_.button(kLoadSlot0 + slot);
        if (p) {
            slots_[i] = p.take();
            texts_[i] = slots_[i]->save_name;
            // Locale 0x42e mit Leutnant, Zug und dem Titel des Levels (+0x08 steht nicht im Repo: Locale-Zeile des
            // Titels, wo es eine gibt).
            const mission::LevelEntry* e = mission::level_by_name(ctx_.host.levels(), slots_[i]->current_level);
            const std::string title =
                e && e->title_line >= 0 ? std::string(ctx_.line(e->title_line)) : slots_[i]->current_level;
            infos_[i] = format_line(format_line(format_line(ctx_.line(kLineSaveListEntry), slots_[i]->lieutenant),
                                                slots_[i]->platoon_name),
                                    title);
            if (b) b->set_visible(true);
        } else if (!save_) {
            texts_[i].clear();
            infos_[i].clear();
            if (b) b->set_visible(false);  // obj_set_flag4_4056e0(Zeile, 0)
        } else {
            texts_[i] = std::string(ctx_.line(kLineSaveEmpty));
            infos_[i] = std::string(ctx_.line(kLineSaveEmptyInfo));
            if (b) b->set_visible(true);
        }
    }
}

void LoadSaveScreen::tick(const input::InputFrame& in, float tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    // Art 8 (0x525f5e): beide OK aus, mit Auswahl und nicht leerem Eingabefeld an.
    const bool ok = selection_ >= 0 && name_ && !name_->text().empty();
    set_enabled(frame_, kLoadOk, ok && !save_);
    set_enabled(frame_, kSaveOk, ok && save_);
}

void LoadSaveScreen::on_widget(const WidgetEvent& e) {
    const int id = e.widget ? e.widget->id : -1;
    if (e.type == UiEvent::Pointer && id >= kLoadSlot0 && id <= kLoadSlot10) {
        ctx_.host.set_tooltip(infos_[static_cast<size_t>(id - kLoadSlot0)]);  // 0x5262b3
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
        ctx_.campaign = CampaignState{};
        ctx_.campaign.platoon = p;
        ctx_.campaign.level = p.current_level;
        ctx_.write_platoon(p);
        leave(id);
        break;
    }
    case kSaveOk: {  // 0x526247
        if (selection_ < 0 || !name_ || name_->text().empty() || !ctx_.campaign.platoon) break;
        game_data::PlatoonFile p = *ctx_.campaign.platoon;
        p.save_name = name_->text();  // +0x10 aus dem Eingabefeld (0x8a4, 0x40 Byte)
        if (p.save_name.size() > static_cast<size_t>(kNameLimit - 1)) p.save_name.resize(kNameLimit - 1);
        if (ctx_.write_platoon_as(slot_file_name(selection_), p)) ctx_.campaign.platoon->save_name = p.save_name;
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
        draw_text(canvas, text, r.x0, r.y0, FontId::TextBlocks, TextAlign::Left, colour);
    }
    // Eingabefeld beim Speichern (Farbe 0x8aa beim Anlegen).
    if (save_ && name_ && !name_->text().empty()) {
        const RectF r = name_->screen_rect();
        draw_text(canvas, name_->text(), r.x0, r.y0, FontId::TextBlocks, TextAlign::Left, kTextColour);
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
    ctx_.campaign_info.page = "Übersicht";
    ctx_.campaign_info.next_click = "c5";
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

// Je Diagnose eine Zeile auf Stufe debug, dazu eine Zusammenfassung.
void log_campaign_diag(const Diagnostics& diag) {
    if (diag.empty()) return;
    log::info("Front End: Nachbesprechung: %zu Hinweise (erster: %s %s)", diag.size(), diag.front().code.c_str(),
              diag.front().text.c_str());
    for (const Diagnostic& d : diag) log::debug("Front End: Nachbesprechung: %s %s", d.code.c_str(), d.text.c_str());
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

CampaignScreen::~CampaignScreen() {
    ctx_.page_info = nullptr;
    ctx_.campaign_info.page.clear();
    ctx_.campaign_info.next_click.clear();
}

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
    if (page_ == kPageBriefing) {
        out.print("grenze: %d", strike_limit());
        if (text_) {
            out.print("texte: ziele %zu, besprechung %zu, nachbesprechung %zu Zeichen", text_->objectives.size(),
                      text_->briefing.size(), text_->debriefing.size());
        } else {
            out.line("texte: keine");
        }
    }
    const game::CampaignTables* tables = nullptr;
    std::optional<game::CampaignTables> tables_storage;
    auto type_name = [&](int t) -> std::string {
        if (t < 0) return "-";
        if (!tables) {
            tables_storage.emplace(ctx_.campaign_tables());
            tables = &*tables_storage;
        }
        const std::string_view n = tables->types.name_of(t);
        return n.empty() ? std::to_string(t) : std::string(n);
    };
    if (page_ != kPageDebriefing) {
        // Seit Welle 8: Start nach entry_limits_ok_529300.
        const Button* launch = panel_.button(kLaunchTeam);
        out.print("start: %s", launch && launch->enabled ? "frei" : "gesperrt");
        std::string missing, over;
        for (int t : launch_.missing) missing += (missing.empty() ? "" : ", ") + type_name(t);
        for (int t : launch_.too_many) over += (over.empty() ? "" : ", ") + type_name(t);
        out.print("pflicht: %s", interface_ ? (missing.empty() ? "erfüllt" : ("fehlt " + missing).c_str()) : "-");
        if (!over.empty()) out.print("technik_zu_viel: %s", over.c_str());
        out.print("plaetze_start: %d/%d, Führer %d/%d", launch_.strike, launch_.max_units, launch_.leaders,
                  launch_.max_leaders);
        out.print("gewaehlt: %d", selected_slot_);
        out.print("knoepfe: LaunchTeam, MissionBriefing, UnitEquip, ExitCampaign, s1..s21");
    }
    if (page_ == kPageEquip) {
        if (ctx_.campaign.platoon && selected_slot_ >= 0 && ctx_.campaign.platoon->units[static_cast<size_t>(selected_slot_)]) {
            const game_data::SavedUnit& u = *ctx_.campaign.platoon->units[static_cast<size_t>(selected_slot_)];
            out.print("ausruestung: Platz %d %s, Waffen %s / %s, Technik %s / %s", selected_slot_, u.name.c_str(),
                      u.type_names[3].c_str(), u.type_names[4].c_str(), u.type_names[5].c_str(), u.type_names[6].c_str());
        } else {
            out.line("ausruestung: kein Soldat");
        }
        out.print("waffenliste: %s, %s, %s (ab %d)", type_name(weapon_shown_[0]).c_str(),
                  type_name(weapon_shown_[1]).c_str(), type_name(weapon_shown_[2]).c_str(), weapon_scroll_);
        out.print("technikliste: %s, %s, %s (ab %d)", type_name(tech_shown_[0]).c_str(),
                  type_name(tech_shown_[1]).c_str(), type_name(tech_shown_[2]).c_str(), tech_scroll_);
        out.print("gewaehlter_gegenstand: %s", type_name(picked_).c_str());
        out.line("knoepfe_ausruestung: eqw1..eqw3, eqt1..eqt3 (wählen), eqi1..eqi4 (ablegen), UEWeaponUp, "
                 "UEWeaponDown, UETechUp, UETechDown, SetDefaultWeapons, SetDefaultTech");
    }
    if (page_ != kPageDebriefing) return;
    out.print("zustand: %d", debrief_state());
    out.print("rollen_nachbesprechung: %d/%d", debrief_scroll_, debrief_scroll_max_);
    if (!debrief_) {
        out.line("nachbesprechung: ohne Ergebnis");
        out.line("knoepfe: ExitDebrief");
        return;
    }
    const game::Debriefing& d = *debrief_;
    out.print("nachbesprechung: Level %s, Punkte %d (%s), UP %d, Tötungen %d, gefallen %d, Rekruten %d",
              ctx_.campaign.level.c_str(), d.score, d.points_awarded ? "vergeben" : "Wiederholung", d.after.upgrade_points,
              d.kills_total, d.fallen, d.recruits);
    out.print("zaehlung: Zustand %d, Schritt %d, Faktor %.2f, Medaille %d, UP angezeigt %d", tally_.state(),
              tally_.step(), tally_.factor(), tally_.medal(), static_cast<int>(tally_.points_shown()));
    out.print("aufruestungen: %s", tally_.upgrades() ? "erlaubt" : "aus (c1m2, c3m7 oder Neustarts)");
    out.print("soldat: %d", result_slot() < 0 ? -1 : kStrikeFirstSlot + result_slot());
    for (int i = 0; i < kStrikeSlots; ++i) {
        const int slot = kStrikeFirstSlot + i;
        const auto& before = d.before.units[static_cast<size_t>(slot)];
        if (!before) continue;
        const auto& after = d.after.units[static_cast<size_t>(slot)];
        const game::SlotStats& st = d.stats[static_cast<size_t>(i)];
        if (after) {
            const bool promoted = before->ints_a[0] != after->ints_a[0];
            std::string medals;
            for (int k = 0; k < game::kTallyMedals; ++k)
                if (after->ints_b[static_cast<size_t>(k)] != before->ints_b[static_cast<size_t>(k)])
                    medals += (medals.empty() ? "" : " ") + std::to_string(k);
            out.print("soldat %d: %s, lebt, Rang %d%s, Tötungen %d (+%d), Erfahrung %d (+%d), Einsätze %d, neue "
                      "Medaillen %s",
                      slot, after->name.c_str(), after->ints_a[0], promoted ? " (befördert)" : "", after->ints_a[1],
                      st.kills, after->ints_a[2], st.experience, after->ints_a[3], medals.empty() ? "-" : medals.c_str());
        } else {
            out.print("soldat %d: %s, gefallen", slot, before->name.c_str());
        }
    }
    out.print("knoepfe: %s", tally_.state() == game::DebriefTally::kUpgrades
                                 ? (tally_.upgrades() ? "ExitDebrief, UG0..UG13" : "ExitDebrief")
                                 : "key Space oder Escape (überspringen)");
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
    medal_icons_ = hidden_frame(kCommonB2d, kMedalIcons, nullptr);
    load_interface();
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
    results_frame_ = {};
    upgrades_frame_ = {};
    overlays_ = {};
    equip_front_ = {};
    equip_weapons_ = {};
    equip_tech_ = {};
    equip_weapon_inv_ = {};
    equip_tech_inv_ = {};
    picked_ = -1;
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
        if (strike_team_) strike_team_.root->set_visible(true);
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
    case kPageDebriefing: {  // 0x2a (entry_2a_message_51e550)
        page_frame_ = add_frame(kFrameMissionDebrief, Anchor::TopLeft, page_root_);
        results_frame_ = add_frame(kFrameMissionResults, Anchor::TopRight, page_root_, false);
        upgrades_frame_ = add_frame(kFrameUpgrades, Anchor::TopRight, page_root_);  // mit UG0 bis UG13
        if (upgrades_frame_) upgrades_frame_.root->set_visible(false);
        upgrades_shown_ = false;
        {
            const auto list = frame_list();
            overlays_ = hidden_frame(kInterfaceB2d, list[static_cast<size_t>(kFrameDbOverlays)].name, page_root_);
        }
        if (strike_team_) strike_team_.root->set_visible(false);  // obj_set_flag4_list_4056a0(+0x44, 0)
        if (panel_) panel_.root->set_visible(false);
        if (debrief_panel_) debrief_panel_.root->set_visible(true);
        // Rollgrenze +0x1c aus dem Nachbesprechungstext und Bild 2 (wie fn_51cc70 mit Schrift 0).
        const assets::B2dBitmap* box2 = ctx_.bitmap(kFrameMissionDebrief, 2);
        debrief_scroll_ = 0;
        debrief_scroll_max_ = text_ && box2 ? briefing_scroll_max(ctx_.host.text(), text_->debriefing,
                                                                  static_cast<float>(box2->w),
                                                                  static_cast<float>(box2->h))
                                            : 0;
        ctx_.host.play_music(kMusicMainMenu);  // sound_stream_play_4f5260(6) bei 0x51e7c5
        start_debriefing();
        break;
    }
    case kPagePlatoon:  // 0x2c und 0x2d
        page_frame_ = add_frame(kFramePlatoonSetup, Anchor::TopRight, page_root_);
        break;
    case kPageEquip:  // 0x2c und 0x2e
        page_frame_ = add_frame(kFrameUnitEquip, Anchor::TopRight, page_root_);
        open_equipment();
        break;
    default:
        break;
    }
    // 0x14: LaunchTeam nach entry_limits_ok_529300, auf Seite 2 unverändert.
    if (page != kPageDebriefing) update_launch();
}

void CampaignScreen::tick(const input::InputFrame& in, float tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    map_time_ += tick_seconds;  // Art 8 von 0x29: +0x10 += frame_seconds_get
    if (page_ == kPageDebriefing && debrief_) tick_debriefing(in, tick_seconds);
    // Befehl campaign: Seite und Knopf zum Weitergehen.
    static constexpr const char* kPages[] = {"Kampagne", "Besprechung", "Nachbesprechung", "Platoon Setup",
                                             "Ausrüstung"};
    CampaignInfo& info = ctx_.campaign_info;
    info.page = page_ >= 0 && page_ <= kPageEquip ? kPages[page_] : "Kampagne";
    if (page_ == kPageDebriefing) {
        info.next_click = debrief_state() == game::DebriefTally::kUpgrades ? "ExitDebrief" : "key Space";
    } else {
        const Button* launch = panel_.button(kLaunchTeam);
        info.next_click = !launch || launch->enabled ? "LaunchTeam" : "UnitEquip";
    }
}

void CampaignScreen::on_click(int id) {
    if (id >= kStrikeSlot1 && id <= kStrikeSlot21) {  // 0x2b: Platz wählen (Nachricht 0x17)
        select_slot(kStrikeFirstSlot + (id - kStrikeSlot1));
        if (page_ == kPageEquip) refresh_equipment();
        return;
    }
    if (id >= kUpgrade0 && id <= kUpgrade13) {  // 0x51eb9a
        if (page_ == kPageDebriefing && debrief_ && tally_.state() == game::DebriefTally::kUpgrades) {
            const game::CampaignTables t = ctx_.campaign_tables();
            if (game::toggle_upgrade(debrief_->after, id - kUpgrade0, t.types)) {
                tally_.set_points_target(debrief_->after.upgrade_points);
                log::info("Front End: Nachbesprechung: Aufrüstung %d, UP %d", id - kUpgrade0,
                          debrief_->after.upgrade_points);
            }
            update_upgrade_buttons();
        }
        return;
    }
    if (page_ == kPageEquip && id >= kWeaponUp && id <= kEquipSlot1 + 3) {
        equip_click(id);
        return;
    }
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
        leave(id);
        break;
    case kExitDebrief:
        // Art 2 der Nachbesprechung: replace_field18_by_field304_51fce0 (Zug fortschreiben und schreiben).
        if (page_ == kPageDebriefing) finish_debriefing();
        leave(id);
        break;
    case kDebriefUp:
        if (page_ == kPageDebriefing && --debrief_scroll_ < 0) debrief_scroll_ = 0;
        break;
    case kDebriefDown:
        if (page_ == kPageDebriefing && ++debrief_scroll_ > debrief_scroll_max_) debrief_scroll_ = debrief_scroll_max_;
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
    } else if (page_ == kPageDebriefing && page_frame_) {
        draw_debriefing(canvas);
        draw_results(canvas);
    } else if (page_ == kPageEquip && page_frame_) {
        draw_equipment(canvas);
    }
    (void)b_;
}

// ---------------------------------------------------------------- Nachbesprechung

game::CampaignResult CampaignScreen::campaign_result(const mission::MissionResult& r) {
    game::CampaignResult c;
    c.level = r.level;
    c.won = r.outcome == mission::MissionOutcome::Won;
    for (const mission::SoldierResult& s : r.soldiers) {
        // Befund: game/units/unit.h nennt platoon_slot 0..20, mission/units.cpp setzt den Zugplatz 36..56 (Kopf von
        // mission/units.h); beides wird angenommen.
        const int i = s.platoon_slot >= kStrikeFirstSlot ? s.platoon_slot - kStrikeFirstSlot : s.platoon_slot;
        if (i < 0 || i >= kStrikeSlots) continue;
        c.dead[static_cast<size_t>(i)] = !s.alive;
        c.stats[static_cast<size_t>(i)].kills = s.kills;  // +0x10; Wanzenlöcher, Gefangene, Erfahrung fehlen
    }
    return c;
}

void CampaignScreen::start_debriefing() {
    if (debrief_tried_) return;  // je Seite einmal, auch wenn sie neu gebaut wird
    debrief_tried_ = true;
    const mission::MissionResult* r = ctx_.host.last_mission_result();
    CampaignInfo& info = ctx_.campaign_info;
    if (!r) {
        log::info("Front End: Nachbesprechung ohne Ergebnis des Einsatzes");
        return;
    }
    info.last_level = r->level;
    info.outcome = outcome_name(r->outcome);
    if (r->outcome != mission::MissionOutcome::Won || r->training) {
        log::warn("Front End: Nachbesprechung: Ergebnis %s (%s), Zug bleibt", info.outcome.c_str(),
                  r->training ? "Training" : "Kampagne");
        return;
    }
    if (!ctx_.campaign.platoon) {
        log::error("Front End: Nachbesprechung ohne Zug");
        return;
    }
    // Der Level der Regeln ist der des Zugs (+0xd8, Nachbesprechung +0x14 = Leveltabelle zum Zug).
    // ABWEICHUNG: Das Original kennt nur das Ergebnis des gerade beendeten Einsatzes. Hier lebt es in der Engine weiter;
    // passt es nicht zum Zug (schon fortgeschrieben, anderer Zug geladen), wird nichts fortgeschrieben.
    if (!files::iequals(r->level, ctx_.campaign.level)) {
        log::warn("Front End: Nachbesprechung: Ergebnis von %s, Zug in %s, Zug bleibt", r->level.c_str(),
                  ctx_.campaign.level.c_str());
        return;
    }
    game::CampaignResult cr = campaign_result(*r);
    const mission::LevelEntry* e = ctx_.level_entry();
    cr.level = e ? std::string(e->name) : ctx_.campaign.level;
    Diagnostics diag;
    debrief_ = game::begin_debriefing(*ctx_.campaign.platoon, cr, ctx_.campaign_tables(), ctx_.rng, &diag);
    log_campaign_diag(diag);
    info.score = debrief_->score;
    info.points_awarded = debrief_->points_awarded;
    info.recruits = debrief_->recruits;
    info.fallen = debrief_->fallen;
    log::info("Front End: Nachbesprechung %s: Punkte %d, UP %d, gefallen %d, Rekruten %d", cr.level.c_str(),
              debrief_->score, debrief_->after.upgrade_points, debrief_->fallen, debrief_->recruits);
    // ExitDebrief erst im Zustand 2 (0x51fd40); vorher die Soldaten nacheinander (game::DebriefTally). Neustarts
    // (0x5cee08) zählt die Engine nicht: 0.
    set_enabled(debrief_panel_, kExitDebrief, false);
    if (Button* b = debrief_panel_.button(kExitDebrief)) b->set_visible(false);
    tally_.start(*debrief_, cr.level, cr.retries);
    log::info("Front End: Nachbesprechung: Zählung beginnt, Aufrüstungen %s", tally_.upgrades() ? "erlaubt" : "aus");
}

void CampaignScreen::tick_debriefing(const input::InputFrame& in, float tick_seconds) {
    std::vector<int> effects;
    // 0x51ea3b: Escape (1) oder Leertaste (0x39) außer im Zustand 2 überspringt die Zählung.
    if (tally_.state() != game::DebriefTally::kUpgrades &&
        (in.pressed(input::Key::Escape) || in.pressed(input::Key::Space))) {
        tally_.skip(&effects);
        log::info("Front End: Nachbesprechung: Zählung übersprungen");
    }
    tally_.tick(tick_seconds, &effects);
    for (int e : effects) ctx_.host.play_effect(e);
    if (tally_.state() == game::DebriefTally::kUpgrades && !upgrades_shown_) show_upgrades();
}

void CampaignScreen::show_upgrades() {
    // obj_mode_init_51fd40: ExitDebrief (0x11) zeigen, die Knöpfe der Upgrades (+0x24) aus, wenn +0x300 == 0;
    // 0x51ecc0 zeichnet im Zustand 2 Upgrades statt MissionResults.
    upgrades_shown_ = true;
    if (results_frame_) results_frame_.root->set_visible(false);
    if (upgrades_frame_) upgrades_frame_.root->set_visible(true);
    if (Button* b = debrief_panel_.button(kExitDebrief)) b->set_visible(true);
    set_enabled(debrief_panel_, kExitDebrief, true);
    update_upgrade_buttons();
    log::info("Front End: Nachbesprechung: Zählung fertig, ExitDebrief frei");
}

void CampaignScreen::update_upgrade_buttons() {
    // rows_14_draw_51fdd0: je Zeile den Knopf erst aus, bei "gekauft" und "bezahlbar" an.
    if (!debrief_) return;
    const game::CampaignTables t = ctx_.campaign_tables();
    for (int row = 0; row < game::units::kUpgradeCount; ++row) {
        const game::UpgradeRow r = game::upgrade_row(debrief_->before, debrief_->after, row, tally_.upgrades(), t.types);
        if (Button* b = upgrades_frame_.button(kUpgrade0 + row))
            b->set_visible(r == game::UpgradeRow::Bought || r == game::UpgradeRow::Affordable);
    }
}

void CampaignScreen::finish_debriefing() {
    if (!debrief_ || debrief_finished_) return;
    debrief_finished_ = true;
    const std::string next = ctx_.next_level_name();
    Diagnostics diag;
    game_data::PlatoonFile p = game::finish_debriefing(debrief_->after, next, ctx_.campaign_tables(), &diag);
    log_campaign_diag(diag);
    if (next.empty()) log::warn("Front End: kein Level nach %s, Zug bleibt dort", ctx_.campaign.level.c_str());
    // fn_4afa00 nach 0x5bb1a8 (im Modus 1 inplay.plt), dann ist die Kopie der Zug des Front Ends.
    ctx_.campaign.training = false;
    ctx_.campaign.level = p.current_level;
    ctx_.campaign.platoon = std::move(p);
    ctx_.write_platoon(*ctx_.campaign.platoon);
    ctx_.campaign_info.debriefed = true;
    ctx_.campaign_info.next_level = ctx_.campaign.level;
}

void CampaignScreen::draw_debriefing(Canvas& canvas) const {
    // 0x51ef50: MissionDebrief bei (0, 0), Bildlagen sind Bildschirmlagen.
    const RectF o = frame_rect(page_frame_);
    const TextRenderer& text = ctx_.host.text();
    if (const assets::B2dBitmap* info = ctx_.bitmap(kFrameMissionDebrief, 400)) {
        const mission::LevelEntry* e = ctx_.level_entry();
        if (e && e->title_line >= 0)
            draw_text(canvas, ctx_.line(e->title_line), o.x0 + static_cast<float>(info->x),
                      o.y0 + static_cast<float>(info->y), FontId::TextBlocks, TextAlign::Left, kTextColour);
    }
    if (text_) {
        TextStyle style;
        style.font = FontId::TextBlocks;
        style.colour = kObjectivesColour;
        if (const assets::B2dBitmap* b1 = ctx_.bitmap(kFrameMissionDebrief, 1))
            text.draw_block(canvas, text_->objectives, bitmap_rect(b1).offset(o.x0, o.y0), style);
        style.colour = kTextColour;
        if (const assets::B2dBitmap* b2 = ctx_.bitmap(kFrameMissionDebrief, 2)) {
            const std::string_view rest =
                skip_lines(text, FontId::TextBlocks, text_->debriefing, static_cast<float>(b2->w), debrief_scroll_);
            if (!rest.empty()) text.draw_block(canvas, rest, bitmap_rect(b2).offset(o.x0, o.y0), style);
        }
    }
    if (const assets::B2dBitmap* t = ctx_.bitmap(kFrameMissionDebrief, 1000)) {
        const std::string_view title = ctx_.line(kLineDebriefTitle);
        const int half_w = text.width(FontId::BigItalic, title) / 2;
        const float y = static_cast<float>(t->h / 2) + static_cast<float>(t->y) - static_cast<float>(half_w);
        draw_text_rotated(text, canvas, title, FontId::BigItalic, o.x0 + static_cast<float>(t->x), o.y0 + y,
                          kTitleAngle, kTitleColour);
    }
}

void CampaignScreen::draw_results(Canvas& canvas) const {
    if (debrief_state() == game::DebriefTally::kUpgrades) {
        draw_upgrades(canvas);
        return;
    }
    if (!results_frame_) return;
    const RectF o = frame_rect(results_frame_);
    draw_centered(canvas, ctx_.line(kLineResultsTitle), ctx_.bitmap(kFrameMissionResults, 1000), o.x0, o.y0, false,
                  kTitleColour, FontId::BigItalic);
    const int shown = result_slot();
    if (!debrief_ || shown < 0) return;
    // unit_stats_screen_draw_51f080: a = Soldat im alten Zug, b = im neuen; Gefallene zeigen a mit Faktor 0.
    const size_t slot = static_cast<size_t>(kStrikeFirstSlot + shown);
    const auto& after = debrief_->after.units[slot];
    const auto& before = debrief_->before.units[slot];
    const bool fallen = tally_.fallen(shown);
    const game_data::SavedUnit* b = !fallen && after ? &*after : before ? &*before : nullptr;
    if (!b) return;
    const game::SlotStats& st = debrief_->stats[static_cast<size_t>(shown)];
    auto at = [&](int id) -> const assets::B2dBitmap* { return ctx_.bitmap(kFrameMissionResults, id); };
    auto label = [&](int id, std::string_view s, Argb colour) {
        if (const assets::B2dBitmap* bm = at(id))
            draw_text(canvas, s, o.x0 + static_cast<float>(bm->x), o.y0 + static_cast<float>(bm->y),
                      FontId::TextBlocks, TextAlign::Left, colour);
    };
    auto value = [&](int id, int v, Argb colour) {  // string_draw_minus_width_538730 an x + w
        if (const assets::B2dBitmap* bm = at(id))
            draw_text(canvas, std::to_string(v), o.x0 + static_cast<float>(bm->x + bm->w),
                      o.y0 + static_cast<float>(bm->y), FontId::TextBlocks, TextAlign::Right, colour);
    };
    auto centred = [&](int id, std::string_view s, Argb colour) {  // string_draw_minus_scaled_width_5386e0
        if (const assets::B2dBitmap* bm = at(id))
            draw_text(canvas, s, o.x0 + static_cast<float>(bm->x + bm->w / 2), o.y0 + static_cast<float>(bm->y),
                      FontId::TextBlocks, TextAlign::Center, colour);
    };
    auto icon = [&](const FrameRefs& refs, int box_id, int at_id, Argb colour) {  // quad_submit_53a900
        const FrameWidget* w = frame_widget(refs);
        const FrameBox* box = w ? w->find_box(box_id) : nullptr;
        const assets::B2dBitmap* bm = at(at_id);
        if (!box || !box->drawn() || !bm) return;
        canvas.quad(box->texture,
                    RectF::xywh(o.x0 + static_cast<float>(bm->x), o.y0 + static_cast<float>(bm->y), box->rect.width(),
                                box->rect.height()),
                    box->uv, colour);
    };
    // "%s %s" (0x56c64c) aus Rangname (0x4aed10) und Name an Bild 1.
    label(1, std::string(ctx_.host.locale().line(kLineRankBase, b->ints_a[0])) + " " + b->name, kTextColour);
    label(30, ctx_.line(kLineResultKills), kTextColour);
    value(31, tally_.counted(st.kills), kTextColour);
    label(32, ctx_.line(kLineResultBugholes), kTextColour);
    value(33, tally_.counted(st.bugholes), kTextColour);
    label(34, ctx_.line(kLineResultCaptured), kTextColour);
    value(35, tally_.counted(st.captured), kTextColour);
    label(36, ctx_.line(kLineResultObjectives), kTextColour);
    value(37, tally_.counted(1), kTextColour);  // ftol(Faktor)
    label(40, ctx_.line(kLineResultExperience), 0xffff0000);
    value(41, tally_.counted(st.experience), 0xffff0000);
    // Medaillen an den Bildern 10 bis 17 (0x58af4c bis 0x58afa0), Name der neuen über Bild 18 (0x58afac).
    for (int i = 0; i < game::kTallyMedals; ++i) {
        icon(medal_icons_, i, 10 + i, tally_.medal_colour(i));
        if (tally_.medal_announced(i)) centred(18, ctx_.host.locale().line(kLineMedalBase, i), 0xffff0000);
    }
    if (const int ov = tally_.fallen_overlay()) {
        // Bild 60 (0x58b048), Helligkeit +0x2e4 * 255 (g_volume_scale, vermutet 255).
        const uint32_t c = static_cast<uint32_t>(static_cast<uint8_t>(static_cast<int>(tally_.fallen_alpha() * 255.0f)));
        icon(overlays_, ov, 60, 0xff000000u | (c << 16) | (c << 8) | c);
        return;
    }
    // Beförderung: Rang im neuen Zug anders als im alten -> Locale 0x3ed mit dem neuen Rang über Bild 50 (0x58b03c).
    if (before && after && before->ints_a[0] != after->ints_a[0])
        centred(50, format_line(ctx_.line(kLinePromoted), ctx_.host.locale().line(kLineRankBase, after->ints_a[0])),
                0xffff0000);
}

void CampaignScreen::draw_upgrades(Canvas& canvas) const {
    if (!upgrades_frame_) return;
    const RectF u = frame_rect(upgrades_frame_);
    draw_centered(canvas, ctx_.line(kLineUpgradesTitle), ctx_.bitmap(kFrameUpgrades, 1000), u.x0, u.y0, false,
                  kTitleColour, FontId::BigItalic);
    if (!debrief_) return;
    auto at = [&](int id) -> const assets::B2dBitmap* { return ctx_.bitmap(kFrameUpgrades, id); };
    auto left = [&](int id, std::string_view s, Argb colour) {
        if (const assets::B2dBitmap* bm = at(id))
            draw_text(canvas, s, u.x0 + static_cast<float>(bm->x), u.y0 + static_cast<float>(bm->y),
                      FontId::TextBlocks, TextAlign::Left, colour);
    };
    auto right = [&](int id, std::string_view s, Argb colour) {
        if (const assets::B2dBitmap* bm = at(id))
            draw_text(canvas, s, u.x0 + static_cast<float>(bm->x + bm->w), u.y0 + static_cast<float>(bm->y),
                      FontId::TextBlocks, TextAlign::Right, colour);
    };
    // rows_14_draw_51fdd0: Kopf mit Zugname (+0x90) mittig über Bild 1, Spaltenköpfe an 100 und 101.
    draw_centered(canvas, format_line(ctx_.line(kLineUpgradesHead), debrief_->after.platoon_name),
                  ctx_.bitmap(kFrameUpgrades, 1), u.x0, u.y0, false);
    left(100, ctx_.line(kLineUpgradesName), kTextColour);
    left(101, ctx_.line(kLineUpgradesCost), kTextColour);
    // Zeilen: Name (Locale-Zeile des Grundtyps) an 10, 12, ... 30, 50, 52, 54, Kosten rechtsbündig daneben.
    const game::CampaignTables t = ctx_.campaign_tables();
    const auto& table = game::units::upgrade_table();
    for (int row = 0; row < game::units::kUpgradeCount; ++row) {
        const int name_id = row < 11 ? 10 + 2 * row : 50 + 2 * (row - 11);
        const game::UpgradeRow r = game::upgrade_row(debrief_->before, debrief_->after, row, tally_.upgrades(), t.types);
        const Argb colour = game::kUpgradeRowColours[static_cast<int>(r)];
        const game::units::UpgradeEntry& e = table[static_cast<size_t>(row)];
        left(name_id, ctx_.host.locale().line(0, e.base), colour);
        right(name_id + 1, std::to_string(e.cost), colour);
    }
    // Bild 102: 0x1ea, nach Neustarts 0x3ee (die Engine zählt keine Neustarts); Bild 103: UP (+0x2fc) rechtsbündig.
    left(102, ctx_.line(kLineUpgradesPoints), kTextColour);
    right(103, std::to_string(static_cast<int>(tally_.points_shown())), kTextColour);
}

// ---------------------------------------------------------------- Start und Ausrüstung (seit Welle 8)

void CampaignScreen::load_interface() {
    // mission_interface_file_read_52b5d0 (Übersicht und Kampagne lesen interface.txt des Levels).
    interface_.reset();
    const mission::LevelEntry* e = ctx_.level_entry();
    const std::string name = e ? std::string(e->name) : ctx_.campaign.level;
    if (name.empty()) return;
    Diagnostics diag;
    auto mi = game_data::load_mission_interface(ctx_.host.files(), name, &diag);
    if (!mi) {
        // Original: GetPrivateProfileStringA liefert überall "", die Tabelle bleibt leer (ENDGAME hat keine Datei).
        log::info("Front End: interface.txt von %s fehlt: %s", name.c_str(), mi.error().c_str());
        interface_ = game_data::InterfaceTable{};
        return;
    }
    const game::CampaignTables t = ctx_.campaign_tables();
    interface_ = game_data::resolve_mission_interface(*mi, t.types, &diag);
}

void CampaignScreen::update_launch() {
    launch_ = {};
    if (!ctx_.campaign.platoon || !interface_) {
        set_enabled(panel_, kLaunchTeam, true);
        return;
    }
    const game::CampaignTables t = ctx_.campaign_tables();
    const LevelTeamLimit* lim = level_team_limit(ctx_.campaign.level);
    const game::units::PlatoonSoldiers soldiers = game::units::soldiers_from_platoon(*ctx_.campaign.platoon, t.types);
    launch_ = game::check_launch(soldiers, *interface_, t.attr, lim ? lim->max_units : 0, lim ? lim->leader_94 : 0);
    set_enabled(panel_, kLaunchTeam, launch_.ok);
}

void CampaignScreen::select_slot(int platoon_slot) {
    if (!ctx_.campaign.platoon || platoon_slot < 0 || platoon_slot >= game_data::kPlatoonUnitSlots) return;
    if (!ctx_.campaign.platoon->units[static_cast<size_t>(platoon_slot)]) return;
    selected_slot_ = platoon_slot;
}

std::optional<game::units::Soldier> CampaignScreen::selected_soldier() {
    if (!ctx_.campaign.platoon || selected_slot_ < 0) return std::nullopt;
    const auto& u = ctx_.campaign.platoon->units[static_cast<size_t>(selected_slot_)];
    if (!u) return std::nullopt;
    const game::CampaignTables t = ctx_.campaign_tables();
    return game::units::soldier_from_saved(*u, selected_slot_, t.types);
}

void CampaignScreen::store_soldier(const game::units::Soldier& s) {
    if (!ctx_.campaign.platoon || selected_slot_ < 0) return;
    const game::CampaignTables t = ctx_.campaign_tables();
    ctx_.campaign.platoon->units[static_cast<size_t>(selected_slot_)] = game::units::to_saved(s, t.types);
    apply_strike_team();
    update_launch();  // Nachricht 0x14 an die Kampagne
}

void CampaignScreen::open_equipment() {
    // Teilrahmen am Ursprung von UnitEquip (rect_update_all_405600 bei 0x5222ef).
    const RectF origin = frame_rect(page_frame_);
    auto sub = [&](int frame) {
        FrameRefs r = add_frame(frame, Anchor::TopLeft, page_root_);
        if (r) r.root->rect = r.root->rect.offset(origin.x0 - r.root->rect.x0, origin.y0 - r.root->rect.y0);
        return r;
    };
    equip_front_ = sub(kFrameUnitEquipFront);
    equip_weapons_ = sub(kFrameUnitEquipWeapon);
    equip_tech_ = sub(kFrameUnitEquipTech);
    equip_weapon_inv_ = sub(kFrameUnitEquipWeaponInv);
    equip_tech_inv_ = sub(kFrameUnitEquipTechInv);
    weapon_scroll_ = 0;
    tech_scroll_ = 0;
    if (selected_slot_ < 0)  // ABWEICHUNG (Kopf von campaign.h): erster belegter Platz
        for (int i = 0; i < kStrikeSlots && selected_slot_ < 0; ++i) select_slot(kStrikeFirstSlot + i);
    refresh_equipment();
}

void CampaignScreen::set_item_button(const FrameRefs& refs, int id, int type) {
    Button* b = refs.button(id);
    if (!b) return;
    b->clear_image(ButtonState::Pressed);
    b->clear_image(ButtonState::Hover);
    const assets::B2dDocument* common = ctx_.common_doc();
    const assets::B2dFrame* f = common ? common->find_frame(kUnitTypeIcons) : nullptr;
    const FrameBox* box = nullptr;
    if (type >= 0 && f) {
        const game::CampaignTables t = ctx_.campaign_tables();
        const std::string_view name = t.types.name_of(type);
        for (size_t k = 0; k < f->bitmaps.size(); ++k)
            if (files::iequals(f->bitmaps[k].name, name) && common->find_texture(f->bitmaps[k].texture_uid)) {
                box = box_of(frame_widget(unit_icons_), *f, k);
                break;
            }
    }
    if (box && box->drawn()) {
        b->set_image(ButtonState::Normal, button_image(*box));
    } else {
        b->clear_image(ButtonState::Normal);
    }
}

void CampaignScreen::refresh_equipment() {
    // unit_hires_view_setup_523f00: Listen und Plätze des gewählten Soldaten.
    weapon_shown_ = {-1, -1, -1};
    tech_shown_ = {-1, -1, -1};
    const std::optional<game::units::Soldier> s = selected_soldier();
    const game::CampaignTables t = ctx_.campaign_tables();
    const game::units::LoadoutContext lc{t.attr, t.catalog, {}};
    std::vector<game::EquipChoice> weapons, tech;
    int weapon_slots = 0;
    if (s && ctx_.campaign.platoon && interface_) {
        const game::units::PlatoonUpgrades up = game::platoon_upgrades(*ctx_.campaign.platoon, t.types);
        const game::units::PlatoonSoldiers all = game::units::soldiers_from_platoon(*ctx_.campaign.platoon, t.types);
        weapons = game::weapon_choices(*s, up, *interface_, lc);
        tech = game::tech_choices(*s, selected_slot_, all, up, *interface_, t.attr);
        weapon_slots = game::weapon_slot_count(*s, lc);
    }
    weapon_scroll_ = std::clamp(weapon_scroll_, 0, std::max(0, static_cast<int>(weapons.size()) - 3));
    tech_scroll_ = std::clamp(tech_scroll_, 0, std::max(0, static_cast<int>(tech.size()) - 3));
    for (int k = 0; k < 3; ++k) {
        const size_t wi = static_cast<size_t>(weapon_scroll_ + k), ti = static_cast<size_t>(tech_scroll_ + k);
        if (wi < weapons.size()) weapon_shown_[static_cast<size_t>(k)] = weapons[wi].type;
        if (ti < tech.size() && !tech[ti].blocked) tech_shown_[static_cast<size_t>(k)] = tech[ti].type;
        set_item_button(equip_weapons_, kEquipWeapon1 + k, weapon_shown_[static_cast<size_t>(k)]);
        set_item_button(equip_tech_, kEquipTech1 + k, ti < tech.size() ? tech[ti].type : -1);
        set_enabled(equip_weapons_, kEquipWeapon1 + k, weapon_shown_[static_cast<size_t>(k)] >= 0);
        set_enabled(equip_tech_, kEquipTech1 + k, tech_shown_[static_cast<size_t>(k)] >= 0);
    }
    // set_flags4_pair_523eb0: hoch nur mit Versatz, runter nur mit weiteren Einträgen.
    set_enabled(equip_front_, kWeaponUp, weapon_scroll_ > 0);
    set_enabled(equip_front_, kWeaponDown, weapon_scroll_ + 3 < static_cast<int>(weapons.size()));
    set_enabled(equip_front_, kTechUp, tech_scroll_ > 0);
    set_enabled(equip_front_, kTechDown, tech_scroll_ + 3 < static_cast<int>(tech.size()));
    // Plätze: eqi1 ab einem, eqi2 ab zwei Waffenplätzen; Technik immer (für Spezialisten alles aus).
    const bool spec = !s || (weapons.empty() && tech.empty() && weapon_slots == 0);
    for (int k = 0; k < 4; ++k) {
        const int type = s ? s->equipment[static_cast<size_t>(k)] : -1;
        const FrameRefs& inv = k < 2 ? equip_weapon_inv_ : equip_tech_inv_;
        set_item_button(inv, kEquipSlot1 + k, type);
        const bool on = s && !spec && (k >= 2 || weapon_slots > k);
        if (Button* b = inv.button(kEquipSlot1 + k)) b->set_visible(on);
    }
}

void CampaignScreen::equip_click(int id) {
    std::optional<game::units::Soldier> s = selected_soldier();
    const game::CampaignTables t = ctx_.campaign_tables();
    const game::units::LoadoutContext lc{t.attr, t.catalog, {}};
    switch (id) {
    case kWeaponUp:
        --weapon_scroll_;
        break;
    case kWeaponDown:
        ++weapon_scroll_;
        break;
    case kTechUp:
        --tech_scroll_;
        break;
    case kTechDown:
        ++tech_scroll_;
        break;
    case kDefaultWeapons:
    case kDefaultTech:
        if (s && ctx_.campaign.platoon) {
            const game::units::PlatoonUpgrades up = game::platoon_upgrades(*ctx_.campaign.platoon, t.types);
            if (id == kDefaultWeapons)
                game::default_weapons(*s, up, lc);
            else
                game::default_tech(*s, up, lc);
            store_soldier(*s);
        }
        break;
    default:
        if (id >= kEquipWeapon1 && id < kEquipWeapon1 + 3) {
            picked_ = weapon_shown_[static_cast<size_t>(id - kEquipWeapon1)];
            picked_tech_ = false;
        } else if (id >= kEquipTech1 && id < kEquipTech1 + 3) {
            picked_ = tech_shown_[static_cast<size_t>(id - kEquipTech1)];
            picked_tech_ = true;
        } else if (id >= kEquipSlot1 && id < kEquipSlot1 + 4 && s && picked_ >= 0) {
            const int slot = id - kEquipSlot1;
            bool done = false;
            if (!picked_tech_ && slot < 2) {
                Diagnostics diag;
                done = game::equip_weapon(*s, static_cast<game::units::TypeId>(picked_), slot, lc, &diag);
            } else if (picked_tech_ && slot >= 2 && interface_ && ctx_.campaign.platoon) {
                const game::units::PlatoonSoldiers all =
                    game::units::soldiers_from_platoon(*ctx_.campaign.platoon, t.types);
                done = game::equip_tech(*s, selected_slot_, all, static_cast<game::units::TypeId>(picked_), slot, *interface_);
            }
            if (done) {
                log::info("Front End: Ausrüstung: Platz %d, %s auf Ausrüstungsplatz %d", selected_slot_,
                          std::string(t.types.name_of(picked_)).c_str(), slot);
                store_soldier(*s);
            }
            picked_ = -1;
        }
        break;
    }
    refresh_equipment();
}

void CampaignScreen::draw_equipment(Canvas& canvas) const {
    // Name des gewählten Soldaten über Bild 2 (UEName) und Leveltitel an Bild 400 von UnitEquip (vermutet wie die
    // übrigen Seiten; der Zeichner 0x523570 ist nicht gelesen).
    if (!page_frame_ || !ctx_.campaign.platoon || selected_slot_ < 0) return;
    const auto& u = ctx_.campaign.platoon->units[static_cast<size_t>(selected_slot_)];
    if (!u) return;
    const RectF o = frame_rect(page_frame_);
    draw_centered(canvas, std::string(ctx_.host.locale().line(kLineRankBase, u->ints_a[0])) + " " + u->name,
                  ctx_.bitmap(kFrameUnitEquip, 2), o.x0, o.y0, false);
}


// ================================================================ 0x36 Optionen

OptionsScreen::OptionsScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void OptionsScreen::on_open() { frame_ = add_frame(kFrameOptions, Anchor::TopLeft); }

void OptionsScreen::on_click(int id) {
    if (id == kOptionsOk || id == kOptionsCancel) leave(id);
}

}  // namespace restta::ui::frontend
