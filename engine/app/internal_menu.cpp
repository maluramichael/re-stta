#include "app/internal_menu.h"

#include "core/text.h"

#include <re/key_names.h>
#include <re/menu_standard.h>
#include <re/settings_keys.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <limits>

namespace restta::app {

namespace {

using config::LauncherTab;
using config::SettingKey;
using config::SettingKind;
using re::menu::Entry;
using re::menu::Kind;
using re::menu::Nav;

// Zahlen in Schritten, mit denen man in endlicher Zeit von min nach max kommt.
int step_for(const SettingKey& k) {
    const double span = k.max - k.min;
    if (span <= 100) return 1;
    return span <= 1000 ? 10 : 100;
}

// Grenzen der Tabelle sind double und reichen bis 4294967295 (unknown_38): ungekürzt gecastet wird daraus INT_MIN,
// die Obergrenze läge dann unter der Untergrenze.
int to_int(double v) {
    constexpr double kLow = std::numeric_limits<int>::min();
    constexpr double kHigh = std::numeric_limits<int>::max();
    return static_cast<int>(std::clamp(v, kLow, kHigh));
}

// The tab of a setting's row, nullptr: no row.
const char* menu_tab(const SettingKey& k) {
    if (k.key == "value_28" || k.key == "unknown_38" || k.key == re::settings::kCheatsKey) return nullptr;
    if (k.key == "sound_quality" || k.key == "hardware_sound") return re::menu::kTabSound;
    switch (k.tab) {
        case LauncherTab::Game:
            return re::menu::kTabGame;
        case LauncherTab::Graphics:
            return re::menu::kTabPicture;
        case LauncherTab::Controls:
            return re::menu::kTabControls;
        default:
            return nullptr;
    }
}

// The rows every game of the family has, under the sections of restta.ini.
std::vector<Entry> shared_entries() {
    constexpr bool kHasExclusiveFullscreen = true;
    std::vector<Entry> entries = re::menu::window_entries("Display", kHasExclusiveFullscreen);
    const auto volumes = re::menu::volume_entries("Options", {"music", "sfx", "voice"});
    entries.insert(entries.end(), volumes.begin(), volumes.end());
    entries.push_back(re::menu::skip_intro_entry("Game"));
    entries.push_back(re::menu::menu_key_entry("Game"));
    return entries;
}

std::size_t tab_position(const Entry& e) {
    const auto* tab =
        std::find(std::begin(re::menu::kStandardTabs), std::end(re::menu::kStandardTabs), std::string_view(e.tab));
    return static_cast<std::size_t>(tab - std::begin(re::menu::kStandardTabs));
}

std::optional<Nav> nav_for(platform::Key key) {
    switch (key) {
        case platform::Key::Up:
            return Nav::Up;
        case platform::Key::Down:
            return Nav::Down;
        case platform::Key::Left:
            return Nav::Left;
        case platform::Key::Right:
            return Nav::Right;
        case platform::Key::Tab:
            return Nav::NextTab;
        case platform::Key::Enter:
            return Nav::Activate;
        case platform::Key::Escape:
            return Nav::Back;
        default:
            return std::nullopt;
    }
}

}  // namespace

InternalMenu::InternalMenu(const config::Settings& current, MenuMode mode, SaveList saves, TeleportMenu teleport)
    : saves_(std::move(saves)), teleport_(std::move(teleport)) {
    build_entries();
    build_saves();
    if (current.cheats) build_teleporter();
    std::stable_sort(entries_.begin(), entries_.end(),
                     [](const Entry& a, const Entry& b) { return tab_position(a) < tab_position(b); });
    re::menu::Hooks hooks;
    hooks.label = [this](std::string_view id) { return label(id); };
    hooks.act = [this](const char* id) { on_action(id); };
    hooks.key_name = [](int vk) { return std::string(re::key_name(vk)); };
    hooks.key_code = [](std::string_view name) {
        const int vk = re::key_from_name(name);
        return vk ? vk : -1;
    };
    menu_ = std::make_unique<re::menu::Menu>(entries_, std::move(hooks));
    menu_->set_allowed(mode.allowed);
    reload(current);
}

void InternalMenu::reload(const config::Settings& current) {
    model_.load(current);
    key_ = config::menu_key_from_name(current.menu_key).value_or(platform::Key::F10);
    menu_->load(re::menu::Store{
        [this](const char* section, const char* key) -> std::optional<std::string> {
            const SettingControl* c = model_.find(std::string(section) + "/" + key);
            if (!c) return std::nullopt;
            // The file may hold a volume like 33.5, a number row only whole ones.
            float number = 0;
            if (c->setting->kind == SettingKind::Float && text::parse_float(c->value, number))
                return std::to_string(std::lround(number));
            return c->value;
        },
        [](const char*, const char*, const std::string&) {},
    });
}

void InternalMenu::build_entries() {
    const auto keep = [this](std::string_view s) { return text_.emplace_back(s).c_str(); };
    for (const Entry& e : shared_entries()) {
        labels_[e.id] = std::string(config::find_setting_key(e.section, e.key)->label);
        entries_.push_back(e);
    }
    for (const SettingControl& c : model_.controls()) {
        const SettingKey* k = c.setting;
        if (!k || c.read_only) continue;
        const char* tab = menu_tab(*k);
        const bool shared =
            std::any_of(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.key && k->key == e.key; });
        if (!tab || shared) continue;
        Entry e{keep(c.id()), tab, Kind::Toggle, keep(k->section), keep(k->key)};
        switch (k->kind) {
            case SettingKind::Bool:
                e.kind = Kind::Toggle;
                e.def = k->def == "1" ? 1 : 0;
                break;
            case SettingKind::Int:
                e.kind = Kind::Number;
                e.min = to_int(k->min);
                e.max = to_int(k->max);
                e.step = step_for(*k);
                e.def = std::clamp(std::atoi(std::string(k->def).c_str()), e.min, e.max);
                break;
            case SettingKind::Choice: {
                e.kind = Kind::Choice;
                std::vector<const char*>& names = name_lists_.emplace_back();
                for (const std::string_view n : text::split(k->choices, '|')) names.push_back(keep(n));
                e.names = names.data();
                e.max = static_cast<int>(names.size()) - 1;
                for (int i = 0; i <= e.max; ++i)
                    if (k->def == names[static_cast<std::size_t>(i)]) e.def = i;
                break;
            }
            default:
                continue;  // Kommazahl und Text bleiben im Launcher
        }
        labels_[e.id] = std::string(k->label);
        entries_.push_back(e);
    }
}

