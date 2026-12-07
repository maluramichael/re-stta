// Handbuch 11, zweiter Test: die Kommandozeile des Launchers mit allen Schaltern bauen, wie Windows zerlegen und mit
// dem Parser der Engine lesen.
//
// Der Bindestrich im Dateinamen ist Absicht: Der Parser (app/command_line.cpp) braucht render/display.cpp und die
// Leveltabelle, die der schmale Build des Launcher-Pakets nicht enthält (RESTTA_ONLY "test_launcher[a-z0-9_]*");
// volle Builds nehmen die Datei mit.
#include "test.h"

#include "app/command_line.h"
#include "app/launcher_model.h"

#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>

#include <shellapi.h>

TEST("app: der Parser der Engine liest jede Kommandozeile des Launchers ohne Warnung") {
    restta::app::LauncherModel model;
    for (const restta::app::SwitchInfo& s : restta::app::switch_table())
        REQUIRE(model.set(s.name, s.arg == restta::app::SwitchArg::None ? "1" : s.example));
    model.set("--data", "D:\\Games\\mit Leer\\");
    std::vector<std::string> args = model.arguments();
    args.insert(args.begin(), "restta.exe");
    const std::string line = restta::app::join_windows_command_line(args);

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
