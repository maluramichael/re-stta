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
//
// Seit der Vorbereitung von Welle 9 (eingefroren): Klassen 15 bis 28 der Kapitel 2 und 3, Platzhalter in
// mission/scripts/c2m1.cpp bis c3m7.cpp:
//   make_c2m1 bis make_c2m7   mission/scripts/c2m*.cpp   w9-skripte-c2
//   make_c3m1 bis make_c3m7   mission/scripts/c3m*.cpp   w9-skripte-c3
// ENDGAME (Leveltabelle +0x00 = 29 = 0x1d) ist über tables_register_all_51aa30 (nicht tables_register_all_4ed8e0)
// registriert (table_entry_init_id1d_4ecbf0, Handler 0x4ecc50): die Endsequenz und der Abspann,
// mission/scripts/endgame.h
// (#3547). Die frühere Annahme "nicht registriert, fn_4edb00 schickt 0x926" war falsch: fn_4edb00 sucht die Klasse in
// derselben 500er-Tabelle und findet sie.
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
std::unique_ptr<MissionScript> make_c2m1();
std::unique_ptr<MissionScript> make_c2m2();
std::unique_ptr<MissionScript> make_c2m3();
std::unique_ptr<MissionScript> make_c2m4();
std::unique_ptr<MissionScript> make_c2m5();
std::unique_ptr<MissionScript> make_c2m6();
std::unique_ptr<MissionScript> make_c2m7();
std::unique_ptr<MissionScript> make_c3m1();
std::unique_ptr<MissionScript> make_c3m2();
std::unique_ptr<MissionScript> make_c3m3();
std::unique_ptr<MissionScript> make_c3m4();
std::unique_ptr<MissionScript> make_c3m5();
std::unique_ptr<MissionScript> make_c3m6();
std::unique_ptr<MissionScript> make_c3m7();
std::unique_ptr<MissionScript> make_endgame();  // Klasse 29, endgame.h

}  // namespace restta::mission::scripts
