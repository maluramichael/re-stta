// Logik des Launchers (app/launcher_model.h).
#include "app/launcher_model.h"

#include "core/files.h"
#include "core/text.h"
#include "data/ini.h"
#include "platform/platform.h"

#include <cmath>

namespace restta::app {

namespace {

using config::LauncherTab;
using config::SettingKey;
using config::SettingKind;

// Alter Schlüssel: wird nur noch gelesen (config/settings.h), das Element zeigt ihn nur an.
constexpr std::string_view kReadOnlySection = "Display";
constexpr std::string_view kReadOnlyKey = "Fullscreen";

// Schalter, deren Zahl nur an oder aus bedeutet (app/command_line.h): als Auswahl statt als Feld.
constexpr std::string_view kFlagSwitches[] = {"sound", "--integer", "--mousecapture"};
constexpr std::string_view kFlagChoices = "0|1";

// Original-Schalter mit Zahl, die auch ohne Zahl gelten, und die Zahl, die das Fehlen bedeutet; --sweep ebenso
// (app/command_line.h).
struct OptionalNumber {
    std::string_view name, value;
};
constexpr OptionalNumber kOptionalNumber[] = {{"sounddevice", "0"}, {"soundsetlatency", "0"}, {"--sweep", "300"}};

constexpr int64_t kMaxSwitchNumber = 4294967295;  // --seed nimmt bis hier

// Wörter einer Auswahl.
std::vector<std::string_view> choice_words(std::string_view choices) {
    if (choices.empty()) return {};
    return text::split(choices, '|');
}

// Das Wort der Auswahl, das zu value passt (ohne Groß-/Kleinschreibung), sonst leer.
std::string_view match_choice(std::string_view choices, std::string_view value) {
    for (const std::string_view w : choice_words(choices))
        if (files::iequals(w, value)) return w;
    return {};
}

std::string one_line(std::string_view s) {
    std::string out;
    for (const char c : s)
        if (c != '\r' && c != '\n' && c != '\0') out += c;
    return out;
}

std::string quoted(std::string_view s) {
    std::string out(1, '"');
    out += s;
    out += '"';
    return out;
}

std::string number_text(double v) {
    if (std::abs(v) < 1e15 && v == std::floor(v)) return std::to_string(static_cast<long long>(v));
    return std::to_string(v);
}

std::string range_text(const SettingKey& k) {
    return number_text(k.min) + " to " + number_text(k.max);
}

// Wert einer Einstellung in der Schreibweise für restta.ini, oder nullopt, wenn er nicht gilt.
std::optional<std::string> checked_setting(const SettingKey& k, std::string_view value) {
    const std::string_view v = text::trim(value);
    switch (k.kind) {
        case SettingKind::Bool:
            if (v == "0" || v == "1") return std::string(v);
            return std::nullopt;
        case SettingKind::Int: {
            int64_t n = 0;
            if (!text::parse_i64(v, n) || static_cast<double>(n) < k.min || static_cast<double>(n) > k.max)
                return std::nullopt;
            return std::to_string(n);
        }
        case SettingKind::Float: {
            float f = 0;
            if (!text::parse_float(v, f) || !std::isfinite(f) || f < k.min || f > k.max) return std::nullopt;
            return std::string(v);
        }
        case SettingKind::Choice: {
            const std::string_view w = match_choice(k.choices, v);
            if (w.empty()) return std::nullopt;
            return std::string(w);
        }
        case SettingKind::Text:
            return one_line(value);
    }
    return std::nullopt;
}

// Werte aller Einstellungen, wie die Engine sie schreiben würde; was sie nicht schreibt, bekommt die Vorgabe der
// Tabelle. In der Reihenfolge von setting_keys().
std::vector<std::string> setting_values(const config::Settings& s) {
    const data::Ini ini = data::Ini::parse(config::format_settings(s));
    std::vector<std::string> out;
    for (const SettingKey& k : config::setting_keys()) out.emplace_back(ini.get(k.section, k.key).value_or(k.def));
    return out;
}

bool is_space_or_semicolon(char c) {
    return c == ';' || text::is_space(c);
}

std::vector<std::string> list_items(std::string_view value) {
    std::vector<std::string> out;
    std::string item;
    for (const char c : value) {
        if (!is_space_or_semicolon(c)) {
            item += c;
        } else if (!item.empty()) {
            out.push_back(std::move(item));
            item.clear();
        }
    }
    if (!item.empty()) out.push_back(std::move(item));
    return out;
}

// Original-Schalter stehen ohne "--" und nehmen jede Zahl wie sscanf %d (app/command_line.h).
bool original_switch(std::string_view name) {
    return !name.starts_with("-");
}

bool switch_number_ok(std::string_view name, std::string_view value) {
    int64_t n = 0;
    if (!text::parse_i64(value, n) || n > kMaxSwitchNumber) return false;
    return n >= (original_switch(name) ? INT32_MIN : 0);
}

void report(std::vector<std::string>* errors, std::string text) {
    if (errors) errors->push_back(std::move(text));
}

}  // namespace

std::string LauncherControl::id() const {
    if (setting) return std::string(setting->section) + "/" + std::string(setting->key);
    return std::string(option->name);
}

std::string LauncherControl::hint() const {
    if (setting) {
        std::string h = "restta.ini [" + std::string(setting->section) + "] " + std::string(setting->key);
        if (setting->kind == SettingKind::Int || setting->kind == SettingKind::Float)
            h += " (" + range_text(*setting) + ")";
        if (read_only) h += ": old key, only read by the engine";
        return h;
    }
    std::string h = "restta.exe " + std::string(option->name);
    if (kind == LauncherControlKind::Choice) {
        h += " " + std::string(choices);
    } else if (option->arg != SwitchArg::None) {
        h += " <" + std::string(option->arg == SwitchArg::Int ? "number" : "value") + ">, e.g. " +
             std::string(option->example);
        if (option->arg == SwitchArg::List) h += " (separate several with ';' or space)";
    }
    return h;
}

LauncherModel::LauncherModel() {
    for (const SettingKey& k : config::setting_keys()) {
        LauncherControl c;
        c.setting = &k;
        c.kind = k.kind == SettingKind::Bool     ? LauncherControlKind::Check
                 : k.kind == SettingKind::Choice ? LauncherControlKind::Choice
                                                 : LauncherControlKind::Field;
        c.tab = k.tab;
        c.label = k.label;
        c.choices = k.choices;
        c.read_only = files::iequals(k.section, kReadOnlySection) && files::iequals(k.key, kReadOnlyKey);
        c.value = std::string(k.def);
        controls_.push_back(std::move(c));
    }
    for (const SwitchInfo& s : switch_table()) {
        LauncherControl c;
        c.option = &s;
        c.kind = s.arg == SwitchArg::None     ? LauncherControlKind::Check
                 : s.arg == SwitchArg::Choice ? LauncherControlKind::Choice
                                              : LauncherControlKind::Field;
        c.tab = s.tab;
        c.label = s.label;
        c.choices = s.choices;
        for (const std::string_view f : kFlagSwitches) {
            if (s.name != f) continue;
            c.kind = LauncherControlKind::Choice;
            c.choices = kFlagChoices;
        }
        c.value = c.kind == LauncherControlKind::Check ? "0" : "";
        controls_.push_back(std::move(c));
    }
}

const LauncherControl* LauncherModel::find(std::string_view id) const {
    for (const LauncherControl& c : controls_)
        if (files::iequals(c.id(), id)) return &c;
    return nullptr;
}

LauncherControl* LauncherModel::find_mutable(std::string_view id) {
    return const_cast<LauncherControl*>(find(id));
}

bool LauncherModel::set(std::string_view id, std::string_view value) {
    LauncherControl* c = find_mutable(id);
    if (!c || c->read_only) return false;
    c->value = std::string(value);
    return true;
}

void LauncherModel::load(const config::Settings& s) {
    const std::vector<std::string> values = setting_values(s);
    // Die ersten Elemente sind die Einstellungen in der Reihenfolge der Tabelle (Konstruktor).
    for (size_t i = 0; i < values.size(); ++i) controls_[i].value = values[i];
}

config::Settings LauncherModel::apply(const config::Settings& base, std::vector<std::string>* errors) const {
    const std::vector<std::string> before = setting_values(base);
    std::string ini;
    std::string_view section;
    for (size_t i = 0; i < before.size(); ++i) {
        const LauncherControl& c = controls_[i];
        const SettingKey& k = *c.setting;
        std::string value = before[i];
        if (!c.read_only) {
            if (const auto v = checked_setting(k, c.value)) {
                value = *v;
            } else {
                const std::string want = k.kind == SettingKind::Choice ? std::string(k.choices) : range_text(k);
                report(errors, std::string(k.label) + ": " + quoted(c.value) + " is not valid (" + want + ")");
            }
        }
        if (k.section != section) {
            section = k.section;
            ini += "[" + std::string(section) + "]\r\n";
        }
        // Anführungszeichen schützen Leerzeichen am Rand, wie format_settings es mit CdDir tut.
        if (k.kind == SettingKind::Text && !value.empty()) value = quoted(value);
        ini += std::string(k.key) + "=" + value + "\r\n";
    }
    Result<config::Settings> r = config::parse_settings(ini);
    return r ? r.take() : base;
}

std::vector<std::string> LauncherModel::arguments(std::vector<std::string>* errors) const {
    std::vector<std::string> out;
    for (const LauncherControl& c : controls_) {
        if (!c.option) continue;
        const std::string name(c.option->name);
        const std::string label(c.label);
        if (c.kind == LauncherControlKind::Check) {
            if (c.value == "1") out.push_back(name);
            continue;
        }
        const std::string value = one_line(c.value);
        const std::string_view trimmed = text::trim(value);
        if (trimmed.empty()) continue;
        if (c.kind == LauncherControlKind::Choice) {
            const std::string_view w = match_choice(c.choices, trimmed);
            if (w.empty()) {
                report(errors, label + ": " + quoted(value) + " is not one of " + std::string(c.choices));
                continue;
            }
            out.push_back(name);
            out.emplace_back(w);
            continue;
        }
        switch (c.option->arg) {
            case SwitchArg::Int:
                if (!switch_number_ok(name, trimmed)) {
                    report(errors, label + ": " + quoted(value) + " is not a valid number");
                    break;
                }
                out.push_back(name);
                out.emplace_back(trimmed);
                break;
            case SwitchArg::List:
                for (std::string& item : list_items(value)) {
                    out.push_back(name);
                    out.push_back(std::move(item));
                }
                break;
            default:
                out.push_back(name);
                out.push_back(value);
                break;
        }
    }
    return out;
}

std::vector<std::string> LauncherModel::prefill(std::span<const std::string> args) {
    std::vector<std::string> rest;
    for (size_t i = 0; i < args.size(); ++i) {
        // Der Parser der Engine nimmt auch --skipintro, --showcase... und --autopilot-...; die Tabelle nennt sie mit
        // einem Strich.
        std::string name = args[i];
        if (name == "--skipintro" || name.starts_with("--autopilot-") || name.starts_with("--showcase"))
            name.erase(0, 1);
        LauncherControl* c = nullptr;
        for (LauncherControl& k : controls_)
            if (k.option && k.option->name == name) c = &k;
        if (!c) {
            rest.push_back(args[i]);
            continue;
        }
        if (c->option->arg == SwitchArg::None) {
            c->value = "1";
            continue;
        }
        const bool has_next = i + 1 < args.size();
        const OptionalNumber* optional = nullptr;
        for (const OptionalNumber& o : kOptionalNumber)
            if (o.name == c->option->name) optional = &o;
        if (optional && (!has_next || !switch_number_ok(name, args[i + 1]))) {
            c->value = std::string(optional->value);
            continue;
        }
        if (!has_next) {
            rest.push_back(args[i]);
            continue;
        }
        const std::string& value = args[++i];
        if (c->option->arg == SwitchArg::List && !c->value.empty())
            c->value += "; " + value;
        else
            c->value = value;
    }
    return rest;
}

std::string join_windows_command_line(std::span<const std::string> args) {
    std::string line;
    for (const std::string& a : args) {
        if (!line.empty()) line += ' ';
        if (!a.empty() && a.find_first_of(" \t\n\v\"") == std::string::npos) {
            line += a;
            continue;
        }
        line += '"';
        size_t backslashes = 0;
        for (const char c : a) {
            if (c == '\\') {
                ++backslashes;
                continue;
            }
            // Backslashes zählen nur vor einem Anführungszeichen: dort doppelt und eines für das Zeichen selbst.
            line.append(c == '"' ? backslashes * 2 + 1 : backslashes, '\\');
            line += c;
            backslashes = 0;
        }
        line.append(backslashes * 2, '\\');  // vor dem schließenden Anführungszeichen
        line += '"';
    }
    return line;
}

std::string_view launcher_tab_name(LauncherTab tab) {
    switch (tab) {
        case LauncherTab::Game:
            return "Game";
        case LauncherTab::Graphics:
            return "Graphics";
        case LauncherTab::Controls:
            return "Controls";
        case LauncherTab::Developer:
            return "Developer";
        case LauncherTab::Mods:
            return "Mods";
    }
    return "?";
}

std::optional<LauncherTab> launcher_tab_from_name(std::string_view name) {
    for (int i = 0; i <= static_cast<int>(LauncherTab::Mods); ++i) {
        const auto tab = static_cast<LauncherTab>(i);
        if (files::iequals(name, launcher_tab_name(tab)) || name == std::to_string(i)) return tab;
    }
    return std::nullopt;
}

LauncherOptions parse_launcher_arguments(std::span<const std::string> args) {
    LauncherOptions o;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        const auto value = [&]() -> const std::string* {
            if (i + 1 < args.size()) return &args[++i];
            o.errors.push_back(a + " needs a value");
            return nullptr;
        };
        if (a == "-background") {
            o.background = true;
        } else if (a == "-quit") {
            o.quit = true;
        } else if (a == "-play") {
            o.play = true;
        } else if (a == "-save") {
            o.save = true;
        } else if (a == "-shot") {
            if (const std::string* v = value()) o.shot = *v;
        } else if (a == "-select") {
            if (const std::string* v = value()) {
                o.select = launcher_tab_from_name(*v);
                if (!o.select) o.errors.push_back("-select: unknown tab " + *v);
            }
        } else if (a == "-set") {
            if (const std::string* v = value()) {
                const size_t eq = v->find('=');
                if (eq == std::string::npos)
                    o.errors.push_back("-set needs ID=VALUE, got " + *v);
                else
                    o.set.emplace_back(v->substr(0, eq), v->substr(eq + 1));
            }
        } else {
            o.engine_args.push_back(a);
        }
    }
    // Aufnahmen und selbst endende Läufe sind Testläufe (Handbuch 18).
    if (!o.shot.empty() || o.quit) o.background = true;
    return o;
}

