// Platzhalter der Vorbereitung von Welle 10: weckt niemand (C1M3 und C3M4 wecken bis zur Umsetzung noch selbst).
// Umsetzung w10-wecken nach unit_order_step_41fce0 (Kopf von mission/wake.h).
#include "mission/wake.h"

namespace restta::mission {

int WakeSystem::update(game::units::UnitList& units, game::EventQueue& events, uint64_t tick) {
    (void)units;
    (void)events;
    (void)tick;
    return 0;
}

}  // namespace restta::mission
