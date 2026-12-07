// Typkatalog der Exe (0x58e9f0, 214 Einträge zu 32 Byte) und seine Umsetzung von game_data::UnitTypeLookup
// (docs/engine/objekte-einheiten.md 2.7, Arbeitspaket E1; Exe-Tabellen nach architektur.md 15).
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-typkatalog (game/units/type_catalog.cpp und die
// Daten in game/units/type_catalog_table.cpp, Datentest gegen die Exe). Dateiparser (Spielstand, interface.txt) kennen
// nur game_data::UnitTypeLookup; die Engine reicht ihnen einen TypeCatalog.
//
// Kategorien nach Index (aus den Namen, objekte-einheiten.md 2.7): 0 bis 12 Munition, 13 bis 28 Bugs, 29 bis 71
// Kulisse, 72 bis 91 Geschosse, 92 bis 109 Anzüge, 110 bis 142 Terraner, 143 bis 200 Waffen, 201 Fahrzeug,
// 202 Kamera, 203 bis 209 Technik, 210 Munition, 211 bis 213 Terraner.
#pragma once

#include "game/units/unit_types.h"
#include "game_data/unit_type_lookup.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace restta::game::units {

struct TypeEntry {
    std::string_view name;             // +0x00 "ST_UNIT_TYPE_..." (Schlüssel in .plt und interface.txt)
    int32_t class_id = 0;              // +0x04 Index in die Klassentabelle 0x869f3c (table_entry_set_537960)
    std::string_view model;            // +0x08 Modellkürzel; leer bei Nullzeiger
    uint32_t mount_bits = 0;           // +0x0c Tragepunktbits
    TypeId default_weapon = kNoType;   // +0x10 Vorgabewaffe (Typindex oder -1)
    TypeId default_weapon2 = kNoType;  // +0x14 zweite Vorgabewaffe
    TypeId default_tech = kNoType;     // +0x18 Vorgabetechnik
    TypeId default_tech2 = kNoType;    // +0x1c zweite Vorgabetechnik
};

// Die kTypeCount Einträge, Index = TypeId (Paket w4-typkatalog).
std::span<const TypeEntry> type_table();

class TypeCatalog final : public game_data::UnitTypeLookup {
public:
    // table: in der Engine type_table(), im Test eine eigene Tabelle.
    explicit TypeCatalog(std::span<const TypeEntry> table);

    // Ohne Groß-/Kleinschreibung wie die Suche des Originals (Regel und Adresse belegt w4-typkatalog); nullopt, wenn
    // unbekannt. "NULL" ist Sache des Aufrufers (unit_type_lookup.h).
    std::optional<int> index_of(std::string_view name) const override;
    std::string_view name_of(int index) const override;

    const TypeEntry* entry(int index) const;  // nullptr außerhalb der Tabelle
    std::span<const TypeEntry> entries() const { return table_; }

private:
    std::span<const TypeEntry> table_;
};

}  // namespace restta::game::units
