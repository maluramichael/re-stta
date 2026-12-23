// Gemeinsame Helfer der Tests von mission/units.h (test_units.cpp, test_units_data.cpp). Anonymer Namensraum, damit
// jede Testdatei ihre eigene Kopie bekommt (architektur.md 7).
#pragma once

#include "game/units/type_catalog.h"

namespace {

// Typkatalog aus der eingebauten Typtabelle, einmal je Testdatei.
inline const restta::game::units::TypeCatalog& catalog() {
    static const restta::game::units::TypeCatalog c(restta::game::units::type_table());
    return c;
}

}  // namespace
