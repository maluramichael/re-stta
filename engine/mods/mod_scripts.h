// Lua-Mods eines Einsatzes (docs/modding.md, Abschnitt "Lua API"; Handbuch 36). Je Mod mit "script" und passender "api"
// eine eigene Lua-Maschine (re::LuaHost aus anvil): abgeschottet, mit Grenzen für Befehle und Speicher, Zufall aus der
// Saat des Einsatzes. Ein Mod, der einen Fehler wirft oder eine Grenze verletzt, wird gestoppt und im Log gemeldet; die
// anderen Mods und das Spiel laufen weiter.
//
// Mods sehen nur einfache Werte (nie Adressen), ändern Gesundheit und erteilen Befehle wie der Spieler. Sie laufen am
// Ende des Ticks, was sie ändern, wirkt ab dem nächsten.
// Bei jedem Ereignis in umgekehrter Ladereihenfolge (der oberste Mod zuletzt).
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/soldier.h"
#include "game/units/unit.h"
#include "mission/commands.h"
#include "mods/mod_set.h"
#include "mods/mod_store.h"
#include "mods/mod_ui.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta::mods {

// Support calls of the mission (support.*). Empty functions: none (tests).
struct ModSupport {
    std::function<int()> air_strikes_left, medevacs_left;
    // caller kNoUnit: the first soldier who can call one. false: nobody can or none is left.
    std::function<bool(game::units::UnitId caller, float x, float y)> air_strike;
    std::function<bool(game::units::UnitId body)> medevac;
};

// Der Einsatz, wie ein Mod ihn sieht. units und commands müssen ModScripts überdauern.
struct ModMission {
    game::units::UnitList& units;
    mission::CommandSink& commands;
    std::string level;
    // Bildpunkt eines Weltpunkts in logischen Pixeln; leer: nicht im Bild. Darf fehlen (Tests).
    std::function<std::optional<std::pair<int, int>>(vec3)> screen;
    std::function<std::pair<int, int>()> screen_size;  // logische Fläche; darf fehlen
    // Platoon records behind soldier.*, as they were when the mission started; may be missing (tests).
    const game::units::PlatoonSoldiers* soldiers = nullptr;
    ModSupport support = {};
    std::function<float()> hud_scale = [] { return 1.0f; };  // ui.scale()
    game_data::ModSave* save = nullptr;                      // behind store.*; must outlive ModScripts
    const game::units::CareerRules* career = nullptr;        // ranks above 8 for soldier.rank
};

inline constexpr float kMaxModFactor = 10.0f;
inline constexpr double kMaxModFactorSeconds = 3600.0;

// Namen für engine.register_handler.
inline constexpr const char* kModEvents[] = {
    "on_mission_start", "on_tick", "on_unit_created", "on_unit_damaged",  "on_unit_killed",   "on_weapon_fired",
    "on_mission_end",   "on_key",  "on_unit_healed",  "on_unit_repaired", "on_equipment_used"};

class ModScripts {
public:
    ModScripts(const ModSet& set, ModMission mission, uint32_t seed);
    ~ModScripts();
    ModScripts(const ModScripts&) = delete;
    ModScripts& operator=(const ModScripts&) = delete;
    ModScripts(ModScripts&&) = delete;
    ModScripts& operator=(ModScripts&&) = delete;

    void mission_start();
    // Am Ende eines Ticks: die Zeichnungen des vorigen verfallen, die Ereignisse der Warteschlange seit dem letzten
    // Aufruf gehen an die Mods, dann on_tick.
    void after_tick(const game::EventQueue& events, uint64_t tick);
    void mission_end(const std::string& outcome, int soldiers_lost = 0, int enemies_killed = 0);
    void key(const std::string& name);

    const std::vector<ModDraw>& draws() const;
    ModUi& ui();                                       // the mouse of the tick goes in here, before after_tick
    size_t running() const;                            // Mods mit Skript, die noch laufen
    size_t stopped() const;                            // gestoppt oder nicht geladen
    const std::vector<std::string>& messages() const;  // Fehler und Grenzen, auch im Log
    const std::vector<std::string>& output() const;    // print und engine.log, auch im Log, höchstens 1000

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Die Lua-Funktionen ("unit.health", "ui.text" ...) für den Schnittstellen-Test gegen docs/modding.md.
std::vector<std::string> mod_api_names();

}  // namespace restta::mods
