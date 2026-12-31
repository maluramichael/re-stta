// restta-launcher (engine/launcher) without a window: a control for every setting and switch, restta.ini as the engine
// reads it, the game folder, the command line and the mod conflicts (Handbuch 11).
#include "test.h"

#include "app/command_line.h"
#include "app/game_dir.h"
#include "config/setting_keys.h"
#include "config/settings.h"
#include "core/files.h"
#include "re/launcher/ini.h"
#include "re/launcher/standard.h"
#include "re/launcher/system.h"
#include "restta_launcher.h"

#include <algorithm>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace rl = re::launcher;
using restta::config::Settings;

namespace {

// A folder that looks like an installed game, without anything to read in it.
std::string fake_game(const std::string& root) {
    for (const char* dir : {"game/Locale", "game/units", "game/missions"})
        CHECK(rl::make_dirs(rl::join_path(root, dir)));
    return rl::join_path(root, "game");
}

// The launcher without a window, in a folder of its own.
struct Rig {
    std::string background = rl::env_value("RESTTA_BACKGROUND");  // start() sets it for the engine
    rl::ui::BoxView view{restta::launcher::theme()};
    restta::launcher::Launcher launcher{restta::launcher::info(), view};
    std::string root, game, ini;

    explicit Rig(const char* name, const std::string& content = {}, std::vector<std::string> args = {},
                 const std::string& folder = {}) {
        root = test::temp_dir(name);
        game = folder.empty() ? fake_game(root) : folder;
        ini = rl::join_path(root, "restta.ini");
        if (!content.empty()) CHECK(rl::write_file(ini, content));
        args.insert(args.begin(), {"-background", "-ini", ini, "-data", game});
        view.attach(launcher);
        launcher.start(root, args);
    }
    ~Rig() { rl::set_env("RESTTA_BACKGROUND", background); }
    Rig(const Rig&) = delete;
    Rig& operator=(const Rig&) = delete;
    Rig(Rig&&) = delete;
    Rig& operator=(Rig&&) = delete;
    std::string value(const char* id) const { return launcher.model.value(id); }
    Settings saved() const {
        std::string text;
        CHECK(rl::read_file(ini, &text));
        auto s = restta::config::parse_settings(text);
        CHECK(static_cast<bool>(s));
        return s ? s.take() : Settings{};
    }
};

std::string other_value(const rl::Control& c) {
    if (c.kind == rl::Kind::Check) return c.value == c.on ? c.off : c.on;
    for (const rl::Choice& choice : c.choices)
        if (!choice.value.empty() && choice.value != c.value) return choice.value;
    return c.value;
}

}  // namespace

TEST("app: the launcher has a control for every setting and every start switch") {
    Rig rig("launcher_cover");
    std::vector<std::string> switches;
    for (const restta::app::SwitchInfo& s : restta::app::switch_table()) switches.emplace_back(s.name);
    for (const std::string& name : rig.launcher.model.uncovered_switches(switches))
        test::fail(__FILE__, __LINE__, "no control for the switch " + name);

    std::vector<std::pair<std::string, std::string>> keys;
    for (const auto& k : restta::config::setting_keys()) keys.emplace_back(k.section, k.key);
    for (const std::string& name : rig.launcher.model.uncovered_keys("restta", keys))
        test::fail(__FILE__, __LINE__, "no control for the key " + name);

    for (const rl::Control& c : rig.launcher.model.controls()) CHECK(!c.label.empty());
    CHECK(rig.launcher.model.find("Display/Fullscreen")->read_only);
    CHECK(rig.launcher.model.find("--dev")->help.find("acceptance") != std::string::npos);
    CHECK(rig.launcher.model.find("Options/volume_music")->kind == rl::Kind::Slider);
    CHECK_EQ(rig.launcher.model.find("Options/volume_music")->page, std::string("sound"));
    for (const std::string& problem : rl::ui::theme_problems(restta::launcher::theme()))
        test::fail(__FILE__, __LINE__, problem);
}

TEST("app: the launcher shows what restta.ini says and saves only what was changed") {
    const std::string before =
        "; mine\r\n[Game]\r\nLanguage=ger\r\nSkipIntro=1\r\n[Display]\r\nWidth=1280\r\nHeight=720\r\n"
        "[Mine]\r\nKeep=7\r\n";
    Rig rig("launcher_save", before);
    CHECK_EQ(rig.value("Game/Language"), std::string("ger"));
    CHECK_EQ(rig.value("resolution"), std::string("1280x720"));
    CHECK(rig.launcher.save());
    std::string text;
    REQUIRE(rl::read_file(rig.ini, &text));
    CHECK_EQ(text, before);

    CHECK(rig.launcher.set("resolution", "1920x1080"));
    CHECK(rig.launcher.set("Options/volume_music", "0.5"));
    CHECK(rig.launcher.set("Game/CdDir", "D:/my CD"));
    CHECK(rig.launcher.save());
    REQUIRE(rl::read_file(rig.ini, &text));
    CHECK(text.find("; mine") != std::string::npos);
    CHECK(text.find("Keep=7") != std::string::npos);
    const Settings s = rig.saved();
    CHECK_EQ(s.display.width, 1920);
    CHECK_EQ(s.display.height, 1080);
    CHECK_NEAR(s.options.volume_music, 0.5, 1e-6);
    CHECK_EQ(s.cd_dir, std::string("D:/my CD"));
}

