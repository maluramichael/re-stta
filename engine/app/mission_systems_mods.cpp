// Lua mods of a mission: what they see and may call (mods/mod_scripts.h), and tables/support.csv.
#include "app/debug_console.h"
#include "app/mission_mods.h"
#include "app/mission_systems.h"
#include "core/log.h"
#include "game/research.h"
#include "render/projection.h"
#include "render/scene_state.h"
#include "ui/mod_layer.h"

#include <utility>

namespace restta::app {

namespace units = game::units;

mods::SupportCounts MissionSystems::mod_support() const {
    return services_.mods ? mods::support_for(*services_.mods, scene_.map_name()) : mods::SupportCounts{};
}

// support.* of the mod scripts: the same calls and limits as the player's buttons.
mods::ModSupport MissionSystems::make_mod_support() {
    mods::ModSupport s;
    s.air_strikes_left = [this] { return airstrikes_ ? airstrikes_->left() : 0; };
    s.medevacs_left = [this] { return medevac_ ? medevac_->supply() : 0; };
    s.air_strike = [this](units::UnitId caller, float x, float y) {
        if (!airstrikes_) return false;
        if (caller == units::kNoUnit)
            rt_.units().for_each([&](const units::Unit& u) {
                if (caller == units::kNoUnit && u.alive() && airstrikes_->ready(u)) caller = u.id;
            });
        const auto height = ground()(x, y);
        return height && airstrikes_->order(rt_.units(), caller, {x, y, *height});
    };
    s.medevac = [this](units::UnitId body) { return medevac_ && medevac_->call(rt_.units(), body); };
    return s;
}

// The combat values of the mods into the systems of the mission; without a mod they keep their own constants.
void MissionSystems::apply_mod_combat() {
    if (!services_.mods || !mods_) return;
    const game::CombatRules& r = services_.mods->combat;
    mods_->pairs = r.damage;
    weapons_->set_rules(r);
    specialists_->set_rates(r.heal_per_second, r.repair_per_second, r.treat_range);
    movement_->set_treat_range(r.treat_range);
    mines_->set_shape(r.mine_line_width, r.mine_scatter, r.mine_trigger);
    cloaks_->set_timing(r.cloak_seconds, r.cloak_recharge);
    medevac_->set_times(r.fallen_seconds, r.medevac_boat_seconds);
    tech_.psychic->set_ranges(r.sense_range, r.control_range, r.shadow_range);
    tech_.nova->set_radius(r.nova_radius);
}

void MissionSystems::apply_mod_research() {
    const auto& platoon = scene_.platoon();
    if (!services_.mods || !platoon) return;
    const auto cells = game::research_cells(services_.mods->research, platoon->file, catalog_);
    if (cells.empty()) return;
    const auto base = services_.files->read_text(mods::kAttrTablePath);  // with the cells of the data mods
    if (!base) return;
    auto patched = units::parse_db_attr(mods::patch_attr_table(*base, cells));
    if (!patched) {
        log::warn("Mod research: st_db_attr: %s", patched.error().c_str());
        return;
    }
    attr_ = patched.take();
    log::info("Mod research: %zu attribute cells", cells.size());
}

void MissionSystems::start_mod_scripts() {
    if (!services_.mods || services_.mods->mods.empty()) return;
    mods::ModMission m{rt_.units(), rt_.commands(), scene_.map_name(), {}, {}, &soldiers_};
    m.screen = [this](vec3 p) -> std::optional<std::pair<int, int>> {
        const world::CameraView* view = scene_.last_view();
        if (!view) return std::nullopt;
        std::string ignored;
        const auto point = world_to_screen(*view, p, ignored);
        if (!point) return std::nullopt;
        return std::pair<int, int>{point->x, point->y};
    };
    if (const render::Renderer* r = services_.renderer)
        m.screen_size = [r]() {
            return std::pair<int, int>{r->display().logical_width(), r->display().logical_height()};
        };
    m.support = make_mod_support();
    m.hud_scale = [this] { return hud_ ? hud_->scale().factor : 1.0f; };
    const auto save = std::make_shared<game_data::ModSave>();
    if (const auto& platoon = scene_.platoon()) *save = game_data::mod_save_of(platoon->file);
    rt_.set_mod_save(save);  // to the debriefing with the result
    m.save = save.get();
    m.career = &services_.mods->career;
    mod_scripts_ = std::make_unique<mods::ModScripts>(*services_.mods, std::move(m), rt_.seed());
    log::info("Mod-Skripte: %zu laufen, %zu gestoppt", mod_scripts_->running(), mod_scripts_->stopped());
    mod_scripts_->mission_start();
}

input::InputFrame mod_input(mods::ModScripts* scripts, const input::InputFrame& in, const MissionSystemsServices& s) {
    if (!scripts) return in;
    const bool taken = scripts->ui().pointer(ui::mod_pointer(in));
    if (const std::string* tip = scripts->ui().tooltip_update(); tip && s.set_tooltip) s.set_tooltip(*tip);
    return taken ? ui::without_left_button(in) : in;
}

void queue_mod_previews(const mods::ModScripts* scripts, const MissionSystemsServices& s,
                        const units::PlatoonSoldiers* soldiers) {
    if (!scripts || !soldiers || !s.queue_previews) return;
    s.queue_previews(scripts->draws(), [soldiers](int slot) -> std::optional<units::Soldier> {
        if (slot < 0 || static_cast<size_t>(slot) >= soldiers->size()) return std::nullopt;
        return (*soldiers)[static_cast<size_t>(slot)];
    });
}

}  // namespace restta::app
