// Gesten der Maus im Einsatz (ui/ingame/gestures.h). Belege im Kopf des Headers.
#include "ui/ingame/gestures.h"

#include "core/log.h"
#include "ui/ingame/hud.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace restta::ui::ingame {

namespace units = game::units;

namespace {

RectF normalized(int x0, int y0, int x1, int y1) {
    return RectF{static_cast<float>(std::min(x0, x1)), static_cast<float>(std::min(y0, y1)),
                 static_cast<float>(std::max(x0, x1)), static_cast<float>(std::max(y0, y1))};
}

void selection_changed(units::UnitList& list, game::EventQueue& events) {
    events.push(game::EventKind::SelectionChanged, units::kNoUnit, units::kNoUnit,
                static_cast<int32_t>(list.selected().size()));
}

}  // namespace

bool selectable(const units::Unit& u) {
    return u.alive() && u.side == units::Side::Human && !u.has(units::UnitHidden | units::UnitNoSelect);
}

void MissionGestures::reset() {
    left_down_ = false;
    right_down_ = false;
    rotated_ = false;
    right_moved_ = 0;
}

float MissionGestures::scale() const {
    return hud_ && hud_->built() ? hud_->scale().factor : 1.0f;
}

float MissionGestures::drag_area() const {
    const float f = scale();
    return static_cast<float>(std::abs(left_x_ - left_x0_)) * static_cast<float>(std::abs(left_y_ - left_y0_)) /
           (f * f);
}

std::optional<RectF> MissionGestures::drag_rect() const {
    if (!left_down_ || drag_area() <= kClickArea) return std::nullopt;
    return normalized(left_x0_, left_y0_, left_x_, left_y_);
}

void MissionGestures::draw(Canvas& canvas, Argb colour) const {
    const std::optional<RectF> r = drag_rect();
    if (!r) return;
    const RectF uv{0, 0, 1, 1};
    const float t = std::max(1.0f, std::floor(scale() + 0.5f));
    canvas.quad(kNoTexture, RectF{r->x0, r->y0, r->x1, r->y0 + t}, uv, colour);
    canvas.quad(kNoTexture, RectF{r->x0, r->y1 - t, r->x1, r->y1}, uv, colour);
    canvas.quad(kNoTexture, RectF{r->x0, r->y0, r->x0 + t, r->y1}, uv, colour);
    canvas.quad(kNoTexture, RectF{r->x1 - t, r->y0, r->x1, r->y1}, uv, colour);
}

void MissionGestures::tick(const input::InputFrame& in, units::UnitList& list, mission::CommandSink& commands,
                           game::EventQueue& events) {
    if (in.focus_lost()) reset();
    HudContext ctx{list, commands, events};
    const bool add = in.shift() || in.ctrl();
    ctrl_ = in.ctrl();
    left_button(in.mouse(), add, ctx);
    right_button(in.mouse(), ctx);
    middle_button(in.mouse(), ctx);
}

bool MissionGestures::over_hud(int x, int y) const {
    return hud_ && hud_->over_hud(x, y);
}

void MissionGestures::left_button(const input::MouseFrame& m, bool add, HudContext& ctx) {
    // Linke Taste: Klick oder Rahmen (input_state_select_47e910).
    if (m.pressed & platform::MouseLeft) {
        left_down_ = !over_hud(m.x, m.y);  // über dem HUD gehört der Klick dem HUD (point_hit_47f430)
        left_x0_ = left_x_ = m.x;
        left_y0_ = left_y_ = m.y;
    }
    if (left_down_) {
        left_x_ = m.x;
        left_y_ = m.y;
        // Beide Tasten zoomen (input_flags_dispatch_47ec40, MissionInput); das Ziehen ist dann kein Klick und kein
        // Rahmen.
        if ((m.buttons & platform::MouseRight) && (m.buttons & platform::MouseLeft)) left_down_ = false;
    }
    if ((m.released & platform::MouseLeft) && left_down_) {
        left_down_ = false;
        if (drag_area() <= kClickArea)
            left_click(left_x_, left_y_, add, ctx);
        else
            box_select(normalized(left_x0_, left_y0_, left_x_, left_y_), add, ctx.units, ctx.events);
    }
}

