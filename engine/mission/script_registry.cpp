// Registrierung der Missionsskripte (Kopf in script_registry.h).
#include "mission/script_registry.h"

#include "core/log.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/scripts.h"

namespace restta::mission {

namespace {

struct Entry {
    int script_class;
    std::string_view name;
    std::unique_ptr<MissionScript> (*make)();
};

// Reihenfolge wie tables_register_all_4ed8e0 (nur die nachgebauten bzw. in Welle 7 geplanten Klassen).
// clang-format off
constexpr Entry kEntries[] = {
    {kScriptClassC1M1A, "C1M1A", &scripts::make_c1m1a},
    {kScriptClassC1M1B, "C1M1B", &scripts::make_c1m1b},
    {kScriptClassC1M1C, "C1M1C", &scripts::make_c1m1c},
    {kScriptClassC1M1D, "C1M1D", &scripts::make_c1m1d},
    {kScriptClassC1M2, "C1M2", &scripts::make_c1m2},
    {kScriptClassC1M3, "C1M3", &scripts::make_c1m3},
    {kScriptClassC1M4, "C1M4", &scripts::make_c1m4},
    {kScriptClassC1M5, "C1M5", &scripts::make_c1m5},
    {kScriptClassC1M6, "C1M6", &scripts::make_c1m6},
    {kScriptClassC1M7, "C1M7", &scripts::make_c1m7},
    {kScriptClassC2M1, "C2M1", &scripts::make_c2m1},
    {kScriptClassC2M2, "C2M2", &scripts::make_c2m2},
    {kScriptClassC2M3, "C2M3", &scripts::make_c2m3},
    {kScriptClassC2M4, "C2M4", &scripts::make_c2m4},
    {kScriptClassC2M5, "C2M5", &scripts::make_c2m5},
    {kScriptClassC2M6, "C2M6", &scripts::make_c2m6},
    {kScriptClassC2M7, "C2M7", &scripts::make_c2m7},
    {kScriptClassC3M1, "C3M1", &scripts::make_c3m1},
    {kScriptClassC3M2, "C3M2", &scripts::make_c3m2},
    {kScriptClassC3M3, "C3M3", &scripts::make_c3m3},
    {kScriptClassC3M4, "C3M4", &scripts::make_c3m4},
    {kScriptClassC3M5, "C3M5", &scripts::make_c3m5},
    {kScriptClassC3M6, "C3M6", &scripts::make_c3m6},
    {kScriptClassC3M7, "C3M7", &scripts::make_c3m7},
    {kScriptClassEndgame, "ENDGAME", &scripts::make_endgame},
};
// clang-format on

const Entry* find(int script_class) {
    for (const Entry& e : kEntries)
        if (e.script_class == script_class) return &e;
    return nullptr;
}

}  // namespace

std::unique_ptr<MissionScript> make_script(int script_class) {
    if (const Entry* e = find(script_class)) {
        if (auto s = e->make()) return s;
        // Vorbereitung Welle 7: Klasse eingetragen, Skript noch nicht geschrieben (Fabrik liefert nullptr).
        log::info("Missionsskript: Klasse %d (%.*s) noch ohne Skript, Einsatz ohne Ziele", script_class,
                  static_cast<int>(e->name.size()), e->name.data());
        return nullptr;
    }
    // ABWEICHUNG: eigene Logzeile; das Original schweigt hier (fn_4edb00 L_4ee8f5) und sperrt nur die Eingabe.
    log::info("Missionsskript: Klasse %d nicht registriert, Einsatz ohne Ziele", script_class);
    return nullptr;
}

bool script_registered(int script_class) {
    const Entry* e = find(script_class);
    return e && e->make() != nullptr;
}

std::string_view script_name(int script_class) {
    const Entry* e = find(script_class);
    return e && e->make() != nullptr ? e->name : std::string_view{};
}

}  // namespace restta::mission
