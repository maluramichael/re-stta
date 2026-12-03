// Registrierung der Missionsskripte (Kopf in script_registry.h).
#include "mission/script_registry.h"

#include "core/log.h"
#include "mission/scripts/c1m1a.h"

namespace restta::mission {

namespace {

struct Entry {
    int script_class;
    std::string_view name;
    std::unique_ptr<MissionScript> (*make)();
};

// Reihenfolge wie tables_register_all_4ed8e0 (nur die nachgebauten Klassen).
constexpr Entry kEntries[] = {
    {kScriptClassC1M1A, "C1M1A", &scripts::make_c1m1a},
};

const Entry* find(int script_class) {
    for (const Entry& e : kEntries)
        if (e.script_class == script_class) return &e;
    return nullptr;
}

}  // namespace

std::unique_ptr<MissionScript> make_script(int script_class) {
    if (const Entry* e = find(script_class)) return e->make();
    // ABWEICHUNG: eigene Logzeile; das Original schweigt hier (fn_4edb00 L_4ee8f5) und sperrt nur die Eingabe.
    log::info("Missionsskript: Klasse %d nicht registriert, Einsatz ohne Ziele", script_class);
    return nullptr;
}

bool script_registered(int script_class) { return find(script_class) != nullptr; }

std::string_view script_name(int script_class) {
    const Entry* e = find(script_class);
    return e ? e->name : std::string_view{};
}

}  // namespace restta::mission
