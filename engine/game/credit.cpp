#include "game/credit.h"

namespace restta::game {

namespace {

// id_value_453770: Erfahrung für einen gefangenen Bug.
int32_t capture_experience(units::TypeId bug) {
    switch (bug) {
        case 0xd:
        case 0xe:
        case 0xf:
        case 0x12:
        case 0x13:
        case 0x17:
        case 0x1a:
            return 40;
        case 0x10:
        case 0x11:
        case 0x14:
        case 0x18:
        case 0x1b:
            return 20;
        default:
            return 0;
    }
}

}  // namespace

void credit_kill(units::Unit& shooter, units::TypeId victim, units::TypeId source, const units::AttrTable& attr) {
    if (victim == units::kBugholeType)
        ++shooter.credit.bugholes;
    else if (victim == 0)
        return;
    if (source == 0xc0 && victim == 0xd) {  // Scharfschützengewehr gegen Brain Bug: fest 250 (0x55c484)
        shooter.credit.experience += 250;
        return;
    }
    // Zwillingsgeschütze 0xc6 und 0xc7: ein Zehntel (0x55c33c), abgeschnitten wie ftol.
    const double factor = source == 0xc6 || source == 0xc7 ? static_cast<double>(0.1f) : 1.0;
    shooter.credit.experience += static_cast<int32_t>(factor * attr[victim].experience_value);
}

void credit_capture(units::UnitList& units, CaptureState& c) {
    units::Unit* by = units.find(c.shooter);
    if (c.credited || !by) return;
    c.credited = true;
    ++by->credit.captured;
    by->credit.experience += capture_experience(c.bug_type);
}

}  // namespace restta::game
