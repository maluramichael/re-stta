// Handbuch 11, second test: build the command line of the launcher with every switch, split it as Windows does and
// read it with the parser of the engine.
#include "test.h"

#include "app/command_line.h"
#include "re/launcher/command.h"
#include "re/launcher/system.h"
#include "restta_launcher.h"

#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>

#include <shellapi.h>

TEST("app: the parser of the engine reads every command line of the launcher without a warning") {
    const std::string background = re::launcher::env_value("RESTTA_BACKGROUND");
    const std::string root = test::temp_dir("launcher_parser");
    re::launcher::ui::BoxView view(restta::launcher::theme());
    restta::launcher::Launcher launcher(restta::launcher::info(), view);
    view.attach(launcher);
    launcher.start(root, {"-background", "-data", "D:\\Games\\mit Leer\\"});
    for (const restta::app::SwitchInfo& s : restta::app::switch_table()) {
        if (s.name == "--data") continue;
        const std::string id = s.name == "--mods" ? "mods_dir" : std::string(s.name);
        // A choice by its words, everything else with the example of the table.
        const bool flag = s.arg == restta::app::SwitchArg::None;
        const bool on_off = s.name == "sound" || s.name == "--integer" || s.name == "--mousecapture";
        REQUIRE(launcher.model.set(id, flag ? "1" : on_off ? "1" : std::string(s.example)));
    }
    re::launcher::set_env("RESTTA_BACKGROUND", background);
    std::vector<std::string> args = launcher.arguments();
    args.insert(args.begin(), "restta.exe");
    const std::string line = re::launcher::join_command_line(args);

    const std::wstring wide(line.begin(), line.end());
    int n = 0;
    wchar_t** parts = CommandLineToArgvW(wide.c_str(), &n);
    REQUIRE(parts != nullptr);
    std::vector<std::string> narrow;
    for (int i = 0; i < n; ++i) {
        std::string a;
        for (const wchar_t* c = parts[i]; *c; ++c) a += static_cast<char>(*c);
        narrow.push_back(std::move(a));
    }
    LocalFree(reinterpret_cast<HLOCAL>(parts));
    CHECK(narrow == args);
    std::vector<const char*> argv;
    argv.reserve(narrow.size());
    for (const std::string& a : narrow) argv.push_back(a.c_str());

    const restta::app::CommandLine cl = restta::app::parse_command_line(static_cast<int>(argv.size()), argv.data());
    for (const std::string& w : cl.warnings) test::fail(__FILE__, __LINE__, w);
    CHECK_EQ(cl.data_dir, std::string("D:\\Games\\mit Leer\\"));
    CHECK(cl.no_movies && cl.headless && cl.dev && cl.background && cl.no_sound);
    CHECK_EQ(cl.speed.value_or(-1), 8);
    CHECK_EQ(cl.clicks.size(), 1u);
    CHECK_EQ(cl.mission, std::string("C1M2"));
}
#endif
