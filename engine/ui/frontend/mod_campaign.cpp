#include "ui/frontend/mod_campaign.h"

#include "core/log.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_team.h"
#include "ui/frontend/frontend_table.h"
#include "ui/frontend/main_menu.h"
#include "ui/frontend/options_screen.h"
#include "ui/frontend/training_select.h"
#include "ui/movie_screen.h"

#include <algorithm>

namespace restta::ui::frontend {

namespace u = game::units;

namespace {

// The campaign screen on top, nullptr elsewhere.
CampaignScreen* campaign_screen(const ScreenHost& screens) {
    return dynamic_cast<CampaignScreen*>(screens.top());
}

// A slot of the platoon as the loaded mods make it.
bool in_platoon(const FrontEndContext& ctx, int slot) {
    const game::PlatoonRules* rules = ctx.host().platoon_rules();
    return (rules ? rules->layout : game_data::PlatoonLayout{}).has(slot);
}

std::optional<u::Soldier> soldier_at(FrontEndContext& ctx, int slot) {
    const auto& platoon = ctx.campaign().platoon;
    if (!platoon || !in_platoon(ctx, slot) || !platoon->units[static_cast<size_t>(slot)]) return std::nullopt;
    u::Soldier s = u::soldier_from_saved(*platoon->units[static_cast<size_t>(slot)], slot, ctx.campaign_tables().types);
    s.level = u::level_of(s.experience, ctx.career());
    return s;
}

// The platoon store.* reads and writes: in the debriefing the one it is about to save.
game_data::PlatoonFile* saved_platoon(FrontEndContext& ctx, const ScreenHost& screens) {
    if (CampaignScreen* c = campaign_screen(screens))
        if (game_data::PlatoonFile* p = c->mod_debrief_platoon()) return p;
    auto& platoon = ctx.campaign().platoon;
    return platoon ? &*platoon : nullptr;
}

}  // namespace

std::string_view screen_name(const Screen* top) {
    if (!top) return "";
    if (const auto* c = dynamic_cast<const CampaignScreen*>(top)) {
        switch (c->page()) {
            case CampaignScreen::kPageBriefing:
                return "briefing";
            case CampaignScreen::kPageDebriefing:
                return c->debrief_state() == game::DebriefTally::kUpgrades ? "research" : "debriefing";
            case CampaignScreen::kPagePlatoon:
                return "platoon";
            case CampaignScreen::kPageEquip:
                return "equipment";
            default:
                return "";
        }
    }
    switch (top->kind()) {
        case MainMenuScreen::kKind:
            return "main_menu";
        case NewPlatoonScreen::kKind:
            return "new_platoon";
        case LoadSaveScreen::kKind:
            return "load_save";
        case OverviewScreen::kKind:
            return "overview";
        case TrainingSelectScreen::kKind:
            return "training_select";
        case OptionsScreen::kKind:
            return "options";
        case MovieScreen::kKind:
            return "movie";
        default:
            return "";
    }
}

mods::MenuDebriefing menu_debriefing(const mission::MissionResult& result, const ScreenHost& screens) {
    mods::MenuDebriefing m{
        mission::outcome_text_en(result.outcome), result.level, result.soldiers_killed, result.enemies_killed, {}};
    const CampaignScreen* c = campaign_screen(screens);
    if (c && c->debriefing()) m.promotions = game::promotions(*c->debriefing(), c->career());
    return m;
}

mods::MenuCampaign menu_campaign(FrontEndContext& ctx, const ScreenHost& screens) {
    mods::MenuCampaign m;
    m.level = [&ctx] { return ctx.campaign().platoon ? ctx.campaign().level : std::string(); };
    m.training = [&ctx] { return ctx.campaign().training; };
    m.soldier = [&ctx](int slot) { return soldier_at(ctx, slot); };
    m.selected = [&screens] {
        const CampaignScreen* c = campaign_screen(screens);
        return c ? c->selected_slot() : -1;
    };
    m.points = [&ctx, &screens] {
        if (const CampaignScreen* c = campaign_screen(screens)) return c->mod_points();
        return ctx.campaign().platoon ? ctx.campaign().platoon->upgrade_points : 0;
    };
    m.researched = [&screens](int row) {
        const CampaignScreen* c = campaign_screen(screens);
        return c && c->mod_researched(row);
    };
    m.move = [&screens](int from, int to) {
        CampaignScreen* c = campaign_screen(screens);
        return c && c->mod_move(from, to);
    };
    m.equip = [&screens](int slot, int place, int type) {
        CampaignScreen* c = campaign_screen(screens);
        return c && c->mod_equip(slot, place, type);
    };
    m.research_row = [&screens](const std::string& id) {
        const CampaignScreen* c = campaign_screen(screens);
        return c ? c->mod_research_row(id) : -1;
    };
    m.research = [&screens](int row) {
        CampaignScreen* c = campaign_screen(screens);
        return c && c->mod_research(row);
    };
    m.mod_save = [&ctx, &screens]() -> std::optional<game_data::ModSave> {
        const game_data::PlatoonFile* p = saved_platoon(ctx, screens);
        if (!p) return std::nullopt;
        return game_data::mod_save_of(*p);
    };
    m.set_mod_save = [&ctx, &screens](const game_data::ModSave& save) {
        if (game_data::PlatoonFile* p = saved_platoon(ctx, screens)) game_data::apply_mod_save(save, *p);
    };
    return m;
}

// CampaignScreen: the writes of the mods

bool CampaignScreen::mod_move(int from, int to) {
    if (page_ == kPageDebriefing || !in_platoon(ctx(), from) || !in_platoon(ctx(), to) || from == to) return false;
    const std::unique_ptr<Team> team = make_team();
    if (!team || !game::move_soldier(team->soldiers, from, to, team->ctx)) return false;
    log::info("Front End: Mod: Platz %d nach %d", from, to);
    commit_team(*team);
    return true;
}

bool CampaignScreen::mod_equip(int slot, int place, int type) {
    // As on the equipment page: only there for levels that have it, and only items its lists offer.
    if (page_ == kPageDebriefing || restricted_level(ctx().campaign().level) || !in_platoon(ctx(), slot)) return false;
    const std::unique_ptr<Team> team = make_team();
    if (!team || !team->soldiers[static_cast<size_t>(slot)]) return false;
    u::Soldier& s = *team->soldiers[static_cast<size_t>(slot)];
    const auto item = static_cast<u::TypeId>(type);
    const auto offered = [item](const auto& choices) {
        return std::any_of(choices.begin(), choices.end(),
                           [item](const game::EquipChoice& c) { return c.type == item && !c.blocked; });
    };
    // The places the equipment page shows: the extra ones only while a mod opens them.
    const game::units::EquipmentRules* rules = equipment_rules();
    if (place >= u::kBasePlaces && !(rules && rules->open(place))) return false;
    if (place == mods::kSuitPlace) {
        const auto suits = game::suit_choices(s, chapter(), team->tables.attr);
        if (std::find(suits.begin(), suits.end(), item) == suits.end()) return false;
        u::assign_type(s, {item, u::sex_of_face(s.face), &team->upgrades}, team->loadout);
    } else if (u::is_weapon_place(place)) {
        const int hands = game::weapon_slot_count(s, team->loadout);
        if (place < u::kBasePlaces ? place >= hands : hands == 0) return false;
        if (team->tech().full(slot, item) ||
            !offered(game::weapon_choices(s, team->upgrades, team->ctx.it, team->loadout)) ||
            !game::equip_weapon(s, {item, place}, team->loadout))
            return false;
    } else {
        const game::TechContext tech = team->tech();
        if (!offered(game::tech_choices(s, slot, tech)) || !game::equip_tech(s, slot, {item, place}, tech))
            return false;
    }
    const std::string_view name = u::is_mod_item(item) ? u::mod_item_key(item) : team->tables.types.name_of(type);
    log::info("Front End: Mod: Platz %d, Ausrüstung %s", slot, std::string(name).c_str());
    commit_team(*team);
    return true;
}

bool CampaignScreen::mod_research(int row) {
    if (page_ != kPageDebriefing || !debrief_ || tally_.state() != game::DebriefTally::kUpgrades ||
        !tally_.upgrades() || row < 0 || row >= static_cast<int>(research().entries.size()))
        return false;
    const game_data::PlatoonFile before = debrief_->after;
    toggle_research(row);
    return debrief_->after != before;
}

bool CampaignScreen::mod_researched(int row) const {
    const auto& platoon = ctx().campaign().platoon;
    if (!debrief_ && !platoon) return false;
    const game_data::PlatoonFile& p = debrief_ ? debrief_->after : *platoon;
    return game::researched(research(), row, p, ctx().campaign_tables().types);
}

int CampaignScreen::mod_research_row(std::string_view id) const {
    return research().row_of(id);
}

int CampaignScreen::mod_points() const {
    if (debrief_) return debrief_->after.upgrade_points;
    const auto& platoon = ctx().campaign().platoon;
    return platoon ? platoon->upgrade_points : 0;
}

}  // namespace restta::ui::frontend
