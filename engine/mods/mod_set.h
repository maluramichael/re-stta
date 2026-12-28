// Datenmods: Ordner unter mods/, Ladereihenfolge und was sie ersetzen (docs/modding.md, Handbuch 36). Eigene Festlegung
// der Engine, das Original kennt keine Mods. Nur Dateien, keine Oberfläche: Engine und Launcher benutzen denselben
// Code; die Lua-Skripte stehen in mods/mod_scripts.h.
//
// Aufbau eines Mod-Ordners (mods/<ordner>/):
//   mod.ini                  Beschreibung (name, version, author, description, min_engine; script, api für Lua)
//   <script>                 Lua-Einstieg laut mod.ini
//   text/<sprache>.txt       Zeilen "line<n>=Text" ersetzen einzelne Texte von Locale/LocaleData.<sprache> (cp1252)
//   tables/st_db_attr.csv    einzelne Zellen von units/st_db_attr.txt: Kopfzeile "type,HP,SPD", je Zeile ein Typ
//   tables/support.csv       air strikes and medevacs of a mission: header "level,air_strikes,medevacs"
//   tables/combat.ini        combat values the original compiles in and single damage factors (mods/mod_combat.h)
//   tables/bugs.ini          detection, pursuit and attackers per target of bug types (mods/mod_bugs.h)
//   tables/research.ini      research entries with cost, needs and effects (mods/mod_research.h)
//   tables/ranks.ini, tables/medals.ini   ranks, XP, limits, medals and their bonuses (mods/mod_career.h)
//   tables/limits.ini        platoon size, strike team, specialists, squads and level limits (mods/mod_limits.h)
//   tables/equipment.ini     more places for weapons and devices, new passive devices, limits (mods/mod_equipment.h)
//   alles andere             ersetzt die Datei gleichen Pfads im Spielordner (außer platoons/, *.lua und readme*)
// Der Spielordner wird nie verändert. mods/load_order.txt: eine Zeile je Ordner, die oberste gewinnt,
// "# <ordner>" ist ausgeschaltet.
#pragma once

#include "core/files.h"
#include "game/bug_rules.h"
#include "game/combat_rules.h"
#include "game/platoon_rules.h"
#include "game/research.h"
#include "game/swarm_rules.h"
#include "game/units/career.h"
#include "game/units/equipment_rules.h"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta::mods {

// Stand der Mod-Schnittstelle: "min_engine" in mod.ini und die Lua-Version "api". kLuaApiVersion wächst nur, wenn
// etwas wegfällt oder sich ändert.
inline constexpr const char* kEngineVersion = "0.5";
inline constexpr const char* kLuaApiVersion = "1";
inline constexpr const char* kLoadOrderFile = "load_order.txt";
inline constexpr const char* kModIniFile = "mod.ini";
inline constexpr const char* kAttrTablePath = "units/st_db_attr.txt";

struct ModInfo {
    std::string folder;  // Ordnername unter mods/
    bool has_ini = false;
    std::string name;  // aus mod.ini, sonst der Ordnername
    std::string version, author, description, min_engine;
    std::string script;        // Lua-Datei im Mod-Ordner, leer: reiner Datenmod
    std::string api;           // Lua-Version, für die der Mod geschrieben ist
    std::string source;        // Inhalt von script (nur bei script_ok)
    bool enabled = false;      // Zeile in load_order.txt ohne '#'
    bool participates = true;  // false: min_engine oder api neuer als diese Engine, der ganze Mod fällt weg
    bool script_ok = false;    // script und api passen und die Datei ist da
    std::string note;          // englischer Kurztext für Launcher und Log, wenn etwas nicht passt
};

struct LoadLine {
    std::string folder;
    bool enabled = true;
};

// Zwei aktive Mods liefern dasselbe: der obere gewinnt.
struct ModConflict {
    std::string what;           // Dateipfad, "text line 12" oder "st_db_attr 16 HP"
    std::string winner, loser;  // Namen der Mods
};

// Eine Zelle: Typ der Zeile und Spalte (Index in der Datei, attr_column).
using CellKey = std::pair<int, int>;

