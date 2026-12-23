// Einheitentypen: Index 0..213 in die Typtabellen des Originals (Typkatalog 0x58e9f0, 214 Einträge zu 32 Byte;
// docs/engine/objekte-einheiten.md 2.7). Gemeinsamer Typ aller Tabellen in game/units (Attribute, Waffenfaktoren,
// Ausrüstung, Soldat).
//
// Der Katalog selbst (Typnamen ST_UNIT_TYPE_* zu Index, Umsetzung von game_data::UnitTypeLookup) kommt als
// Exe-Tabelle in dieses Modul (Entscheidung 13.1, docs/engine/architektur.md 15); bis dahin gilt nur dieser Header.
// Die Zahl der Typen steht einmal in game_data/unit_type_lookup.h, weil Dateiparser in game_data sie ohne die
// Spiellogik brauchen.
#pragma once

#include "game_data/unit_type_lookup.h"

#include <cstdint>

namespace restta::game::units {

using TypeId = int16_t;
inline constexpr TypeId kNoType = -1;
// 0xd6: Schleife am Ende von unit_db_attr_load_495990, Tabelle 0x8268 = 214 * 0x9c Byte.
inline constexpr int kTypeCount = game_data::kUnitTypeCount;
static_assert(kTypeCount == 214);

constexpr bool valid_type(int32_t id) {
    return id >= 0 && id < kTypeCount;
}

// Geschlecht des Gesichts (Feld +4 in der Gesichtertabelle 0x592488): wählt den Grundtyp 122 oder 123.
enum class Sex : uint8_t { Male, Female };

constexpr Sex sex_from(bool female) {
    return female ? Sex::Female : Sex::Male;
}

}  // namespace restta::game::units
