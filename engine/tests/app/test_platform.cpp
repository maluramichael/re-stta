// Platform proof (#5471): the built restta opens its window (invisible, silent) and reaches mission C1M1A. One case per
// operating system, so progress/features.txt counts each on its own (results from the other systems come in through
// tools/engine_progress.py --record --platform). Linux needs a display, without one the case skips (xvfb-run works).
#include "platform/platform.h"
#include "platform/process.h"
#include "test.h"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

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
        std::FILE* f = std::fopen((dir + name).c_str(), "wb");
        REQUIRE(f != nullptr);
        std::fputs(text, f);
        std::fclose(f);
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
    REQUIRE(child.start({exe, "--background", "--data", data, "--settings", dir + "restta.ini", "--mission", "C1M1A",
                         "--seed", "1", "--script", dir + "run.txt"},
                        dir + "out.txt"));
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
