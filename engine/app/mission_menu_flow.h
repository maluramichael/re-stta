// Pause menu (class 0x34) and result screen (class 0x35) of the running mission: while one is open the world stands and
// the mission gets no input. The dialogs themselves are ui::ingame::MissionMenu, this decides what their buttons do.
#pragma once

#include "app/mission_audio.h"
#include "app/mission_services.h"
#include "game/units/soldier.h"
#include "mission/controller.h"
#include "ui/ingame/mission_menu.h"

#include <functional>
#include <memory>
#include <vector>

namespace restta::app {

class MissionMenuFlow {
public:
    // What the flow needs of MissionSystems. controller and audio are created by later load steps, so it keeps the
    // owners, not the objects.
    struct Links {
        MissionRuntime& rt;
        const MissionSystemsServices& services;
        const game::units::PlatoonSoldiers& soldiers;
        const std::unique_ptr<mission::MissionController>& controller;
        const std::unique_ptr<MissionAudio>& audio;
        std::function<void()> close_views;  // sniper scope and spy camera
        std::function<void(int shape)> set_cursor;
    };

    explicit MissionMenuFlow(Links links);

    // Game/Game.b2d, locale and textures from the services. A missing file is logged and leaves the menus off.
    void load(const ui::ingame::HudScale& scale);

    void open_pause_menu();
    bool menu_tick(const input::InputFrame& in);
    void close_menu();
    bool holds_failure() const;  // the outcome waits for the player's answer on the result screen
    void show_result_screen();

    bool is_open() const { return menu_.is_open(); }
    ui::ingame::MenuKind kind() const { return menu_.kind(); }
    void draw(ui::Canvas& canvas, const ui::TextRenderer& text) const { menu_.draw(canvas, text); }
    // An open dialog takes the input of the layers below it.
    void debug_layers(std::vector<ui::DebugLayer>& out) const;

private:
    void menu_choice(ui::ingame::MenuButton choice);
    void change_volume(ui::ingame::MenuButton arrow);
    ui::TextureId leader_portrait();
    void set_world_paused(bool paused) const {
        if (services_.set_world_paused) services_.set_world_paused(paused);
    }

    MissionRuntime& rt_;
    const MissionSystemsServices& services_;
    const game::units::PlatoonSoldiers& soldiers_;
    const std::unique_ptr<mission::MissionController>& controller_;
    const std::unique_ptr<MissionAudio>& audio_;
    std::function<void()> close_views_;
    std::function<void(int shape)> set_cursor_;

    ui::ingame::MissionMenu menu_;
    mission::MissionOutcome failed_ = mission::MissionOutcome::Running;  // outcome behind the result screen
    int music_before_result_ = -1;
};

}  // namespace restta::app
