// UnitDrawer::model_key: keep it in step with model_path in unit_draw.cpp.
#include "game/units/unit_draw.h"

namespace restta::game::units {

uint64_t UnitDrawer::model_key(const Unit& u) const {
    uint64_t key = static_cast<uint16_t>(u.type);
    key |= uint64_t{static_cast<uint8_t>(u.kind)} << 16;
    key |= uint64_t{u.alive()} << 24;
    key |= uint64_t{static_cast<uint8_t>(u.anim)} << 25;  // destroyed structures (dying)
    if (u.type == kBugholeType) {
        if (const std::optional<BugholeDraw> d = bughole_draw(u)) {
            key |= uint64_t{static_cast<uint8_t>(d->phase)} << 40;
            key |= uint64_t{static_cast<uint8_t>(d->shape)} << 48;
        }
    }
    return key;
}

}  // namespace restta::game::units
