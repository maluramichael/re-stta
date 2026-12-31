// Tabelle der Schlüssel von restta.ini (Kopf in setting_keys.h).
#include "config/setting_keys.h"

#include "core/files.h"

#include <re/settings_keys.h>

#include <array>

namespace restta::config {

namespace {

using K = SettingKind;
using T = LauncherTab;
namespace rs = re::settings;

constexpr const char* kMusic = rs::kVolumeKeys[static_cast<int>(rs::Volume::Music)];
constexpr const char* kSfx = rs::kVolumeKeys[static_cast<int>(rs::Volume::Sfx)];
constexpr const char* kVoice = rs::kVolumeKeys[static_cast<int>(rs::Volume::Voice)];

// Vorgaben wie config/settings.h (Settings, DisplaySettings, GameOptions).
constexpr std::array<SettingKey, 30> kKeys = {{
    {"Game", "language", K::Choice, "eng", 0, 0, "eng|ger|fre|spa", T::Game, "Language", "Language"},
    {"Game", rs::kSkipIntroKey, K::Bool, "1", 0, 1, {}, T::Game, "Skip intro movies", "SkipIntro"},
    // choices: common ones only; the file and the menu in the game take every name of config/menu_key.h.
    {"Game", rs::kMenuKeyKey, K::Choice, "F10", 0, 0, "F10|F9|F11|F12|F8|F7|F6|Insert|Home|Pause", T::Controls,
     "Key for the internal menu", "MenuKey"},
    {"Game", rs::kCheatsKey, K::Bool, "0", 0, 1, {}, T::Game, "Cheats", "Cheats"},
    {"Game", "attack_move", K::Bool, "0", 0, 1, {}, T::Controls, "Attack-move with Ctrl + click", "AttackMove"},
    {"Game", "cd_dir", K::Text, "", 0, 0, {}, T::Game, "CD folder (optional)", "CdDir"},
    {"Display", rs::kWidthKey, K::Int, "640", 640, 16384, {}, T::Graphics, "Width", "Width"},
    {"Display", rs::kHeightKey, K::Int, "480", 480, 16384, {}, T::Graphics, "Height", "Height"},
    {"Display", rs::kWindowKey, K::Choice, "windowed", 0, 0, "windowed|borderless|fullscreen", T::Graphics,
     "Display mode", "Mode"},
    {"Display", "fullscreen_mode", K::Choice, "borderless", 0, 0, "borderless|fullscreen", T::Graphics,
     "Alt+Enter switches to", "FullscreenMode"},
    {"Display", "Fullscreen", K::Bool, "0", 0, 1, {}, T::Graphics, "Fullscreen (old key, read only)"},
    {"Display", rs::kIntegerScaleKey, K::Bool, "1", 0, 1, {}, T::Graphics, "Integer scaling", "IntegerScale"},
    {"Display", rs::kBordersKey, K::Choice, "blur", 0, 0, "blur|black", T::Graphics, "Borders", "Borders"},
    {"Display", "max_scale", K::Float, "0", 0, 16, {}, T::Graphics, "Maximum UI scale (0 = none)", "MaxScale"},
    {"Display", rs::kVsyncKey, K::Bool, "1", 0, 1, {}, T::Graphics, "VSync", "VSync"},
    {"Display", "max_fps", K::Int, "250", 0, 10000, {}, T::Graphics, "Frame limit without VSync (0 = none)", "MaxFps"},
    {"Display",
     "mouse_capture",
     K::Bool,
     "1",
     0,
     1,
     {},
     T::Controls,
     "Hold mouse in the window during missions",
     "MouseCapture"},
    {"Display", "performance_display", K::Choice, "off", 0, 0, "off|small|detailed", T::Graphics,
     "Performance display"},
    {"Display", "performance_corner", K::Choice, "top_right", 0, 0, "top_left|top_right|bottom_left|bottom_right",
     T::Graphics, "Corner of the display"},
    {"Options", "detail", K::Int, "2", -2147483648.0, 2147483647.0, {}, T::Graphics, "Detail level", "detail_10"},
    {"Options",
     "terrain_quality",
     K::Int,
     "1",
     -2147483648.0,
     2147483647.0,
     {},
     T::Graphics,
     "Terrain quality (0, 1, 2)",
     "unknown_14"},
    {"Options",
     "particle_quality",
     K::Int,
     "2",
     -2147483648.0,
     2147483647.0,
     {},
     T::Graphics,
     "Particle quality (0, 1, 2)",
     "level_18"},
    {"Options",
     "surface_quality",
     K::Int,
     "2",
     -2147483648.0,
     2147483647.0,
     {},
     T::Graphics,
     "Surface quality (0, 1, 2)",
     "flag_1c"},
    {"Options",
     "sound_quality",
     K::Int,
     "1",
     -2147483648.0,
     2147483647.0,
     {},
     T::Game,
     "Sound quality (0 = 22 kHz, 1 = 44.1 kHz, 2 = 48 kHz)"},
    {"Options", "hardware_sound", K::Int, "1", -2147483648.0, 2147483647.0, {}, T::Game, "Hardware sound"},
    {"Options", "value_28", K::Float, "1", -1e9, 1e9, {}, T::Game, "Option +0x28"},
    {"Options", kSfx, K::Float, "100", 0, rs::kVolumeMax, {}, T::Game, "Effects volume", "volume_effects"},
    {"Options", kMusic, K::Float, "30", 0, rs::kVolumeMax, {}, T::Game, "Music volume", "volume_music"},
    {"Options", kVoice, K::Float, "80", 0, rs::kVolumeMax, {}, T::Game, "Speech volume", "volume_speech"},
    {"Options", "unknown_38", K::Int, "0", 0, 4294967295.0, {}, T::Game, "Option +0x38"},
}};

}  // namespace

std::span<const SettingKey> setting_keys() {
    return kKeys;
}

const SettingKey* find_setting_key(std::string_view section, std::string_view key) {
    for (const SettingKey& k : kKeys)
        if (files::iequals(k.section, section) &&
            (files::iequals(k.key, key) || (!k.formerly.empty() && files::iequals(k.formerly, key))))
            return &k;
    return nullptr;
}

}  // namespace restta::config
