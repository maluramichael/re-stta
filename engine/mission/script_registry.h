// Registrierung der Missionsskripte je Klasse (Leveltabelle +0x00 script_class; docs/engine/ki-missionen.md 3.1
// Schritt 9 und 3.5; Paket w6-missionsskript).
//
// Im Original trägt tables_register_all_4ed8e0 je Level einen Tabelleneintrag ein (table_entry_init(id, handler,
// size), z.B. table_entry_init_id05_4e6ac0: Klasse 5, c1m1a_message_4e6b20, 0x90 Byte). fn_4edb00 legt die Instanz an,
// wenn die Klasse registriert ist (table_500_find_by_key_5382c0) und table_58cd38_entry(2)->+4 passt; sonst bleibt
// 0x5b7ec8 leer, die Mission bekommt 0x926 mit 1 (send_926_4f0cd0) und die Eingabe wird gesperrt
// (set_input_locked_52cfe0(1)). Eine Logzeile schreibt das Original dabei nicht.
#pragma once

#include "mission/script.h"

#include <memory>
#include <string_view>

namespace restta::mission {

// Klassen mit Skript (bisher nur C1M1A).
inline constexpr int kScriptClassC1M1A = 5;  // table_entry_init_id05_4e6ac0

// Neues Skript der Klasse; nullptr, wenn die Klasse nicht registriert ist (dann eine eigene Logzeile, siehe .cpp;
// der Einsatz läuft ohne Ziele).
std::unique_ptr<MissionScript> make_script(int script_class);
// Ist für die Klasse ein Skript registriert (Levelauswahl färbt im Original danach, level_select_list_draw_52a280)?
bool script_registered(int script_class);
// Name des Skripts der Klasse ("C1M1A"), leer ohne.
std::string_view script_name(int script_class);

}  // namespace restta::mission
