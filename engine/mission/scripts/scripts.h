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
// ENDGAME (Leveltabelle +0x00 = 29 = 0x1d) hat im Original kein Skript: tables_register_all_4ed8e0 trägt nach Klasse 4
// und drei Klassen der Oberfläche (register_entry_34_52b990, table_entry_register_35_530d20, register_entry_33_52ca20)
// nur die Skriptklassen 5 bis 0x1c ein (letzte table_entry_init_id1c_4e55a0); fn_4edb00 findet Klasse 0x1d nicht und
// schickt 0x926 mit 1 (Befund der Vorbereitung von Welle 9, architektur.md 16).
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

}  // namespace restta::mission::scripts