void MissionGestures::right_button(const input::MouseFrame& m, HudContext& ctx) {
    // Rechte Taste: Umsehen beim Ziehen, sonst Klick beim Loslassen.
    if (m.pressed & platform::MouseRight) {
        right_down_ = !over_hud(m.x, m.y);
        rotated_ = false;
        right_moved_ = 0;
    }
    if (right_down_) {
        if (m.buttons & platform::MouseLeft) {
            rotated_ = true;  // Zoom mit beiden Tasten, kein Klick und kein Umsehen
        } else {
            right_moved_ += std::abs(m.dx) + std::abs(m.dy);
            if (!rotated_ && right_moved_ >= kRotateThreshold) {
                rotated_ = true;
                ctx.events.push(game::EventKind::CameraRotated);  // C1M1A "Mouse look" (0x4e8480)
                last_ = "umsehen";
            }
        }
    }
    if ((m.released & platform::MouseRight) && right_down_) {
        right_down_ = false;
        if (!rotated_) right_click(m.x, m.y, ctx);
        rotated_ = false;
    }
}

// input_state_select_47e910: the middle button off the HUD sends 0x727(0, 0x10) like key F, the command Artillery.
void MissionGestures::middle_button(const input::MouseFrame& m, HudContext& ctx) {
    if (!hud_ || !(m.pressed & platform::MouseMiddle) || over_hud(m.x, m.y)) return;
    hud_->on_action({input::Action::HudCommand, 0, original_special_index(SpecialCommand::Artillery)}, ctx);
}

void MissionGestures::command(const mission::Command& cmd, HudContext& ctx, const char* how) {
    if (hud_)
        hud_->issue(cmd, ctx, how);
    else
        ctx.commands.issue(cmd);
    last_ = how;
}

std::optional<mission::Command> MissionGestures::pending_command(PendingCommand pending, const ClickTarget& t) const {
    // Zeigermodus aus dem HUD (COM1, COM3, COM5): der Klick gibt den gewählten Befehl.
    const units::Unit* u = t.unit;
    mission::Command cmd;
    if (pending == PendingCommand::Move) {
        const std::optional<vec3> g = picker_.ground_at(t.x, t.y);
        if (!g) return std::nullopt;
        cmd.kind = mission::CommandKind::Move;
        cmd.point = *g;
        cmd.formation = hud_->formation();
        return cmd;
    }
    if (pending == PendingCommand::Attack) {
        if (u && u->alive() && units::allegiance(*u) != units::Side::Human) {
            cmd.kind = mission::CommandKind::Attack;
            cmd.target = t.id;
            cmd.point = u->position;
            return cmd;
        }
        const std::optional<vec3> g = picker_.ground_at(t.x, t.y);
        if (!g) return std::nullopt;
        cmd.kind = mission::CommandKind::Attack;  // on the ground: the enemy beside it or nothing (apply_command)
        cmd.point = *g;
        return cmd;
    }
    if (pending == PendingCommand::Guard && u && u->alive()) {
        cmd.kind = mission::CommandKind::Follow;
        cmd.target = t.id;
        cmd.point = u->position;
        return cmd;
    }
    return std::nullopt;
}

void MissionGestures::special_click(const ClickTarget& t, HudContext& ctx) {
    // Sonderbefehl mit Ziel (Taste oder Knopf, Aufgabe 6): der Klick gibt das Ziel; passt es nicht, bleibt der Modus.
    const units::UnitId target = hud_->wants_fallen() ? picker_.fallen_at(t.x, t.y) : t.id;
    if (hud_->give_special_target(target, picker_.ground_at(t.x, t.y), ctx)) last_ = "linksklick (Sonderbefehl)";
}

