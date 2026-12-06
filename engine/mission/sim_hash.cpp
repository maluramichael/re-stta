// Prüfsumme des Spielzustands (Kopf in sim_hash.h). Platzhalter der Vorbereitung von Welle 9: liefert 0. Umsetzung
// w9-zeitraffer.
#include "mission/sim_hash.h"

namespace restta::mission {

uint64_t sim_hash(const game::units::UnitList& /*units*/, uint32_t /*rng_state*/, uint64_t /*events_total*/) {
    return 0;
}

}  // namespace restta::mission