TEST("app: every changed setting reaches the engine, a new restta.ini gets every key") {
    Rig rig("launcher_all", "[Game]\r\n");
    std::set<std::string> changed;
    for (const auto& k : restta::config::setting_keys()) {
        const std::string id = std::string(k.section) + "/" + std::string(k.key);
        const rl::Control* c = rig.launcher.model.find(id);
        if (!c || c->read_only) continue;
        std::string value = other_value(*c);
        if (value == c->value) value = k.kind == restta::config::SettingKind::Text ? "x" : "0.25";
        if (k.kind == restta::config::SettingKind::Int && c->kind == rl::Kind::Number) value = "3";
        CHECK(rig.launcher.set(id, value));
        changed.insert(id);
    }
    CHECK(changed.size() >= 22);
    CHECK(rig.launcher.save());
    const std::string written = restta::config::format_settings(rig.saved());
    CHECK(written != restta::config::format_settings(Settings{}));
    for (const std::string& id : changed) {
        const Rig back("launcher_all_back", written);
        CHECK_EQ(back.value(id.c_str()), rig.value(id.c_str()));
    }

    // Play without a file yet: the engine must not be left with a half file, it imports the registry only without one.
    Rig fresh("launcher_new");
    CHECK(fresh.launcher.save());
    std::string text;
    REQUIRE(rl::read_file(fresh.ini, &text));
    rl::IniFile ini;
    ini.parse(text);
    for (const auto& k : restta::config::setting_keys())
        if (!ini.get(std::string(k.section), std::string(k.key)))
            test::fail(__FILE__, __LINE__, "not in the new file: " + std::string(k.key));
}

TEST("app: the launcher has the standard pages, one check Cheats and no page for testers") {
    Rig rig("launcher_pages", {}, {"--seed", "7"});
    const rl::Model& model = rig.launcher.model;
    for (const std::string& problem : rl::standard_problems(model)) test::fail(__FILE__, __LINE__, problem);
    std::vector<std::string> pages;
    for (const rl::Page& page : model.pages()) pages.push_back(page.id);
    CHECK(pages == std::vector<std::string>({"game", "picture", "sound", "controls", "mods"}));

    const rl::Control* cheats = model.find("Game/Cheats");
    REQUIRE(cheats);
    CHECK_EQ(cheats->page, std::string("game"));
    CHECK_EQ(cheats->label, std::string("Cheats"));
    for (const char* id : {"Options/unknown_14", "Options/level_18", "Options/flag_1c"})
        CHECK_EQ(model.find(id)->page, std::string("picture"));
    // Kept in the file, not shown: nobody knows what they mean, and the engine only reads the old key.
    // anvil draws what has no page into the main view, so these are hidden too.
    const auto hidden = [&](const std::string& id) {
        const rl::Control* c = model.find(id);
        REQUIRE(c);
        CHECK_EQ(c->page, std::string());
        if (model.is_visible(*c)) test::fail(__FILE__, __LINE__, "shown in the main view: " + id);
    };
    for (const char* id : {"Options/value_28", "Options/unknown_38", "Display/Fullscreen"}) hidden(id);
    // Start switches have no page, apart from the two for mods.
    for (const restta::app::SwitchInfo& s : restta::app::switch_table()) {
        if (s.tab == restta::config::LauncherTab::Mods || s.name == "--data") continue;
        hidden(std::string(s.name));
    }

    const std::vector<std::string> line = rig.launcher.arguments();
    const auto seed = std::find(line.begin(), line.end(), "--seed");
    CHECK(seed != line.end() && seed + 1 != line.end() && *(seed + 1) == "7");
}

TEST("app: the launcher names the configured menu key in the help of Cheats") {
    Rig rig("launcher_menu_key", "[Game]\r\nMenuKey=F9\r\n");
    const rl::Control* cheats = rig.launcher.model.find("Game/Cheats");
    REQUIRE(cheats);
    CHECK(cheats->help.find("F9") != std::string::npos);
    CHECK(rig.launcher.set("Game/MenuKey", "Home"));
    CHECK(cheats->help.find("Home") != std::string::npos);
    CHECK(cheats->help.find("F9") == std::string::npos);
}

