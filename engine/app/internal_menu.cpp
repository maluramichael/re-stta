#include "app/internal_menu.h"

#include "core/text.h"

#include <algorithm>
#include <cstdlib>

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

InternalMenu::InternalMenu(const config::Settings& current, bool developer, bool allowed) {
    model_.load(current);
    build_entries();
    re::menu::Hooks hooks;
    hooks.label = [this](std::string_view id) { return label(id); };
    menu_.emplace(entries_, std::move(hooks));
    menu_->set_allowed(allowed);
    menu_->set_developer(developer);
    menu_->load(re::menu::Store{
        [this](const char* section, const char* key) -> std::optional<std::string> {
            const LauncherControl* c = model_.find(std::string(section) + "/" + key);
            if (!c) return std::nullopt;
            return c->value;
        },
        [](const char*, const char*, const std::string&) {},
    });
}

void InternalMenu::build_entries() {
    const auto keep = [this](std::string_view s) { return text_.emplace_back(s).c_str(); };
    for (const LauncherControl& c : model_.controls()) {
        const SettingKey* k = c.setting;
        if (!k || c.read_only) continue;
        const char* tab = keep(launcher_tab_name(k->tab));
        Entry e{keep(c.id()), tab, Kind::Toggle, keep(k->section), keep(k->key)};
        e.developer = k->tab == LauncherTab::Developer;
        switch (k->kind) {
            case SettingKind::Bool:
                e.kind = Kind::Toggle;
                e.def = k->def == "1" ? 1 : 0;
                break;
            case SettingKind::Int:
                e.kind = Kind::Number;
                e.min = static_cast<int>(k->min);
                e.max = static_cast<int>(k->max);
                e.step = step_for(*k);
                e.def = std::clamp(std::atoi(std::string(k->def).c_str()), e.min, e.max);
                break;
            case SettingKind::Choice: {
                e.kind = Kind::Choice;
                std::vector<const char*>& names = name_lists_.emplace_back();
                for (std::string_view n : text::split(k->choices, '|')) names.push_back(keep(n));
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

std::string InternalMenu::label(std::string_view id) const {
    const auto it = labels_.find(std::string(id));
    if (it != labels_.end()) return it->second;
    if (id == "on") return "On";
    if (id == "off") return "Off";
    return std::string(id);
}

bool InternalMenu::on_key(platform::Key key) {
    if (key == platform::Key::F10) {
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
    c.char_h = text.line_height(kFont);
    canvas.set_layer(950);  // über dem Zeiger (900)
    menu_->draw(c, width, height, std::max(1, height / 480));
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
    if (!settings_differ(next, base)) return std::nullopt;
    return next;
}

}  // namespace restta::app
