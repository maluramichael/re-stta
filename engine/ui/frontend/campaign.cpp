// Kampagnenbildschirm 0x28 mit den Seiten Besprechung 0x29 und Nachbesprechung 0x2a (Rahmen und Bedienung),
// Platoon Setup und Ausrüstung (Seitenwechsel). Die Teile Zug (campaign_team.cpp) und Nachbesprechung
// (campaign_debrief.cpp) liegen daneben, die übrigen Bildschirme des Wegs in campaign_screens.cpp. Belege in
// campaign.h.
#include "ui/frontend/campaign.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/preset_table.h"
#include "game_data/platoon_layout.h"
#include "platform/platform.h"
#include "ui/button.h"
#include "ui/frame_widget.h"
#include "ui/frontend/campaign_parts.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <ranges>
#include <string>

namespace restta::ui::frontend {

using parts::bitmap_rect;
using parts::frame_widget;
using parts::load_text;

std::optional<game_data::MissionText> parts::load_text(FrontEndContext& ctx) {
    const mission::LevelEntry* e = ctx.level_entry();
    const std::string_view name = e ? e->name : std::string_view(ctx.campaign().level);
    if (name.empty()) return std::nullopt;
    auto t = game_data::load_mission_text(ctx.host().files(), name, ctx.host().language());
    if (!t) {
        // Original: leere Texte (mission_text_load_51e130 liest fünf leere Abschnitte).
        log::warn("Front End: Missionstext von %s fehlt: %s", std::string(name).c_str(), t.error().c_str());
        return std::nullopt;
    }
    return t.take();
}

const char* outcome_name(mission::MissionOutcome o) {
    switch (o) {
        case mission::MissionOutcome::Running:
            return "läuft";
        case mission::MissionOutcome::Won:
            return "Sieg";
        case mission::MissionOutcome::Lost:
            return "Niederlage";
        case mission::MissionOutcome::Aborted:
            return "Abbruch";
        case mission::MissionOutcome::Restart:
            return "Neustart";
        case mission::MissionOutcome::LieutenantDead:
            return "Leutnant tot";
    }
    return "?";
}

// 0x28 Kampagne

CampaignScreen::CampaignScreen(FrontEndContext& ctx, int page, int64_t b)
    : FrontEndScreen(kKind, ctx), first_page_(page), b_(b) {
    set_extra_press_effect(kEffectCampaignPress);
}

CampaignScreen::~CampaignScreen() {
    ctx().set_page_info(nullptr);
    ctx().set_item_target(nullptr);
    ctx().campaign_info().page.clear();
    ctx().campaign_info().next_click.clear();
}

// Typname für die Debug-Zeilen; die Tabellen holt erst der erste gültige Typ.
class CampaignScreen::TypeNames {
public:
    explicit TypeNames(FrontEndContext& ctx) : ctx_(ctx) {}

