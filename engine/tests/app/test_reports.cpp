#include "test.h"

#include "app/front_end_host.h"
#include "app/game_dir.h"
#include "app/movie_output.h"
#include "app/startup.h"
#include "app/startup_log.h"
#include "config/settings.h"
#include "core/binary.h"
#include "core/files.h"
#include "log_capture.h"
#include "platform/platform.h"
#include "ui/text.h"

#include <array>
#include <cstdint>
#include <span>
#include <sstream>
#include <string>
#include <string_view>

using namespace restta;

TEST("report_portable") {
    const std::string game = test::temp_dir("report_portable");
    const auto writable = [](const std::string&) { return true; };
    const config::SettingsLocation settings = config::choose_settings_location(game, "", "", writable);
    CHECK(settings.place == config::SettingsPlace::GameDir);
    CHECK_EQ(settings.path(), game + config::kSettingsFile);
    files::FileSystem settings_files(game);
    REQUIRE(settings_files.write_text(settings.file, "[Game]\r\n"));
    CHECK(settings_files.exists(config::kSettingsFile));
    const app::SaveRoot saves = app::choose_save_root(game, "", "", writable);
    CHECK(saves.place == app::SavePlace::GameDir);
    files::FileSystem save_files(saves.dir);
    REQUIRE(save_files.write_text("platoons/portable.plt", "portable"));
    CHECK(save_files.exists("platoons/portable.plt"));
    CHECK_EQ(app::find_game_dir(game), game);  // --data takes precedence and is kept verbatim.
    CHECK_EQ(app::find_game_dir("D:/original"), std::string("D:/original"));
    const std::string program = test::temp_dir("report_portable_program");
    for (const char* folder : {"Locale", "units", "missions"}) REQUIRE(platform::make_dir(program + folder));
    CHECK_EQ(app::choose_game_dir("", program, "", "D:/fallback"), program);
    CHECK_EQ(app::choose_game_dir("D:/explicit", program, "", "D:/fallback"), std::string("D:/explicit"));
}

TEST("report_other_edition") {
    const std::string game = test::temp_dir("report_other_edition");
    REQUIRE(platform::make_dir(game + "lOcAlE"));
    REQUIRE(platform::make_dir(game + "UNITS"));
    REQUIRE(platform::make_dir(game + "Missions"));
    CHECK(app::looks_like_game_dir(game));
    CHECK_EQ(app::missing_game_folders(game), std::string());

    const std::string incomplete = test::temp_dir("report_other_edition_missing");
    REQUIRE(platform::make_dir(incomplete + "Locale"));
    CHECK_EQ(app::missing_game_folders(incomplete), std::string("units, missions"));
}

TEST("report_other_edition_missing_font") {
    const std::string root = test::temp_dir("report_other_edition_font");
    REQUIRE(platform::make_dir(root + "Fonts"));
    std::ostringstream data;
    data << "[T0]\nF=x.ppm\nUId=4\n";
    int index = 0;
    for (const std::string_view frame : assets::kFontFrames)
        data << "[F" << index++ << "]\nD=\"" << frame << "\" 16 16\nB0=\"A\" 0 65 0 0 6 8 0 0 0 0 0 0\n";
    files::FileSystem fs(root);
    REQUIRE(fs.write_text("Fonts/Fonts_eng.b2d", data.str()));
    ui::FontSet fonts;
    Diagnostics diag;
    const Status status = fonts.load(fs, "ger", {}, &diag);
    CHECK(status);
    CHECK(fonts.loaded());
    CHECK_EQ(fonts.file(), std::string("Fonts/Fonts_eng.b2d"));
    REQUIRE(!diag.empty());
    CHECK(diag[0].text.find("Fonts/Fonts_ger.b2d") != std::string::npos);
}

TEST("report_other_edition_missing_film") {
    const files::FileSystem fs(test::temp_dir("report_other_edition_film"));
    app::EngineMovieOutput output(fs, nullptr, nullptr);
    test_app::LogCapture log;
    CHECK(!output.start("FMV/edition-intro.avi"));
    REQUIRE(!log.lines.empty());
    CHECK(log.lines.back().find("Film nicht abspielbar: FMV/edition-intro.avi") != std::string::npos);
    CHECK(!output.playing());
}

TEST("report_folder_names") {
    const std::string root = test::temp_dir("report_folder_names");
    const std::string game = root + "Spiel mit ÄÖÜ/";
    const std::string program = root + "Программа mit Leerzeichen/";
    const std::string user = root + "Benutzer Ä/";
    REQUIRE(platform::make_dir(game));
    REQUIRE(platform::make_dir(program));
    REQUIRE(platform::make_dir(user));
    for (const char* folder : {"Locale", "units", "missions"}) REQUIRE(platform::make_dir(program + folder));

    files::FileSystem fs(game);
    REQUIRE(fs.write_text("Datei.txt", "ok"));
    const auto text = fs.read_text("Datei.txt");
    REQUIRE(text.has_value());
    CHECK_EQ(*text, std::string("ok"));
    const config::SettingsLocation settings =
        config::choose_settings_location(game, user, "", [](const std::string&) { return true; });
    CHECK_EQ(settings.dir, game);
    CHECK_EQ(settings.path(), game + config::kSettingsFile);
    CHECK_EQ(app::choose_game_dir("", program, "", "fallback"), program);
    const config::SettingsLocation profile_settings =
        config::choose_settings_location(game, user, "", [](const std::string&) { return false; });
    CHECK(profile_settings.place == config::SettingsPlace::UserDir);
    CHECK_EQ(profile_settings.dir, user);
}

TEST("report_start_failure_log") {
    const test_app::LogCapture log;
    Profiler profiler;
    app::Startup startup(profiler);
    startup.set(app::StartStep::Window, [] { return false; });
    CHECK(!startup.start(app::StartupOptions{}));
    CHECK(log.has("WinMain: Starting..."));
    CHECK(log.has("Start abgebrochen im Schritt Fenster (create_main_window 0x401fe0)"));
}

TEST("report_start_failure_log_headers") {
    const std::string dir = test::temp_dir("report_start_failure_log_headers");
    files::FileSystem fs(dir);
    const test_app::LogCapture log;
    app::log_startup_header(dir);
    REQUIRE(log.lines.size() == 3);
    CHECK(log.lines[0].starts_with("Version: ") && log.lines[0].size() > std::string_view("Version: ").size());
    CHECK(log.lines[1].starts_with("System: ") && log.lines[1].size() > std::string_view("System: ").size());
    CHECK_EQ(log.lines[2], std::string("Edition: Unknown"));

    std::array<uint8_t, 88> pe{};
    pe[0] = 'M';
    pe[1] = 'Z';
    store_le32(pe.data() + 0x3c, 64);
    pe[64] = 'P';
    pe[65] = 'E';
    pe[68] = 0x4c;
    pe[69] = 0x01;
    store_le32(pe.data() + 72, 0x3bdd24e3);
    REQUIRE(fs.write_all("StarshipTroopers.exe", std::span(pe).first(72)));
    app::log_startup_header(dir);
    CHECK_EQ(log.lines.back(), std::string("Edition: Unknown"));

    REQUIRE(fs.write_all("sttafix-backup/StarshipTroopers.exe", pe));
    app::log_startup_header(dir);
    CHECK_EQ(log.lines.back(), std::string("Edition: Nvidia patch"));
}
