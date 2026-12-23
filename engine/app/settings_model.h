// The settings of restta.ini as a list of values: one entry per row of config::setting_keys(). The internal menu
// (app/internal_menu) edits them. restta-launcher has its own model, the one of anvil (engine/launcher).
//
// The values run through config::format_settings and config::parse_settings, the same code the engine uses, so the
// model does not know the fields of config::Settings itself.
//
// Values are text: check "0"/"1", field anything, choice one of the words of SettingKey::choices.
#pragma once

#include "config/setting_keys.h"
#include "config/settings.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

struct SettingControl {
    const config::SettingKey* setting = nullptr;
    bool read_only = false;  // shown only (the old key Fullscreen)
    std::string value;

    // "Display/Width".
    std::string id() const;
};

class SettingsModel {
public:
    // Every setting with its default, in the order of the file.
    SettingsModel();

    std::span<const SettingControl> controls() const { return controls_; }
    const SettingControl* find(std::string_view id) const;
    // false for an unknown id or a read only entry. The value is checked by apply.
    bool set(std::string_view id, std::string_view value);

    void load(const config::Settings& s);
    // The settings of the entries. An invalid value keeps the one of base and gives a message.
    config::Settings apply(const config::Settings& base, std::vector<std::string>* errors = nullptr) const;

private:
    std::vector<SettingControl> controls_;
};

// "Game", "Graphics", "Controls", "Developer", "Mods".
std::string_view tab_name(config::LauncherTab tab);
// Would a and b give different files?
bool settings_differ(const config::Settings& a, const config::Settings& b);

}  // namespace restta::app
