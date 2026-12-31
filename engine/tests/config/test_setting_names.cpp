// restta.ini under the names all games share (re/settings_keys.h) and under the ones releases up to 0.4.1 wrote.
#include "test.h"

#include "config/settings.h"
#include "core/files.h"

#include <array>
#include <string>
#include <string_view>

namespace config = restta::config;
using config::Settings;

namespace {

// One file as releases up to 0.4.1 wrote it (with the keys added since), one with the same values under today's names.
constexpr const char* kOld =
    "[Game]\r\nLanguage=ger\r\nSkipIntro=0\r\nMenuKey=F9\r\nCheats=1\r\nAttackMove=1\r\nCdDir=\"D:/cd\"\r\n"
    "[Display]\r\nWidth=1280\r\nHeight=720\r\nMode=window\r\nFullscreenMode=fullscreen\r\nFullscreen=0\r\n"
    "IntegerScale=0\r\nBorders=black\r\nMaxScale=3\r\nVSync=0\r\nMaxFps=60\r\nMouseCapture=0\r\n"
    "performance_display=small\r\nperformance_corner=top_left\r\n"
    "[Options]\r\ndetail_10=1\r\nunknown_14=0\r\nlevel_18=1\r\nflag_1c=0\r\nsound_quality=2\r\nhardware_sound=0\r\n"
    "value_28=0.5\r\nvolume_effects=0.7\r\nvolume_music=0.2\r\nvolume_speech=0.5\r\nunknown_38=7\r\n";
constexpr const char* kNew =
    "[Game]\r\nlanguage=ger\r\nskip_intro=0\r\nmenu_key=F9\r\ncheats=1\r\nattack_move=1\r\ncd_dir=\"D:/cd\"\r\n"
    "[Display]\r\nwidth=1280\r\nheight=720\r\nwindow=windowed\r\nfullscreen_mode=fullscreen\r\nFullscreen=0\r\n"
    "integer_scale=0\r\nborders=black\r\nmax_scale=3\r\nvsync=0\r\nmax_fps=60\r\nmouse_capture=0\r\n"
    "performance_display=small\r\nperformance_corner=top_left\r\n"
    "[Options]\r\ndetail=1\r\nterrain_quality=0\r\nparticle_quality=1\r\nsurface_quality=0\r\nsound_quality=2\r\n"
    "hardware_sound=0\r\nvalue_28=0.5\r\nsfx_volume=70\r\nmusic_volume=20\r\nvoice_volume=50\r\nunknown_38=7\r\n";

Settings parsed(std::string_view text) {
    restta::Diagnostics diag;
    auto r = config::parse_settings(text, &diag);
    REQUIRE(r.ok());
    for (const restta::Diagnostic& d : diag) test::fail(__FILE__, __LINE__, d.code + ": " + d.text);
    return *r;
}

// Without diagnostics: a short file misses most keys.
Settings read(std::string_view text) {
    auto r = config::parse_settings(text);
    REQUIRE(r.ok());
    return *r;
}

bool has_line(const std::string& text, std::string_view line) {
    return text.find("\r\n" + std::string(line)) != std::string::npos;
}

class NoRegistry final : public config::LegacySource {
public:
    config::LegacyValues read() override { return {}; }
};

}  // namespace

TEST("config: a file with the old names loads to the same settings") {
    const Settings old = parsed(kOld);
    CHECK_EQ(config::format_settings(old), config::format_settings(parsed(kNew)));
    CHECK_EQ(old.language, std::string("ger"));
    CHECK(!old.skip_intro);
    CHECK(old.cheats);
    CHECK(old.display.mode == config::ScreenMode::Window);
    CHECK_EQ(old.display.width, 1280);
    CHECK_EQ(old.options.unknown_14, 0);
    CHECK_EQ(old.options.volume_effects, 0.7f);
    CHECK_EQ(old.options.volume_music, 0.2f);
}