std::optional<config::SettingsLocation> launcher_settings_location(const std::string& game_dir,
                                                                   const std::string& user_dir,
                                                                   std::string_view settings_override, bool background,
                                                                   const config::WritableCheck& writable) {
    if (background && settings_override.empty()) return std::nullopt;
    return config::choose_settings_location(game_dir, user_dir, settings_override, writable);
}

LauncherSettings load_launcher_settings(const std::optional<config::SettingsLocation>& location,
                                        config::LegacySource& legacy) {
    LauncherSettings out;
    if (!location) return out;
    Diagnostics diag;
    const files::FileSystem fs(location->dir);
    if (fs.exists(location->file)) {
        auto r = config::load_settings(fs, location->file, &diag);
        if (r) {
            out.settings = r.take();
            out.from_file = true;
        } else {
            out.broken = true;
            out.notes.push_back(r.error());
        }
    } else {
        const config::LegacyValues v = legacy.read();
        if (!v.empty()) config::apply_legacy(out.settings, v, &diag);
    }
    for (const Diagnostic& d : diag)
        out.notes.push_back((d.line > 0 ? "line " + std::to_string(d.line) + ": " : std::string()) + d.text + " (" +
                            d.code + ")");
    return out;
}

bool save_launcher_settings(const config::SettingsLocation& location, const config::Settings& settings) {
    if (platform::path_kind(location.dir) == platform::PathKind::None) platform::make_dir(location.dir);
    files::FileSystem fs(location.dir);
    return config::save_settings(fs, location.file, settings);
}

bool settings_differ(const config::Settings& a, const config::Settings& b) {
    return config::format_settings(a) != config::format_settings(b);
}

}  // namespace restta::app
