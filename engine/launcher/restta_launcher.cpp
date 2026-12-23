// restta_launcher.h. anvil works with UTF-8 paths; the engine and its file functions take the ANSI code page of
// Windows, so every path goes through ansi() before it reaches engine code.
#include "restta_launcher.h"

#include "app/command_line.h"
#include "app/game_dir.h"
#include "assets/b2d.h"
#include "assets/image.h"
#include "config/legacy_registry.h"
#include "config/setting_keys.h"
#include "config/settings.h"
#include "core/files.h"
#include "mods/mod_set.h"
#include "platform/platform.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <string_view>

extern const unsigned char restta_title[], restta_icon[];
extern const unsigned int restta_title_size, restta_icon_size;

namespace restta::launcher {

using re::launcher::Control;
using re::launcher::IniFile;
using re::launcher::Kind;
namespace rl = re::launcher;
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

const char* page_of(const config::SettingKey& k) {
    if (one_of(k.key, {"sound_quality", "hardware_sound", "volume_effects", "volume_music", "volume_speech"}))
        return "sound";
    switch (k.tab) {
        case config::LauncherTab::Graphics:
            return "picture";
        case config::LauncherTab::Controls:
            return "controls";
        case config::LauncherTab::Developer:
            return "workshop";
        case config::LauncherTab::Mods:
            return "mods";
        case config::LauncherTab::Game:
            break;
    }
    return "game";
}

// One control per row of the settings table.
void declare_settings(rl::Model& model) {
    for (const config::SettingKey& k : config::setting_keys()) {
        const std::string section(k.section), key(k.key), id = section + "/" + key;
        if (key == "Height") continue;  // part of the resolution
        if (key == "Width") {
            Control& c = model.add("picture", Kind::Choice, "resolution", "Window size");
            c.editable = true;
            for (const char* size : {"640x480", "800x600", "1024x768", "1280x720", "1280x960", "1600x900", "1600x1200",
                                     "1920x1080", "2560x1440", "3840x2160"})
                c.choices.push_back({size, size, {}});
            c.stored_size(kIni, section, "Width", "Height")
                .with_default("640x480")
                .with_help("restta.ini [Display] Width and Height, at least 640x480.")
                .with_check([](const rl::Model&, const std::string& v) {
                    int w = 0, h = 0;
                    return rl::parse_size(v, &w, &h) && w >= config::kMinWidth && h >= config::kMinHeight
                               ? std::string()
                               : "Window size: at least 640x480.";
                });
            continue;
        }

        const std::string label(k.label);
        Control* c = nullptr;
        if (key == "sound_quality") {
            c = &model.add(page_of(k), Kind::Choice, id, "Sound quality");
            c->with_choices({{"0", "22 kHz", {}}, {"1", "44.1 kHz", {}}, {"2", "48 kHz", {}}});
        } else if (key == "hardware_sound" || k.kind == config::SettingKind::Bool) {
            c = &model.add(page_of(k), Kind::Check, id, label);
        } else if (key.starts_with("volume_")) {
            c = &model.add(page_of(k), Kind::Slider, id, label);
            c->with_range(k.min, k.max, 0.05);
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
        c->with_default(std::string(k.def)).stored(kIni, section, key);
        c->with_help("restta.ini [" + section + "] " + key);
        if (one_of(k.key, {"unknown_14", "flag_1c", "value_28", "unknown_38", "level_18"}))
            c->in_group("Original options of unknown meaning");
        if (key == "Fullscreen") {
            c->read_only = true;
            c->disabled_when([](const rl::Model&) { return std::string("Old key, the engine only reads it."); });
        }
    }
}

// The group of a switch on the Workshop page.
const char* group_of(const app::SwitchInfo& s) {
    if (s.tab == config::LauncherTab::Mods) return "For one start";
    if (s.name.starts_with("-autopilot")) return "Autopilot";
    if (s.name.starts_with("-showcase")) return "Showcase";
    switch (s.tab) {
        case config::LauncherTab::Game:
            return "Sound and intro";
        case config::LauncherTab::Graphics:
            return "Picture for one start";
        case config::LauncherTab::Controls:
            return "Input for one start";
        default:
            return "Test runs";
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
    const char* page = s.tab == config::LauncherTab::Mods ? "mods" : "workshop";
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

// One control per row of the switch table: for one start only, passed to the engine, never stored.
void declare_switches(rl::Model& model) {
    for (const app::SwitchInfo& s : app::switch_table())
        if (s.name != "--data")  // the game folder
            add_switch(model, s).in_group(group_of(s)).with_help(help_of(s));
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
    ui::decode_png(restta_icon, restta_icon_size, &t.icon);
    t.title_focus_x = 0.2f;  // the logo of the game, the trooper of our picture
    t.name = "Starship Troopers";
    t.folder_hint = "Choose the folder of the installed game (with Locale, units and missions).";
    return t;
}

rl::Picture Launcher::title_picture() {
    const files::FileSystem fs(ansi(folder()));
    auto doc = assets::load_b2d(fs, "Interface/Interface.b2d");
    if (!doc) return {};
    const assets::B2dFrame* frame = doc.value().find_frame("StarshipTroopersBackground");
    if (!frame || frame->width <= 0 || frame->height <= 0) return {};
    rl::Picture out;
    out.width = frame->width;
    out.height = frame->height;
    out.argb.assign(static_cast<size_t>(out.width) * static_cast<size_t>(out.height), 0xff000000u);
    for (const assets::B2dBitmap& b : frame->bitmaps) {
        const assets::B2dTexture* texture = doc.value().find_texture(b.texture_uid);
        if (!texture) continue;
        const auto bytes = fs.read_all(doc.value().texture_path(*texture));
        if (!bytes) continue;
        const auto image = assets::decode_ppm(*bytes);
        if (!image) continue;
        const assets::Image& src = image.value();
        for (int y = std::max(0, -b.y); y < b.h && b.y + y < out.height; ++y) {
            const int sy =
                std::clamp(static_cast<int>((b.v + b.dv * (static_cast<float>(y) + 0.5f) / static_cast<float>(b.h)) *
                                            static_cast<float>(src.height)),
                           0, src.height - 1);
            for (int x = std::max(0, -b.x); x < b.w && b.x + x < out.width; ++x) {
                const int sx = std::clamp(
                    static_cast<int>((b.u + b.du * (static_cast<float>(x) + 0.5f) / static_cast<float>(b.w)) *
                                     static_cast<float>(src.width)),
                    0, src.width - 1);
                const uint8_t* p =
                    &src.pixels[static_cast<size_t>(sy * src.width + sx) * static_cast<size_t>(src.channels())];
                if (src.channels() == 4 && p[3] < 128) continue;
                out.argb[static_cast<size_t>((b.y + y) * out.width + b.x + x)] =
                    0xff000000u | (uint32_t{p[0]} << 16) | (uint32_t{p[1]} << 8) | uint32_t{p[2]};
            }
        }
    }
    return out;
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
    model.add_page("game", "Game");
    model.add_page("picture", "Picture");
    model.add_page("sound", "Sound");
    model.add_page("controls", "Controls");
    model.add_page("mods", "Mods");
    constexpr bool kDeveloperPage = true;
    model.add_page("workshop", "Workshop", kDeveloperPage);
    use_mods("mods", mods::kEngineVersion, mods::kLuaApiVersion);
    model.add("mods", Kind::List, "mods", "Mods");
    declare_settings(model);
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
    const mods::ModSet set = mods::build_mods(ansi(mods.dir()), lines, model.value("Game/Language"));
    std::vector<rl::ModConflict> out;
    out.reserve(set.conflicts.size() + set.mods.size());
    for (const mods::ModConflict& c : set.conflicts) out.push_back({rl::from_ansi(c.what), c.winner, c.loser});
    // A note without a loser is shown as it is: a script the engine cannot load, e.g. a missing file.
    for (const mods::ModInfo& m : set.mods)
        if (!m.script.empty() && !m.script_ok && !m.note.empty())
            out.push_back({rl::from_ansi(m.name + ": " + m.note), {}, {}});
    return out;
}

rl::RunResult Launcher::run_engine(const rl::Run& r) {
    rl::Run run = r;
    run.dir.clear();  // relative paths in switches count from where the launcher was started
    if (run.wait) run.timeout_ms = 60 * 60 * 1000;  // a whole autopilot run goes through here
    return rl::run(run);
}

}  // namespace restta::launcher