void InternalMenu::build_saves() {
    const auto keep = [this](std::string_view s) { return text_.emplace_back(s).c_str(); };
    for (const std::string& name : saves_.names) {
        const char* id = keep("save:" + name);
        save_names_[id] = name;
        entries_.push_back(Entry{id, re::menu::kTabSaves, Kind::Action});
    }
    // Ohne Stände bleibt der Reiter leer, also gibt es ihn nicht.
}

void InternalMenu::build_teleporter() {
    if (teleport_.levels.empty()) return;
    const auto keep = [this](std::string_view s) { return text_.emplace_back(s).c_str(); };
    const auto choice = [&](const char* id, std::vector<const char*>& names) {
        Entry e{id, re::menu::kTabCheats, Kind::Choice};
        e.names = names.data();
        e.max = static_cast<int>(names.size()) - 1;
        entries_.push_back(e);
    };
    std::vector<const char*>& levels = name_lists_.emplace_back();
    for (const std::string& l : teleport_.levels) levels.push_back(keep(l));
    std::vector<const char*>& kits = name_lists_.emplace_back();
    for (const char* kit : {"as carried", "as in a new game", "everything"}) kits.push_back(kit);
    choice("teleport.level", levels);
    choice("teleport.kit", kits);
    entries_.push_back(Entry{"teleport.go", re::menu::kTabCheats, Kind::Action});
    labels_["teleport.level"] = "Level";
    labels_["teleport.kit"] = "Equipment";
    labels_["teleport.go"] = "Jump (Enter)";
}

