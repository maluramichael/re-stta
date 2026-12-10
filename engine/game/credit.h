// Gutschrift für die Nachbesprechung in Unit::credit (#3251, docs/engine.md).
#pragma once

#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"

namespace restta::game {

// send_235_42df10: Erfahrung nach dem Typ des Opfers; ein Wanzenloch zählt eigens (und nicht als Abschuss).
void credit_kill(units::Unit& shooter, units::TypeId victim, units::TypeId source, const units::AttrTable& attr);

// entry_d9_message_4526a0 (0x428), einmal je Netz: ein Gefangener und Erfahrung nach id_value_453770 für den Schützen.
void credit_capture(units::UnitList& units, CaptureState& c);

}  // namespace restta::game