TEST("config: saving writes only the new names, unknown keys stay") {
    const std::string before = std::string(kOld) + "Mine=1\r\n[Own]\r\nKeep=2\r\n";
    const std::string after = config::format_settings(read(before), before);
    for (const char* old :
         {"Language=", "SkipIntro=", "MenuKey=",        "Cheats=",         "AttackMove=",   "CdDir=",
          "Width=",    "Height=",    "Mode=",           "FullscreenMode=", "IntegerScale=", "Borders=",
          "MaxScale=", "VSync=",     "MaxFps=",         "MouseCapture=",   "detail_10=",    "unknown_14=",
          "level_18=", "flag_1c=",   "volume_effects=", "volume_music=",   "volume_speech="})
        if (has_line(after, old)) test::fail(__FILE__, __LINE__, std::string("old name written: ") + old);
    for (const char* line :
         {"language=ger", "skip_intro=0", "menu_key=F9", "window=windowed", "Fullscreen=0", "detail=1",
          "terrain_quality=0", "sfx_volume=70\r\n", "music_volume=20\r\n", "voice_volume=50\r\n", "Mine=1", "Keep=2"})
        if (!has_line(after, line)) test::fail(__FILE__, __LINE__, std::string("missing: ") + line);
    CHECK_EQ(config::format_settings(read(after), after), after);
}

TEST("config: with the old and the new name in the file the new one wins") {
    const Settings s = read(
        "[Game]\r\nSkipIntro=0\r\nskip_intro=1\r\n"
        "[Display]\r\nMode=fullscreen\r\nwindow=borderless\r\n"
        "[Options]\r\nvolume_music=0.9\r\nmusic_volume=10\r\nlevel_18=0\r\nparticle_quality=1\r\n");
    CHECK(s.skip_intro);
    CHECK(s.display.mode == config::ScreenMode::Borderless);
    CHECK_EQ(s.options.volume_music, 0.1f);
    CHECK_EQ(s.options.level_18, 1);
}

TEST("config: a switch reads the words of every shared check box") {
    const auto cheats = [](std::string_view word) { return read("[Game]\r\ncheats=" + std::string(word)).cheats; };
    for (const char* on : {"1", "yes", "on", "true", "On", "YES"}) CHECK(cheats(on));
    for (const char* off : {"0", "no", "off", "false", "Off"}) CHECK(!cheats(off));
    CHECK(read("[Display]\r\nvsync=off").display.vsync == false);
    CHECK(read("[Display]\r\ninteger_scale=on").display.integer_scale);
}

TEST("config: volumes are 0 to 100 in the file and keep their exact value") {
    CHECK_EQ(read("[Options]\r\nmusic_volume=30").options.volume_music, 0.3f);
    Settings s;
    CHECK(has_line(config::format_settings(s), "music_volume=30\r\n"));
    CHECK(has_line(config::format_settings(s), "sfx_volume=100\r\n"));
    for (const float v : {1.0f / 3.0f, 0.555f, 0.0f, 1.0f}) {
        s.options.volume_music = v;
        CHECK_EQ(read(config::format_settings(s)).options.volume_music, v);
    }
}

TEST("config: the window mode reads windowed and the older window") {
    for (const char* word : {"windowed", "window", "WINDOWED"})
        CHECK(config::parse_screen_mode(word) == config::ScreenMode::Window);
    CHECK_EQ(std::string_view(config::screen_mode_name(config::ScreenMode::Window)), std::string_view("windowed"));
}

TEST("config: a file with old names is rewritten once when the game starts") {
    const std::string dir = test::temp_dir("setting_names_start");
    restta::files::FileSystem fs(dir);
    NoRegistry legacy;
    REQUIRE(fs.write_text("restta.ini", std::string(kOld) + "Mine=1\r\n"));
    const Settings s = config::load_or_create_settings(fs, legacy);
    CHECK_EQ(s.options.volume_music, 0.2f);
    const std::string migrated = fs.read_text("restta.ini").value_or("");
    CHECK(has_line(migrated, "skip_intro=0"));
    CHECK(has_line(migrated, "music_volume=20\r\n"));
    CHECK(has_line(migrated, "Mine=1"));
    CHECK(!has_line(migrated, "SkipIntro="));
    CHECK_EQ(config::format_settings(read(migrated)), config::format_settings(s));

    // A file that only differs in spelling and missing keys stays as the player wrote it.
    const std::string mine = "; mine\r\n[Display]\r\nVSync=0\r\nwindow=window\r\n";
    REQUIRE(fs.write_text("restta.ini", mine));
    config::load_or_create_settings(fs, legacy);
    CHECK_EQ(fs.read_text("restta.ini").value_or(""), mine);
}