void MissionGestures::attack_or_move(const ClickTarget& t, HudContext& ctx, const ClickWords& words) {
    const units::Unit* u = t.unit;
    mission::Command cmd;
    if (u && u->alive() && units::allegiance(*u) != units::Side::Human) {
        cmd.kind = mission::CommandKind::Attack;  // rect_click_apply_47f4d0: Angriff (0x264)
        cmd.target = t.id;
        cmd.point = u->position;
        command(cmd, ctx, words.attack);
    } else if (const std::optional<vec3> g = picker_.ground_at(t.x, t.y)) {
        cmd.kind = mission::CommandKind::Move;  // Bewegung (0x266/0x283)
        cmd.point = *g;
        cmd.formation = hud_ ? hud_->formation() : -1;
        cmd.attack_move = ctrl_ && attack_move_ && attack_move_();
        command(cmd, ctx, words.move);
    }
}

void MissionGestures::left_click(int x, int y, bool add, HudContext& ctx) {
    const units::UnitId id = picker_.unit_at(x, y);
    const ClickTarget t{x, y, id, ctx.units.find(id)};
    const units::Unit* u = t.unit;
    const PendingCommand pending = hud_ ? hud_->pending() : PendingCommand::None;
    if (pending == PendingCommand::Special) {
        special_click(t, ctx);
        return;
    }
    if (pending == PendingCommand::Tech) {
        if (hud_->give_tech_target(id, picker_.ground_at(x, y), ctx)) last_ = "linksklick (Technik)";
        return;
    }
    if (pending == PendingCommand::Waypoints) {  // units under the pointer do not count, only the ground (0x47f4d0)
        if (const std::optional<vec3> g = picker_.ground_at(x, y)) {
            hud_->add_waypoint(*g, ctx);
            last_ = "linksklick wegpunkt";
        }
        return;
    }
    if (pending != PendingCommand::None) {
        if (const std::optional<mission::Command> cmd = pending_command(pending, t)) {
            hud_->clear_pending();
            command(*cmd, ctx, "linksklick (HUD-Befehl)");
        }
        return;
    }
    if (u && u->alive() && u->has(units::UnitUsable)) {
        // rect_click_apply_47f4d0: Antwortet das Ziel auf 0x24f mit Modus 3 oder 4, geht 0x22f an das Ziel, ohne
        // Befehl an die Auswahl (ein Tor lässt sich bedienen, ohne dass jemand davorsteht).
        mission::Command cmd;
        cmd.kind = mission::CommandKind::Use;
        cmd.target = id;
        cmd.point = u->position;
        command(cmd, ctx, "linksklick bedienen");
        return;
    }
    if (u && selectable(*u)) {
        if (!add) ctx.units.clear_selection();
        ctx.units.select(id);
        selection_changed(ctx.units, ctx.events);
        last_ = "auswahl " + std::to_string(id);
        return;
    }
    if (ctx.units.selected().empty()) return;
    attack_or_move(t, ctx, {"linksklick angriff", "linksklick bewegen"});
}

void MissionGestures::right_click(int x, int y, HudContext& ctx) {
    if (hud_ && hud_->pending() != PendingCommand::None) {
        hud_->clear_pending();  // wie der Rechtsklick in den Sondermodi (reset_state_9_47df50): abbrechen
        last_ = "rechtsklick bricht ab";
        return;
    }
    if (ctx.units.selected().empty()) return;
    const units::UnitId id = picker_.unit_at(x, y);
    attack_or_move({x, y, id, ctx.units.find(id)}, ctx, {"rechtsklick angriff", "rechtsklick bewegen"});
}

void MissionGestures::box_select(const RectF& r, bool add, units::UnitList& list, game::EventQueue& events) {
    std::vector<units::UnitId> ids;
    for (const units::UnitId id : picker_.units_in_rect(r)) {
        const units::Unit* u = list.find(id);
        if (u && selectable(*u) && static_cast<int>(ids.size()) < kMaxBoxUnits) ids.push_back(id);
    }
    if (!add) list.clear_selection();
    for (const units::UnitId id : ids) list.select(id);
    selection_changed(list, events);
    char buf[96];
    std::snprintf(buf, sizeof buf, "rahmen %d,%d-%d,%d: %zu", static_cast<int>(r.x0), static_cast<int>(r.y0),
                  static_cast<int>(r.x1), static_cast<int>(r.y1), ids.size());
    last_ = buf;
}

}  // namespace restta::ui::ingame
