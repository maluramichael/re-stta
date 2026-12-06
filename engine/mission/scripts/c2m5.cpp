// Missionsskript C2M5 (Fabrik in mission/scripts/scripts.h, Klasse in mission/script_registry.h).
//
// Stand der Vorbereitung von Welle 9: Platzhalter des Pakets w9-skripte-c2. Die Fabrik liefert nullptr, bis das Skript
// geschrieben ist; der Einsatz läuft dann ohne Ziele (mission/script_registry.cpp).
#include "mission/scripts/scripts.h"

namespace restta::mission::scripts {

std::unique_ptr<MissionScript> make_c2m5() { return nullptr; }

}  // namespace restta::mission::scripts
