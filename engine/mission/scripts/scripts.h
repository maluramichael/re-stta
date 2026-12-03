// Fabriken der Missionsskripte der Welle 7 (Vorbereitung Welle 7, architektur.md 7 und 14).
//
// Eingefroren seit der Vorbereitung von Welle 7. mission/script_registry.cpp trägt die Klassen 6 bis 14 schon ein; jede
// Fabrik steht in der .cpp ihres Skripts und gehört dem Paket, das das Skript schreibt (bis dahin liefert sie nullptr,
// die Registrierung meldet dann "noch ohne Skript"):
//   make_c1m1b, make_c1m1c, make_c1m1d   mission/scripts/c1m1b.cpp, c1m1c.cpp, c1m1d.cpp   w7-skripte-training
//   make_c1m2, make_c1m3                 mission/scripts/c1m2.cpp, c1m3.cpp                w7-skripte-c1m2
//   make_c1m4, make_c1m5                 mission/scripts/c1m4.cpp, c1m5.cpp                w7-skripte-c1m4
//   make_c1m6, make_c1m7                 mission/scripts/c1m6.cpp, c1m7.cpp                w7-skripte-c1m6
// Klassen und Handler: mission/script_registry.h. C1M1A (Klasse 5) steht in mission/scripts/c1m1a.h.
#pragma once

#include "mission/script.h"

#include <memory>

namespace restta::mission::scripts {

std::unique_ptr<MissionScript> make_c1m1b();
std::unique_ptr<MissionScript> make_c1m1c();
std::unique_ptr<MissionScript> make_c1m1d();
std::unique_ptr<MissionScript> make_c1m2();
std::unique_ptr<MissionScript> make_c1m3();
std::unique_ptr<MissionScript> make_c1m4();
std::unique_ptr<MissionScript> make_c1m5();
std::unique_ptr<MissionScript> make_c1m6();
std::unique_ptr<MissionScript> make_c1m7();

}  // namespace restta::mission::scripts
