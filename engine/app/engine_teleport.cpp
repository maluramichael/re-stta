// Teleporter for testers: the Engine side of the tab of the F10 menu (app/internal_menu.h, app/teleport.h).
#include "app/engine.h"

#include "core/log.h"
#include "mission/level_table.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string_view>
#include <utility>

namespace restta::app {

// The key that closed the menu does nothing in the game, also while it is held down.
bool Engine::swallow_closing_key(const platform::Event& e) {
    if (closing_key_ == platform::Key::Unknown || e.key != closing_key_) return false;
    if (e.type == platform::EventType::KeyUp) {
        closing_key_ = platform::Key::Unknown;
        return true;
    }
    return e.type == platform::EventType::KeyDown && e.repeat;
}

// Never unattended (Handbuch 18, 30). A test opens it in the background with RESTTA_MENU_TEST=1.
bool Engine::menu_allowed() const {
    if (showcase_ || !command_line_.record_path.empty() || !command_line_.replay_path.empty()) return false;
    const char* test = std::getenv("RESTTA_MENU_TEST");
    if (test && std::string_view(test) == "1") return true;
    return !background_ && !command_line_.debug_interface();
}

TeleportMenu Engine::teleport_menu() {
    TeleportMenu menu;
    if (!settings_.cheats || !has_game_data_) return menu;
    const std::vector<const mission::LevelEntry*> levels = teleport_levels(files_);
    for (const mission::LevelEntry* e : levels) menu.levels.push_back(teleport_label(*e, locale_));
    menu.jump = [this, levels](int level, TeleportKit kit) {
        if (level >= 0 && static_cast<size_t>(level) < levels.size())
            jump_.emplace(levels[static_cast<size_t>(level)], kit);
    };
    return menu;
}

void Engine::teleport(const mission::LevelEntry& level, TeleportKit kit) {
    const bool in_mission = active_scene_ && active_scene_->started() &&
                            active_scene_->runtime().outcome() == mission::MissionOutcome::Running;
    TaskId front;
    kernel_.for_each_task([&front](const Task& task, int) {
        if (task.task_class() == game::kFrontEndClass) front = task.id();
    });
    // While a transition loads or a mission ends there is nothing to jump from.
    if (!flow_ || kernel_.get(flow_->transition()) || (!in_mission && !front)) {
        log::warn("Teleporter: not now, the game is between two screens");
        return;
    }
    Diagnostics diag;
    const TeleportRequest req{level, kit, mission_seed(command_line_, std::time(nullptr)).seed, &mods_.platoon};
    auto platoon = teleport_platoon(files_, locale_, req, &diag);
    for (const Diagnostic& d : diag) log::debug("Teleporter: %s (%s)", d.text.c_str(), d.code.c_str());
    if (!platoon) {
        log::error("Teleporter: %s", platoon.error().c_str());
        return;
    }
    teleport_platoon_ = platoon.take();
    flow_host_.set_teleported();
    helps_.add_cheat("teleporter");
    const auto training = mission::training_levels();
    front_end_.preselect_mission(level.name,
                                 std::any_of(training.begin(), training.end(),
                                             [&level](std::string_view n) { return files::iequals(n, level.name); }),
                                 "Teleporter");
    if (in_mission) {
        loop_.set_world_paused(false);  // also out of the pause menu of the mission
        active_scene_->request_end(mission::MissionOutcome::Restart);
    } else {
        front_end_.stop_music();
        kernel_.finish(front, game::kFrontEndStartMission);
    }
}

}  // namespace restta::app
