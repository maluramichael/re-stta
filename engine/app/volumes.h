// The three volumes of the game between the options, the mixer and everything that changes them.
#pragma once

#include "audio/sound_system.h"
#include "config/options.h"
#include "ui/ingame/mission_menu.h"

namespace restta::app {

inline ui::ingame::MenuVolumes volumes_of(const config::GameOptions& o) {
    return {o.volume_effects, o.volume_music, o.volume_speech};
}

inline void set_volumes(audio::SoundSystem& sound, const ui::ingame::MenuVolumes& v) {
    sound.set_sfx(v.effects);
    sound.set_music(v.music);
    sound.set_dialogue(v.speech);
}

}  // namespace restta::app
