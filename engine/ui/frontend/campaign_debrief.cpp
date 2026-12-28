// Kampagnenbildschirm 0x28, Teil Nachbesprechung 0x2a: Ergebnis des Einsatzes, Zählung (game::DebriefTally),
// Aufrüstungen und Fortschreiben des Zugs. Belege in campaign.h, Regeln in game/campaign.h.
#include "core/files.h"
#include "core/log.h"
#include "game/units/preset_table.h"
#include "ui/button.h"
#include "ui/frame_widget.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"

#include <string>
#include <vector>

namespace restta::ui::frontend {

using parts::frame_widget;

namespace {

// Je Diagnose eine Zeile auf Stufe debug, dazu eine Zusammenfassung.
void log_campaign_diag(const Diagnostics& diag) {
    if (diag.empty()) return;
    log::info("Front End: Nachbesprechung: %zu Hinweise (erster: %s %s)", diag.size(), diag.front().code.c_str(),
              diag.front().text.c_str());
    for (const Diagnostic& d : diag) log::debug("Front End: Nachbesprechung: %s %s", d.code.c_str(), d.text.c_str());
}

}  // namespace

game::CampaignResult CampaignScreen::campaign_result(const mission::MissionResult& r) {
    game::CampaignResult c;
    c.retries = r.retries;
    c.platoon_medals = r.platoon_medals;
    c.level = r.level;
    c.won = r.outcome == mission::MissionOutcome::Won;
    for (const mission::SoldierResult& s : r.soldiers) {
        // Befund: game/units/unit.h nennt platoon_slot 0..20, mission/units.cpp setzt den Zugplatz 36..56 (Kopf von
        // mission/units.h); beides wird angenommen.
        const int i = s.platoon_slot >= kStrikeFirstSlot ? s.platoon_slot - kStrikeFirstSlot : s.platoon_slot;
        if (i < 0 || i >= kStrikeSlots) continue;
        c.dead[static_cast<size_t>(i)] = !s.alive;
        c.evacuated[static_cast<size_t>(i)] = s.evacuated;
        game::SlotStats& stats = c.stats[static_cast<size_t>(i)];
        stats.bugholes = s.bugholes;
        stats.captured = s.captured;
        stats.kills = s.kills;
        stats.experience = s.experience;
    }
    return c;
}

void CampaignScreen::start_debriefing() {
    if (debrief_tried_) return;  // je Seite einmal, auch wenn sie neu gebaut wird
    debrief_tried_ = true;
    const mission::MissionResult* r = ctx().host().last_mission_result();
    CampaignInfo& info = ctx().campaign_info();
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
    if (!ctx().campaign().platoon) {
        log::error("Front End: Nachbesprechung ohne Zug");
        return;
    }
    // Der Level der Regeln ist der des Zugs (+0xd8, Nachbesprechung +0x14 = Leveltabelle zum Zug).
    // ABWEICHUNG: Das Original kennt nur das Ergebnis des gerade beendeten Einsatzes. Hier lebt es in der Engine
    // weiter; passt es nicht zum Zug (schon fortgeschrieben, anderer Zug geladen), wird nichts fortgeschrieben.
    if (!files::iequals(r->level, ctx().campaign().level)) {
        log::warn("Front End: Nachbesprechung: Ergebnis von %s, Zug in %s, Zug bleibt", r->level.c_str(),
                  ctx().campaign().level.c_str());
        return;
    }
    game::CampaignResult cr = campaign_result(*r);
    const mission::LevelEntry* e = ctx().level_entry();
    cr.level = e ? std::string(e->name) : ctx().campaign().level;
    // Before the debriefing moves and removes soldiers: what the mods wrote goes with each of them.
    if (r->mod_save) game_data::apply_mod_save(*r->mod_save, *ctx().campaign().platoon);
    Diagnostics diag;
    debrief_ = game::begin_debriefing(*ctx().campaign().platoon, cr, {ctx().campaign_tables(), ctx().rng(), &diag});
    log_campaign_diag(diag);
    info.score = debrief_->score;
    info.points_awarded = debrief_->points_awarded;
    info.recruits = debrief_->recruits;
    info.fallen = debrief_->fallen;
    log::info("Front End: Nachbesprechung %s: Punkte %d, UP %d, gefallen %d, Rekruten %d", cr.level.c_str(),
              debrief_->score, debrief_->after.upgrade_points, debrief_->fallen, debrief_->recruits);
    // ExitDebrief erst im Zustand 2 (0x51fd40); vorher die Soldaten nacheinander (game::DebriefTally).
    disable(debrief_panel_, kExitDebrief);
    if (Button* b = debrief_panel_.button(kExitDebrief)) b->set_visible(false);
    tally_.start(*debrief_, cr.level, cr.retries);
    log::info("Front End: Nachbesprechung: Zählung beginnt, Aufrüstungen %s", tally_.upgrades() ? "erlaubt" : "aus");
}

void CampaignScreen::tick_debriefing(const input::InputFrame& in, double tick_seconds) {
    std::vector<int> effects;
    // 0x51ea3b: Escape (1) oder Leertaste (0x39) außer im Zustand 2 überspringt die Zählung.
    if (tally_.state() != game::DebriefTally::kUpgrades &&
        (in.pressed(input::Key::Escape) || in.pressed(input::Key::Space))) {
        tally_.skip(&effects);
        log::info("Front End: Nachbesprechung: Zählung übersprungen");
    }
    tally_.tick(static_cast<float>(tick_seconds), &effects);
    for (const int e : effects) ctx().host().play_effect(e);
    if (tally_.state() == game::DebriefTally::kUpgrades && !upgrades_shown_) show_upgrades();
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
    for (int row = 0; row < game::units::kUpgradeCount; ++row) {
        const game::UpgradeRow r =
            game::upgrade_row({debrief_->before, debrief_->after, tally_.upgrades()}, row, t.types);
        if (Button* b = upgrades_frame_.button(kUpgrade0 + row))
            b->set_visible(r == game::UpgradeRow::Bought || r == game::UpgradeRow::Affordable);
    }
}

void CampaignScreen::finish_debriefing() {
    if (!debrief_ || debrief_finished_) return;
    debrief_finished_ = true;
    const std::string next = ctx().next_level_name();
    Diagnostics diag;
    game_data::PlatoonFile p = game::finish_debriefing(debrief_->after, next, ctx().campaign_tables(), &diag);
    log_campaign_diag(diag);
    if (next.empty()) log::warn("Front End: kein Level nach %s, Zug bleibt dort", ctx().campaign().level.c_str());
    // fn_4afa00 nach 0x5bb1a8 (im Modus 1 inplay.plt), dann ist die Kopie der Zug des Front Ends.
    ctx().campaign().training = false;
    ctx().campaign().level = p.current_level;
    ctx().campaign().platoon = std::move(p);
    ctx().write_platoon(*ctx().campaign().platoon);
    ctx().campaign_info().debriefed = true;
    ctx().campaign_info().next_level = ctx().campaign().level;
}

void CampaignScreen::open_debriefing() {
    // 0x2a (entry_2a_message_51e550)
    page_frame_ = add_frame(kFrameMissionDebrief, Anchor::TopLeft, page_root_);
    results_frame_ = add_frame(kFrameMissionResults, Anchor::TopRight, page_root_, Buttons::Without);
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
    const assets::B2dBitmap* box2 = ctx().bitmap(kFrameMissionDebrief, 2);
    debrief_scroll_ = 0;
    debrief_scroll_max_ = text_ && box2 ? briefing_scroll_max(ctx().host().text(), text_->debriefing,
                                                              static_cast<float>(box2->w), static_cast<float>(box2->h))
                                        : 0;
    ctx().host().play_music(kMusicMainMenu);  // sound_stream_play_4f5260(6) bei 0x51e7c5
    start_debriefing();
}

void CampaignScreen::upgrade_click(int id) {
    // 0x51eb9a: UG0 bis UG13 kaufen bzw. geben zurück, nur im Zustand 2.
    if (page_ != kPageDebriefing || !debrief_ || tally_.state() != game::DebriefTally::kUpgrades) return;
    const game::CampaignTables t = ctx().campaign_tables();
    if (game::toggle_upgrade(debrief_->after, id - kUpgrade0, t.types)) {
        tally_.set_points_target(debrief_->after.upgrade_points);
        log::info("Front End: Nachbesprechung: Aufrüstung %d, UP %d", id - kUpgrade0, debrief_->after.upgrade_points);
    }
    update_upgrade_buttons();
}

void CampaignScreen::draw_debriefing(Canvas& canvas) const {
    // 0x51ef50: MissionDebrief bei (0, 0), Bildlagen sind Bildschirmlagen.
    draw_mission_page(canvas, {kFrameMissionDebrief, kLineDebriefTitle, kObjectivesColour,
                               &game_data::MissionText::debriefing, debrief_scroll_});
}

const game_data::SavedUnit* CampaignScreen::result_unit() const {
    const int shown = result_slot();
    if (!debrief_ || shown < 0) return nullptr;
    // unit_stats_screen_draw_51f080: a = Soldat im alten Zug, b = im neuen; Gefallene zeigen a (mit Faktor 0).
    const size_t slot = static_cast<size_t>(kStrikeFirstSlot + shown);
    const auto& after = debrief_->after.units[slot];
    const auto& before = debrief_->before.units[slot];
    if (!tally_.fallen(shown) && after) return &*after;
    return before ? &*before : nullptr;
}

Portrait CampaignScreen::portrait(const game_data::SavedUnit& unit) const {
    const game::CampaignTables t = ctx().campaign_tables();
    const game::units::Soldier s = game::units::soldier_from_saved(unit, 0, t.types);
    return Portrait{s.face, game::units::face_lit(s.suit, s.specialist)};
}

void CampaignScreen::text_at(Canvas& canvas, std::string_view s, const BitmapPlace& place,
                             const LineStyle& style) const {
    // string_draw_5386a0 an x, string_draw_minus_width_538730 an x + w, string_draw_minus_scaled_width_5386e0 an
    // x + w/2 (ganzzahlig wie das Original).
    const assets::B2dBitmap* bm = place.bitmap;
    if (!bm) return;
    int x = bm->x;
    if (style.align == TextAlign::Right) x = bm->x + bm->w;
    if (style.align == TextAlign::Center) x = bm->x + bm->w / 2;
    draw_text(canvas, s, {place.origin.x + static_cast<float>(x), place.origin.y + static_cast<float>(bm->y)}, style);
}

void CampaignScreen::draw_results(Canvas& canvas) const {
    if (debrief_state() == game::DebriefTally::kUpgrades) {
        draw_upgrades(canvas);
        return;
    }
    if (!results_frame_) return;
    const RectF o = frame_rect(results_frame_);
    draw_centered(canvas, ctx().line(kLineResultsTitle), {ctx().bitmap(kFrameMissionResults, 1000), {o.x0, o.y0}},
                  kTitleStyle);
    const int shown = result_slot();
    const game_data::SavedUnit* b = result_unit();
    if (!b) return;
    const game::SlotStats& st = debrief_->stats[static_cast<size_t>(shown)];
    auto text = [&](int id, std::string_view s, const LineStyle& style) {
        text_at(canvas, s, {ctx().bitmap(kFrameMissionResults, id), {o.x0, o.y0}}, style);
    };
    const LineStyle label{.colour = kTextColour};
    const LineStyle value{.align = TextAlign::Right, .colour = kTextColour};
    // "%s %s" (0x56c64c) aus Rangname (0x4aed10) und Name an Bild 1.
    text(1, std::string(ctx().host().locale().line(kLineRankBase, b->ints_a[0])) + " " + b->name, label);
    if (const assets::B2dBitmap* bm = ctx().bitmap(kFrameMissionResults, 20))  // 0x58afb8
        draw_face(canvas, portrait(*b), {o.x0 + static_cast<float>(bm->x), o.y0 + static_cast<float>(bm->y)});
    text(30, ctx().line(kLineResultKills), label);
    text(31, std::to_string(tally_.counted(st.kills)), value);
    text(32, ctx().line(kLineResultBugholes), label);
    text(33, std::to_string(tally_.counted(st.bugholes)), value);
    text(34, ctx().line(kLineResultCaptured), label);
    text(35, std::to_string(tally_.counted(st.captured)), value);
    text(36, ctx().line(kLineResultObjectives), label);
    text(37, std::to_string(tally_.counted(1)), value);  // ftol(Faktor)
    text(40, ctx().line(kLineResultExperience), {.colour = 0xffff0000});
    text(41, std::to_string(tally_.counted(st.experience)), {.align = TextAlign::Right, .colour = 0xffff0000});
    draw_result_marks(canvas);
}

void CampaignScreen::draw_result_marks(Canvas& canvas) const {
    if (!debrief_) return;  // draw_results prüft das schon (result_unit)
    const RectF o = frame_rect(results_frame_);
    const size_t slot = static_cast<size_t>(kStrikeFirstSlot + result_slot());
    const auto& after = debrief_->after.units[slot];
    const auto& before = debrief_->before.units[slot];
    auto at = [&](int id) { return BitmapPlace{ctx().bitmap(kFrameMissionResults, id), {o.x0, o.y0}}; };
    auto icon = [&](const FrameRefs& refs, int box_id, int at_id, Argb colour) {  // quad_submit_53a900
        const FrameWidget* w = frame_widget(refs);
        const FrameBox* box = w ? w->find_box(box_id) : nullptr;
        const assets::B2dBitmap* bm = ctx().bitmap(kFrameMissionResults, at_id);
        if (!box || !box->drawn() || !bm) return;
        canvas.quad(box->texture,
                    RectF::xywh(o.x0 + static_cast<float>(bm->x), o.y0 + static_cast<float>(bm->y), box->rect.width(),
                                box->rect.height()),
                    box->uv, colour);
    };
    const LineStyle announce{.align = TextAlign::Center, .colour = 0xffff0000};
    // Medaillen an den Bildern 10 bis 17 (0x58af4c bis 0x58afa0), Name der neuen über Bild 18 (0x58afac).
    for (int i = 0; i < game::kTallyMedals; ++i) {
        icon(medal_icons_, i, 10 + i, tally_.medal_colour(i));
        if (tally_.medal_announced(i)) text_at(canvas, ctx().host().locale().line(kLineMedalBase, i), at(18), announce);
    }
    if (const int ov = tally_.fallen_overlay()) {
        // Bild 60 (0x58b048), Helligkeit +0x2e4 * 255 (g_volume_scale, vermutet 255).
        const uint32_t c =
            static_cast<uint32_t>(static_cast<uint8_t>(static_cast<int>(tally_.fallen_alpha() * 255.0f)));
        icon(overlays_, ov, 60, 0xff000000u | (c << 16) | (c << 8) | c);
        return;
    }
    // Beförderung: Rang im neuen Zug anders als im alten -> Locale 0x3ed mit dem neuen Rang über Bild 50 (0x58b03c).
    if (before && after && before->ints_a[0] != after->ints_a[0])
        text_at(canvas,
                format_line(ctx().line(kLinePromoted), ctx().host().locale().line(kLineRankBase, after->ints_a[0])),
                at(50), announce);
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
    // rows_14_draw_51fdd0: Kopf mit Zugname (+0x90) mittig über Bild 1, Spaltenköpfe an 100 und 101.
    draw_centered(canvas, format_line(ctx().line(kLineUpgradesHead), debrief_->after.platoon_name),
                  {ctx().bitmap(kFrameUpgrades, 1), {u.x0, u.y0}});
    text(100, ctx().line(kLineUpgradesName), left);
    text(101, ctx().line(kLineUpgradesCost), left);
    // Zeilen: Name (Locale-Zeile des Grundtyps) an 10, 12, ... 30, 50, 52, 54, Kosten rechtsbündig daneben.
    const game::CampaignTables t = ctx().campaign_tables();
    const auto& table = game::units::upgrade_table();
    for (int row = 0; row < game::units::kUpgradeCount; ++row) {
        const int name_id = row < 11 ? 10 + 2 * row : 50 + 2 * (row - 11);
        const game::UpgradeRow r =
            game::upgrade_row({debrief_->before, debrief_->after, tally_.upgrades()}, row, t.types);
        const Argb colour = game::kUpgradeRowColours[static_cast<int>(r)];
        const game::units::UpgradeEntry& e = table[static_cast<size_t>(row)];
        text(name_id, ctx().host().locale().line(0, e.base), {.colour = colour});
        text(name_id + 1, std::to_string(e.cost), {.align = TextAlign::Right, .colour = colour});
    }
    // Bild 102: 0x1ea, nach Neustarts 0x3ee (die Engine zählt keine Neustarts); Bild 103: UP (+0x2fc) rechtsbündig.
    text(102, ctx().line(kLineUpgradesPoints), left);
    text(103, std::to_string(static_cast<int>(tally_.points_shown())), right);
}

void CampaignScreen::debug_debrief_lines(debug::Output& out) const {
    out.print("zustand: %d", debrief_state());
    out.print("rollen_nachbesprechung: %d/%d", debrief_scroll_, debrief_scroll_max_);
    if (!debrief_) {
        out.line("nachbesprechung: ohne Ergebnis");
        out.line("knoepfe: ExitDebrief");
        return;
    }
    const game::Debriefing& d = *debrief_;
    out.print("nachbesprechung: Level %s, Punkte %d (%s), UP %d, Tötungen %d, gefallen %d, Rekruten %d",
              ctx().campaign().level.c_str(), d.score, d.points_awarded ? "vergeben" : "Wiederholung",
              d.after.upgrade_points, d.kills_total, d.fallen, d.recruits);
    out.print("zaehlung: Zustand %d, Schritt %d, Faktor %.2f, Medaille %d, UP angezeigt %d", tally_.state(),
              tally_.step(), tally_.factor(), tally_.medal(), static_cast<int>(tally_.points_shown()));
    out.print("aufruestungen: %s", tally_.upgrades() ? "erlaubt" : "aus (c1m2, c3m7 oder Neustarts)");
    out.print("soldat: %d", result_slot() < 0 ? -1 : kStrikeFirstSlot + result_slot());
    if (const game_data::SavedUnit* shown = result_unit()) {
        const Portrait p = portrait(*shown);
        out.print("gesicht: %s", ctx().face_info(p).c_str());
    }
    for (int i = 0; i < kStrikeSlots; ++i) debug_result_line(out, d, i);
    out.print("knoepfe: %s", tally_.state() == game::DebriefTally::kUpgrades
                                 ? (tally_.upgrades() ? "ExitDebrief, UG0..UG13" : "ExitDebrief")
                                 : "key Space oder Escape (überspringen)");
}

void CampaignScreen::debug_result_line(debug::Output& out, const game::Debriefing& d, int i) {
    const int slot = kStrikeFirstSlot + i;
    const auto& before = d.before.units[static_cast<size_t>(slot)];
    if (!before) return;
    const auto& after = d.after.units[static_cast<size_t>(slot)];
    const game::SlotStats& st = d.stats[static_cast<size_t>(i)];
    if (!after) {
        out.print("soldat %d: %s, gefallen", slot, before->name.c_str());
        return;
    }
    const bool promoted = before->ints_a[0] != after->ints_a[0];
    std::string medals;
    for (int k = 0; k < game::kTallyMedals; ++k)
        if (after->ints_b[static_cast<size_t>(k)] != before->ints_b[static_cast<size_t>(k)])
            medals += (medals.empty() ? "" : " ") + std::to_string(k);
    out.print(
        "soldat %d: %s, lebt, Rang %d%s, Tötungen %d (+%d), Erfahrung %d (+%d), Einsätze %d, neue "
        "Medaillen %s",
        slot, after->name.c_str(), after->ints_a[0], promoted ? " (befördert)" : "", after->ints_a[1], st.kills,
        after->ints_a[2], st.experience, after->ints_a[3], medals.empty() ? "-" : medals.c_str());
}

}  // namespace restta::ui::frontend
