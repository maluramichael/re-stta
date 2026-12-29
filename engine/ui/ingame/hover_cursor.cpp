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

}  // namespace

HoverTarget hover_target(const units::UnitList& list, const WorldPicker& picker, int x, int y) {
    HoverTarget t;
    t.unit = kind_of(list.find(picker.unit_at(x, y)));
    t.selection = !list.selected().empty();
    t.ground = click_moves(t) && picker.ground_at(x, y).has_value();
    return t;
}

int hover_cursor_shape(const HoverTarget& t) {
    if (click_moves(t)) return t.ground ? kCursorMove : kCursorMoveBlocked;
    switch (t.unit) {
        case HoverTarget::Unit::Usable:
            return kCursorHand;
        case HoverTarget::Unit::Selectable:
            return kCursorSelect;
        case HoverTarget::Unit::Own:
            return kCursorSelectBlocked;
        case HoverTarget::Unit::Enemy:
            return t.selection ? kCursorAttack : kCursorDefault;
        case HoverTarget::Unit::None:
            break;
    }
    return kCursorDefault;
}

}  // namespace restta::ui::ingame
