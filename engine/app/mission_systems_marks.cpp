// The marks over the units: those of the living (ui/ingame/unit_marks.h) and of the fallen (ui/ingame/fallen_view.h).
// This part only gathers what the views need.
#include "app/mission_systems.h"

#include "game_data/platoon_layout.h"
#include "render/projection.h"
#include "ui/ingame/ui_scale.h"

#include <cmath>

namespace restta::app {

namespace units = game::units;

std::optional<vec2> screen_of(const world::CameraView& cv, vec3 p, float* depth) {
    const vec3 v = transform_point(cv.world_to_view, p);
    if (!(v.z < -cv.view.near_z)) return std::nullopt;
    const render::ScreenVertex s = render::project(render::derive_terms(cv.view), v);
    if (!std::isfinite(s.x) || !std::isfinite(s.y)) return std::nullopt;
    if (depth) *depth = -v.z;
    return vec2{s.x, s.y};
}

const units::Soldier* soldier_in(const units::PlatoonSoldiers& soldiers, const units::Unit& u) {
    if (u.platoon_slot < 0 || static_cast<size_t>(u.platoon_slot) >= soldiers.size()) return nullptr;
    const std::optional<units::Soldier>& soldier = soldiers[u.platoon_slot];
    return soldier ? &*soldier : nullptr;
}

int shown_rank(const units::Soldier& s, const mods::ModSet* mods) {
    return units::career_rank(s.rank, s.mod_data, mods ? &mods->career : nullptr);
}

ui::ingame::MarkView MissionSystems::mark_view() const {
    using ui::ingame::MarkView;
    if (scope_open()) return MarkView::Scope;
    if (view_lock_.held() || menu_flow_.kind() == ui::ingame::MenuKind::GameOver) return MarkView::Locked;
    return spycam_open() ? MarkView::SpyCam : MarkView::World;
}

ui::ingame::UnitFacts MissionSystems::unit_facts(const units::Unit& u) const {
    ui::ingame::UnitFacts f;
    f.place = game_data::unit_strike_place(u.platoon_slot);
    if (f.place < 0) f.place = hud_->strike_slots().place_of(u.id);  // joined on the field
    if (const units::Soldier* s = soldier_in(soldiers_, u)) f.rank = shown_rank(*s, services_.mods);
    f.hud_shown = u.id == hud_->current_unit();
    if (projectiles_) {
        const units::Vitals v = projectiles_->peek_vitals(u);
        f.armour = v.armor;
        f.armour_max = v.armor_max;
    }
    if (tech_.shields && (game::raises_power_shield(u.type) || game::raises_force_shield(u.type)))
        f.store = static_cast<float>(tech_.shields->energy(u) / game::shield_store(u.type).seconds);
    if (weapons_) f.delivery_left = weapons_->delivery_left(u.id);
    return f;
}

void MissionSystems::draw_living_marks(ui::Canvas& canvas) const {
    const world::CameraView* view = scene_.follow().view_or(scene_.last_view());
    if (!view) return;
    const ui::ingame::HudScale& scale = hud_->scale();
    const ui::ingame::MarkView kind = mark_view();
    std::vector<ui::ingame::PlacedMark> marks;
    rt_.units().for_each([&](const units::Unit& u) {
        if (u.side != units::Side::Human) return;
        const ui::ingame::UnitMark mark = ui::ingame::unit_mark(u, kind, unit_facts(u));
        if (mark.empty()) return;
        const vec3 above = u.draw_position.at(draw_time_) + vec3{0.0f, 0.0f, ui::ingame::kFallenMarkHeight};
        if (const auto s = screen_of(*view, above)) marks.push_back({{s->x / scale.factor, s->y / scale.factor}, mark});
    });
    ui::ingame::ScaledCanvas hud(canvas, scale);
    ui::ingame::draw_unit_marks(hud, mark_icons_, marks);
}

void MissionSystems::draw_fallen_marks(ui::Canvas& canvas, const ui::TextRenderer& text) const {
    const world::CameraView* view = scene_.follow().view_or(scene_.last_view());
    if (!medevac_ || !view || scope_open() || spycam_open() || view_lock_.held()) return;
    const ui::ingame::HudScale& scale = hud_->scale();
    std::vector<ui::ingame::FallenMark> marks;
    for (const auto& [id, f] : medevac_->fallen()) {
        const units::Unit* u = rt_.units().find(id);
        if (!u || u->has(units::UnitHidden)) continue;
        if (const auto s = screen_of(*view, u->position + vec3{0.0f, 0.0f, ui::ingame::kFallenMarkHeight}))
            marks.push_back({{s->x / scale.factor, s->y / scale.factor}, f.fate, f.left});
    }
    ui::ingame::ScaledCanvas hud(canvas, scale);
    ui::ingame::draw_fallen(hud, text, fallen_icons_, marks);
}

}  // namespace restta::app
