// Kampagnenbildschirm 0x28, Teil Zug: Strike Team 0x2b, Platoon Setup 0x2c (Reserve) und Soldatenblatt 0x2d,
// Ausrüstung 0x2e, Prüfung für LaunchTeam. Belege in campaign.h, Regeln in game/campaign.h.
#include "ui/frontend/campaign_team.h"
#include "core/log.h"
#include "game/tech.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game_data/platoon_layout.h"
#include "ui/button.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>

namespace restta::ui::frontend {

namespace u = game::units;

using parts::frame_widget;
using parts::type_icon_box;

namespace {

// Letzter gültiger der drei Grundtypen (last_not_minus1_of3_4aea70 über u+0x48..+0x50).
std::string_view last_base_type(const game_data::SavedUnit& unit) {
    for (int i = 2; i >= 0; --i) {
        const std::string& t = unit.type_names[static_cast<size_t>(i)];
        if (!t.empty() && t != game_data::kNoTypeName) return t;
    }
    return {};
}

// "%d" im Locale-Text durch value ersetzen (va_format wie bei Zeile 0x1bb der Stufe); ohne "%d" bleibt der Text.
std::string format_number(std::string_view fmt, int value) {
    std::string out(fmt);
    if (const size_t p = out.find("%d"); p != std::string::npos) out.replace(p, 2, std::to_string(value));
    return out;
}

}  // namespace

int CampaignScreen::slot_of_button(int id) const {
    if (id >= kStrikeSlot1 && id <= kStrikeSlot21) return places_.strike_slot(id - kStrikeSlot1);
    if (id >= kRosterSlot1 && id <= kRosterSlot36) return places_.roster_slot(id - kRosterSlot1);
    return -1;
}

std::unique_ptr<CampaignScreen::Team> CampaignScreen::make_team() const {
    if (!ctx().campaign().platoon || !interface_) return nullptr;
    const game::SquadSize squad = squad_size(ctx().campaign().level, ctx().host().platoon_rules());
    return std::make_unique<Team>(ctx().campaign_tables(), *ctx().campaign().platoon, *interface_, squad.troopers,
                                  squad.specialists);
}

void CampaignScreen::commit_team(Team& team) {
    // 0x14 mit 0 an 0x28: slots_swap_best_count6_all_4b0850, dann alle Kinder neu. Die Auswahl hängt am Soldaten
    // (Kennung +0x40, hier Soldier::slot aus dem Einlesen), nicht am Platz.
    const int selected = selected_slot_;
    game::swap_best(team.soldiers);
    selected_slot_ = -1;
    for (int i = 0; i < game_data::kPlatoonSlotCapacity; ++i) {
        const auto& s = team.soldiers[static_cast<size_t>(i)];
        if (s && s->slot == selected) selected_slot_ = i;
    }
    Diagnostics diag;
    u::soldiers_to_platoon(team.soldiers, *ctx().campaign().platoon, {team.tables.types, u::face_is_female, &diag});
    if (selected_slot_ < 0) select_lieutenant();
    apply_strike_team();
    apply_roster();
    update_launch();
    if (page_ == kPageEquip) refresh_equipment();
}

void CampaignScreen::select_lieutenant() {
    // best_slot_le6_4affd0 beim Anlegen von 0x28 (die Auswahl +0x20 ist der Leutnant).
    selected_slot_ = -1;
    if (!ctx().campaign().platoon) return;
    const game::CampaignTables t = ctx().campaign_tables();
    selected_slot_ = u::preset_leader_slot(u::soldiers_from_platoon(*ctx().campaign().platoon, t.types));
}

// Plätze (0x2b, 0x2c)

CampaignScreen::StrikeSlot CampaignScreen::apply_slot(Button* b, const game_data::SavedUnit* unit, SlotSymbol symbol) {
    StrikeSlot s;
    if (b) {
        // entry_2b_message_520b60 und entry_2c_message_5201d0: Ersatzfarben der Knöpfe.
        b->set_hover_fallback(0xffc8c8ff);
        b->set_pressed_fallback(0xffc8c8c8);
    }
    if (!unit) {
        if (b) {
            b->clear_image(ButtonState::Normal);
            b->clear_image(ButtonState::Pressed);
            b->clear_image(ButtonState::Hover);
        }
        return s;
    }
    s.used = true;
    s.rank = game::career_rank(*unit, ctx().career());
    const FrameBox* box = slot_icon(*unit, symbol, s.icon);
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
    return s;
}

const FrameBox* CampaignScreen::slot_icon(const game_data::SavedUnit& unit, SlotSymbol symbol,
                                          std::string& name) const {
    const assets::B2dDocument* common = ctx().common_doc();
    const assets::B2dFrame* misc_frame = common ? common->find_frame(kMiscIcons) : nullptr;
    // entry_by_flags_4aeaf0 bzw. Symbolart 1 bis 4.
    std::string_view type;
    int misc = -1;
    if (icon_mode_ == 0 || symbol == SlotSymbol::Base) {
        if (!(unit.flags & 2u)) {
            type = last_base_type(unit);
        } else {
            misc = (unit.flags & 8u) ? 1 : (unit.flags & 0x10u) ? 2 : 3;
        }
    } else {
        const std::string& t = unit.type_names[static_cast<size_t>(2 + icon_mode_)];
        if (t != game_data::kNoTypeName) type = t;
    }
    if (!type.empty()) {
        const FrameBox* box = type_icon_box(unit_icons_, common, type);
        if (box) name = std::string(type);
        return box;
    }
    if (misc < 0 || !misc_frame) return nullptr;
    name = std::string(kMiscIcons) + ":" + std::to_string(misc);
    const FrameWidget* w = frame_widget(misc_icons_);
    return w ? w->find_box(misc) : nullptr;
}

void CampaignScreen::apply_strike_team() {
    slots_ = {};
    const auto& platoon = ctx().campaign().platoon;
    for (int i = 0; i < game_data::kStrikeTeamSlots; ++i) {
        const int slot = places_.strike_slot(i);
        const game_data::SavedUnit* unit = nullptr;
        if (platoon && slot >= 0 && platoon->units[static_cast<size_t>(slot)])
            unit = &*platoon->units[static_cast<size_t>(slot)];
        // Die Führerplätze 54 bis 56 zeigen immer das Typsymbol.
        slots_[static_cast<size_t>(i)] =
            apply_slot(strike_team_.button(kStrikeSlot1 + i), unit,
                       game_data::is_specialist_slot(slot) ? SlotSymbol::Base : SlotSymbol::ByMode);
    }
    update_leader_arrows();
    limit_leader_slots();
}

void CampaignScreen::update_leader_arrows() {
    // Führerplätze 54 bis 56: Pfeile (Kennung Platz - 2 und Platz + 1) nur mit einem Soldaten, für den es in der
    // Richtung einen Typ gibt (find_entry_side_down/up_accepted 0x4b0ec0, 0x4b0df0; ohne Spezialisten gelten beide).
    const std::unique_ptr<Team> team = make_team();
    for (int k = 0; k < game_data::kSpecialistSlotCount; ++k) {
        const u::Soldier* s = nullptr;
        const auto slot = static_cast<size_t>(places_.strike_slot(game_data::kTrooperSlotCount + k));
        if (team && team->soldiers[slot]) s = &*team->soldiers[slot];
        const bool none = s && s->specialist == u::kNoType;
        set_enabled(strike_team_, kStrikeUp19 + k,
                    s && (none || game::next_specialist(*s, -1, team->ctx) != u::kNoType));
        set_enabled(strike_team_, kStrikeDown19 + k,
                    s && (none || game::next_specialist(*s, 1, team->ctx) != u::kNoType));
    }
}

void CampaignScreen::limit_leader_slots() {
    // s19 bis s21 an, dann 3 - Level +0x94 mal den höchsten freien Führerplatz aus (Schleife am Ende von 0x5215c0).
    // With a fourth specialist of a mod the same over four places, of which the view shows three.
    const std::span<const int> slots = places_.layout.specialist_slots();
    const auto& platoon = ctx().campaign().platoon;
    const auto used = [&](int k) {
        return platoon && platoon->units[static_cast<size_t>(slots[static_cast<size_t>(k)])].has_value();
    };
    std::array<bool, game_data::kMaxSpecialists> off{};
    const game::SquadSize squad = squad_size(ctx().campaign().level, ctx().host().platoon_rules());
    int s = static_cast<int>(slots.size());
    for (int left = s - squad.specialists; left > 0; --left) {
        if (--s > 0) {
            while (used(s)) {
                --s;
                if (s == 0) break;
            }
        }
        if (s >= 0) off[static_cast<size_t>(s)] = true;
    }
    for (int k = 0; k < game_data::kSpecialistSlotCount; ++k)
        set_enabled(strike_team_, kStrikeSlot19 + k, !off[static_cast<size_t>(places_.first_specialist() + k)]);
}

void CampaignScreen::apply_roster() {
    // copy_entry_states_5208e0: Plätze 0..35 mit der Symbolart des Strike Teams.
    roster_slots_ = {};
    if (!roster_) return;
    const auto& platoon = ctx().campaign().platoon;
    for (int i = 0; i < game_data::kReserveSlotCount; ++i) {
        const int slot = places_.roster_slot(i);
        const game_data::SavedUnit* unit = nullptr;
        if (platoon && slot >= 0 && platoon->units[static_cast<size_t>(slot)])
            unit = &*platoon->units[static_cast<size_t>(slot)];
        roster_slots_[static_cast<size_t>(i)] = apply_slot(roster_.button(kRosterSlot1 + i), unit, SlotSymbol::ByMode);
    }
}

int CampaignScreen::strike_count() const {
    int n = 0;
    if (const auto& platoon = ctx().campaign().platoon)
        for (const int slot : places_.layout.strike_slots()) n += platoon->units[static_cast<size_t>(slot)] ? 1 : 0;
    return n;
}

int CampaignScreen::roster_count() const {
    int n = 0;
    const auto& platoon = ctx().campaign().platoon;
    if (platoon)
        for (const int slot : places_.layout.reserve_slots()) n += platoon->units[static_cast<size_t>(slot)] ? 1 : 0;
    return n;
}

int CampaignScreen::strike_limit() const {
    return squad_size(ctx().campaign().level, ctx().host().platoon_rules()).troopers;
}

void CampaignScreen::draw_slot_marks(Canvas& canvas, const FrameRefs& frame, int first_button,
                                     std::span<const StrikeSlot> slots) const {
    // draw_slot_icons_521840 bzw. _520a00: Rangsymbol rechts oben im Platz, beim gewählten Soldaten dazu MiscIcons 0
    // an der Ecke des Platzes in 0x46ff0000 (table_entry_4aeb70(icons, 0)).
    const FrameWidget* ranks = frame_widget(rank_icons_);
    const FrameWidget* misc = frame_widget(misc_icons_);
    for (size_t i = 0; i < slots.size(); ++i) {
        const StrikeSlot& s = slots[i];
        const Button* b = frame.button(first_button + static_cast<int>(i));
        if (!s.used || !b) continue;
        const RectF sr = b->screen_rect();
        const std::optional<FrameBox> r =
            rank_box(s.rank, ctx().career_art(), [&](int n) { return ranks ? ranks->find_box(n) : nullptr; });
        if (r && r->drawn())
            canvas.quad(r->texture,
                        RectF::xywh(sr.x1 - r->rect.width() - 2.0f, sr.y0 + 2.0f, r->rect.width(), r->rect.height()),
                        r->uv, 0xffffffff);
        if (slot_of_button(first_button + static_cast<int>(i)) != selected_slot_) continue;
        const FrameBox* mark = misc ? misc->find_box(0) : nullptr;
        if (mark && mark->drawn())
            canvas.quad(mark->texture, RectF::xywh(sr.x0, sr.y0, mark->rect.width(), mark->rect.height()), mark->uv,
                        kSelectionColour);
    }
}

void CampaignScreen::draw_strike_team(Canvas& canvas) const {
    if (!strike_team_ || !strike_team_.root->visible()) return;
    const RectF o = frame_rect(strike_team_);
    draw_slot_marks(canvas, strike_team_, kStrikeSlot1, slots_);
    draw_squad_numbers(canvas);
    draw_scroll_arrows(canvas, strike_team_, kSquadsUp);
    // 0x5213a0: Texte.
    const assets::B2dFrame* f = ctx().interface_frame(kFrameStrikeTeam);
    if (!f) return;
    if (const assets::B2dBitmap* b = f->find_id(400))
        draw_text(canvas, ctx().line(kLineAutoSelect),
                  {o.x0 + static_cast<float>(b->x + b->w), o.y0 + static_cast<float>(b->y)},
                  {.align = TextAlign::Right, .colour = kTextColour, .shadow = Shadow::On});
    draw_centered(canvas, ctx().line(kLineStrikeTitle), {f->find_id(1000), {o.x0, o.y0}}, kTitleStyle);
    const int count = strike_count(), limit = strike_limit();
    const std::string counter = std::to_string(count) + "/" + std::to_string(limit);  // "%d/%d" 0x58b2e0
    draw_centered(canvas, counter, {f->find_id(2), {o.x0, o.y0}},
                  {.colour = count <= limit ? kTextColour : 0xffff0000, .shadow = Shadow::On});
}

void CampaignScreen::draw_roster(Canvas& canvas) const {
    if (!roster_) return;
    const RectF o = frame_rect(roster_);
    // panel_draw_slots_5207d0: Zugname (+0x90) mittig über Bild 1000, dann die Symbole.
    if (const auto& platoon = ctx().campaign().platoon)
        draw_centered(canvas, platoon->platoon_name, {ctx().bitmap(kFramePlatoonSetup, 1000), {o.x0, o.y0}},
                      kTitleStyle);
    draw_slot_marks(canvas, roster_, kRosterSlot1, roster_slots_);
    draw_scroll_arrows(canvas, roster_, kReserveUp);
}

// Bedienung

void CampaignScreen::on_press(int id) {
    // 0x824 (Ziehen beginnt): den Soldaten wählen (Nachricht 0x15) und merken.
    const int slot = slot_of_button(id);
    if (slot < 0 || page_ == kPageDebriefing) return;
    const auto& platoon = ctx().campaign().platoon;
    if (!platoon || !platoon->units[static_cast<size_t>(slot)]) return;
    drag_from_ = slot;
    select_slot(slot);
    if (page_ == kPageEquip) refresh_equipment();
}

void CampaignScreen::finish_drag() {
    // Loslassen: 0x826 über einem anderen Platz, sonst 0x825 (nichts).
    const int from = drag_from_;
    drag_from_ = -1;
    const Widget* hit = ui().hit_test(ui().pointer_x(), ui().pointer_y());
    const int to = hit ? slot_of_button(hit->id) : -1;
    if (to < 0 || to == from) return;
    const std::unique_ptr<Team> team = make_team();
    if (!team || !game::move_soldier(team->soldiers, from, to, team->ctx)) return;
    log::info("Front End: Platoon Setup: Platz %d nach %d", from, to);
    commit_team(*team);
}

void CampaignScreen::run_auto_select() {
    const std::unique_ptr<Team> team = make_team();
    if (!team) return;
    Diagnostics diag;
    game::auto_select(team->soldiers, team->ctx, &diag);
    commit_team(*team);
    log::info("Front End: AutoSelect %s: %d/%d auf den Plätzen, Start %s", ctx().campaign().level.c_str(),
              launch_.strike + launch_.leaders, launch_.max_units + launch_.max_leaders,
              launch_.ok ? "frei" : "gesperrt");
}

void CampaignScreen::specialist_click(int id) {
    // 0x34..0x36 (s19up bis s21up) rufen entry_apply_side_down_521970, 0x37..0x39 die Gegenrichtung (0x520f50).
    const bool up = id >= kStrikeDown19;
    const int slot = places_.strike_slot(game_data::kTrooperSlotCount + id - (up ? kStrikeDown19 : kStrikeUp19));
    const std::unique_ptr<Team> team = make_team();
    if (!team || !team->soldiers[static_cast<size_t>(slot)]) return;
    u::Soldier& s = *team->soldiers[static_cast<size_t>(slot)];
    if (game::step_specialist(s, up ? 1 : -1, team->ctx)) commit_team(*team);
}

void CampaignScreen::select_slot(int platoon_slot) {
    const auto& platoon = ctx().campaign().platoon;
    if (!platoon || platoon_slot < 0 || platoon_slot >= game_data::kPlatoonSlotCapacity) return;
    if (!platoon->units[static_cast<size_t>(platoon_slot)]) return;
    if (selected_slot_ != platoon_slot) medal_scroll_ = 0;
    selected_slot_ = platoon_slot;
}

// Soldatenblatt 0x2d

void CampaignScreen::draw_description(Canvas& canvas) const {
    // panel_draw_title_428_524da0 mit unit_stats_compare_draw_524e90; Lagen aus der Tabelle 0x58b4c0 (Bildkennungen
    // des Rahmens UnitDescription, der bei (0, 0) liegt).
    if (!page_frame_) return;
    const RectF o = frame_rect(page_frame_);
    draw_page_title(canvas, kFrameUnitDescription, kLineDescriptionTitle, o);
    const auto& platoon = ctx().campaign().platoon;
    if (!platoon || selected_slot_ < 0) return;
    const auto& unit = platoon->units[static_cast<size_t>(selected_slot_)];
    if (!unit) return;
    const game::CampaignTables t = ctx().campaign_tables();
    u::Soldier s = u::soldier_from_saved(*unit, selected_slot_, t.types);
    s.level = u::level_of(s.experience, t.career);
    // Bild 400: "Rang, Name" (0x58b3ec; im Original ein Eingabefeld zum Umbenennen).
    const int rank = u::career_rank(s.rank, s.mod_data, ctx().career());
    sheet_text(canvas, 400, rank_title(ctx().host().locale(), {kLineRankBase}, rank, ctx().career()) + ", " + s.name,
               {.colour = kTextColour});
    // Bild 401: Gesicht (0x58b4d8).
    if (const assets::B2dBitmap* b = ctx().bitmap(kFrameUnitDescription, 401))
        draw_face(canvas, Portrait{s.face, u::face_lit(s.suit, s.specialist)},
                  {o.x0 + static_cast<float>(b->x), o.y0 + static_cast<float>(b->y)});
    draw_sheet_icons(canvas, s, t.types);
    draw_sheet_rows(canvas, s);
    draw_sheet_stats(canvas, s, t.attr);
}

void CampaignScreen::sheet_text(Canvas& canvas, int id, std::string_view value, const LineStyle& style) const {
    const assets::B2dBitmap* b = ctx().bitmap(kFrameUnitDescription, id);
    if (!b) return;
    const RectF o = frame_rect(page_frame_);
    const int x = style.align == TextAlign::Right ? b->x + b->w : b->x;
    draw_text(canvas, value, {o.x0 + static_cast<float>(x), o.y0 + static_cast<float>(b->y)}, style);
}

void CampaignScreen::sheet_icon(Canvas& canvas, int id, const FrameBox* box) const {
    const assets::B2dBitmap* b = ctx().bitmap(kFrameUnitDescription, id);
    if (!b || !box || !box->drawn()) return;
    const RectF o = frame_rect(page_frame_);
    canvas.quad(box->texture,
                RectF::xywh(o.x0 + static_cast<float>(b->x), o.y0 + static_cast<float>(b->y), box->rect.width(),
                            box->rect.height()),
                box->uv, 0xffffffff);
}

void CampaignScreen::draw_sheet_icons(Canvas& canvas, const u::Soldier& s,
                                      const game_data::UnitTypeLookup& types) const {
    // 402: Zugabzeichen (+0xd0), 403: erste Waffe, 404: Anzug.
    const FrameWidget* insignia = frame_widget(insignia_icons_);
    const auto& platoon = ctx().campaign().platoon;  // draw_description prüft ihn
    sheet_icon(canvas, 402, insignia && platoon ? insignia->find_box(platoon->insignia + 1) : nullptr);
    const assets::B2dDocument* common = ctx().common_doc();
    if (s.equipment[0] != u::kNoType)
        sheet_icon(canvas, 403, type_icon_box(unit_icons_, common, types.name_of(s.equipment[0])));
    if (s.suit != u::kNoType) sheet_icon(canvas, 404, type_icon_box(unit_icons_, common, types.name_of(s.suit)));
    // Medaillen (+0x98.., list_slots_update_525a40): bis zu drei ab +0x20 an den Bildern 500 bis 502.
    const FrameWidget* medals = frame_widget(medal_icons_);
    int shown = 0;
    const CareerArt art = ctx().career_art();
    for (int i = medal_scroll_; i < u::medal_count(art.rules) && shown < 3; ++i) {
        if (!u::has_medal({s.rank, s.awards, s.mod_data}, i, art.rules)) continue;
        const std::optional<FrameBox> box =
            medal_box(i, art, [&](int n) { return medals ? medals->find_box(n) : nullptr; });
        sheet_icon(canvas, 500 + shown++, box ? &*box : nullptr);
    }
}

void CampaignScreen::draw_sheet_rows(Canvas& canvas, const u::Soldier& s) const {
    // Zeilen rechtsbündig: Rang (0x408), Stufe (0x409), Abschüsse (0x40a), Einsätze (0x40b), Erfahrung (0x40c).
    struct Row {
        int label_id, value_id, line;
        std::string value;
    };
    const Row rows[] = {
        {200, 201, 0x408,
         rank_title(ctx().host().locale(), {kLineShortRankBase, true},
                    u::career_rank(s.rank, s.mod_data, ctx().career()), ctx().career())},
        {202, 203, 0x409, format_number(ctx().line(kLineLevelFormat), s.level)},
        {206, 207, 0x40a, std::to_string(s.kills)},
        {208, 209, 0x40b, std::to_string(s.missions)},
        {210, 211, 0x40c, std::to_string(s.experience)},
    };
    for (const Row& r : rows) {
        sheet_text(canvas, r.label_id, ctx().line(r.line), {.align = TextAlign::Right, .colour = kLabelColour});
        sheet_text(canvas, r.value_id, r.value, {.align = TextAlign::Right, .colour = kTextColour});
    }
}

void CampaignScreen::draw_sheet_stats(Canvas& canvas, const u::Soldier& s, const u::AttrTable& attr) const {
    // Werte (0x40d bis 0x413 an 300..306, Zahlen an 320..326): wirksam, dahinter der Anteil von Anzug oder
    // Spezialist (mit Mods auch von Rang, Medaillen und Geräten) grün bzw. rot, dazu Zielsysteme und Ferngläser
    // (ABWEICHUNG, game/tech.h). Formate 0x5610d4,
    // 0x58b660 (ACC mit %), 0x58b654 (RANGE mit m), 0x58b668.
    const RectF o = frame_rect(page_frame_);
    u::SoldierStats total = u::effective_stats(s, attr, ctx().career(), {equipment_rules()});
    const auto [acc, range] = game::tech_bonus(s, equipment_rules(), attr);
    total[static_cast<size_t>(u::SoldierStat::Acc)] += acc;
    total[static_cast<size_t>(u::SoldierStat::Range)] += range;
    for (int i = 0; i < u::kSoldierStatCount; ++i) {
        const size_t k = static_cast<size_t>(i);
        const char* unit_text = i == 1 ? "%" : i == 2 ? "m" : "";
        sheet_text(canvas, 300 + i, ctx().line(kLineStatBase + i), {.colour = kLabelColour});
        const std::string value = std::to_string(static_cast<int>(total[k])) + unit_text;
        sheet_text(canvas, 320 + i, value, {.colour = kTextColour});
        const float diff = total[k] - s.stats[k];
        const assets::B2dBitmap* b = ctx().bitmap(kFrameUnitDescription, 320 + i);
        if (!b || diff == 0.0f) continue;
        const std::string extra = (diff > 0 ? "+" : "") + std::to_string(static_cast<int>(diff)) + (i == 1 ? "%" : "");
        const float x = o.x0 + static_cast<float>(b->x + ctx().host().text().width(FontId::TextBlocks, value));
        draw_text(canvas, extra, {x, o.y0 + static_cast<float>(b->y)}, {.colour = diff > 0 ? 0xff00ff00 : 0xffff0000});
    }
}

void CampaignScreen::update_medal_buttons() {
    // list_slots_update_525a40: MedalLeft nur mit Versatz, MedalRight nur mit mehr als drei Medaillen ab dort.
    int hits = 0;
    const auto& platoon = ctx().campaign().platoon;
    if (platoon && selected_slot_ >= 0) {
        const auto& unit = platoon->units[static_cast<size_t>(selected_slot_)];
        const u::CareerRules* career = ctx().career();
        for (int i = medal_scroll_; unit && i < u::medal_count(career); ++i)
            hits += u::has_medal({unit->ints_a[0], unit->ints_b, unit->mod_data}, i, career) ? 1 : 0;
    }
    set_enabled(page_frame_, kMedalLeft, medal_scroll_ > 0);
    set_enabled(page_frame_, kMedalRight, hits > 3);
}

// Start

void CampaignScreen::load_interface() {
    // mission_interface_file_read_52b5d0 (Übersicht und Kampagne lesen interface.txt des Levels).
    interface_.reset();
    const mission::LevelEntry* e = ctx().level_entry();
    const std::string name = e ? std::string(e->name) : ctx().campaign().level;
    if (name.empty()) return;
    Diagnostics diag;
    auto mi = game_data::load_mission_interface(ctx().host().files(), name, &diag);
    if (!mi) {
        // Original: GetPrivateProfileStringA liefert überall "", die Tabelle bleibt leer (ENDGAME hat keine Datei).
        log::info("Front End: interface.txt von %s fehlt: %s", name.c_str(), mi.error().c_str());
        interface_ = game_data::InterfaceTable{};
        return;
    }
    const game::CampaignTables t = ctx().campaign_tables();
    interface_ = game_data::resolve_mission_interface(*mi, t.types, &diag);
}

void CampaignScreen::update_launch() {
    launch_ = {};
    required_.clear();
    const std::unique_ptr<Team> team = make_team();
    if (!team) {
        enable(panel_, kLaunchTeam);
        return;
    }
    launch_ = game::check_launch(team->soldiers, team->ctx.it, team->tables.attr,
                                 {team->ctx.max_units, team->ctx.max_leaders, team->tables.equipment});
    set_enabled(panel_, kLaunchTeam, launch_.ok);
    for (int i = 0; i < u::kTypeCount; ++i) {
        const game_data::InterfaceEntry& e = team->ctx.it[static_cast<size_t>(i)];
        if (!e.mandatory) continue;
        const auto type = static_cast<u::TypeId>(i);
        Required r{i, game::count_for_launch(team->soldiers, type, team->tables.attr), e.mandatory_count, true};
        for (const u::TypeId m : launch_.missing) r.reached = r.reached && m != type;
        required_.push_back(r);
    }
    // Over a limit of [tech] or of a mod: the line says why LaunchTeam is off.
    for (const u::TypeId t : launch_.too_many)
        required_.push_back({t, game::count_equipped(team->soldiers, t),
                             game::strike_limit(team->ctx.it, team->tables.equipment, t), false});
}

void CampaignScreen::draw_required(Canvas& canvas) const {
    // slot_list_draw_529020: Kasten "Pflicht" ab Bild 2 der Leiste, eine Zeile je Typ.
    const assets::B2dBitmap* b = ctx().bitmap(kFrameControlPanel, 2);
    if (!b || !panel_) return;
    const RectF o = frame_rect(panel_);
    const float x = o.x0 + static_cast<float>(b->x);
    float y = o.y0 + static_cast<float>(b->y);
    const float step = static_cast<float>(ctx().host().text().line_height(FontId::TextBlocks));
    for (const Required& r : required_) {
        const std::string name = u::is_mod_item(static_cast<u::TypeId>(r.type))
                                     ? item_name(r.type)
                                     : std::string(ctx().host().locale().line(0, r.type));
        const std::string text =
            std::to_string(r.have) + "/" + std::to_string(r.need) + " " + name + (r.need != 1 ? "s" : "");
        draw_text(canvas, text, {x, y}, {.colour = r.reached ? kRequiredDone : kRequiredOpen, .shadow = Shadow::On});
        y += step;
    }
    if (required_.empty())
        draw_text(canvas, ctx().line(kLineNoRequired), {x, y}, {.colour = kTextColour, .shadow = Shadow::On});
}

// Ausrüstung 0x2e

void CampaignScreen::open_equipment() {
    // Teilrahmen am Ursprung von UnitEquip (rect_update_all_405600 bei 0x5222ef).
    const RectF origin = frame_rect(page_frame_);
    auto sub = [&](int frame) {
        FrameRefs r = add_frame(frame, Anchor::TopLeft, page_root_);
        if (r) r.root->rect = r.root->rect.offset(origin.x0 - r.root->rect.x0, origin.y0 - r.root->rect.y0);
        return r;
    };
    equip_front_ = sub(kFrameUnitEquipFront);
    equip_suits_ = sub(kFrameUnitEquipSuit);
    equip_weapons_ = sub(kFrameUnitEquipWeapon);
    equip_tech_ = sub(kFrameUnitEquipTech);
    equip_weapon_inv_ = sub(kFrameUnitEquipWeaponInv);
    equip_tech_inv_ = sub(kFrameUnitEquipTechInv);
    add_extra_places();
    weapon_scroll_ = 0;
    tech_scroll_ = 0;
    refresh_equipment();
}

void CampaignScreen::set_item_button(const FrameRefs& refs, int id, int type) {
    Button* b = refs.button(id);
    if (!b) return;
    b->clear_image(ButtonState::Pressed);
    b->clear_image(ButtonState::Hover);
    b->set_tint(0xffffffff);
    if (const TextureId icon = device_icon(type); icon != kNoTexture) {
        b->set_image(ButtonState::Normal, {icon, RectF{0.0f, 0.0f, 1.0f, 1.0f}, b->rect.width(), b->rect.height()});
        return;
    }
    // An extra place of a mod has no box painted on the page: an empty one shows as a pale square.
    if (type < 0 && place_of_button(id) >= u::kBasePlaces) {
        b->set_tint(0x30ffffff);
        b->set_image(ButtonState::Normal, {kNoTexture, {}, b->rect.width(), b->rect.height()});
        return;
    }
    const FrameBox* box = nullptr;
    if (type >= 0) box = type_icon_box(unit_icons_, ctx().common_doc(), ctx().campaign_tables().types.name_of(type));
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
    suit_shown_ = {-1, -1, -1, -1, -1, -1, -1};
    equip_shown_.fill(-1);
    const std::unique_ptr<Team> team = make_team();
    const u::Soldier* s = team ? team->soldier_at(selected_slot_) : nullptr;
    std::vector<game::EquipChoice> weapons, tech;
    int weapon_slots = 0;
    if (s) {
        weapons = game::weapon_choices(*s, team->upgrades, team->ctx.it, team->loadout);
        tech = game::tech_choices(*s, selected_slot_, team->tech());
        weapon_slots = game::weapon_slot_count(*s, team->loadout);
        // collect_matching_records_523ab0: die ersten sieben Anzüge (Versatz +0x30 bleibt 0).
        const std::vector<u::TypeId> suits = game::suit_choices(*s, chapter(), team->tables.attr);
        for (size_t k = 0; k < suit_shown_.size() && k < suits.size(); ++k) suit_shown_[k] = suits[k];
    }
    for (int k = 0; k < 7; ++k) {
        const int type = suit_shown_[static_cast<size_t>(k)];
        set_item_button(equip_suits_, kEquipSuit1 + k, type);
        set_enabled(equip_suits_, kEquipSuit1 + k, type >= 0);
    }
    weapon_scroll_ = std::clamp(weapon_scroll_, 0, std::max(0, static_cast<int>(weapons.size()) - 3));
    tech_scroll_ = std::clamp(tech_scroll_, 0, std::max(0, static_cast<int>(tech.size()) - 3));
    for (int k = 0; k < 3; ++k) {
        const size_t wi = static_cast<size_t>(weapon_scroll_ + k), ti = static_cast<size_t>(tech_scroll_ + k);
        if (wi < weapons.size() && !team->tech().full(selected_slot_, weapons[wi].type))
            weapon_shown_[static_cast<size_t>(k)] = weapons[wi].type;
        if (ti < tech.size() && !tech[ti].blocked) tech_shown_[static_cast<size_t>(k)] = tech[ti].type;
        set_item_button(equip_weapons_, kEquipWeapon1 + k, wi < weapons.size() ? weapons[wi].type : -1);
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
    refresh_places(s, spec, weapon_slots);
}

void CampaignScreen::equip_click(int id) {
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
        default:
            if (id >= kEquipWeapon1 && id < kEquipWeapon1 + 3) {
                picked_ = weapon_shown_[static_cast<size_t>(id - kEquipWeapon1)];
                picked_tech_ = false;
                break;
            }
            if (id >= kEquipTech1 && id < kEquipTech1 + 3) {
                picked_ = tech_shown_[static_cast<size_t>(id - kEquipTech1)];
                picked_tech_ = true;
                break;
            }
            if (id >= kEquipSuit1 && id < kEquipSuit1 + 7) {
                if (equip_suit(id)) return;  // commit_team hat die Seite neu aufgebaut
                break;
            }
            // Ändern: SetDefaultWeapons, SetDefaultTech oder Ablegen auf eqi1 bis eqi4.
            if (equip_change(id)) return;  // commit_team hat die Seite neu aufgebaut
            break;
    }
    refresh_equipment();
}

namespace {

// Name ohne ST_UNIT_TYPE_ und ohne _FEM, Großbuchstaben: so nennt ein Spieler das Symbol, ob Soldat oder Soldatin.
std::string item_key(std::string_view name) {
    constexpr std::string_view kPrefix = "ST_UNIT_TYPE_";
    constexpr std::string_view kFemale = "_FEM";
    std::string s;
    for (const char c : name) s += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (s.starts_with(kPrefix)) s.erase(0, kPrefix.size());
    if (s.size() > kFemale.size() && s.ends_with(kFemale)) s.erase(s.size() - kFemale.size());
    return s;
}

}  // namespace

std::optional<debug::Point> CampaignScreen::item_point(std::string_view name, std::string& error) {
    // Klickziel item:NAME: der Knopf, dessen Symbol den Gegenstand zeigt. Anzüge stehen alle auf den Knöpfen eqs1 bis
    // eqs7; Waffen und Technik blättert die Seite wie ein Spieler (UEWeaponDown, UETechDown), bis der Eintrag unter
    // eqw1 bis eqw3 bzw. eqt1 bis eqt3 steht.
    if (page_ != kPageEquip) {
        error = "die Ausrüstungsseite ist nicht offen";
        return std::nullopt;
    }
    const std::unique_ptr<Team> team = make_team();
    if (!team || selected_slot_ < 0 || !team->soldiers[static_cast<size_t>(selected_slot_)]) {
        error = "kein Soldat gewählt";
        return std::nullopt;
    }
    const u::Soldier& s = *team->soldiers[static_cast<size_t>(selected_slot_)];
    const std::string want = item_key(name);
    auto matches = [&](int type) {
        const std::string_view key = u::mod_item_key(static_cast<u::TypeId>(type));  // "<mod>:<id>" of a device
        if (!key.empty()) return item_key(key.substr(key.find(':') + 1)) == want;
        return type >= 0 && item_key(team->tables.types.name_of(type)) == want;
    };
    auto centre = [&](const FrameRefs& refs, int id) -> std::optional<debug::Point> {
        const Button* b = refs.button(id);
        if (!b || !b->visible() || !b->enabled) return std::nullopt;
        const RectF r = b->screen_rect();
        return debug::Point{static_cast<int>((r.x0 + r.x1) * 0.5f), static_cast<int>((r.y0 + r.y1) * 0.5f)};
    };
    for (int k = 0; k < 7; ++k)
        if (matches(suit_shown_[static_cast<size_t>(k)])) return centre(equip_suits_, kEquipSuit1 + k);
    const auto weapons = game::weapon_choices(s, team->upgrades, team->ctx.it, team->loadout);
    for (size_t i = 0; i < weapons.size(); ++i) {
        if (!matches(weapons[i].type)) continue;
        if (static_cast<int>(i) < weapon_scroll_ || static_cast<int>(i) >= weapon_scroll_ + 3) {
            weapon_scroll_ = static_cast<int>(i);
            refresh_equipment();
        }
        return centre(equip_weapons_, kEquipWeapon1 + static_cast<int>(i) - weapon_scroll_);
    }
    const auto tech = game::tech_choices(s, selected_slot_, team->tech());
    for (size_t i = 0; i < tech.size(); ++i) {
        if (!matches(tech[i].type) || tech[i].blocked) continue;
        if (static_cast<int>(i) < tech_scroll_ || static_cast<int>(i) >= tech_scroll_ + 3) {
            tech_scroll_ = static_cast<int>(i);
            refresh_equipment();
        }
        return centre(equip_tech_, kEquipTech1 + static_cast<int>(i) - tech_scroll_);
    }
    error = "Gegenstand '" + std::string(name) + "' steht in keiner Liste von Platz " + std::to_string(selected_slot_);
    return std::nullopt;
}

int CampaignScreen::chapter() const {
    const mission::LevelEntry* e = ctx().level_entry();
    return e ? e->campaign : 0;
}

bool CampaignScreen::equip_suit(int id) {
    // 0x823 mit 0x81 bis 0x87 (0x522ee6): unit_slot_assign_4aeec0 mit dem Typ des Knopfs (Feld +0x9c), danach
    // clear_28_524730 und die Listen neu. Ein Knopf ohne Typ tut nichts.
    const int type = suit_shown_[static_cast<size_t>(id - kEquipSuit1)];
    if (type < 0) return false;
    const std::unique_ptr<Team> team = make_team();
    if (!team || selected_slot_ < 0 || !team->soldiers[static_cast<size_t>(selected_slot_)]) return false;
    u::Soldier& s = *team->soldiers[static_cast<size_t>(selected_slot_)];
    u::assign_type(s, {static_cast<u::TypeId>(type), u::sex_of_face(s.face), &team->upgrades}, team->loadout);
    log::info("Front End: Ausrüstung: Platz %d, Anzug %s", selected_slot_,
              std::string(team->tables.types.name_of(type)).c_str());
    commit_team(*team);
    return true;
}

bool CampaignScreen::equip_change(int id) {
    const std::unique_ptr<Team> team = make_team();
    const int place = place_of_button(id);
    const bool drop = place >= 0;
    const int item = picked_;
    if (drop) picked_ = -1;
    if (!team || selected_slot_ < 0 || !team->soldiers[static_cast<size_t>(selected_slot_)]) return false;
    u::Soldier& s = *team->soldiers[static_cast<size_t>(selected_slot_)];
    if (id == kDefaultWeapons) {
        game::default_weapons(s, team->upgrades, team->loadout);
    } else if (id == kDefaultTech) {
        game::default_tech(s, team->upgrades, team->loadout);
    } else if (drop && item >= 0) {
        const auto type = static_cast<u::TypeId>(item);
        bool done = false;
        if (!picked_tech_ && u::is_weapon_place(place) && !team->tech().full(selected_slot_, type)) {
            Diagnostics diag;
            done = game::equip_weapon(s, {type, place}, team->loadout, &diag);
        } else if (picked_tech_ && u::is_device_place(place)) {
            done = game::equip_tech(s, selected_slot_, {type, place}, team->tech());
        }
        if (!done) return false;
        const std::string_view key = u::mod_item_key(type);
        log::info("Front End: Ausrüstung: Platz %d, %s auf Ausrüstungsplatz %d", selected_slot_,
                  std::string(key.empty() ? team->tables.types.name_of(item) : key).c_str(), place);
    } else {
        return false;
    }
    commit_team(*team);
    return true;
}

void CampaignScreen::draw_equipment(Canvas& canvas) const {
    // Name des gewählten Soldaten über Bild 2 (UEName); Überschrift 0x427 gedreht an Bild 1000 (vermutet wie 0x428
    // des Soldatenblatts, der Zeichner 0x523570 ist nicht gelesen).
    if (!page_frame_) return;
    const RectF o = frame_rect(page_frame_);
    draw_page_title(canvas, kFrameUnitEquip, kLineEquipTitle, o);
    const auto& platoon = ctx().campaign().platoon;
    if (!platoon || selected_slot_ < 0) return;
    const auto& unit = platoon->units[static_cast<size_t>(selected_slot_)];
    if (!unit) return;
    const std::string rank =
        rank_title(ctx().host().locale(), {kLineRankBase}, game::career_rank(*unit, ctx().career()), ctx().career());
    draw_centered(canvas, rank + " " + unit->name, {ctx().bitmap(kFrameUnitEquip, 2), {o.x0, o.y0}});
}

}  // namespace restta::ui::frontend