void InternalMenu::on_action(std::string_view id) {
    if (id == "teleport.go") {
        const int level = menu_->value("teleport.level");
        const auto kit = static_cast<TeleportKit>(menu_->value("teleport.kit"));
        menu_->close();
        if (teleport_.jump) teleport_.jump(level, kit);
        return;
    }
    const auto it = save_names_.find(std::string(id));
    if (it == save_names_.end() || removed_[it->first]) return;
    if (armed_ != it->first) {  // erster Enter: nachfragen
        armed_ = it->first;
        return;
    }
    armed_.clear();
    removed_[it->first] = saves_.remove && saves_.remove(it->second);
}

std::string InternalMenu::label(std::string_view id) const {
    if (const auto s = save_names_.find(std::string(id)); s != save_names_.end()) {
        const auto r = removed_.find(s->first);
        if (r != removed_.end() && r->second) return s->second + " (deleted)";
        if (armed_ == s->first) return "Delete " + s->second + "? Press Enter again";
        return s->second + " (Enter deletes)";
    }
    const auto it = labels_.find(std::string(id));
    if (it != labels_.end()) return it->second;
    if (id == "on") return "On";
    if (id == "off") return "Off";
    // Choices of the performance display
    if (id == "small") return "Small";
    if (id == "detailed") return "Detailed";
    if (id == "top_left") return "Top left";
    if (id == "top_right") return "Top right";
    if (id == "bottom_left") return "Bottom left";
    if (id == "bottom_right") return "Bottom right";
    return std::string(id);
}

bool InternalMenu::on_key(platform::Key key) {
    if (menu_->capturing()) {
        capture_key(key);
        return true;
    }
    if (key == key_) {
        menu_->toggle();
        return true;
    }
    if (!menu_->is_open()) return false;
    if (const auto n = nav_for(key)) {
        const bool value_change = *n == Nav::Left || *n == Nav::Right || *n == Nav::Activate;
        menu_->nav(*n);
        if (value_change) changed_ = true;
    }
    return true;  // ein offenes Menü verbraucht alle Tasten
}

// The row of the menu key waits for a key: Esc gives up, the keys that drive the menu cannot open it.
void InternalMenu::capture_key(platform::Key key) {
    if (const auto n = nav_for(key)) {
        if (*n == Nav::Back) menu_->nav(Nav::Back);
        return;
    }
    const int vk = re::key_from_name(config::menu_key_name(key));
    if (vk && menu_->capture(vk)) changed_ = true;
}

void InternalMenu::draw(ui::Canvas& canvas, const ui::TextRenderer& text, int width, int height) const {
    if (!menu_->is_open()) return;
    constexpr ui::FontId kFont = ui::FontId::TextBlocks;
    re::menu::Canvas c;
    c.fill = [&canvas](int x, int y, int w, int h, std::uint32_t argb) {
        canvas.quad(
            ui::kNoTexture,
            ui::RectF::xywh(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h)),
            ui::RectF{0, 0, 1, 1}, argb);
    };
    c.text = [&](int x, int y, const std::string& s, std::uint32_t argb) {
        ui::TextStyle style;
        style.font = kFont;
        style.colour = argb;
        text.draw(canvas, s, static_cast<float>(x), static_cast<float>(y), style);
    };
    c.text_width = [&](const std::string& s) { return text.width(kFont, s); };
    // Menu::draw deckelt die Breite bei 160 * Maßstab: mit doppeltem Maßstab und halber Zeilenhöhe wird das Feld
    // 320 breit (Zeilenabstand bleibt Schrifthöhe plus Rand), die Zeilen passen mit den langen Beschriftungen.
    c.char_h = text.line_height(kFont) / 2;
    canvas.set_layer(950);  // über dem Zeiger (900)
    menu_->draw(c, width, height, 2 * std::max(1, height / 480));
}

void InternalMenu::write_back() {
    menu_->save(re::menu::Store{
        nullptr,
        [this](const char* section, const char* key, const std::string& value) {
            model_.set(std::string(section) + "/" + key, value);
        },
    });
}

std::optional<config::Settings> InternalMenu::take_changes(const config::Settings& base) {
    if (!changed_) return std::nullopt;
    changed_ = false;
    write_back();
    config::Settings next = model_.apply(base);
    key_ = config::menu_key_from_name(next.menu_key).value_or(key_);
    if (!settings_differ(next, base)) return std::nullopt;
    return next;
}

}  // namespace restta::app
