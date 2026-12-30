#include "ui/ingame/hover_cursor.h"

#include "ui/cursor.h"
#include "ui/ingame/gestures.h"

namespace restta::ui::ingame {

namespace units = game::units;

namespace {

HoverTarget::Unit kind_of(const units::Unit* u) {
    if (!u || !u->alive()) return HoverTarget::Unit::None;
    if (u->has(units::UnitUsable)) return HoverTarget::Unit::Usable;
    if (selectable(*u)) return HoverTarget::Unit::Selectable;
    return units::allegiance(*u) == units::Side::Human ? HoverTarget::Unit::Own : HoverTarget::Unit::Enemy;
}

// The click goes to the ground, past a unit of the own side that cannot be selected.
bool click_moves(const HoverTarget& t) {
    return t.selection && (t.unit == HoverTarget::Unit::None || t.unit == HoverTarget::Unit::Own);
}

bool own(const HoverTarget& t) {
    return t.unit == HoverTarget::Unit::Selectable || t.unit == HoverTarget::Unit::Own;
}

bool foreign(const HoverTarget& t) {
    return t.unit == HoverTarget::Unit::Enemy;
}

int either(bool allowed, int shape, int blocked) {
    return allowed ? shape : blocked;
}

struct Shapes {
    int allowed;
    int blocked;
};

// The two tables of the original (0x566810, 0x566898).
Shapes shapes_of(HoverMode mode) {
    switch (mode) {
        case HoverMode::Move:
            return {kCursorMove, kCursorMoveBlocked};
        case HoverMode::Attack:
        case HoverMode::TechOnUnit:
        case HoverMode::TechOnGround:
            return {kCursorAttack, kCursorAttackBlocked};
        case HoverMode::Guard:
            return {kCursorGuard, kCursorGuardBlocked};
        case HoverMode::Heal:
            return {kCursorHeal, kCursorHealBlocked};
        case HoverMode::Repair:
            return {kCursorRepair, kCursorRepairBlocked};
        case HoverMode::ControlMind:
            return {kCursorControlMind, kCursorControlMindBlocked};
        case HoverMode::LayMines:
            return {kCursorLayMines, kCursorLayMinesBlocked};
        case HoverMode::Medevac:
            return {kCursorMedevac, kCursorMedevacBlocked};
        case HoverMode::Airstrike:
            return {kCursorAirstrike, kCursorAirstrikeBlocked};
        case HoverMode::PickUpBug:
            return {kCursorPickUpBug, kCursorPickUpBugBlocked};
        case HoverMode::MicroRocket:
            return {kCursorMicroRocket, kCursorMicroRocketBlocked};
        case HoverMode::Artillery:
            return {kCursorArtillery, kCursorArtilleryBlocked};
        case HoverMode::Waypoints:
            return {kCursorWaypoint, kCursorWaypointBlocked};
        case HoverMode::Normal:
            break;
    }
    return {kCursorDefault, kCursorDefault};
}

// Does the target fit the command?
bool fits(const HoverTarget& t) {
    switch (t.mode) {
        case HoverMode::Move:
        case HoverMode::LayMines:
        case HoverMode::TechOnGround:
        case HoverMode::Waypoints:
            return t.ground;
        case HoverMode::Guard:
        case HoverMode::Heal:
        case HoverMode::Repair:
            return own(t);
        case HoverMode::Medevac:
            return t.unit == HoverTarget::Unit::Fallen;
        case HoverMode::Airstrike:
            return t.ground || foreign(t);
        default:  // Attack, ControlMind, PickUpBug, TechOnUnit, the shots
            return foreign(t);
    }
}

// Micro Rocket and Artillery also shoot at a point of the ground.
bool attacks_ground(const HoverTarget& t) {
    const bool shot = t.mode == HoverMode::MicroRocket || t.mode == HoverMode::Artillery;
    return shot && t.ground && !foreign(t);
}

int normal_shape(const HoverTarget& t) {
    if (click_moves(t)) return either(t.ground, kCursorMove, kCursorMoveBlocked);
    switch (t.unit) {
        case HoverTarget::Unit::Selectable:
            return kCursorSelect;
        case HoverTarget::Unit::Own:
            return kCursorSelectBlocked;
        case HoverTarget::Unit::Enemy:
            return either(t.selection, kCursorAttack, kCursorDefault);
        case HoverTarget::Unit::Usable:
        case HoverTarget::Unit::Fallen:
        case HoverTarget::Unit::None:
            break;
    }
    return kCursorDefault;
}

}  // namespace

HoverMode hover_mode(PendingCommand pending, SpecialCommand special, bool tech_on_unit) {
    switch (pending) {
        case PendingCommand::None:
            return HoverMode::Normal;
        case PendingCommand::Move:
            return HoverMode::Move;
        case PendingCommand::Attack:
            return HoverMode::Attack;
        case PendingCommand::Guard:
            return HoverMode::Guard;
        case PendingCommand::Waypoints:
            return HoverMode::Waypoints;
        case PendingCommand::Tech:
            return tech_on_unit ? HoverMode::TechOnUnit : HoverMode::TechOnGround;
        case PendingCommand::Special:
            break;
    }
    switch (special) {
        case SpecialCommand::Heal:
            return HoverMode::Heal;
        case SpecialCommand::Repair:
            return HoverMode::Repair;
        case SpecialCommand::ControlMind:
            return HoverMode::ControlMind;
        case SpecialCommand::LayMines:
            return HoverMode::LayMines;
        case SpecialCommand::Medevac:
            return HoverMode::Medevac;
        case SpecialCommand::Airstrike:
            return HoverMode::Airstrike;
        case SpecialCommand::MicroRocket:
            return HoverMode::MicroRocket;
        case SpecialCommand::Artillery:
            return HoverMode::Artillery;
        default:  // the others act at once (special_aim)
            return HoverMode::Normal;
    }
}

HoverTarget hover_target(const units::UnitList& list, const WorldPicker& picker, ScreenPoint at, HoverMode mode) {
    HoverTarget t;
    t.mode = mode;
    t.unit = kind_of(list.find(picker.unit_at(at.x, at.y)));
    if (mode == HoverMode::Medevac && t.unit != HoverTarget::Unit::Usable &&
        picker.fallen_at(at.x, at.y) != units::kNoUnit)
        t.unit = HoverTarget::Unit::Fallen;
    t.selection = !list.selected().empty();
    t.ground = (mode != HoverMode::Normal || click_moves(t)) && picker.ground_at(at.x, at.y).has_value();
    return t;
}

int hover_cursor_shape(const HoverTarget& t) {
    if (t.unit == HoverTarget::Unit::Usable) return kCursorHand;
    if (t.mode == HoverMode::Normal) return normal_shape(t);
    if (attacks_ground(t)) return kCursorAttackGround;
    const Shapes shapes = shapes_of(t.mode);
    return either(fits(t), shapes.allowed, shapes.blocked);
}

int hud_cursor_shape(HoverMode mode) {
    switch (mode) {
        case HoverMode::Guard:
        case HoverMode::Heal:
        case HoverMode::Repair:
        case HoverMode::Medevac:
            return shapes_of(mode).blocked;
        default:
            return kCursorDefault;
    }
}

}  // namespace restta::ui::ingame
