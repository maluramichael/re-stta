// Missionsskript C3M2 (Fabrik in mission/scripts/scripts.h, Klasse in mission/script_registry.h).
//
// Stand der Vorbereitung von Welle 9: Platzhalter des Pakets w9-skripte-c3. Die Fabrik liefert nullptr, bis das Skript
// geschrieben ist; der Einsatz läuft dann ohne Ziele (mission/script_registry.cpp).
#include "mission/scripts/scripts.h"

namespace restta::mission::scripts {

std::unique_ptr<MissionScript> make_c3m2() { return nullptr; }

}  // namespace restta::mission::scripts
