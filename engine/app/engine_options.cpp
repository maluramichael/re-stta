// The engine side of the options page 0x36 (ui/frontend/options_screen.h): restta.ini in and out, and what takes
// effect at once. Volumes and texture detail apply now, the resolution from the next mission on (the front end stays
// 640x480 like the original's), sound quality from the next start (sound_init_4f3ab0 reads it once).
#include "app/engine.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"

#include <algorithm>

namespace restta::app {

void Engine::apply_volumes(const ui::ingame::MenuVolumes& v) {
    if (!sound_live_) return;
    sound_.set_sfx(v.effects);
    sound_.set_music(v.music);
    sound_.set_dialogue(v.speech);
}

void Engine::wire_options_page(EngineFrontEndHost::Links& fe) {
    fe.options_values = [this] {
        const config::GameOptions& o = settings_.options;
        return ui::frontend::OptionsValues{
            .size = {settings_.display.width, settings_.display.height},
            .texture = o.detail_10,
            .terrain = o.unknown_14,
            .particles = o.level_18,
            .surface = o.flag_1c,
            .sound_quality = o.sound_quality,
            .hardware_sound = o.hardware_sound != 0,
            .volumes = {o.volume_effects, o.volume_music, o.volume_speech},
        };
    };
    // The original lists the modes of the card from 640x480 on (options_video_menu_init_527f60).
    fe.screen_sizes = [] {
        std::vector<ui::frontend::ScreenSize> sizes;
        for (const platform::DisplayMode& m : platform::display_modes())
            if (m.width >= config::kMinWidth && m.height >= config::kMinHeight) sizes.push_back({m.width, m.height});
        std::ranges::sort(sizes, [](const auto& a, const auto& b) {
            return a.width != b.width ? a.width < b.width : a.height < b.height;
        });
        sizes.erase(std::ranges::unique(sizes).begin(), sizes.end());
        return sizes;
    };
    fe.preview_volumes = [this](const ui::ingame::MenuVolumes& v) { apply_volumes(v); };
    fe.play_dialogue = [this](int id) {
        if (sound_live_) sound_.play_dialogue(id);
    };
    fe.store_options = [this](const ui::frontend::OptionsValues& v) { store_options(v); };
}

void Engine::store_options(const ui::frontend::OptionsValues& v) {
    config::GameOptions& o = settings_.options;
    o.detail_10 = v.texture;
    o.unknown_14 = v.terrain;
    o.level_18 = v.particles;
    o.flag_1c = v.surface;
    o.sound_quality = v.sound_quality;
    o.hardware_sound = v.hardware_sound ? 1 : 0;
    o.volume_effects = v.volumes.effects;
    o.volume_music = v.volumes.music;
    o.volume_speech = v.volumes.speech;
    if (v.size != ui::frontend::ScreenSize{settings_.display.width, settings_.display.height}) {
        settings_.display.width = flow_host_.links().game_width = v.size.width;
        settings_.display.height = flow_host_.links().game_height = v.size.height;
    }
    apply_volumes(v.volumes);
    const gfx::DetailFlags detail = gfx::detail_flags(o.detail_10);
    if (detail.applies) textures_.set_low_res_effects(detail.effects_low_res);
    save_settings_file();
    make_internal_menu();  // it holds its own copy of the settings
}

}  // namespace restta::app