// Support calls of one mission; empty: as the game has it.
struct SupportCounts {
    std::optional<int> air_strikes, medevacs;
};
inline constexpr int kMaxSupportCount = 99;
inline constexpr const char* kAllLevels = "*";

// One key of tables/limits.ini that won, and where it stands.
struct LimitValue {
    int value = 0;
    std::string where;
};

// Die geladene Auswahl, der wichtigste Mod zuerst.
struct ModSet {
    std::vector<ModInfo> mods;
    std::vector<ModConflict> conflicts;
    std::vector<std::string> skipped;          // "Ordner oder Datei: Grund"
    std::map<std::string, std::string> files;  // files::overlay_key -> native Datei
    std::map<int, std::string> texts;          // Locale-Zeile -> Text
    std::map<CellKey, std::string> cells;
    std::map<std::string, SupportCounts> support;   // level name in upper case, or kAllLevels
    game::CombatRules combat;                       // tables/combat.ini (mods/mod_combat.h)
    game::BugRuleMap bugs;                          // tables/bugs.ini (mods/mod_bugs.h)
    game::Research research;                        // tables/research.ini (mods/mod_research.h)
    game::units::CareerRules career;                // tables/ranks.ini, medals.ini (mods/mod_career.h)
    game::units::EquipmentRules equipment;          // tables/equipment.ini (mods/mod_equipment.h)
    game::PlatoonRules platoon;                     // tables/limits.ini (mods/mod_limits.h)
    std::map<std::string, game::SwarmRules> swarm;  // nests of tables/limits.ini, by level or kAllLevels
    std::map<std::pair<std::string, std::string>, LimitValue> limit_values;  // {section, key}, before finish_limits
};

// The row of the level wins over the row for all levels, per column.
SupportCounts support_for(const ModSet& set, std::string_view level);

// Liest die aktiven Mods der Zeilen aus mods_dir; language_ext: "eng", "ger", ... für text/<sprache>.txt.
ModSet build_mods(const std::string& mods_dir, const std::vector<LoadLine>& lines, const std::string& language_ext);
// build_mods mit den Zeilen aus mods_dir/load_order.txt; ohne Datei leer.
ModSet load_mods(const std::string& mods_dir, const std::string& language_ext);
// Hängt Dateien und gepatchte Tabelle in fs ein. Zellen ohne passende Zeile kommen nach set.skipped.
void apply_mods(ModSet& set, files::FileSystem& fs);
// Schreibt Mods, Konflikte und Übersprungenes ins Log; ohne Mods schweigt es.
void log_mods(const ModSet& set);

// Spaltenindex in st_db_attr.txt (1 bis 27, Namen ohne Groß-/Kleinschreibung), -1 unbekannt bzw. nicht änderbar.
int attr_column(std::string_view name);
// Ersetzt in text die Zellen; used bekommt die Schlüssel, für die es eine Zeile gab.
std::string patch_attr_table(std::string_view input, const std::map<CellKey, std::string>& cells,
                             std::vector<CellKey>* used = nullptr);

// Ladereihenfolge und Launcher.
std::vector<LoadLine> parse_load_order(const std::string& content);
std::string format_load_order(const std::vector<LoadLine>& lines);
// Ein Pfadteil ohne Punkt am Anfang, keine Laufwerks- oder Gerätenamen.
bool valid_folder_name(const std::string& name);
// Beschreibung eines Ordners aus seiner mod.ini.
ModInfo read_mod_info(const std::string& mods_dir, const std::string& folder);
// Alle Mods: erst die Zeilen aus load_order.txt (soweit der Ordner da ist), dann die übrigen Ordner, ausgeschaltet.
std::vector<ModInfo> scan_mods(const std::string& mods_dir);
std::vector<LoadLine> to_lines(const std::vector<ModInfo>& mods);
bool save_load_order(const std::string& mods_dir, const std::vector<ModInfo>& mods);
// Verschiebt den Eintrag um delta Plätze (negativ: nach oben), liefert den neuen Index.
size_t move_mod(std::vector<ModInfo>& mods, size_t index, int delta);

}  // namespace restta::mods
