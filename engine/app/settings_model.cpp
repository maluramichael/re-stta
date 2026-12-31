// The settings of restta.ini as a list of values (app/settings_model.h).
#include "app/settings_model.h"

#include "core/files.h"
#include "core/text.h"
#include "data/ini.h"

#include <re/settings_keys.h>

#include <cmath>
#include <optional>

namespace restta::app {

namespace {

using config::LauncherTab;
using config::SettingKey;
using config::SettingKind;

// Old key: only read by the engine (config/settings.h), the entry only shows it.
constexpr std::string_view kReadOnlySection = "Display";
constexpr std::string_view kReadOnlyKey = "Fullscreen";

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
    // The menu offers a few keys, the file may name any of config/menu_key.h.
    if (k.key == re::settings::kMenuKeyKey) return config::normalize_menu_key(v);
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

void report(std::vector<std::string>* errors, std::string text) {
    if (errors) errors->push_back(std::move(text));
}

}  // namespace

std::string SettingControl::id() const {
    return std::string(setting->section) + "/" + std::string(setting->key);
}

SettingsModel::SettingsModel() {
    for (const SettingKey& k : config::setting_keys()) {
        SettingControl c;
        c.setting = &k;
        c.read_only = files::iequals(k.section, kReadOnlySection) && files::iequals(k.key, kReadOnlyKey);
        c.value = std::string(k.def);
        controls_.push_back(std::move(c));
    }
}

const SettingControl* SettingsModel::find(std::string_view id) const {
    for (const SettingControl& c : controls_)
        if (files::iequals(c.id(), id)) return &c;
    return nullptr;
}

bool SettingsModel::set(std::string_view id, std::string_view value) {
    const SettingControl* found = find(id);
    if (!found || found->read_only) return false;
    controls_[static_cast<size_t>(found - controls_.data())].value = std::string(value);
    return true;
}

void SettingsModel::load(const config::Settings& s) {
    const std::vector<std::string> values = setting_values(s);
    // Die ersten Elemente sind die Einstellungen in der Reihenfolge der Tabelle (Konstruktor).
    for (size_t i = 0; i < values.size(); ++i) controls_[i].value = values[i];
}

config::Settings SettingsModel::apply(const config::Settings& base, std::vector<std::string>* errors) const {
    const std::vector<std::string> before = setting_values(base);
    std::string ini;
    std::string_view section;
    for (size_t i = 0; i < before.size(); ++i) {
        const SettingControl& c = controls_[i];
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

std::string_view tab_name(LauncherTab tab) {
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

bool settings_differ(const config::Settings& a, const config::Settings& b) {
    return config::format_settings(a) != config::format_settings(b);
}

}  // namespace restta::app
