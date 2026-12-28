// What MissionSystems takes from the engine (app/mission_systems.h).
#pragma once

#include "app/mission_scene.h"
#include "audio/sound_system.h"
#include "core/files.h"
#include "game/units/soldier.h"
#include "game_data/locale.h"
#include "gfx/texture_registry.h"
#include "mods/mod_scripts.h"
#include "mods/mod_ui.h"
#include "ui/canvas.h"
#include "ui/ingame/mission_menu.h"

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace restta::app {

// Was MissionSystems von der Engine braucht; alles lebt länger als der Einsatz.
struct MissionSystemsServices {
    const files::FileSystem* files = nullptr;
    gfx::TextureRegistry* textures = nullptr;
    audio::SoundSystem* sound = nullptr;
    TimeSource* time = nullptr;  // die Zeitquelle der Schleife für den Ton des Einsatzes (Karte 3472), leer: ohne
    std::string language_ext = "eng";
    const game_data::LocaleTable* locale = nullptr;
    const render::Renderer* renderer = nullptr;  // logische Fläche für das HUD
    // Eingabe sperren bzw. freigeben (EngineMissionHost::set_input_enabled); leer: keine Wirkung.
    std::function<bool(bool on)> set_input_enabled;
    // Ist die Eingabe frei (EngineMissionHost::input_enabled)? Sperrt Autopilot-Befehle während Kamerafahrten wie die
    // Eingabe eines Spielers (Integration Welle 9, w9-autopilot); leer: immer frei.
    std::function<bool()> input_enabled;
    // Sniper scope open: hide the cursor of the game and take the raw motion of the mouse alone. Empty: no effect.
    std::function<void(bool on)> capture_mouse;
    // Shape of the game's cursor (index of ui/cursor_table.cpp), 0 the arrow. Empty: no effect.
    std::function<void(int shape)> cursor_shape;
    // Pause menu and result screen (ui/ingame/mission_menu.h). Empty: the pause menu does not stop the world, shows
    // full volumes and no tooltips.
    std::function<void(bool paused)> set_world_paused;
    std::function<ui::ingame::MenuVolumes()> volumes;
    std::function<void(const ui::ingame::MenuVolumes&)> set_volumes;
    std::function<void(std::string_view tooltip)> set_tooltip;
    // A failed mission shows the result screen (retry, restart, exit). Off: the outcome ends the mission at once
    // (--sweep and tools without a player).
    bool result_screen = false;
    // Entwicklerbefehle des Autopiloten (--dev, seit der Vorbereitung von Welle 9, 13.46).
    bool dev = false;
    int particle_detail = 2;  // Particle Quality of the options, 0 to 2
    // Setting AttackMove, read at every click. Empty: off.
    std::function<bool()> attack_move;
    // Aktive Mods (mods/mod_set.h): ihre Lua-Skripte laufen je Einsatz. nullptr: ohne.
    const mods::ModSet* mods = nullptr;
    // Their pictures (game path to texture) and the 3D soldiers they placed, drawn after the canvas. Empty: none.
    std::function<ui::TextureId(std::string_view path)> mod_image;
    std::function<void(std::span<const mods::ModDraw>, std::function<std::optional<game::units::Soldier>(int slot)>)>
        queue_previews;
};

}  // namespace restta::app
