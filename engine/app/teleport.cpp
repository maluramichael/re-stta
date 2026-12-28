#include "app/teleport.h"

#include "game/debriefing.h"
#include "game/platoon_setup.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/promote_table.h"
#include "game/units/rank_table.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"
#include "game_data/platoon_layout.h"
#include "ui/frontend/frontend_table.h"

#include <algorithm>
#include <ctime>

namespace restta::app {

namespace {

namespace units = game::units;

constexpr int kTopRank = units::kSuitRankCount - 1;

// The tables a platoon needs, from the installation. They point into each other: not copyable.
struct Tables {
    units::AttrTable attr;
    units::PromoteTable promote;
    units::LoadoutCatalog catalog = units::loadout_catalog(units::type_table());
    units::TypeCatalog types{units::type_table()};
};

// Index of the training button of this level (TR_1 to TR_4), -1 for a level of the campaign.
int training_button(std::string_view level) {
    const auto names = mission::training_levels();
    for (size_t i = 0; i < names.size(); ++i)
        if (files::iequals(names[i], level)) return static_cast<int>(i);
    return -1;
}

// What building the squad of one jump reads.
struct Jump {
    const files::FileSystem& fs;
    const Tables& t;
    const mission::LevelEntry& level;
    const game::PlatoonRules* rules;
    Diagnostics* diag;
};

Result<game_data::PlatoonFile> new_platoon(const Jump& jump, const game_data::LocaleTable& locale, uint32_t seed) {
    const auto& [fs, t, level, rules, diag] = jump;
    const units::NameFile names = units::NameFile::load(fs);
    const units::PresetContext ctx{t.attr, t.promote, t.catalog, t.types,
                                   units::installation_name_source(names, locale)};
    MsvcRand rng(seed);
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
    if (const std::tm* lt = std::localtime(&now)) tm = *lt;
    const units::PresetRun run{ctx, rng, diag};
    if (const int button = training_button(level.name); button >= 0)
        return units::new_platoon_from_preset(ui::frontend::kTrainingPresets[static_cast<size_t>(button)], run, tm);
    units::PlatoonTemplate block;
    block.lieutenant = "Tester";
    block.platoon_name = "Teleporter";
    block.profile = 2;  // the first face of the new platoon screen
    return units::new_platoon_from_template(block, run, tm);
}

// Every soldier at the top rank, every upgrade, outside the training the best suit of the chapter.
void give_everything(units::PlatoonSoldiers& soldiers, game_data::PlatoonFile& platoon, const Tables& t,
                     const mission::LevelEntry& level) {
    platoon.upgrades.clear();
    for (const units::UpgradeEntry& e : units::upgrade_table())
        if (units::valid_type(e.base)) platoon.upgrades.emplace_back(t.types.name_of(e.base));
    const units::PlatoonUpgrades upgrades = game::platoon_upgrades(platoon, t.types);
    const units::LoadoutContext loadout{t.attr, t.catalog, {}};
    for (auto& s : soldiers) {
        if (!s) continue;
        if (s->rank < kTopRank) {
            s->experience = std::max(s->experience, units::first_level_of_rank(kTopRank).xp_threshold);
            units::apply_ranks(*s, kTopRank, t.promote);
        }
        const std::vector<units::TypeId> suits = training_button(level.name) < 0
                                                     ? game::suit_choices(*s, level.campaign, t.attr)
                                                     : std::vector<units::TypeId>{};
        if (suits.empty())
            (void)units::revalidate_equipment(*s, &upgrades, loadout);
        else
            (void)units::assign_type(*s, {suits.back(), units::sex_of_face(s->face), &upgrades}, loadout);
    }
}

bool has_strike_team(const units::PlatoonSoldiers& soldiers) {
    const std::vector<int> slots = soldiers.layout.strike_slots();
    return std::any_of(slots.begin(), slots.end(),
                       [&](int slot) { return soldiers[static_cast<size_t>(slot)].has_value(); });
}

// AutoSelect of the Platoon Setup: fills the strike team up to the limits of the level, with what it demands.
void fill_strike_team(units::PlatoonSoldiers& soldiers, const game_data::PlatoonFile& platoon, const Jump& jump) {
    const auto& [fs, t, level, rules, diag] = jump;
    const auto mi = game_data::load_mission_interface(fs, level.name);
    const game_data::InterfaceTable it =
        mi ? game_data::resolve_mission_interface(*mi, t.types) : game_data::InterfaceTable{};
    const units::LoadoutContext loadout{t.attr, t.catalog, {}};
    const units::PlatoonUpgrades upgrades = game::platoon_upgrades(platoon, t.types);
    const game::SquadSize squad =
        ui::frontend::squad_size(level.name, rules, {game_data::kTrooperSlotCount, game_data::kSpecialistSlotCount});
    game::auto_select(soldiers, {loadout, it, upgrades, squad.troopers, squad.specialists}, diag);
}

}  // namespace

std::vector<const mission::LevelEntry*> teleport_levels(const files::FileSystem& fs) {
    std::vector<const mission::LevelEntry*> out;
    for (const mission::LevelEntry& e : mission::level_table())
        if (fs.is_dir("missions/" + std::string(e.name))) out.push_back(&e);
    return out;
}

std::string teleport_label(const mission::LevelEntry& level, const game_data::LocaleTable& locale) {
    std::string out(level.name);
    if (level.title_line >= 0) {
        const std::string_view title = locale.line(level.title_line);
        if (!title.empty()) out += "  " + std::string(title);
    }
    return out;
}

Result<MissionPlatoon> teleport_platoon(const files::FileSystem& fs, const game_data::LocaleTable& locale,
                                        const TeleportRequest& req, Diagnostics* diag) {
    auto attr = units::load_db_attr(fs, diag);
    if (!attr) return Error{attr.error()};
    auto promote = units::load_promote(fs, diag);
    if (!promote) return Error{promote.error()};
    const Tables t{attr.take(), promote.take()};

    const Jump jump{fs, t, req.level, req.rules, diag};
    const bool training = training_button(req.level.name) >= 0;
    const int slot = training ? game_data::kSlotTraining : game_data::kSlotInPlay;
    MissionPlatoon out;
    bool carried = false;
    if (req.kit == TeleportKit::Carried) {
        // A training platoon belongs to its level (training.plt is rewritten by every training button).
        if (auto plt = game_data::load_platoon(fs, slot, diag);
            plt && (!training || files::iequals(plt->current_level, req.level.name))) {
            out.file = plt.take();
            out.source = std::string(game_data::platoon_path(slot)) + " (teleporter)";
            carried = true;
        }
    }
    if (!carried) {
        auto made = new_platoon(jump, locale, req.seed);
        if (!made) return Error{made.error()};
        out.file = made.take();
        out.from_preset = true;
        out.source = req.kit == TeleportKit::Everything ? "teleporter, everything" : "teleporter, new game";
    }
    out.file.current_level = std::string(req.level.name);

    const units::PlatoonRead read{nullptr, req.rules ? req.rules->layout : game_data::PlatoonLayout{}};
    units::PlatoonSoldiers soldiers = units::soldiers_from_platoon(out.file, t.types, diag, read);
    if (req.kit == TeleportKit::Everything) give_everything(soldiers, out.file, t, req.level);
    // A training platoon comes with its team; a new campaign platoon has only the lieutenant until AutoSelect.
    if (!training && (!carried || !has_strike_team(soldiers))) fill_strike_team(soldiers, out.file, jump);
    units::soldiers_to_platoon(soldiers, out.file, {t.types, units::face_is_female, diag});
    return out;
}

}  // namespace restta::app
