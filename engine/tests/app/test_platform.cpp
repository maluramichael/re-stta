// Platform proof (#5471): the built restta opens its window (invisible, silent) and reaches mission C1M1A. One case per
// operating system, so progress/features.txt counts each on its own (results from the other systems come in through
// tools/engine_progress.py --record --platform). Linux needs a display, without one the case skips (xvfb-run works).
#include "platform/platform.h"
#include "platform/process.h"
#include "test.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

namespace {

#ifdef __APPLE__
// Entry of a process in the list of the window server: `pid = 123 type="Foreground" flavor=3 ...`, a flag such as
// !signalled may stand before the type. Empty while the process is not registered.
std::string window_server_entry(const std::string& pid) {
    FILE* list = popen("/usr/bin/lsappinfo list", "r");
    if (!list) return {};
    std::string text;
    std::array<char, 4096> part{};
    while (const size_t n = fread(part.data(), 1, part.size(), list)) text.append(part.data(), n);
    pclose(list);
    const size_t at = text.find("pid = " + pid + " ");
    return at == std::string::npos ? std::string() : text.substr(at, text.find('\n', at) - at);
}

// RST-5912: automated runs put one icon each into the Dock. Looks at the process until its picture is there, because
// SDL makes it a foreground app only some time after the start.
void check_no_dock_icon(const std::string& pid_file, const std::string& shot) {
    int seen = 0, foreground = 0;
    for (int i = 0; i < 200 && !restta::platform::file_exists(shot); ++i) {
        std::string pid;
        std::ifstream(pid_file) >> pid;
        const std::string entry = pid.empty() ? pid : window_server_entry(pid);
        if (!entry.empty()) ++seen;
        if (entry.find("type=\"Foreground\"") != std::string::npos) ++foreground;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    CHECK(seen > 0);
    CHECK_EQ(foreground, 0);
}
#endif

void reach_mission() {
    const std::string data = test::data_dir();
    if (data.empty()) SKIP("RESTTA_DATA fehlt");
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) SKIP("no display (run under xvfb-run)");
#endif
#ifdef _WIN32
    const std::string exe = restta::platform::exe_dir() + "restta.exe";
#else
    const std::string exe = restta::platform::exe_dir() + "restta";
#endif
    if (!restta::platform::file_exists(exe)) SKIP("restta is not built");
    const std::string dir = restta::platform::exe_dir() + "platform-run/";
    REQUIRE(restta::platform::make_dir(dir));
    const std::string shot = dir + "mission.png";
    restta::platform::remove_file(shot);
    const auto put = [&dir](const char* name, const char* text) {
        std::ofstream f(dir + name, std::ios::binary);
        f << text;
        REQUIRE(f.good());
    };
    put("restta.ini", "[Display]\nWidth=640\nHeight=480\nMaxFps=60\n");  // waitfor counts frames
    put("run.txt",
        "waitfor state \"ladebildschirm: aus\" 1800\n"
        "waitfor state \"wurzelblende: aus\" 600\n"
        "waitfor log \"C1M1A: Dropship landed\" 300\n"
        "wait 30\n"
        "shot mission.png\n"
        "quit 0\n");
    restta::platform::ChildPipe child;
    // NOLINTNEXTLINE(misc-const-correctness): the macOS branch below prepends the shell
    std::vector<std::string> args = {exe,         "--background", "--data", data, "--settings", dir + "restta.ini",
                                     "--mission", "C1M1A",        "--seed", "1",  "--script",   dir + "run.txt"};
#ifdef __APPLE__
    const std::string pid_file = dir + "pid.txt";
    restta::platform::remove_file(pid_file);
    // The shell leaves its process id and becomes restta.
    args.insert(args.begin(), {"/bin/sh", "-c", "echo $$ > \"$0\"; exec \"$@\"", pid_file});
#endif
    REQUIRE(child.start(args, dir + "out.txt"));
#ifdef __APPLE__
    check_no_dock_icon(pid_file, shot);
#endif
    CHECK_EQ(child.finish(), 0);
    CHECK(restta::platform::file_exists(shot));
}

}  // namespace

#if defined(_WIN32)
TEST("platform: Windows window reaches mission C1M1A") {
    reach_mission();
}
#elif defined(__APPLE__)
TEST("platform: macOS window reaches mission C1M1A") {
    reach_mission();
}
#else
TEST("platform: Linux window reaches mission C1M1A") {
    reach_mission();
}
#endif
