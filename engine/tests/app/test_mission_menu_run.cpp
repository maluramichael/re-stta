// RST-5852: the pause menu in a real mission run of the built restta, operated like a player does it: Escape, clicks
// on the buttons of the frame. Needs the game data; the window stays invisible and silent.
#include "test.h"

#include "game_child.h"
#include "platform/platform.h"
#include "platform/process.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

std::string built_restta() {
#ifdef _WIN32
    return restta::platform::exe_dir() + "restta.exe";
#else
    return restta::platform::exe_dir() + "restta";
#endif
}

std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

// The lines a command printed between "echo <mark>" and "echo end <mark>", without the time stamps of the log.
std::string block(const std::string& log, const std::string& mark) {
    const size_t from = log.find("== " + mark + " ==");
    const size_t to = log.find("== end " + mark + " ==");
    if (from == std::string::npos || to == std::string::npos) return {};
    std::string out;
    for (size_t at = log.find("soldat:", from); at != std::string::npos && at < to; at = log.find("soldat:", at + 1))
        out += log.substr(at, log.find('\n', at) - at) + '\n';
    return out;
}

// Start of a run: the mission with the landing over and the input free.
constexpr const char* kInMission =
    "waitfor state \"ladebildschirm: aus\" 100000\n"
    "waitfor state \"wurzelblende: aus\" 100000\n"
    "waitfor log \"C1M1A: Dropship landed\" 100000\n"
    "waitfor state \"eingabe_frei: ja\" 100000\n"
    "wait 60\n";

// Runs restta on C1M1A with the script and returns its log; empty data: the case is skipped.
std::string play(const std::string& name, const std::string& script) {
    const std::string data = test::data_dir();
    if (data.empty()) SKIP("RESTTA_DATA fehlt");
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) SKIP("no display (run under xvfb-run)");
#endif
    const std::string exe = built_restta();
    if (!restta::platform::file_exists(exe)) SKIP("restta is not built");
    const std::string dir = restta::platform::exe_dir() + name + "/";
    REQUIRE(restta::platform::make_dir(dir));
    {
        std::ofstream ini(dir + "restta.ini", std::ios::binary);
        ini << "[Display]\nWidth=640\nHeight=480\nMaxFps=60\n";  // waitfor counts frames
        std::ofstream run(dir + "run.txt", std::ios::binary);
        run << script;
        REQUIRE(run.good());
    }
    restta::platform::ChildPipe child;
    REQUIRE(child.start({exe, "--background", "--data", data, "--settings", dir + "restta.ini", "--mission", "C1M1A",
                         "--seed", "1", "--script", dir + "run.txt"},
                        dir + "out.txt"));
    CHECK_EQ(finish_game(child), 0);
    return read_file(restta::platform::exe_dir() + "restta.log");
}

}  // namespace

TEST("app: pause menu in a mission run: pause, volume, resume, restart, exit (RESTTA_DATA)") {
    std::string script = kInMission;
    script +=
        "select team\n"
        "order move 100,100\n"
        "wait 30\n"
        "key Escape\n"
        "waitfor state \"welt_pausiert: ja\" 600\n"
        "waitfor ui PauseResume 600\n"
        "echo == paused ==\nteam\necho == end paused ==\n"
        "wait 90\n"
        "shot pause.png\n"
        "echo == later ==\nteam\necho == end later ==\n"
        "click OP_SOUNDSFXUP\n"  // the left arrow: down
        "wait 30\n"
        "click PauseResume\n"
        "waitfor state \"welt_pausiert: nein\" 600\n"
        "wait 90\n"
        "echo == moved ==\nteam\necho == end moved ==\n"
        "key Escape\n"
        "waitfor state \"welt_pausiert: ja\" 600\n"
        "wait 10\n"
        "key Escape\n"
        "waitfor state \"welt_pausiert: nein\" 600\n"
        "key Escape\n"
        "waitfor ui PauseRestart 600\n"
        "wait 10\n"
        "click PauseRestart\n"
        "wait 120\n";  // past the loading screen, the camera rides lock the input again
    script += kInMission;
    script +=
        "echo == again ==\nteam\necho == end again ==\n"
        "key Escape\n"
        "waitfor ui PauseExit 600\n"
        "wait 10\n"
        "click PauseExit\n"
        "waitfor ui NewGame 100000\n"
        "quit 0\n";
    const std::string log = play("menu-run", script);
    const std::string paused = block(log, "paused");
    CHECK(!paused.empty());
    CHECK_EQ(block(log, "later"), paused);  // the world stands still
    CHECK(block(log, "moved") != paused);   // and runs on afterwards
    // Restart: the same mission is loaded a second time with the same soldiers.
    const size_t first = log.find("] C1M1A: Dropship landed");
    CHECK(first != std::string::npos && log.find("] C1M1A: Dropship landed", first + 1) != std::string::npos);
    CHECK(!block(log, "again").empty());
    CHECK_EQ(std::ranges::count(block(log, "again"), '\n'), std::ranges::count(paused, '\n'));
    CHECK(read_file(restta::platform::exe_dir() + "menu-run/restta.ini").find("volume_effects=0.9") !=
          std::string::npos);
}
