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

// Klassen mit Skript (C1M1A seit Welle 6; die übrigen sind seit der Vorbereitung von Welle 7 eingetragen, ihre
// Fabriken in mission/scripts/scripts.h liefern nullptr, bis das Paket der Welle 7 das Skript schreibt). Handler und
// Datengröße aus tables_register_all_4ed8e0 (src/re/game/text_4e.cpp, Registrierungen in text_4b.cpp, text_4c.cpp ...).
inline constexpr int kScriptClassC1M1A = 5;  // table_entry_init_id05_4e6ac0: c1m1a_message_4e6b20, 0x90 Byte
inline constexpr int kScriptClassC1M1B = 6;  // table_entry_init_id06_4e8d90: Handler 0x4e8df0, 0x224 Byte
inline constexpr int kScriptClassC1M1C = 7;  // table_entry_init_id07_4e9ab0: Handler 0x4e9b10, 0x368 Byte
inline constexpr int kScriptClassC1M1D = 8;  // table_entry_init_id08_4eb1b0: Handler 0x4eb210, 0x74 Byte
inline constexpr int kScriptClassC1M2 = 9;   // table_register_9_4b19d0: Handler 0x4b1a30, 0x2a8 Byte
inline constexpr int kScriptClassC1M3 = 10;  // table_register_10_4b2f80: Handler 0x4b2fe0, 0x170 Byte
inline constexpr int kScriptClassC1M4 = 11;  // table_register_11_4b5400: Handler 0x4b5460, 0xf4 Byte
inline constexpr int kScriptClassC1M5 = 12;  // table_register_12_4b6cc0: Handler 0x4b6d20, 0x12c Byte
inline constexpr int kScriptClassC1M6 = 13;  // table_entry_init_id0d_4e27a0: Handler 0x4e27f0, 0x140 Byte
inline constexpr int kScriptClassC1M7 = 14;  // table_entry_set_0e_4cff50: Handler 0x4cffb0, 0x150 Byte
// Seit der Vorbereitung von Welle 9 (Fabriken in mission/scripts/scripts.h, Platzhalter liefern nullptr).
inline constexpr int kScriptClassC2M1 = 15;  // table_entry_set_0f_4caa40: Handler 0x4caaa0, 0x480 Byte
inline constexpr int kScriptClassC2M2 = 16;  // table_entry_set_10_4c2d50: Handler 0x4c2db0, 0x384 Byte
inline constexpr int kScriptClassC2M3 = 17;  // table_register_17_4bae50: Handler 0x4baeb0, 0x434 Byte
inline constexpr int kScriptClassC2M4 = 18;  // table_entry_set_12_4c5290: Handler 0x4c52f0, 0x630 Byte
inline constexpr int kScriptClassC2M5 = 19;  // table_register_19_4bdba0: Handler 0x4bdc00, 0x164 Byte
inline constexpr int kScriptClassC2M6 = 20;  // table_register_20_4b8290: Handler 0x4b82f0, 0x148 Byte
inline constexpr int kScriptClassC2M7 = 21;  // table_register_21_4bff30: Handler 0x4bffa0, 0x3bc Byte
inline constexpr int kScriptClassC3M1 = 22;  // table_entry_set_16_4d3720: Handler 0x4d3790, 0x380 Byte
inline constexpr int kScriptClassC3M2 = 23;  // table_entry_set_17_4d55a0: Handler 0x4d5600, 0x32c Byte
inline constexpr int kScriptClassC3M3 = 24;  // table_entry_set_18_4d77f0: Handler 0x4d7850, 0x210 Byte
inline constexpr int kScriptClassC3M4 = 25;  // table_entry_set_19_4dcc90: Handler 0x4dccf0, 0x458 Byte
inline constexpr int kScriptClassC3M5 = 26;  // table_entry_init_id1a_4e05e0: Handler 0x4e0640, 0xac Byte
inline constexpr int kScriptClassC3M6 = 27;  // table_entry_init_id1b_4e3e80: Handler 0x4e3ee0, 0x2a8 Byte
inline constexpr int kScriptClassC3M7 = 28;  // table_entry_init_id1c_4e55a0: Handler 0x4e5600, 0x2d4 Byte
// ENDGAME: registriert über tables_register_all_51aa30 (table_entry_init_id1d_4ecbf0: Handler 0x4ecc50, 0x48 Byte).
inline constexpr int kScriptClassEndgame = 29;

// Neues Skript der Klasse; nullptr, wenn die Klasse nicht registriert ist oder ihre Fabrik (noch) kein Skript liefert
// (dann eine eigene Logzeile, siehe .cpp; der Einsatz läuft ohne Ziele).
std::unique_ptr<MissionScript> make_script(int script_class);
// Ist für die Klasse ein Skript registriert, dessen Fabrik ein Skript liefert (Levelauswahl färbt im Original danach,
// level_select_list_draw_52a280)?
bool script_registered(int script_class);
// Name des Skripts der Klasse ("C1M1A"), leer ohne.
std::string_view script_name(int script_class);

}  // namespace restta::mission