    std::string operator()(int t) {
        if (t < 0) return "-";
        const auto type = static_cast<game::units::TypeId>(t);
        if (game::units::is_mod_item(type)) return std::string(game::units::mod_item_key(type));
        if (!tables_) tables_.emplace(ctx_.campaign_tables());
        const std::string_view n = tables_->types.name_of(t);
        return n.empty() ? std::to_string(t) : std::string(n);
    }

private:
    FrontEndContext& ctx_;
    std::optional<game::CampaignTables> tables_;
};

void CampaignScreen::debug_lines(debug::Output& out) const {
    debug_page_lines(out);
    TypeNames type_name(ctx());
    if (page_ != kPageDebriefing) debug_team_lines(out, type_name);
    if (page_ == kPageEquip) debug_equip_lines(out, type_name);
    if (page_ == kPageDebriefing) debug_debrief_lines(out);
}

void CampaignScreen::debug_page_lines(debug::Output& out) const {
    static constexpr const char* kPageNames[] = {"keine", "Besprechung", "Nachbesprechung", "Platoon Setup",
                                                 "Ausrüstung"};
    out.print("seite: %d (%s)", page_, page_ >= 0 && page_ <= kPageEquip ? kPageNames[page_] : "?");
    out.print("rollen: %d/%d", scroll_, scroll_max_);
    out.print("kartenmodus: %d", map_mode_);
    if (page_ == kPageBriefing && map_mode_ == 1) debug_xeno_lines(out);
    if (map_rect_.empty()) {
        out.line("karte: keine");
    } else {
        out.print("karte: %s %g,%g %gx%g", format_line(kTacMapFormat, ctx().campaign().level).c_str(), map_rect_.x0,
                  map_rect_.y0, map_rect_.width(), map_rect_.height());
    }
    out.print("marken: %zu", markers_.size());
    out.print("strike: %d/%d", strike_count(), strike_limit());
    out.print("symbolart: %d", icon_mode_);
    for (int i = 0; i < game_data::kStrikeTeamSlots; ++i) {
        const StrikeSlot& s = slots_[static_cast<size_t>(i)];
        if (s.used)
            out.print("platz %d: %s, Rang %d", places_.strike_slot(i), s.icon.empty() ? "-" : s.icon.c_str(), s.rank);
    }
    if (places_.strike_steps() > 0 || places_.reserve_steps() > 0)
        out.print("ansicht: gruppe %d, spezialist %d, reserve_reihe %d", places_.first_squad() + 1,
                  places_.first_specialist() + 1, places_.reserve_step() + 1);
    if (page_ != kPageBriefing) return;
    out.print("grenze: %d", strike_limit());
    if (text_) {
        out.print("texte: ziele %zu, besprechung %zu, nachbesprechung %zu Zeichen", text_->objectives.size(),
                  text_->briefing.size(), text_->debriefing.size());
    } else {
        out.line("texte: keine");
    }
}

void CampaignScreen::debug_team_lines(debug::Output& out, TypeNames& type_name) const {
    // Seit Welle 8: Start nach entry_limits_ok_529300.
    const Button* launch = panel_.button(kLaunchTeam);
    out.print("start: %s", launch && launch->enabled ? "frei" : "gesperrt");
    std::string missing, over;
    for (const int t : launch_.missing) missing += (missing.empty() ? "" : ", ") + type_name(t);
    for (const int t : launch_.too_many) over += (over.empty() ? "" : ", ") + type_name(t);
    out.print("pflicht: %s", interface_ ? (missing.empty() ? "erfüllt" : ("fehlt " + missing).c_str()) : "-");
    if (!over.empty()) out.print("technik_zu_viel: %s", over.c_str());
    out.print("plaetze_start: %d/%d, Führer %d/%d", launch_.strike, launch_.max_units, launch_.leaders,
              launch_.max_leaders);
    out.print("gewaehlt: %d", selected_slot_);
    const auto& platoon = ctx().campaign().platoon;
    if (page_ == kPagePlatoon && platoon && selected_slot_ >= 0 &&
        platoon->units[static_cast<size_t>(selected_slot_)]) {
        const Portrait p = portrait(*platoon->units[static_cast<size_t>(selected_slot_)]);
        out.print("gesicht: %s", ctx().face_info(p).c_str());
    }
    out.print("reserve: %d/%d", roster_count(), places_.layout().reserve);
    out.line(
        "knoepfe: LaunchTeam, AutoSelect, MissionBriefing, UnitDescription, UnitEquip, ExitCampaign, "
        "s1..s21, s19up..s21down");
    if (page_ == kPagePlatoon || page_ == kPageEquip)
        out.line("knoepfe_reserve: p1..p36; Umsetzen mit drag X1,Y1 X2,Y2 (Mitten aus ui)");
    if (places_.strike_steps() > 0 || places_.reserve_steps() > 0)
        out.line("knoepfe_rollen: squadup, squaddown, reserveup, reservedown (auch Mausrad)");
    debug_soldier_lines(out);
}

void CampaignScreen::debug_soldier_lines(debug::Output& out) const {
    const auto& platoon = ctx().campaign().platoon;
    if (!platoon) return;
    const bool roster_page = page_ == kPagePlatoon || page_ == kPageEquip;
    for (int i = 0; i < game_data::kPlatoonSlotCapacity; ++i) {
        const auto& u = platoon->units[static_cast<size_t>(i)];
        if (!u || (game_data::is_reserve_slot(i) && !roster_page)) continue;
        out.print("soldat %d: %s, Rang %d, Typ %s%s, Waffen %s / %s, Technik %s / %s", i, u->name.c_str(), u->ints_a[0],
                  u->type_names[0].c_str(),
                  u->type_names[2] != game_data::kNoTypeName ? (" " + u->type_names[2]).c_str() : "",
                  u->type_names[3].c_str(), u->type_names[4].c_str(), u->type_names[5].c_str(),
                  u->type_names[6].c_str());
    }
}

void CampaignScreen::debug_equip_lines(debug::Output& out, TypeNames& type_name) const {
    const auto& platoon = ctx().campaign().platoon;
    if (platoon && selected_slot_ >= 0 && platoon->units[static_cast<size_t>(selected_slot_)]) {
        const game_data::SavedUnit& u = *platoon->units[static_cast<size_t>(selected_slot_)];
        out.print("ausruestung: Platz %d %s, Waffen %s / %s, Technik %s / %s", selected_slot_, u.name.c_str(),
                  u.type_names[3].c_str(), u.type_names[4].c_str(), u.type_names[5].c_str(), u.type_names[6].c_str());
        out.print("anzug: %s (Rang %d)", u.type_names[1].c_str(), u.ints_a[0]);
        if (const auto places = u.mod_data.find(".equipment"); places != u.mod_data.end())
            for (const auto& [place, item] : places->second) out.print("mod_platz %s: %s", place.c_str(), item.c_str());
    } else {
        out.line("ausruestung: kein Soldat");
    }
    out.print("waffenliste: %s, %s, %s (ab %d)", type_name(weapon_shown_[0]).c_str(),
              type_name(weapon_shown_[1]).c_str(), type_name(weapon_shown_[2]).c_str(), weapon_scroll_);
    out.print("technikliste: %s, %s, %s (ab %d)", type_name(tech_shown_[0]).c_str(), type_name(tech_shown_[1]).c_str(),
              type_name(tech_shown_[2]).c_str(), tech_scroll_);
    out.print("anzugliste: %s, %s, %s, %s, %s, %s, %s (Kapitel %d)", type_name(suit_shown_[0]).c_str(),
              type_name(suit_shown_[1]).c_str(), type_name(suit_shown_[2]).c_str(), type_name(suit_shown_[3]).c_str(),
              type_name(suit_shown_[4]).c_str(), type_name(suit_shown_[5]).c_str(), type_name(suit_shown_[6]).c_str(),
              chapter() + 1);
    out.print("gewaehlter_gegenstand: %s", type_name(picked_).c_str());
    out.line(
        "knoepfe_ausruestung: eqs1..eqs7 (Anzug anlegen), eqw1..eqw3, eqt1..eqt3 (wählen), eqi1..eqi8 (ablegen), "
        "UEWeaponUp, "
        "UEWeaponDown, UETechUp, UETechDown, SetDefaultWeapons, SetDefaultTech");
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

std::string_view CampaignScreen::skip_lines(const TextRenderer& text, const Wrap& wrap, std::string_view s, int first) {
    if (first <= 0) return s;
    const auto lines = text.wrap(wrap.font, s, wrap.width);
    if (static_cast<size_t>(first) >= lines.size()) return {};
    const std::string_view line = lines[static_cast<size_t>(first)];
    // Die Zeilen zeigen in s; ein Rest ohne Zeiger in s (Attrappen) beginnt bei der Zeile selbst.
    if (line.data() >= s.data() && line.data() <= s.data() + s.size())
        return s.substr(static_cast<size_t>(line.data() - s.data()));
    return line;
}

FrameRefs CampaignScreen::hidden_frame(std::string_view b2d, std::string_view frame, Widget* parent) {
    FrameRefs refs = add_frame_from({b2d, frame}, Anchor::TopLeft, parent, Buttons::Without);
    if (refs) refs.root->set_visible(false);
    return refs;
}

void CampaignScreen::on_open() {
    // Hintergrund vermutet (Zeichner der Seiten 0x29 bis 0x2e zeichnen ihn nicht selbst).
    add_frame(kFrameCampaignGame, Anchor::TopLeft, nullptr, Buttons::Without);
    // Ebene der Seiten vor dem Strike Team: Seiten zeichnen ihre Rahmen mit z 2.0 (0x51d370, 0x51d900), das Strike
    // Team mit 1.5 (list_set_obj_48_405670 in 0x520b60), es liegt also davor (Überlappung bei MissionBrief).
    pages_layer_ = &ui().emplace<Group>(RectF::xywh(0, 0, 640, 480));
    strike_team_ = add_frame(kFrameStrikeTeam, Anchor::BottomRight);  // 0x2b
    if (const game::PlatoonRules* rules = ctx().host().platoon_rules()) places_.set_layout(rules->layout);
    add_scroll_arrows(strike_team_, Places::Strike);
    panel_ = add_frame(kFrameControlPanel, Anchor::BottomLeft);
    debrief_panel_ = add_frame(kFrameControlPanelDebrief, Anchor::BottomLeft);
    if (debrief_panel_) debrief_panel_.root->set_visible(false);
    const mission::LevelEntry* e = ctx().level_entry();
    if (restricted_level(e ? e->name : std::string_view(ctx().campaign().level))) {
        disable(panel_, kMissionBriefing);
        disable(panel_, kUnitDescription);
        disable(panel_, kUnitEquip);
    }
    text_ = load_text(ctx());
    // Symbole des Strike Teams aus common/common.b2d (icon_tables_load_4ae7e0), versteckt.
    unit_icons_ = hidden_frame(kCommonB2d, kUnitTypeIcons, nullptr);
    rank_icons_ = hidden_frame(kCommonB2d, kRankIcons, nullptr);
    misc_icons_ = hidden_frame(kCommonB2d, kMiscIcons, nullptr);
    medal_icons_ = hidden_frame(kCommonB2d, kMedalIcons, nullptr);
    insignia_icons_ = hidden_frame(kCommonB2d, kInsigniaIcons, nullptr);
    load_interface();
    // ExitCampaign verwirft die Änderungen (0x22 Fall 4: Zug neu laden); hier der Stand beim Anlegen.
    entry_platoon_ = ctx().campaign().platoon;
    select_lieutenant();
    apply_strike_team();
    set_page(first_page_);
    ctx().set_page_info([this](debug::Output& out) { debug_lines(out); });
    ctx().set_item_target([this](std::string_view name, std::string& error) { return item_point(name, error); });
}

void CampaignScreen::set_map_mode(int mode) {
    // set_mode_b30_51e0c0: beide Knopflisten aus, dann die des Modus an. Gezeichnet wird im Modus 0 die Karte
    // (0x51d900), im Modus 1 der Xenograph (0x51dc70).
    map_mode_ = mode;
    xeno_next_ = -1;
    xeno_old_ = 1.0f;
    if (map_frame_) map_frame_.root->set_visible(mode == 0);
    if (xeno_frame_) xeno_frame_.root->set_visible(mode == 1);
}

void CampaignScreen::clear_page() {
    if (page_root_) {
        ui().destroy(*page_root_);
        page_root_ = nullptr;
    }
    page_frame_ = {};
    results_frame_ = {};
    upgrades_frame_ = {};
    overlays_ = {};
    equip_front_ = {};
    equip_suits_ = {};
    equip_weapons_ = {};
    equip_tech_ = {};
    equip_weapon_inv_ = {};
    equip_tech_inv_ = {};
    roster_ = {};
    roster_slots_ = {};
    drag_from_ = -1;
    picked_ = -1;
    map_frame_ = {};
    xeno_frame_ = {};
    bug_icons_ = {};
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
}

void CampaignScreen::set_page(int page) {
    clear_page();
    page_ = page;
    if (page < kPageBriefing || page > kPageEquip) return;
    page_root_ = pages_layer_ ? &pages_layer_->emplace<Group>(RectF::xywh(0, 0, 640, 480))
                              : &ui().emplace<Group>(RectF::xywh(0, 0, 640, 480));
    switch (page) {
        case kPageBriefing:  // 0x29
            open_briefing();
            break;
        case kPageDebriefing:  // 0x2a (entry_2a_message_51e550)
            open_debriefing();
            break;
        case kPagePlatoon:  // 0x2c und 0x2d: Soldatenblatt links, Reserve rechts oben
            page_frame_ = add_frame(kFrameUnitDescription, Anchor::TopLeft, page_root_);
            roster_ = add_frame(kFramePlatoonSetup, Anchor::TopRight, page_root_);
            add_scroll_arrows(roster_, Places::Reserve);
            apply_roster();
            break;
        case kPageEquip:  // 0x2c und 0x2e: UnitEquip links (rect_update_all mit (0, 0) in 0x522140)
            page_frame_ = add_frame(kFrameUnitEquip, Anchor::TopLeft, page_root_);
            roster_ = add_frame(kFramePlatoonSetup, Anchor::TopRight, page_root_);
            add_scroll_arrows(roster_, Places::Reserve);
            apply_roster();
            open_equipment();
            break;
        default:
            break;
    }
    // 0x14: LaunchTeam nach entry_limits_ok_529300, auf Seite 2 unverändert.
    if (page != kPageDebriefing) update_launch();
}

void CampaignScreen::open_briefing() {
    page_frame_ = add_frame(kFrameMissionBrief, Anchor::TopLeft, page_root_);
    map_frame_ = add_frame(kFrameMissionMap, Anchor::TopRight, page_root_);
    xeno_frame_ = add_frame(kFrameXenograph, Anchor::TopRight, page_root_);
    bug_icons_ = hidden_frame(kInterfaceB2d, kBugIconFrame, page_root_);
    xeno_type_ = next_bug(-1, 1);
    set_map_mode(0);
    // +0x20 aus der Besprechung und Bild 2 von MissionBrief (fn_51cc70).
    const assets::B2dBitmap* box2 = ctx().bitmap(kFrameMissionBrief, 2);
    if (text_ && box2)
        scroll_max_ = briefing_scroll_max(ctx().host().text(), text_->briefing, static_cast<float>(box2->w),
                                          static_cast<float>(box2->h));
    load_map();
}

void CampaignScreen::load_map() {
    // tacmap_load_51d660
    const std::string name = format_line(kTacMapFormat, ctx().campaign().level);
    const assets::B2dDocument* doc = ctx().tacmaps_doc();
    const assets::B2dFrame* tf = doc ? doc->find_frame(name) : nullptr;
    const assets::B2dBitmap* map = tf ? tf->find_id(0) : nullptr;
    const assets::B2dBitmap* slot = ctx().bitmap(kFrameMissionMap, 1);
    if (!map || !slot || !map_frame_) {
        log::warn("Front End: Karte %s fehlt in %s", name.c_str(), std::string(kTacMapsB2d).c_str());
        return;
    }
    tacmap_ = hidden_frame(kTacMapsB2d, name, page_root_);
    tacmap_icons_ = hidden_frame(kTacMapsB2d, kTacMapIcons, page_root_);
    // 0x51d900: (Bild-1-Breite - Kartenbreite) * 0.5 + (640 - Rahmenbreite) + Bild-x, ebenso y ohne Versatz.
    const float fx =
        static_cast<float>(slot->w - map->w) * 0.5f + (640.0f - map_frame_.width) + static_cast<float>(slot->x);
    const float fy = static_cast<float>(slot->h - map->h) * 0.5f + static_cast<float>(slot->y);
    map_rect_ = RectF::xywh(fx, fy, static_cast<float>(map->w), static_cast<float>(map->h));
    add_map_markers(*tf);
}

void CampaignScreen::add_map_markers(const assets::B2dFrame& tf) {
    // Marken: Bild 1 und 2 je einmal (das letzte der Datei), alle Bilder 3 und 4 in Listenreihenfolge.
    auto centre = [](const assets::B2dBitmap& b) {
        // Ganzzahlig halbiert wie das Original.
        const int cx = b.w / 2 + b.x, cy = b.h / 2 + b.y;
        return Marker{0, static_cast<float>(cx), static_cast<float>(cy)};
    };
    for (const int id : {1, 2}) {
        if (const assets::B2dBitmap* b = tf.find_id(id)) {
            Marker m = centre(*b);
            m.icon = id;
            if (m.cx >= 0.0f) markers_.push_back(m);  // 0x51d900 zeichnet nur bei x >= 0.0 (0x55c324)
        }
    }
    for (const int id : {3, 4}) {
        for (const assets::B2dBitmap& b : std::views::reverse(tf.bitmaps)) {
            if (b.id != id) continue;
            Marker m = centre(b);
            m.icon = id;
            markers_.push_back(m);
        }
    }
}

void CampaignScreen::tick(const input::InputFrame& in, double tick_seconds) {
    FrontEndScreen::tick(in, tick_seconds);
    if (drag_from_ >= 0 && (in.mouse().released & platform::MouseLeft)) finish_drag();
    if (page_ != kPageDebriefing) wheel_places(in.mouse().wheel);
    if (page_ == kPagePlatoon) update_medal_buttons();
    map_time_ += tick_seconds;  // Art 8 von 0x29: +0x10 += frame_seconds_get
    if (page_ == kPageBriefing) tick_xenograph(tick_seconds);
    if (page_ == kPageDebriefing && debrief_) tick_debriefing(in, tick_seconds);
    // Befehl campaign: Seite und Knopf zum Weitergehen.
    static constexpr const char* kPages[] = {"Kampagne", "Besprechung", "Nachbesprechung", "Platoon Setup",
                                             "Ausrüstung"};
    CampaignInfo& info = ctx().campaign_info();
    info.page = page_ >= 0 && page_ <= kPageEquip ? kPages[page_] : "Kampagne";
    if (page_ == kPageDebriefing) {
        info.next_click = debrief_state() == game::DebriefTally::kUpgrades ? "ExitDebrief" : "key Space";
    } else {
        const Button* launch = panel_.button(kLaunchTeam);
        info.next_click = !launch || launch->enabled ? "LaunchTeam" : "AutoSelect";
    }
}

void CampaignScreen::on_click(int id) {
    if (slot_click(id)) return;
    if (id >= kUpgrade0 && id <= kUpgrade13) {  // 0x51eb9a
        upgrade_click(id);
        return;
    }
    if (page_ == kPageEquip && is_equip_button(id)) {
        equip_click(id);
        return;
    }
    if (page_ == kPagePlatoon && (id == kMedalLeft || id == kMedalRight)) {  // list_slots_update_525a40
        medal_scroll_ =
            std::clamp(medal_scroll_ + (id == kMedalRight ? 1 : -1), 0, game::units::medal_count(ctx().career()) - 1);
        update_medal_buttons();
        return;
    }
    if (!scroll_click(id)) button_click(id);
}

void CampaignScreen::button_click(int id) {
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
            leave(id);
            break;
        case kExitCampaign:
            ctx().campaign().platoon = entry_platoon_;  // das Original lädt den Zug neu
            leave(id);
            break;
        case kAutoSelect:
            if (page_ != kPageDebriefing) run_auto_select();
            break;
        case kExitDebrief:
            // Art 2 der Nachbesprechung: replace_field18_by_field304_51fce0 (Zug fortschreiben und schreiben).
            if (page_ == kPageDebriefing) finish_debriefing();
            leave(id);
            break;
        case kMissionMap:
            if (page_ == kPageBriefing) set_map_mode(0);
            break;
        case kXenograph:
            if (page_ == kPageBriefing) set_map_mode(1);
            break;
        case kXenographBugUp:
        case kXenographBugDown:
            if (page_ == kPageBriefing) step_bug(id == kXenographBugUp ? -1 : 1);
            break;
        case kStToggleIconDisplay:  // 0x520f11: +0x1814 im Kreis 0 bis 4, dann 0x14 (entries_apply_5215c0)
            icon_mode_ = (icon_mode_ + 1) % 5;
            apply_strike_team();
            apply_roster();
            break;
        default:
            break;
    }
}

bool CampaignScreen::slot_click(int id) {
    // 0x2b und 0x2c: Platz wählen (Nachricht 0x15)
    if ((id >= kStrikeSlot1 && id <= kStrikeSlot21) || (id >= kRosterSlot1 && id <= kRosterSlot36)) {
        select_slot(slot_of_button(id));
        if (page_ == kPageEquip) refresh_equipment();
        return true;
    }
    if (id >= kSquadsUp && id <= kReserveDown) {
        scroll_places(id == kSquadsUp     ? -1
                      : id == kSquadsDown ? 1
                                          : 0,
                      id == kReserveUp     ? -1
                      : id == kReserveDown ? 1
                                           : 0);
        return true;
    }
    if (id >= kStrikeUp19 && id <= kStrikeDown19 + 2) {
        specialist_click(id);
        return true;
    }
    return false;
}

bool CampaignScreen::scroll_click(int id) {
    switch (id) {
        case kDebriefUp:
            if (page_ == kPageDebriefing && --debrief_scroll_ < 0) debrief_scroll_ = 0;
            return true;
        case kDebriefDown:
            if (page_ == kPageDebriefing && ++debrief_scroll_ > debrief_scroll_max_)
                debrief_scroll_ = debrief_scroll_max_;
            return true;
        case kBriefUp:  // 0x51d1b9: -1, nicht unter 0
            if (page_ == kPageBriefing && --scroll_ < 0) scroll_ = 0;
            return true;
        case kBriefDown:  // 0x51d1d2: +1, nicht über +0x20
            if (page_ == kPageBriefing && ++scroll_ > scroll_max_) scroll_ = scroll_max_;
            return true;
        default:
            return false;
    }
}

void CampaignScreen::draw_briefing(Canvas& canvas) const {
    // draw_list_rects_51d550 (MissionBrief liegt bei (0, 0), Bildlagen sind Bildschirmlagen).
    draw_mission_page(
        canvas, {kFrameMissionBrief, kLineBriefingTitle, kTextColour, &game_data::MissionText::briefing, scroll_});
}

void CampaignScreen::draw_mission_page(Canvas& canvas, const MissionPage& page) const {
    const RectF o = frame_rect(page_frame_);
    const TextRenderer& text = ctx().host().text();
    if (const assets::B2dBitmap* info = ctx().bitmap(page.frame, 400)) {
        const mission::LevelEntry* e = ctx().level_entry();
        // Level +0x08 steht nicht im Repo; die Locale-Zeile mit demselben Text, wo es eine gibt
        // (mission/level_table.h).
        if (e && e->title_line >= 0)
            draw_text(canvas, ctx().line(e->title_line),
                      {o.x0 + static_cast<float>(info->x), o.y0 + static_cast<float>(info->y)},
                      {.colour = kTextColour});
    }
    if (text_) {
        TextStyle style;
        style.font = FontId::TextBlocks;
        style.colour = page.objectives_colour;
        if (const assets::B2dBitmap* b1 = ctx().bitmap(page.frame, 1))
            text.draw_block(canvas, text_->objectives, bitmap_rect(b1).offset(o.x0, o.y0), style);
        style.colour = kTextColour;
        if (const assets::B2dBitmap* b2 = ctx().bitmap(page.frame, 2)) {
            const std::string_view rest =
                skip_lines(text, {FontId::TextBlocks, static_cast<float>(b2->w)}, (*text_).*page.body, page.scroll);
            if (!rest.empty()) text.draw_block(canvas, rest, bitmap_rect(b2).offset(o.x0, o.y0), style);
        }
    }
    draw_page_title(canvas, page.frame, page.title_line, o);
}

void CampaignScreen::draw_page_title(Canvas& canvas, int frame, int line, const RectF& origin) const {
    // 0x51d3dc, 0x524da0: y = Bild-y + h/2 - Breite/2, x = Bild-x von Bild 1000, Schrift 2, gedreht um pi/2.
    const assets::B2dBitmap* t = ctx().bitmap(frame, 1000);
    if (!t) return;
    const std::string_view title = ctx().line(line);
    const int half_w = ctx().host().text().width(FontId::BigItalic, title) / 2;
    const int half_h = t->h / 2;  // ganzzahlig wie das Original
    const float y = static_cast<float>(half_h) + static_cast<float>(t->y) - static_cast<float>(half_w);
    draw_text_rotated(
        ctx().host().text(), canvas, title,
        {FontId::BigItalic, {origin.x0 + static_cast<float>(t->x), origin.y0 + y}, kTitleAngle, kTitleColour});
}

void CampaignScreen::draw_map(Canvas& canvas) const {
    if (!map_frame_ || map_mode_ != 0) return;
    const RectF o = frame_rect(map_frame_);
    draw_centered(canvas, ctx().line(kLineMapTitle), {ctx().bitmap(kFrameMissionMap, 1000), {o.x0, o.y0}}, kTitleStyle);
    if (map_rect_.empty()) return;
    const FrameWidget* map = frame_widget(tacmap_);
    if (const FrameBox* b = map ? map->find_box(0) : nullptr; b && b->drawn())
        canvas.quad(b->texture, map_rect_, b->uv, 0xffffffff);
    // Puls (sin(2t) + 1) * 0.5 * 255 (0x55c308, 0x55c314), abgeschnitten auf ein Byte als Alpha.
    const float phase = static_cast<float>(map_time_);
    const float pulse = (std::sin(phase + phase) + 1.0f) * 0.5f * 255.0f;
    const Argb colour = (static_cast<Argb>(static_cast<uint8_t>(static_cast<int>(pulse))) << 24) | 0xffffffu;
    const FrameWidget* icons = frame_widget(tacmap_icons_);
    for (const Marker& m : markers_) {
        const FrameBox* ib = icons ? icons->find_box(m.icon) : nullptr;
        if (!ib || !ib->drawn()) continue;
        const int iw = static_cast<int>(ib->rect.width()), ih = static_cast<int>(ib->rect.height());
        const int half_w = iw / 2, half_h = ih / 2;  // ganzzahlig wie das Original
        const float x = map_rect_.x0 + m.cx - static_cast<float>(half_w);
        const float y = map_rect_.y0 + m.cy - static_cast<float>(half_h);
        canvas.quad(ib->texture, RectF::xywh(x, y, ib->rect.width(), ib->rect.height()), ib->uv, colour);
    }
}

void CampaignScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    if (panel_ && panel_.root->visible()) {
        const RectF o = frame_rect(panel_);
        draw_centered(canvas, ctx().line(kLineControlPanelTitle), {ctx().bitmap(kFrameControlPanel, 1), {o.x0, o.y0}},
                      {.colour = 0xffe3f5ff, .shadow = Shadow::On});
        draw_required(canvas);
    }
    draw_strike_team(canvas);
    if (page_ == kPageBriefing && page_frame_) {
        draw_briefing(canvas);
        draw_map(canvas);
        draw_xenograph(canvas);
    } else if (page_ == kPageDebriefing && page_frame_) {
        draw_debriefing(canvas);
        draw_results(canvas);
    } else if (page_ == kPagePlatoon) {
        draw_description(canvas);
        draw_roster(canvas);
    } else if (page_ == kPageEquip) {
        draw_equipment(canvas);
        draw_roster(canvas);
    }
    (void)b_;
}

}  // namespace restta::ui::frontend
