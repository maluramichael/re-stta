// The marks over the fallen (ui/ingame/fallen_view.h) and the look-ups they share with the other parts.
#include "app/mission_systems.h"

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
