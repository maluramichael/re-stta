// Missionsskript C1M1B (Fabrik in mission/scripts/scripts.h, Klasse in mission/script_registry.h).
//
// Stand der Vorbereitung von Welle 7: Platzhalter des Pakets w7-skripte-training. Die Fabrik liefert nullptr, bis das Skript
// geschrieben ist; der Einsatz läuft dann ohne Ziele (mission/script_registry.cpp).
#include "mission/scripts/scripts.h"

namespace restta::mission::scripts {

std::unique_ptr<MissionScript> make_c1m1b() { return nullptr; }

}  // namespace restta::mission::scripts
