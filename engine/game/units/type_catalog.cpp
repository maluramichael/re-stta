// TypeCatalog: Typnamen zu Index und zurück über eine Katalogtabelle (in der Engine type_table()).
//
// Suchregel des Originals, unit_type_index_by_name_49b890 (Nachbau src/re/game/text_49.cpp): Schleife i = 0 bis 0xd5
// über unit_type_entry 0x49b770 (0x58e9f0 + i * 32), Vergleich des Namens +0x00 mit _strcmpi (CRT 0x54e130), der erste
// Treffer gewinnt, sonst -1. _strcmpi faltet ohne gesetztes Gebietsschema (0x5caa48 == 0) nur A bis Z auf a bis z,
// alle anderen Bytes werden genau verglichen. Das Spiel ruft setlocale nicht (weder in symbols/ noch im Nachbau zu
// finden), also gilt dieser Zweig; für die Katalognamen (nur Großbuchstaben, Ziffern und '_') wäre es ohnehin gleich.
// Genutzt vom Leser des Spielstands fn_4af440 (Typnamen der Unit-Zeile, [UPGRADES]), von den Rückrufen von
// mission_interface_file_read_52b5d0 und vom Platzierungsleser (Nachbau text_48.cpp).
//
// Unterschied zum C-Text des Originals: Ein Name mit Nullbyte in der Mitte ist hier unbekannt; im Original endete der
// Text am Nullbyte. Aus Dateien kommen solche Namen nicht (sscanf %s und GetPrivateProfileStringA liefern C-Texte).
#include "game/units/type_catalog.h"

#include "core/files.h"

#include <algorithm>
#include <cstddef>

namespace restta::game::units {

TypeCatalog::TypeCatalog(std::span<const TypeEntry> table) : table_(table) {}

std::optional<int> TypeCatalog::index_of(std::string_view name) const {
    // Wie die Schleife bis 0xd6: höchstens kTypeCount Einträge, erster Treffer.
    const size_t n = std::min(table_.size(), static_cast<size_t>(kTypeCount));
    for (size_t i = 0; i < n; ++i)
        if (files::iequals(table_[i].name, name)) return static_cast<int>(i);
    return std::nullopt;
}

std::string_view TypeCatalog::name_of(int index) const {
    const TypeEntry* e = entry(index);
    return e ? e->name : std::string_view{};
}

const TypeEntry* TypeCatalog::entry(int index) const {
    if (index < 0 || index >= kTypeCount || static_cast<size_t>(index) >= table_.size()) return nullptr;
    return &table_[static_cast<size_t>(index)];
}

}  // namespace restta::game::units
