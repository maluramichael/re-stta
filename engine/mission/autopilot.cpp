// Autopilot (Kopf in autopilot.h). Platzhalter der Vorbereitung von Welle 9: meldet keine Befehle an. Umsetzung
// w9-autopilot.
#include "mission/autopilot.h"

#include <utility>

namespace restta::mission {

Autopilot::Autopilot(game::units::UnitList& units, CommandSink& sink, game::EventQueue& events,
                     const nav::NavMesh* mesh, GroundFn ground, bool dev)
    : units_(units), sink_(sink), events_(events), mesh_(mesh), ground_(std::move(ground)), dev_(dev) {}

void Autopilot::register_debug(debug::Registry& /*reg*/) {}

}  // namespace restta::mission
