// Auflösung der Einheiten-Typnamen (ST_UNIT_TYPE_*) zu Indizes 0..213 und zurück.
//
// Dateiformate (Spielstand .plt, interface.txt, placement.txt) führen Typnamen als Text. Ihre Parser lassen sie Text;
// aufgelöst wird über diese Schnittstelle, die das Einheiten-Subsystem bereitstellt (Typkatalog, im Original Tabelle
// 0x58e9f0, 214 Einträge zu 32 Byte; docs/engine/objekte-einheiten.md 2.7). So hängen Dateiparser nicht an der
// Spiellogik (Entscheidung docs/engine/architektur.md).
//
// Woher der Katalog kommt (eigene Tabelle im Repo oder zur Laufzeit aus der installierten Exe), entscheidet der
// Auftraggeber; bis dahin ist das Paket für den Katalog gesperrt, Tests nutzen eine Attrappe.
#pragma once

#include <optional>
#include <string_view>

namespace restta::game_data {

inline constexpr int kUnitTypeCount = 214;

class UnitTypeLookup {
public:
    virtual ~UnitTypeLookup() = default;
    // Ohne Groß-/Kleinschreibung; nullopt, wenn unbekannt. "NULL" steht in Spielständen für "keiner" und ist
    // Sache des Aufrufers.
    virtual std::optional<int> index_of(std::string_view name) const = 0;
    // Leer, wenn der Index außerhalb 0..kUnitTypeCount-1 liegt.
    virtual std::string_view name_of(int index) const = 0;

protected:
    UnitTypeLookup() = default;
    UnitTypeLookup(const UnitTypeLookup&) = default;
    UnitTypeLookup& operator=(const UnitTypeLookup&) = default;
    UnitTypeLookup(UnitTypeLookup&&) = default;
    UnitTypeLookup& operator=(UnitTypeLookup&&) = default;
};

}  // namespace restta::game_data
