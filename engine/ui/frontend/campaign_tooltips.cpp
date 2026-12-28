// Tooltips of the campaign screen that name what a button shows: the items of the equipment page
// (campaign_equipment_message_522140, message 0x82e) and the soldiers in the slots of the strike team and the
// reserve (0x520b60, 0x5201d0), and the rows of a further research page. Every other button keeps the line of the
// locale for its id.
#include "game_data/platoon_layout.h"
#include "ui/career_view.h"
#include "ui/frontend/campaign.h"

#include <string>

namespace restta::ui::frontend {

namespace {

constexpr int kLineCarrying = 0x404;   // " Carrying a %s as main weapon."
constexpr int kLineEmptySlot = 0x405;  // "Drag a trooper into this empty slot."

}  // namespace

void CampaignScreen::on_widget(const WidgetEvent& e) {
    if (e.type == UiEvent::Pointer && e.widget) {
        if (const std::optional<std::string> tip = slot_tooltip(e.widget->id)) {
            ctx().host().set_tooltip(*tip);
            return;
        }
    }
    FrontEndScreen::on_widget(e);
}

std::string CampaignScreen::item_name(int type) const {
    // locale_get_string_offset(0, type): the line of the type. A device of a mod has its own name.
    const game::units::EquipmentRules* rules = equipment_rules();
    if (const game::units::ModDevice* d = rules ? rules->device(static_cast<game::units::TypeId>(type)) : nullptr)
        return table_text(ctx().host().locale(), d->name);
    return std::string(ctx().line(type + 1));
}

int CampaignScreen::shown_item(int button) const {
    if (button >= kEquipSuit1 && button < kEquipSuit1 + 7)
        return suit_shown_[static_cast<size_t>(button - kEquipSuit1)];
    if (button >= kEquipWeapon1 && button < kEquipWeapon1 + 3)
        return weapon_shown_[static_cast<size_t>(button - kEquipWeapon1)];
    if (button >= kEquipTech1 && button < kEquipTech1 + 3)
        return tech_shown_[static_cast<size_t>(button - kEquipTech1)];
    if (const int place = place_of_button(button); place >= 0) return equip_shown_[static_cast<size_t>(place)];
    return -1;
}

std::optional<std::string> CampaignScreen::slot_tooltip(int button) const {
    if (const int type = page_ == kPageEquip ? shown_item(button) : -1; type >= 0) return item_name(type);
    // The game's lines name its own rows, not the entries of a further page.
    if (button >= kUpgrade0 && button <= kUpgrade13 && upgrade_page_ > 0) {
        const int row = upgrade_page_ * (kUpgrade13 - kUpgrade0 + 1) + (button - kUpgrade0);
        if (row < static_cast<int>(research().entries.size())) return research_name(row);
    }
    int slot = -1;
    if (button >= kStrikeSlot1 && button <= kStrikeSlot21) slot = game_data::strike_slot(button - kStrikeSlot1);
    if (button >= kRosterSlot1 && button <= kRosterSlot36) slot = button - kRosterSlot1;
    const auto& platoon = ctx().campaign().platoon;
    if (slot < 0 || !platoon) return std::nullopt;
    const auto& unit = platoon->units[static_cast<size_t>(slot)];
    if (!unit) return std::string(ctx().line(kLineEmptySlot));
    std::string tip =
        rank_title(ctx().host().locale(), {kLineRankBase}, game::career_rank(*unit, ctx().career()), ctx().career()) +
        " " + unit->name;
    const std::optional<int> weapon = ctx().campaign_tables().types.index_of(unit->type_names[3]);
    if (weapon) tip += format_line(ctx().line(kLineCarrying), item_name(*weapon));
    return tip;
}

}  // namespace restta::ui::frontend
