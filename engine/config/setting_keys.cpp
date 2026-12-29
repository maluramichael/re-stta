// Tabelle der Schlüssel von restta.ini (Kopf in setting_keys.h).
#include "config/setting_keys.h"

#include "core/files.h"

#include <array>

namespace restta::config {

namespace {

using K = SettingKind;
using T = LauncherTab;

// Vorgaben wie config/settings.h (Settings, DisplaySettings, GameOptions).
constexpr std::array<SettingKey, 30> kKeys = {{
    {"Game", "Language", K::Choice, "eng", 0, 0, "eng|ger|fre|spa", T::Game, "Language"},
    {"Game", "SkipIntro", K::Bool, "1", 0, 1, {}, T::Game, "Skip intro movies"},
    {"Game", "MenuKey", K::Choice, "F10", 0, 0, "F10|F9|F11|F12|F8|F7|F6|Insert|Home|Pause", T::Controls,
     "Key for the internal menu"},
    {"Game", "Cheats", K::Bool, "0", 0, 1, {}, T::Developer, "Teleporter for testers"},
    {"Game", "AttackMove", K::Bool, "0", 0, 1, {}, T::Controls, "Attack-move with Ctrl + click"},
    {"Game", "CdDir", K::Text, "", 0, 0, {}, T::Game, "CD folder (optional)"},
    {"Display", "Width", K::Int, "640", 640, 16384, {}, T::Graphics, "Width"},
    {"Display", "Height", K::Int, "480", 480, 16384, {}, T::Graphics, "Height"},
    {"Display", "Mode", K::Choice, "window", 0, 0, "window|borderless|fullscreen", T::Graphics, "Display mode"},
    {"Display", "FullscreenMode", K::Choice, "borderless", 0, 0, "borderless|fullscreen", T::Graphics,
     "Alt+Enter switches to"},
    {"Display", "Fullscreen", K::Bool, "0", 0, 1, {}, T::Graphics, "Fullscreen (old key, read only)"},
    {"Display", "IntegerScale", K::Bool, "1", 0, 1, {}, T::Graphics, "Integer scaling"},
    {"Display", "Borders", K::Choice, "blur", 0, 0, "blur|black", T::Graphics, "Borders"},
    {"Display", "MaxScale", K::Float, "0", 0, 16, {}, T::Graphics, "Maximum UI scale (0 = none)"},
    {"Display", "VSync", K::Bool, "1", 0, 1, {}, T::Graphics, "VSync"},
    {"Display", "MaxFps", K::Int, "250", 0, 10000, {}, T::Graphics, "Frame limit without VSync (0 = none)"},
    {"Display", "MouseCapture", K::Bool, "1", 0, 1, {}, T::Controls, "Hold mouse in the window during missions"},
    {"Display", "performance_display", K::Choice, "off", 0, 0, "off|small|detailed", T::Graphics,
     "Performance display"},
    {"Display", "performance_corner", K::Choice, "top_right", 0, 0, "top_left|top_right|bottom_left|bottom_right",
     T::Graphics, "Corner of the display"},
    {"Options", "detail_10", K::Int, "2", -2147483648.0, 2147483647.0, {}, T::Graphics, "Detail level"},
    {"Options", "unknown_14", K::Int, "1", -2147483648.0, 2147483647.0, {}, T::Game, "Terrain quality (0, 1, 2)"},
    {"Options", "level_18", K::Int, "2", -2147483648.0, 2147483647.0, {}, T::Graphics, "Particle quality (0, 1, 2)"},
    {"Options", "flag_1c", K::Int, "2", -2147483648.0, 2147483647.0, {}, T::Game, "Surface quality (0, 1, 2)"},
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
    {"Options", "volume_effects", K::Float, "1", 0, 1, {}, T::Game, "Effects volume"},
    {"Options", "volume_music", K::Float, "0.3", 0, 1, {}, T::Game, "Music volume"},
    {"Options", "volume_speech", K::Float, "0.8", 0, 1, {}, T::Game, "Speech volume"},
    {"Options", "unknown_38", K::Int, "0", 0, 4294967295.0, {}, T::Game, "Option +0x38"},
}};

}  // namespace

std::span<const SettingKey> setting_keys() {
    return kKeys;
}

const SettingKey* find_setting_key(std::string_view section, std::string_view key) {
    for (const SettingKey& k : kKeys)
        if (files::iequals(k.section, section) && files::iequals(k.key, key)) return &k;
    return nullptr;
}

}  // namespace restta::config