TEST("app: the launcher takes a game folder only if it looks like one") {
    const Rig good("launcher_folder");
    CHECK(good.launcher.folder_state().ok);
    Rig empty("launcher_folder_empty", {}, {}, test::temp_dir("launcher_nothing"));
    CHECK(!empty.launcher.folder_state().ok);
    CHECK(empty.launcher.folder_state().text.find("Locale") != std::string::npos);
    CHECK(!empty.launcher.play_problem().empty());
    // Outside the code page of Windows (Cyrillic): the programs run with UTF-8 (platform/utf8.manifest).
    const std::string cyrillic =
        fake_game(rl::join_path(test::temp_dir("launcher_unicode"), "\xd0\xb8\xd0\xb3\xd1\x80\xd0\xb0"));
    CHECK(restta::app::looks_like_game_dir(cyrillic));
    const Rig other("launcher_folder_unicode", {}, {}, cyrillic);
    CHECK(other.launcher.folder_state().ok);
}

TEST("app: start switches preset the launcher and reach the command line") {
    const std::vector<std::string> args = {"nomovies",
                                           "sound",
                                           "0",
                                           "--click",
                                           "389,445,150",
                                           "--click",
                                           "10,20,30",
                                           "--speed",
                                           "0",
                                           "--mode",
                                           "borderless",
                                           "--autopilot-seed",
                                           "12",
                                           "--skipintro",
                                           "-showcase",
                                           "-showcase-speed",
                                           "max",
                                           "--mods",
                                           "D:/no mods here",
                                           "--sounddevice-x"};
    Rig rig("launcher_switches", {}, args);
    const std::vector<std::string> line = rig.launcher.arguments();
    const auto has = [&](std::vector<std::string> part) {
        for (size_t i = 0; i + part.size() <= line.size(); ++i)
            if (std::equal(part.begin(), part.end(), line.begin() + static_cast<std::ptrdiff_t>(i))) return true;
        return false;
    };
    CHECK(has({"--data", rig.game}));
    CHECK(has({"nomovies"}));
    CHECK(has({"sound", "0"}));
    CHECK(has({"--click", "389,445,150", "--click", "10,20,30"}));
    CHECK(has({"--speed", "0"}));
    CHECK(has({"--mode", "borderless"}));
    CHECK(has({"-autopilot-seed", "12"}));
    CHECK(has({"-skipintro"}));
    CHECK(has({"-showcase"}));
    CHECK(has({"-showcase-speed", "max"}));
    // Made absolute by the launcher; on Linux "D:/..." is a relative path.
    const auto mods = std::find(line.begin(), line.end(), "--mods");
    CHECK(mods != line.end() && mods + 1 != line.end() && (mods + 1)->ends_with("no mods here"));
    CHECK(rig.launcher.set("mods_dir", "here"));
    CHECK(std::filesystem::path(rig.launcher.model.value("mods_dir")).is_absolute());
    CHECK(has({"--settings", rig.ini}));  // -ini: the engine reads the file the launcher edits
    // One unknown switch is an error of the run, not silently dropped.
    CHECK_EQ(rig.launcher.run_switches().value_or(-1), 2);

    for (const char* bad : {"-1", "abc", "4294967296"}) {
        CHECK(rig.launcher.set("-autopilot-seed", bad));
        CHECK(!rig.launcher.problems().empty());
    }
}

TEST("app: the launcher names two mods that change the same text line, as the engine does") {
    const std::string mods = test::temp_dir("launcher_mods_folder");
    for (const char* name : {"one", "two"}) {
        const std::string dir = rl::join_path(mods, name);
        CHECK(rl::write_file(rl::join_path(dir, "text/eng.txt"), std::string("line12=") + name + "\r\n"));
    }
    CHECK(rl::write_file(rl::join_path(mods, "load_order.txt"), "one\r\ntwo\r\n"));
    Rig rig("launcher_mods", {}, {"--mods", mods});
    REQUIRE(rig.launcher.mods.list().size() == 2);
    const auto conflicts = rig.launcher.conflicts();
    REQUIRE(conflicts.size() == 1);
    CHECK_EQ(conflicts[0].winner, std::string("one"));
    CHECK_EQ(conflicts[0].loser, std::string("two"));

    CHECK(rl::write_file(rl::join_path(mods, "two/mod.ini"), "script=gone.lua\r\napi=1\r\n"));
    const auto noted = rig.launcher.conflicts();
    REQUIRE(noted.size() == 2);
    CHECK(noted[1].what.find("gone.lua") != std::string::npos);
}

TEST("app: the launcher has its title picture, lettering and spine") {
    const re::launcher::ui::Theme theme = restta::launcher::theme();
    CHECK(theme.title.height > theme.title.width);
    CHECK(!theme.lettering.empty());
    CHECK(!theme.spine.empty());
    CHECK(!theme.icon.empty());
    CHECK((theme.lettering.argb.front() >> 24) == 0);  // transparent ground
}
