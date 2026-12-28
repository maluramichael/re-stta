#include "mods/mod_set.h"

#include "core/log.h"
#include "core/text.h"
#include "mods/mod_bugs.h"
#include "mods/mod_career.h"
#include "mods/mod_combat.h"
#include "mods/mod_equipment.h"
#include "mods/mod_limits.h"
#include "mods/mod_research.h"
#include "re/mod_manifest.h"

#include <algorithm>

namespace restta::mods {
namespace {

// Spalten von st_db_attr.txt nach ihrer Stelle in der Zeile (Kopfkommentar der Datei). 0 ist der Typ, 28 die Flags:
// beide nicht änderbar.
constexpr const char* kAttrColumns[] = {"Type",
                                        "Operator",
                                        "RANK",
                                        "Grade",
                                        "Experience",
                                        "NumClips",
                                        "NumHarnessClips",
                                        "ContextSensitiveValue",
                                        "Class",
                                        "ACC",
                                        "MOR",
                                        "ARM",
                                        "HP",
                                        "RANGE",
                                        "PSI",
                                        "SPD",
                                        "STR",
                                        "AMMO",
                                        "MASS",
                                        "FORCE",
                                        "SIZE",
                                        "RU",
                                        "NHR",
                                        "NHL",
                                        "INT",
                                        "GNT",
                                        "ABILITY",
                                        "ARRIVAL"};
constexpr int kAttrColumnCount = static_cast<int>(std::size(kAttrColumns));
constexpr int kMaxDepth = 16;
constexpr bool kSwitchedOff = false;

std::vector<std::string_view> lines_of(std::string_view text) {
    if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);
    return text::split(text, '\n');
}

std::optional<std::string> read_in(const files::FileSystem& dir, const std::string& path) {
    return dir.read_text(path);
}

// Pfade aller Dateien unter dir (relativ zum Mod-Ordner, mit '/').
void walk(const files::FileSystem& mod, const std::string& dir, int depth, std::vector<std::string>& out) {
    if (depth > kMaxDepth) return;
    for (const std::string& name : mod.list(dir)) {
        const std::string path = dir.empty() ? name : dir + "/" + name;
        if (mod.is_dir(path))
            walk(mod, path, depth + 1, out);
        else
            out.push_back(path);
    }
}

// Dateien, die zum Mod selbst gehören und keine Spieldatei ersetzen. platoons/ sind die Stände des Spielers.
bool own_file(const std::string& key) {
    if (key == kModIniFile || key == kLoadOrderFile || key.ends_with(".lua")) return true;
    if (key.starts_with("text/") || key.starts_with("tables/") || key.starts_with("platoons/")) return true;
    return key.starts_with("readme") || key.starts_with("liesmich");
}

void apply_script_status(ModInfo& info, const files::FileSystem& mod) {
    const re::ScriptStatus st = re::script_status(info.script, info.api, kLuaApiVersion);
    if (st == re::ScriptStatus::None) return;
    info.note = re::script_status_text(st, info.api, kLuaApiVersion);
    if (st == re::ScriptStatus::ApiTooNew) info.participates = false;
    if (st != re::ScriptStatus::Ok) return;
    if (auto source = read_in(mod, info.script)) {
        info.source = std::move(*source);
        if (info.source.starts_with("\xEF\xBB\xBF")) info.source.erase(0, 3);
        info.script_ok = true;
        info.note.clear();
    } else {
        info.note = "script file " + info.script + " is missing";
    }
}

// Sammelt je Schlüssel den Mod, der ihn liefert: der erste (obere) gewinnt, weitere sind Konflikte.
struct Merger {
    ModSet& set;
    std::map<std::string, std::string> owners;
    bool claim(const std::string& what, const std::string& mod) {
        const auto [it, fresh] = owners.emplace(what, mod);
        if (!fresh && it->second != mod) set.conflicts.push_back({what, it->second, mod});
        return fresh;
    }
};

// "line<n>=Text"; Kommentare (';', '#') und leere Zeilen übergangen.
void merge_texts(Merger& m, const ModInfo& mod, const std::string& content) {
    for (std::string_view line : lines_of(content)) {
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (text::trim(line).empty() || text::trim(line)[0] == ';' || text::trim(line)[0] == '#') continue;
        const size_t eq = line.find('=');
        int32_t n = -1;
        const std::string_view key = eq == std::string_view::npos ? std::string_view() : text::trim(line.substr(0, eq));
        if (!key.starts_with("line") || !text::parse_int(key.substr(4), n) || n < 0) {
            m.set.skipped.push_back(mod.name + ": text line without line<n>=: " + std::string(line.substr(0, 40)));
            continue;
        }
        if (m.claim("text line " + std::to_string(n), mod.name)) m.set.texts[n] = std::string(line.substr(eq + 1));
    }
}

bool is_number(std::string_view v, bool integer) {
    size_t i = (!v.empty() && (v[0] == '-' || v[0] == '+')) ? 1 : 0;
    int digits = 0, dots = 0;
    for (; i < v.size(); ++i) {
        if (v[i] >= '0' && v[i] <= '9')
            ++digits;
        else if (v[i] == '.' && !integer)
            ++dots;
        else
            return false;
    }
    return digits > 0 && dots <= 1;
}

// Spalten 7 und 9 bis 27 sind Kommazahlen, der Rest ganze Zahlen (game/units/attr_table.cpp).
bool float_column(int c) {
    return c == 7 || c >= 9;
}

// Kopfzeile "type,HP,SPD": je Feld der Spaltenindex, -1 unbekannt.
std::vector<int> table_columns(Merger& m, const std::string& mod, std::string_view line) {
    const std::vector<std::string_view> f = text::split(line, ',');
    std::vector<int> columns{0};
    for (size_t i = 1; i < f.size(); ++i) {
        columns.push_back(attr_column(text::trim(f[i])));
        if (columns.back() < 0) m.set.skipped.push_back(mod + ": unknown column " + std::string(text::trim(f[i])));
    }
    return columns;
}

void merge_row(Merger& m, const std::string& mod, const std::vector<int>& columns, std::string_view line) {
    const std::vector<std::string_view> f = text::split(line, ',');
    int32_t type = -1;
    if (!text::parse_int(text::trim(f[0]), type) || type < 0) {
        m.set.skipped.push_back(mod + ": table row without type number: " + std::string(line.substr(0, 40)));
        return;
    }
    for (size_t i = 1; i < f.size() && i < columns.size(); ++i) {
        const std::string_view v = text::trim(f[i]);
        const int c = columns[i];
        if (c <= 0 || v.empty()) continue;  // leere Zellen ändern nichts
        const std::string what = "st_db_attr " + std::to_string(type) + " " + kAttrColumns[c];
        if (!is_number(v, !float_column(c)))
            m.set.skipped.push_back(mod + ": " + what + ": not a number: " + std::string(v));
        else if (m.claim(what, mod))
            m.set.cells[{type, c}] = std::string(v);
    }
}

void merge_cells(Merger& m, const ModInfo& mod, const std::string& content) {
    std::vector<int> columns;
    for (std::string_view line : lines_of(content)) {
        line = text::trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (columns.empty())
            columns = table_columns(m, mod.name, line);
        else
            merge_row(m, mod.name, columns, line);
    }
}

struct SupportCell {
    std::string level, column;
    std::string_view value;
};

void merge_support_cell(Merger& m, const std::string& mod, const SupportCell& cell) {
    const auto& [level, column, value] = cell;
    std::optional<int> SupportCounts::* member = nullptr;
    if (column == "AIR_STRIKES") member = &SupportCounts::air_strikes;
    if (column == "MEDEVACS") member = &SupportCounts::medevacs;
    if (!member || value.empty()) return;  // empty cells change nothing
    const std::string what = "support " + level + " " + column;
    int32_t n = 0;
    if (level.empty() || !text::parse_int(value, n) || n < 0 || n > kMaxSupportCount)
        m.set.skipped.push_back(mod + ": " + what + ": not a number from 0 to 99: " + std::string(value));
    else if (m.claim(what, mod))
        m.set.support[level].*member = n;
}

// "level,air_strikes,medevacs" with one row per level name (or "*"); columns in any order.
void merge_support(Merger& m, const ModInfo& mod, const std::string& content) {
    std::vector<std::string> header;
    for (std::string_view line : lines_of(content)) {
        line = text::trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        const std::vector<std::string_view> f = text::split(line, ',');
        if (header.empty()) {
            for (const std::string_view name : f) header.push_back(text::upper(text::trim(name)));
            continue;
        }
        for (size_t i = 1; i < f.size() && i < header.size(); ++i)
            merge_support_cell(m, mod.name, {text::upper(text::trim(f[0])), header[i], text::trim(f[i])});
    }
}

void merge_mod(Merger& m, const std::string& mods_dir, const ModInfo& mod, const std::string& language_ext) {
    const files::FileSystem dir(mods_dir + "/" + mod.folder);
    std::vector<std::string> all;
    walk(dir, "", 0, all);
    for (const std::string& rel : all) {
        const std::string key = files::overlay_key(rel);
        if (own_file(key)) continue;
        if (!m.claim(key, mod.name)) continue;
        if (auto native = dir.find(rel)) m.set.files[key] = *native;
    }
    if (auto t = read_in(dir, "text/" + language_ext + ".txt")) merge_texts(m, mod, *t);
    if (auto t = read_in(dir, "tables/st_db_attr.csv")) merge_cells(m, mod, *t);
    if (auto t = read_in(dir, "tables/support.csv")) merge_support(m, mod, *t);
    const auto claim = [&](const std::string& what) { return m.claim(what, mod.name); };
    if (auto t = read_in(dir, kCombatTablePath)) merge_combat(m.set, mod.name, *t, claim);
    if (auto t = read_in(dir, kLimitsTablePath)) merge_limits(m.set, mod.name, *t, claim);
    if (auto t = read_in(dir, kBugTablePath)) merge_bugs(m.set, mod.name, *t, claim);
    if (auto t = read_in(dir, kRanksTablePath)) merge_ranks(m.set, mod, *t, claim);
    if (auto t = read_in(dir, kMedalsTablePath)) merge_medals(m.set, mod, *t, claim);
    if (auto t = read_in(dir, kEquipmentTablePath)) merge_equipment(m.set, mod, *t, claim);
}

// After merge_mod of all mods: a research may unlock a device of a mod below.
void merge_mod_research(Merger& m, const std::string& mods_dir, const ModInfo& mod) {
    const auto claim = [&](const std::string& what) { return m.claim(what, mod.name); };
    const files::FileSystem dir(mods_dir + "/" + mod.folder);
    if (auto t = read_in(dir, kResearchTablePath)) merge_research(m.set, mod, *t, claim);
}

bool blank(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// Eine Zeile der Tabelle: Wort 0 ist der Typ, die Wörter mit einer Zelle werden ersetzt, der Rest bleibt byteweise.
std::string patch_row(std::string_view line, const std::map<CellKey, std::string>& cells, std::vector<CellKey>* used) {
    if (line.find("//") != std::string_view::npos) return std::string(line);
    std::string out;
    int32_t type = -1;
    int column = 0;
    size_t i = 0, copied = 0;
    while (i < line.size()) {
        if (blank(line[i])) {
            ++i;
            continue;
        }
        size_t j = i;
        while (j < line.size() && !blank(line[j])) ++j;
        if (column == 0) {
            if (!text::parse_int(line.substr(i, j - i), type)) break;
        } else if (const auto hit = cells.find({type, column}); hit != cells.end()) {
            out.append(line.substr(copied, i - copied)).append(hit->second);
            copied = j;
            if (used) used->push_back(hit->first);
        }
        ++column;
        i = j;
    }
    return out.append(line.substr(copied));
}

}  // namespace

int attr_column(std::string_view name) {
    for (int i = 1; i < kAttrColumnCount; ++i)
        if (files::iequals(name, kAttrColumns[i])) return i;
    return -1;
}

std::string patch_attr_table(std::string_view input, const std::map<CellKey, std::string>& cells,
                             std::vector<CellKey>* used) {
    std::string out;
    out.reserve(input.size());
    for (size_t pos = 0; pos < input.size();) {
        const size_t nl = input.find('\n', pos);
        const size_t end = nl == std::string_view::npos ? input.size() : nl + 1;
        out += patch_row(input.substr(pos, end - pos), cells, used);
        pos = end;
    }
    return out;
}

bool valid_folder_name(const std::string& name) {
    return !name.empty() && name[0] != '.' && name.find_first_of("/\\") == std::string::npos &&
           re::is_safe_relative_path(name);
}

std::vector<LoadLine> parse_load_order(const std::string& content) {
    std::vector<LoadLine> out;
    for (const std::string_view raw : lines_of(content)) {
        std::string_view line = text::trim(raw);
        if (line.empty() || line.starts_with("##")) continue;  // "##": Kommentar
        bool enabled = true;
        if (line[0] == '#') {
            enabled = false;
            line = text::trim(line.substr(1));
        }
        const std::string folder(line);
        if (!valid_folder_name(folder)) continue;
        const bool seen =
            std::any_of(out.begin(), out.end(), [&](const LoadLine& l) { return files::iequals(l.folder, folder); });
        if (!seen) out.push_back({folder, enabled});
    }
    return out;
}

std::string format_load_order(const std::vector<LoadLine>& lines) {
    std::string out =
        "## re-stta load order, written by the launcher. One mod folder per line, the top line wins.\r\n"
        "## \"# <folder>\" is a mod that is switched off.\r\n";
    for (const LoadLine& l : lines) out += (l.enabled ? "" : "# ") + l.folder + "\r\n";
    return out;
}

ModInfo read_mod_info(const std::string& mods_dir, const std::string& folder) {
    const files::FileSystem dir(mods_dir + "/" + folder);
    ModInfo info;
    info.folder = folder;
    const auto ini = read_in(dir, kModIniFile);
    info.has_ini = ini.has_value();
    const re::ModManifest m = re::ModManifest::parse(ini.value_or(std::string()));
    info.name = m.name.empty() ? folder : m.name;
    info.version = m.version;
    info.author = m.author;
    info.description = m.description;
    info.min_engine = m.min_engine;
    info.script = m.script;
    info.api = m.api;
    if (!info.min_engine.empty() && re::compare_versions(info.min_engine, kEngineVersion) > 0) {
        info.participates = false;
        info.note = "needs engine " + info.min_engine + " (this is " + kEngineVersion + ")";
        return info;
    }
    apply_script_status(info, dir);
    return info;
}

ModSet build_mods(const std::string& mods_dir, const std::vector<LoadLine>& lines, const std::string& language_ext) {
    ModSet set;
    Merger merger{set, {}};
    const files::FileSystem root(mods_dir);
    for (const LoadLine& line : lines) {
        if (!line.enabled) continue;
        if (!valid_folder_name(line.folder) || !root.is_dir(line.folder)) {
            set.skipped.push_back(line.folder + ": folder missing");
            continue;
        }
        ModInfo info = read_mod_info(mods_dir, line.folder);
        info.enabled = true;
        if (!info.participates) {
            set.skipped.push_back(info.name + ": " + info.note);
            continue;
        }
        merge_mod(merger, mods_dir, info, language_ext);
        set.mods.push_back(std::move(info));
    }
    for (const ModInfo& mod : set.mods) merge_mod_research(merger, mods_dir, mod);
    finish_career(merger.set);
    finish_limits(merger.set);
    game::order_research(set.research, set.skipped);  // needs may point into a mod below
    return set;
}

ModSet load_mods(const std::string& mods_dir, const std::string& language_ext) {
    const auto content = files::FileSystem(mods_dir).read_text(kLoadOrderFile);
    if (!content) return {};
    return build_mods(mods_dir, parse_load_order(*content), language_ext);
}

void apply_mods(ModSet& set, files::FileSystem& fs) {
    fs.set_overlay(set.files);
    if (set.cells.empty()) return;
    const auto base = fs.read_text(kAttrTablePath);  // eine ganze Ersatzdatei eines Mods ist hier schon die Basis
    if (!base) {
        set.skipped.push_back(std::string(kAttrTablePath) + ": missing, table cells not applied");
        return;
    }
    std::vector<CellKey> used;
    fs.set_content(kAttrTablePath, patch_attr_table(*base, set.cells, &used));
    for (const auto& [key, value] : set.cells)
        if (std::find(used.begin(), used.end(), key) == used.end())
            set.skipped.push_back("st_db_attr: no row for type " + std::to_string(key.first) + ", column " +
                                  kAttrColumns[key.second]);
}

SupportCounts support_for(const ModSet& set, std::string_view level) {
    SupportCounts out;
    for (const std::string& key : {text::upper(level), std::string(kAllLevels)}) {
        const auto it = set.support.find(key);
        if (it == set.support.end()) continue;
        if (!out.air_strikes) out.air_strikes = it->second.air_strikes;
        if (!out.medevacs) out.medevacs = it->second.medevacs;
    }
    return out;
}

void log_mods(const ModSet& set) {
    if (set.mods.empty() && set.skipped.empty()) return;
    log::info("Mods: %zu aktiv, %zu Dateien, %zu Texte, %zu Zellen, %zu Konflikte", set.mods.size(), set.files.size(),
              set.texts.size(), set.cells.size(), set.conflicts.size());
    for (size_t i = 0; i < set.mods.size(); ++i) {
        const ModInfo& m = set.mods[i];
        log::info("Mod %zu: %s %s [%s]%s %s", i + 1, m.name.c_str(), m.version.c_str(), m.folder.c_str(),
                  m.script_ok ? ", Lua" : "", m.note.c_str());
    }
    for (const ModConflict& c : set.conflicts)
        log::warn("Mod-Konflikt: %s: \"%s\" gewinnt vor \"%s\"", c.what.c_str(), c.winner.c_str(), c.loser.c_str());
    for (const std::string& s : set.skipped) log::warn("Mod übersprungen: %s", s.c_str());
    const game_data::PlatoonLayout& l = set.platoon.layout;
    if (l != game_data::PlatoonLayout{} || !set.platoon.levels.empty())
        log::info("Mod limits: reserve %d, troopers %d, specialists %d, squads %d, %zu level(s) with own limits",
                  l.reserve, l.troopers, l.specialists, l.squads, set.platoon.levels.size());
    if (!set.swarm.empty()) log::info("Mod limits: bug nests of %zu level(s)", set.swarm.size());
}

std::vector<ModInfo> scan_mods(const std::string& mods_dir) {
    const files::FileSystem root(mods_dir);
    std::vector<ModInfo> out;
    const auto listed = [&out](const std::string& folder) {
        return std::any_of(out.begin(), out.end(), [&](const ModInfo& m) { return files::iequals(m.folder, folder); });
    };
    const auto add = [&](const std::string& folder, bool enabled) {
        if (!valid_folder_name(folder) || !root.is_dir(folder) || listed(folder)) return;
        out.push_back(read_mod_info(mods_dir, folder));
        out.back().enabled = enabled;
    };
    if (const auto content = root.read_text(kLoadOrderFile))
        for (const LoadLine& l : parse_load_order(*content)) add(l.folder, l.enabled);
    for (const std::string& name : root.list("")) add(name, kSwitchedOff);
    return out;
}

std::vector<LoadLine> to_lines(const std::vector<ModInfo>& mods) {
    std::vector<LoadLine> out;
    out.reserve(mods.size());
    for (const ModInfo& m : mods) out.push_back({m.folder, m.enabled});
    return out;
}

bool save_load_order(const std::string& mods_dir, const std::vector<ModInfo>& mods) {
    files::FileSystem root(mods_dir);
    return root.write_text(kLoadOrderFile, format_load_order(to_lines(mods)));
}

size_t move_mod(std::vector<ModInfo>& mods, size_t index, int delta) {
    if (index >= mods.size()) return index;
    const auto last = static_cast<long long>(mods.size()) - 1;
    const auto to = static_cast<size_t>(std::clamp<long long>(static_cast<long long>(index) + delta, 0, last));
    ModInfo moved = std::move(mods[index]);
    mods.erase(mods.begin() + static_cast<std::ptrdiff_t>(index));
    mods.insert(mods.begin() + static_cast<std::ptrdiff_t>(to), std::move(moved));
    return to;
}

}  // namespace restta::mods
