// The finished restta-launcher beside the test program, on every system: opens and closes, draws itself, starts the
// built restta. Always with -background, without a visible window. The model of the launcher is in test_launcher.cpp.
#include "test.h"

#include "platform/platform.h"
#include "re/launcher/system.h"

#include <cstdlib>
#include <string>
#include <vector>

namespace rl = re::launcher;

namespace {

constexpr int kOk = 0, kNoGameData = 3;  // exit codes of the launcher (docs/launcher.md of anvil)

std::string built(const char* name) {
    std::string path = restta::platform::exe_dir() + name;
#ifdef _WIN32
    path += ".exe";
#endif
    return path;
}

// Its exit code, -1 if it did not start or hung.
int run_launcher(std::vector<std::string> args) {
    args.insert(args.begin(), "-background");
    const std::string background = rl::env_value("RESTTA_BACKGROUND");  // the launcher sets it for the engine only
    rl::Run start;
    start.exe = built("restta-launcher");
    start.args = std::move(args);
    start.capture = true;
    start.timeout_ms = 300000;
    const rl::RunResult result = rl::run(start);
    rl::set_env("RESTTA_BACKGROUND", background);
    if (result.started && !result.timed_out) return result.exit_code;
    test::fail(__FILE__, __LINE__, "restta-launcher did not end: " + result.error + result.output);
    return -1;
}

}  // namespace

TEST("app: the built launcher opens, draws itself and refuses Play without game data") {
    if (!restta::platform::file_exists(built("restta-launcher"))) SKIP("restta-launcher is not built");
    const std::string dir = test::temp_dir("launcher_program");
    CHECK_EQ(run_launcher({"-quit"}), kOk);
    CHECK_EQ(run_launcher({"-shot", dir + "launcher.png"}), kOk);
    CHECK(rl::file_size(dir + "launcher.png") > 20000);
    CHECK_EQ(run_launcher({"-data", dir, "-play"}), kNoGameData);
}

TEST("app: Play in the built launcher starts the built game with the chosen settings") {
    const std::string data = test::data_dir();
    if (data.empty()) SKIP("RESTTA_DATA fehlt");
#if !defined(_WIN32) && !defined(__APPLE__)
    // --headless too: SDL needs a video device (xvfb-run, or SDL_VIDEODRIVER=offscreen).
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY") && !std::getenv("SDL_VIDEODRIVER"))
        SKIP("no display");
#endif
    if (!restta::platform::file_exists(built("restta-launcher")) || !restta::platform::file_exists(built("restta")))
        SKIP("restta-launcher or restta is not built");
    const std::string dir = test::temp_dir("launcher_play");
    CHECK_EQ(run_launcher({"-ini", dir + "restta.ini", "-data", data, "-set", "Game/Language=ger", "--headless",
                           "--frames", "30", "--mission", "C1M1A", "--log", dir + "restta.log", "-play"}),
             kOk);
    std::string ini, log;
    CHECK(rl::read_file(dir + "restta.ini", &ini));
    CHECK(ini.find("Language = ger") != std::string::npos);
    CHECK(rl::read_file(dir + "restta.log", &log));
    CHECK(log.find("restta.ini (") != std::string::npos);  // the engine read the file the launcher wrote
    CHECK(log.find("C1M1A") != std::string::npos);
    CHECK(log.find("Exit-Code 0") != std::string::npos);
}
