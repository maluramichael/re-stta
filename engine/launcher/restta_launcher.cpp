// restta_launcher.h. anvil works with UTF-8 paths; the engine and its file functions take the ANSI code page of
// Windows, so every path goes through ansi() before it reaches engine code.
#include "restta_launcher.h"

#include "app/command_line.h"
#include "app/game_dir.h"
#include "config/legacy_registry.h"
#include "config/setting_keys.h"
#include "config/settings.h"
#include "core/files.h"
#include "mods/mod_set.h"
#include "platform/platform.h"

#include <re/launcher/performance.h>
#include <re/launcher/standard.h>
#include <re/settings_keys.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <string_view>

extern const unsigned char restta_title[], restta_lettering[], restta_spine[], restta_icon[];
extern const unsigned int restta_title_size, restta_lettering_size, restta_spine_size, restta_icon_size;

namespace restta::launcher {

using re::launcher::Control;
using re::launcher::IniFile;
using re::launcher::Kind;
namespace rl = re::launcher;
namespace rs = re::settings;
namespace ui = re::launcher::ui;

namespace {

constexpr const char* kIni = "restta";  // id of restta.ini; the first one, so -ini names it
constexpr const char* kOwnIni = "launcher";

std::string ansi(const std::string& utf8) {
    std::string out;
    return rl::to_ansi(utf8, &out) ? out : utf8;
}

bool one_of(std::string_view name, std::initializer_list<std::string_view> list) {
    return std::find(list.begin(), list.end(), name) != list.end();
}

// "window" as "Window"; the words with a name of their own are listed.
std::string choice_label(std::string_view word) {
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 5> kNamed = {
        {{"eng", "English"},
         {"ger", "Deutsch"},
         {"fre",
          "Fran\xc3\xa7"
          "ais"},
         {"spa", "Espa\xc3\xb1ol"},
         {"borderless", "Borderless window"}}};
    for (const auto& [from, to] : kNamed)
        if (from == word) return std::string(to);
    std::string out(word);
    if (!out.empty() && out[0] >= 'a' && out[0] <= 'z') out[0] = static_cast<char>(out[0] - 'a' + 'A');
    return out;
}

std::vector<rl::Choice> choices_of(std::string_view list) {
    std::vector<rl::Choice> out;
    for (size_t from = 0; from <= list.size();) {
        const size_t to = std::min(list.find('|', from), list.size());
        const std::string_view word = list.substr(from, to - from);
        out.push_back({std::string(word), choice_label(word), {}});
        from = to + 1;
    }
    return out;
}

// anvil draws a control without a page into the main view, so it has to be hidden too. It shows up there while its
// value is wrong: a hidden control is not checked.
void hide(Control& c) {
    c.shown_when([&c](const rl::Model& model) { return !model.problem(c).empty(); });
}

// "": kept in the model and in the file, not shown. Two options of the original whose meaning nobody knows, and the
// old key Fullscreen that the engine only reads.
const char* page_of(const config::SettingKey& k) {
    if (one_of(k.key, {"value_28", "unknown_38", "Fullscreen"})) return "";
    if (one_of(k.key, {"sound_quality", "hardware_sound"})) return "sound";
    switch (k.tab) {
        case config::LauncherTab::Graphics:
            return "picture";
        case config::LauncherTab::Controls:
            return "controls";
        case config::LauncherTab::Mods:
            return "mods";
        case config::LauncherTab::Developer:  // no setting has it, only switches
        case config::LauncherTab::Game:
            break;
    }
    return "game";
}

// The one switch for testers. Its help names the key that opens the menu in the game, as chosen on Controls.
void describe_cheats(rl::Model& model) {
    model.find(rs::kCheatsKey)
        ->in_group("Testing")
        .with_help("For testing: the menu in the game (key " + model.value(rs::kMenuKeyKey) +
                   ") gets a teleporter into every mission.");
}

// Rows without a control of their own here: Height is part of the resolution, and the performance display has the
// same two controls in all our games, with their help text and German texts (anvil).
bool covered_elsewhere(rl::Model& model, const config::SettingKey& k) {
    if (k.key == re::perf::kLevelKey) rl::add_performance_display(model, page_of(k), kIni, std::string(k.section));
    return k.key == rs::kHeightKey || k.key == re::perf::kLevelKey || k.key == re::perf::kCornerKey;
}

// The window size: the sizes the game offers, at least the front end of the original.
Control& add_resolution(rl::Model& model, const config::SettingKey& k) {
    const config::DisplaySettings defaults;
    const std::string section(k.section);
    Control& c = rl::add_window_size(model, kIni, section, defaults.width, defaults.height);
    c.choices.clear();
    for (const char* size : {"640x480", "800x600", "1024x768", "1280x720", "1280x960", "1600x900", "1600x1200",
                             "1920x1080", "2560x1440", "3840x2160"})
        c.choices.push_back({size, size, {}});
    const std::string height(config::find_setting_key(k.section, rs::kHeightKey)->formerly);
    return c.formerly_pair(section, std::string(k.formerly), height)
        .with_help("restta.ini [" + section + "] width and height, at least 640x480.")
        .with_check([](const rl::Model&, const std::string& v) {
            int w = 0, h = 0;
            return rl::parse_size(v, &w, &h) && w >= config::kMinWidth && h >= config::kMinHeight
                       ? std::string()
                       : "Window size: at least 640x480.";
        });
}

// The settings every game has come from anvil, so key, values and label are the same everywhere. nullptr for one of
// this game only.
Control* add_shared(rl::Model& model, const config::SettingKey& k) {
    const std::string section(k.section), initial(k.def), former(k.formerly);
    const bool on = initial == "1";
    Control* c = nullptr;
    if (k.key == rs::kWidthKey) return &add_resolution(model, k);
    constexpr bool kExclusiveFullscreen = true;
    if (k.key == rs::kWindowKey)
        return &rl::add_window_mode(model, kIni, section, kExclusiveFullscreen, initial)
                    .formerly(section, former, {{"window", rs::kWindowValues[0]}});
    for (const rs::Volume channel : {rs::Volume::Music, rs::Volume::Sfx, rs::Volume::Voice})
        if (k.key == rs::kVolumeKeys[static_cast<int>(channel)])
            return &rl::add_volume(model, kIni, section, channel, std::stoi(initial))
                        .formerly_scaled(section, former, 1.0);
    if (k.key == rs::kIntegerScaleKey) c = &rl::add_integer_scale(model, kIni, section, on);
    if (k.key == rs::kBordersKey) c = &rl::add_borders(model, kIni, section, initial);
    if (k.key == rs::kVsyncKey) c = &rl::add_vsync(model, kIni, section, on);
    if (k.key == rs::kSkipIntroKey) c = &rl::add_skip_intro(model, kIni, section, on);
    if (k.key == rs::kCheatsKey) c = &rl::add_cheats(model, kIni, section, on);
    if (k.key == rs::kMenuKeyKey) {
        c = &rl::add_menu_key(model, kIni, section, initial);
        c->key_names = config::menu_key_names();
    }
    return c ? &c->formerly(section, former) : nullptr;
}

// A setting of this game only.
Control& add_own(rl::Model& model, const config::SettingKey& k) {
    const std::string section(k.section), key(k.key), id = section + "/" + key, label(k.label);
    Control* c = nullptr;
    if (key == "sound_quality") {
        c = &model.add(page_of(k), Kind::Choice, id, "Sound quality");
        c->with_choices({{"0", "22 kHz", {}}, {"1", "44.1 kHz", {}}, {"2", "48 kHz", {}}});
    } else if (key == "hardware_sound" || k.kind == config::SettingKind::Bool) {
        c = &model.add(page_of(k), Kind::Check, id, label);
    } else if (k.kind == config::SettingKind::Choice) {
        c = &model.add(page_of(k), Kind::Choice, id, label);
        c->with_choices(choices_of(k.choices));
    } else if (k.kind == config::SettingKind::Text) {
        c = &model.add(page_of(k), Kind::Path, id, label);
    } else {
        c = &model.add(page_of(k), Kind::Number, id, label);
        c->with_range(k.min, k.max);
        c->whole = k.kind == config::SettingKind::Int;
    }
    c->with_default(std::string(k.def)).stored(kIni, section, key).with_help("restta.ini [" + section + "] " + key);
    if (!k.formerly.empty()) c->formerly(section, std::string(k.formerly));
    if (key == "Fullscreen") c->read_only = true;
    if (c->page.empty()) hide(*c);
    return *c;
}

// One control per row of the settings table.
void declare_settings(rl::Model& model) {
    for (const config::SettingKey& k : config::setting_keys()) {
        if (covered_elsewhere(model, k)) continue;
        if (!add_shared(model, k)) add_own(model, k);
    }
}

std::string help_of(const app::SwitchInfo& s) {
    std::string help(s.name);
    if (!s.example.empty()) help += ", e.g. " + std::string(s.example);
    if (s.arg == app::SwitchArg::List) help += " (several with ';' or space)";
    if (s.name == "--dev") help += ". Never used in acceptance runs.";
    if (s.name == "--headless" || s.name == "--background")
        help += ". The game then has no visible window: only the Task Manager ends it.";
    return help;
}

// The control that takes the value of one switch.
Control& add_switch(rl::Model& model, const app::SwitchInfo& s) {
    const std::string name(s.name), label(s.label);
    const char* page = s.tab == config::LauncherTab::Mods ? "mods" : "";  // "": no control to see
    if (name == "--mods") return model.add(page, Kind::Path, "mods_dir", label).as_switch(name);
    if (one_of(s.name, {"sound", "--integer", "--mousecapture"}))
        return model.add(page, Kind::Choice, name, label)
            .with_choices({{"", "(not set)", {}}, {"0", "Off", {}}, {"1", "On", {}}})
            .as_switch(name);
    switch (s.arg) {
        case app::SwitchArg::None:
            return model.add(page, Kind::Check, name, label).as_flag({name});
        case app::SwitchArg::Choice: {
            std::vector<rl::Choice> choices = choices_of(s.choices);
            choices.insert(choices.begin(), {"", "(not set)", {}});
            return model.add(page, Kind::Choice, name, label).with_choices(std::move(choices)).as_switch(name);
        }
        case app::SwitchArg::Int: {
            Control& c = model.add(page, Kind::Number, name, label).as_switch(name);
            // The original switches (no dash) take any int32, like sscanf %d.
            c.with_range(name.starts_with("-") ? 0.0 : -2147483648.0, 4294967295.0);
            c.whole = true;
            return c;
        }
        case app::SwitchArg::Text:
        case app::SwitchArg::List:
            break;
    }
    return model.add(page, Kind::Text, name, label)
        .as_switch(name, s.arg == app::SwitchArg::List ? rl::Form::Each : rl::Form::Value);
}

// One control per row of the switch table: for one start only, passed to the engine, never stored. Only those for mods
// are shown, the others are for developers: they stay on the command line of the launcher.
void declare_switches(rl::Model& model) {
    for (const app::SwitchInfo& s : app::switch_table()) {
        if (s.name == "--data") continue;  // the game folder
        Control& c = add_switch(model, s).with_help(help_of(s));
        if (c.page.empty())
            hide(c);
        else
            c.in_group("For one start");
    }
}

// The values of restta.ini that the registry of the original gives on a first start, as the engine would import them.
void import_original(rl::Model& model) {
    config::RegistrySource legacy;
    const config::LegacyValues values = legacy.read();
    if (values.empty()) return;
    config::Settings settings;
    Diagnostics diag;
    config::apply_legacy(settings, values, &diag);
    IniFile ini(true);
    ini.parse(config::format_settings(settings));
    for (Control& c : model.controls()) {
        if (c.ini.empty() || c.ini[0].ini != kIni || c.changed()) continue;
        auto value = ini.get(c.ini[0].section, c.ini[0].key);
        if (value && c.size_pair) {
            const auto height = ini.get(c.ini[1].section, c.ini[1].key);
            value = *value + "x" + height.value_or("480");
        }
        if (value) c.value = c.loaded = *value;
    }
}

}  // namespace

rl::Info info() {
    return {"restta", "Starship Troopers", RESTTA_VERSION, "RESTTA", {"restta"}, true};
}

ui::Theme theme() {
    ui::Theme t;
    t.dark = ui::rgb(0x0B1622);
    t.light = ui::rgb(0xE6EBF1);
    t.main = ui::rgb(0xB8C4D0);  // the silver of the icon
    t.on_main = ui::rgb(0x0B1622);
    t.hot = ui::rgb(0xFFD02E);
    t.table = ui::rgb(0x0B1622);
    t.play = ui::rgb(0xC8331F);
    t.on_play = ui::rgb(0xFFFFFF);
    ui::decode_png(restta_title, restta_title_size, &t.title);
    ui::decode_png(restta_lettering, restta_lettering_size, &t.lettering);
    ui::decode_png(restta_spine, restta_spine_size, &t.spine);
    ui::decode_png(restta_icon, restta_icon_size, &t.icon);
    t.name = "Starship Troopers";
    t.folder_hint = "Choose the folder of the installed game (with Locale, units and missions).";
    return t;
}

void Launcher::declare() {
    texts.language = "en";  // the labels of this game have no other language yet, a mix of two reads badly
    rl::IniSpec engine{kIni, config::kSettingsFile};
    engine.ansi = true;
    engine.write_all = true;  // the engine imports the original's registry only while restta.ini is missing
    add_ini(engine);
    const rl::IniSpec own{kOwnIni, "restta-launcher.ini"};
    add_ini(own);

    model.add("", Kind::Path, "game_dir", "Game folder").stored(kOwnIni, "launcher", "folder").as_switch("--data");
    for (const char* page : {"game", "picture", "sound", "controls", "mods"}) rl::add_standard_page(model, page);
    use_mods("mods", mods::kEngineVersion, mods::kLuaApiVersion);
    model.add("mods", Kind::List, "mods", "Mods");
    declare_settings(model);
    describe_cheats(model);
    declare_switches(model);
    model.add("game", Kind::Message, "settings_file", "Settings file");
}

std::vector<std::string> Launcher::folder_candidates() {
    // The setup puts the launcher into the game folder; RESTTA_DATA is the engine's own fallback.
    return {dir(), rl::env_value("RESTTA_DATA"), rl::setup_entry("re-stta", "InstallLocation")};
}

rl::FolderState Launcher::check_folder(const std::string& folder) {
    rl::FolderState state = rl::Launcher::check_folder(folder);
    if (state.ok && !app::looks_like_game_dir(ansi(folder)))
        state = {false, rl::Severity::Error,
                 tr("This is not a Starship Troopers folder: Locale, units or missions are missing.")};
    return state;
}

std::string Launcher::ini_path(const rl::IniSpec& spec) const {
    if (spec.id != kIni) return rl::Launcher::ini_path(spec);
    // The same choice as the engine (config::choose_settings_location).
    const config::SettingsLocation location = config::choose_settings_location(
        ansi(folder()), platform::user_config_dir(), ansi(model.value("--settings")), config::dir_writable);
    return rl::from_ansi(location.path());
}

bool Launcher::ini_allowed(size_t index) const {
    // --settings names a file of this run, so it is read and written in background runs too.
    return (index == 0 && !model.value("--settings").empty()) || rl::Launcher::ini_allowed(index);
}

void Launcher::loaded() {
    describe_cheats(model);
    Control* note = model.find("settings_file");
    if (!ini_allowed(0)) {
        note->value = tr("Background run: settings are neither read nor written.");
        return;
    }
    // The file the core reads: the one of -ini, else the engine's choice.
    const std::string path = switches().ini.empty() ? ini_path({kIni, config::kSettingsFile}) : switches().ini;
    note->value = path;
    std::string text;
    if (!rl::read_file(path, &text))
        import_original(model);
    else if (!config::parse_settings(text))
        note->value = tr("%1 is not a settings file: the defaults are shown.", {path});
}

void Launcher::changed(const std::string& id) {
    if (id == "--settings") reload();
    if (id == rs::kMenuKeyKey) describe_cheats(model);
    // The engine counts a relative --mods from the working folder, the core from the program folder.
    if (id == "mods_dir" && !model.value(id).empty()) {
        std::error_code error;
        const auto full = std::filesystem::absolute(ansi(model.value(id)), error);
        const std::string absolute = error ? std::string() : rl::from_ansi(full.string());
        if (!absolute.empty() && absolute != model.value(id)) set(id, absolute);  // reads the folder again
    }
}

bool Launcher::launcher_switch(const std::string& name, const std::function<std::string()>& next) {
    // The engine takes these with two dashes too.
    if (name != "--skipintro" && !name.starts_with("--autopilot-") && !name.starts_with("--showcase")) return false;
    const Control* c = model.find(name.substr(1));
    if (!c) return false;
    const std::string id = c->id;
    return model.set(id, c->kind == Kind::Check ? "1" : next());
}

std::vector<std::string> Launcher::arguments() {
    std::vector<std::string> out = rl::Launcher::arguments();
    // -ini: the engine has to read the file the launcher edits.
    if (!switches().ini.empty() && model.value("--settings").empty()) {
        out.emplace_back("--settings");
        out.push_back(switches().ini);
    }
    return out;
}

std::vector<rl::ModConflict> Launcher::mod_conflicts() {
    // The engine also finds two mods that change the same text line or table cell.
    std::vector<mods::LoadLine> lines;
    for (const rl::Mod& m : mods.list()) lines.push_back({ansi(m.folder), m.enabled});
    const mods::ModSet set = mods::build_mods(ansi(mods.dir()), lines, model.value("Game/language"));
    std::vector<rl::ModConflict> out;
    out.reserve(set.conflicts.size() + set.mods.size());
    for (const mods::ModConflict& c : set.conflicts) out.push_back({rl::from_ansi(c.what), c.winner, c.loser});
    // A note without a loser is shown as it is: a script the engine cannot load, e.g. a missing file.
    for (const mods::ModInfo& m : set.mods)
        if (!m.script.empty() && !m.script_ok && !m.note.empty())
            out.push_back({rl::from_ansi(m.name + ": " + m.note), {}, {}});
    // Mods left out and keys that a table rejected.
    for (const std::string& s : set.skipped) out.push_back({rl::from_ansi(s), {}, {}});
    return out;
}

rl::RunResult Launcher::run_engine(const rl::Run& r) {
    rl::Run run = r;
    run.dir.clear();  // relative paths in switches count from where the launcher was started
    if (run.wait) run.timeout_ms = 60 * 60 * 1000;  // a whole autopilot run goes through here
    return rl::run(run);
}

}  // namespace restta::launcher
