// What restta-launcher adds to the launcher of anvil (re::launcher, design "Big Box"): the controls of this game, made
// from the tables of the engine (config::setting_keys, app::switch_table), its settings file, its game folder, its mod
// conflicts and its box. tests/app/test_launcher.cpp holds that every setting and switch has a control.
#pragma once

#include "re/launcher/box_view.h"

#include <functional>
#include <string>
#include <vector>

namespace restta::launcher {

re::launcher::Info info();
// Colours, icon and a screenshot of the engine; with a game folder the box shows the game's title screen instead.
re::launcher::ui::Theme theme();

class Launcher : public re::launcher::Launcher {
public:
    using re::launcher::Launcher::Launcher;

    // The background of the game's main menu from the player's data, empty without it.
    re::launcher::Picture title_picture() override;
    // The command line of the engine, with -ini handed on as --settings.
    std::vector<std::string> arguments() override;

protected:
    void declare() override;
    void loaded() override;
    void changed(const std::string& id) override;
    std::vector<std::string> folder_candidates() override;
    re::launcher::FolderState check_folder(const std::string& folder) override;
    std::string ini_path(const re::launcher::IniSpec& spec) const override;
    bool ini_allowed(size_t index) const override;
    bool launcher_switch(const std::string& name, const std::function<std::string()>& next) override;
    std::vector<re::launcher::ModConflict> mod_conflicts() override;
    re::launcher::RunResult run_engine(const re::launcher::Run& r) override;
};

}  // namespace restta::launcher
